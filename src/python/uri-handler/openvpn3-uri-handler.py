#!/usr/bin/python3
#  OpenVPN 3 Linux client -- Next generation OpenVPN client
#
#  SPDX-License-Identifier: AGPL-3.0-only
#
#  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
#

##
# @file  openvpn3-uri-handler
#
# @brief  Handler for openvpn:// URIs.  Currently only the
#         openvpn://import-profile/<https-url> operation is supported,
#         which downloads a configuration profile (typically from a
#         web portal, after the user has authenticated in the web
#         browser) and imports it into the ConfigManager.
#
#         If the same profile has been imported earlier, the existing
#         profile is replaced while preserving the profile name,
#         overrides, ACL and other settings.

import argparse
import fcntl
import hashlib
import os
import re
import signal
import socket
import ssl
import sys
import urllib.error
import urllib.parse
import urllib.request
from xml.sax.saxutils import escape as xml_escape, unescape as xml_unescape

import dbus
import openvpn3


URI_SCHEME = 'openvpn://'
OP_IMPORT_PROFILE = 'import-profile'

# System tags assigned to profiles imported by this utility
TAG_URI_IMPORT = 'openvpn3-uri-import'
TAG_URI_IMPORT_ID = 'uri-import='

# Upper limit of the accepted configuration profile size
MAX_PROFILE_SIZE = 1024 * 1024

# Upper limit of the time it may take to download the profile, in seconds
DOWNLOAD_TIMEOUT = 60

# Upper limit of the length of messages shown to the user
MAX_MESSAGE_LENGTH = 256

OPENVPN3_DEBUG = os.getenv('OPENVPN3_DEBUG') is not None


class UriHandlerError(Exception):
    """Errors which should be presented to the user as-is"""
    pass


def sanitize(text):
    """
    Makes text, which may contain server provided parts, safe for
    showing it to the user, by
    replacing non-printable characters (like terminal escape sequences)
    and limiting the length.
    """

    text = ''.join(c if c.isprintable() else ' ' if c.isspace() else '�'
                   for c in str(text).strip())
    if len(text) > MAX_MESSAGE_LENGTH:
        text = text[:MAX_MESSAGE_LENGTH] + '...'
    return text


def DEBUG(msg):
    if OPENVPN3_DEBUG:
        print('[DEBUG] ' + msg, file=sys.stderr)


def WARNING(msg):
    print('WARNING: ' + sanitize(msg), file=sys.stderr)


class Notifier(object):
    """
    Reports the result to the user.  Messages are always printed to the
    console.  If a desktop session is available, a desktop notification
    is sent via the org.freedesktop.Notifications service as well; this
    is the only feedback the user gets when started from a web browser.

    Messages are sanitized here, so callers can pass server provided
    text as-is.
    """

    def __init__(self):
        self.__intf = None

        # Avoid D-Bus auto-launching a session bus if there is none
        rundir = os.getenv('XDG_RUNTIME_DIR')
        if os.getenv('DBUS_SESSION_BUS_ADDRESS') is None \
           and (rundir is None or not os.path.exists(os.path.join(rundir, 'bus'))):
            return

        try:
            bus = dbus.SessionBus()
            obj = bus.get_object('org.freedesktop.Notifications',
                                 '/org/freedesktop/Notifications')
            self.__intf = dbus.Interface(obj, 'org.freedesktop.Notifications')
        except dbus.exceptions.DBusException as e:
            DEBUG('Desktop notifications unavailable: ' + str(e))


    def __notify(self, summary, body, icon, urgency):
        if self.__intf is None:
            return
        try:
            self.__intf.Notify('OpenVPN 3 Linux', dbus.UInt32(0), icon,
                               summary, xml_escape(body), dbus.Array([], 's'),
                               {'urgency': dbus.Byte(urgency)},
                               dbus.Int32(-1))
        except dbus.exceptions.DBusException as e:
            DEBUG('Failed sending desktop notification: ' + str(e))


    def Success(self, summary, body):
        body = sanitize(body)
        print(body)
        self.__notify(summary, body, 'network-vpn', 1)


    def Error(self, summary, body):
        body = sanitize(body)
        print('ERROR: ' + body, file=sys.stderr)
        self.__notify(summary, body, 'dialog-error', 2)


def parse_import_uri(uri):
    """
    Parses an openvpn://import-profile/https://... URI and returns the
    embedded download URL.  Only https:// download URLs are accepted.
    """

    uri = uri.strip()
    if not uri.lower().startswith(URI_SCHEME):
        raise UriHandlerError(f'Unsupported URI; expected an {URI_SCHEME} URI')

    operation, sep, target = uri[len(URI_SCHEME):].partition('/')
    if OP_IMPORT_PROFILE != operation.lower():
        raise UriHandlerError(f'Unsupported operation "{operation}"; '
                              f'only "{OP_IMPORT_PROFILE}" is supported')
    if not target:
        raise UriHandlerError('The URI is missing the profile download URL')

    if 'https' != urllib.parse.urlsplit(target).scheme.lower():
        raise UriHandlerError('Only https:// download URLs are supported')

    return target


class HTTPSOnlyRedirectHandler(urllib.request.HTTPRedirectHandler):
    """Refuses HTTP redirects to anything else than https:// URLs"""

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if 'https' != urllib.parse.urlsplit(newurl).scheme.lower():
            raise UriHandlerError('Refusing to follow a redirect to a non-https URL')
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def parse_as_error(data):
    """
    Extracts the error message from an OpenVPN Access Server XML error
    response.  Returns None if the data is not such a response.

    This deliberately does not use an XML parser, to not be exposed to
    entity expansion attacks by malicious servers.
    """

    m = re.search(rb'<Error>.*?<Message>(.*?)</Message>', data, re.DOTALL)
    if not m:
        return None
    return xml_unescape(m.group(1).decode('utf-8', 'replace'))


def dbus_error_message(excp):
    """Returns the error message of a D-Bus exception, without the error name"""

    msg = excp.get_dbus_message()
    if msg.startswith('GDBus.Error:'):
        msg = msg.split(': ', 1)[-1]
    return msg


def download_timeout(signum, frame):
    raise UriHandlerError('Timeout while downloading the profile')


def fetch_profile(url):
    """
    Downloads the configuration profile from the given https:// URL.
    Returns a tuple of the profile and the name of the server it was
    downloaded from, after following any redirects.
    """

    # The fragment is never sent to the server, drop it
    parts = urllib.parse.urlsplit(url)
    query = (parts.query and parts.query + '&' or '') + 'tls-cryptv2=1'
    url = urllib.parse.urlunsplit(parts._replace(query=query, fragment=''))

    sslctx = ssl.create_default_context()
    handler = urllib.request.HTTPSHandler(context=sslctx,
                                          debuglevel=OPENVPN3_DEBUG and 1 or 0)
    opener = urllib.request.build_opener(handler, HTTPSOnlyRedirectHandler)
    opener.addheaders = [('User-agent',
                          'openvpn3-linux::openvpn3-uri-handler/'
                          + openvpn3.constants.VERSION)]

    DEBUG('Download URL: ' + url)
    host = urllib.parse.urlsplit(url).hostname

    # The socket timeout applies to each read, the alarm limits the time
    # the whole download may take.
    signal.signal(signal.SIGALRM, download_timeout)
    signal.alarm(DOWNLOAD_TIMEOUT)
    try:
        with opener.open(url, timeout=30) as response:
            host = urllib.parse.urlsplit(response.geturl()).hostname
            data = response.read(MAX_PROFILE_SIZE + 1)
    except urllib.error.HTTPError as e:
        # The server responding, which may be a redirect target
        host = urllib.parse.urlsplit(e.geturl()).hostname
        msg = parse_as_error(e.read(65536))
        msg = msg or f'Server responded with HTTP {e.code} {e.reason}'
        raise UriHandlerError(f'{host}: {msg}')
    except urllib.error.URLError as e:
        if isinstance(e.reason, ssl.SSLError) \
           and 'CERTIFICATE_VERIFY_FAILED' == e.reason.reason:
            # verify_message is only available with Python 3.7+
            detail = getattr(e.reason, 'verify_message', None)
            raise UriHandlerError('Server HTTPS certificate validation failed'
                                  + (detail and ': ' + detail or ''))
        elif isinstance(e.reason, ssl.SSLError):
            raise UriHandlerError('TLS error: ' + str(e.reason.reason))
        elif isinstance(e.reason, socket.gaierror):
            raise UriHandlerError(e.reason.strerror)
        raise UriHandlerError(str(e.reason))
    except (socket.timeout, TimeoutError):
        raise UriHandlerError('Timeout while downloading the profile')
    finally:
        signal.alarm(0)

    if len(data) > MAX_PROFILE_SIZE:
        raise UriHandlerError('The downloaded profile is too large')

    try:
        profile = data.decode('utf-8')
    except UnicodeDecodeError:
        raise UriHandlerError('The downloaded profile is not a valid text file')

    return profile, host


def get_profile_identity(profile, host):
    """
    Returns the value of the OVPN_ACCESS_SERVER_PROFILE meta option, which
    identifies the profile on the Access Server.  Profiles from other
    servers lack this option, those are identified by the server name.
    """

    m = re.search(r'^\s*#\s*OVPN_ACCESS_SERVER_PROFILE=(.*?)\s*$',
                  profile, re.MULTILINE)
    if not m or not m.group(1):
        return host
    return m.group(1)


def find_existing_profiles(cfgmgr, identity_tag):
    """
    Locates profiles owned by the calling user which were imported earlier
    for the same profile identity, via the system:uri-import= tag.  This
    works even if the profile was renamed.
    """

    uid = os.getuid()
    return [c for c in cfgmgr.SearchByTag('system:' + identity_tag)
            if int(c.GetProperty('owner')) == uid]


def capture_settings(cfg):
    """Retrieves the user settings of a configuration profile to preserve"""

    return {
        'name': str(cfg.GetConfigName()),
        'persistent': bool(cfg.GetProperty('persistent')),
        'readonly': bool(cfg.GetProperty('readonly')),
        'locked_down': bool(cfg.GetProperty('locked_down')),
        'transfer_owner_session': bool(cfg.GetProperty('transfer_owner_session')),
        'public_access': bool(cfg.GetProperty('public_access')),
        'dco': bool(cfg.GetProperty('dco')),
        'acl': [int(uid) for uid in cfg.GetProperty('acl')],
        'overrides': dict(cfg.GetOverrides()),
        'tags': cfg.GetTags(),
    }


def apply_settings(cfg, settings):
    """Applies settings retrieved by capture_settings() to a profile"""

    for prop in ('locked_down', 'transfer_owner_session', 'public_access', 'dco'):
        if bool(cfg.GetProperty(prop)) != settings[prop]:
            cfg.SetProperty(prop, settings[prop])

    for uid in settings['acl']:
        cfg.AccessGrant(dbus.UInt32(uid))

    for key, value in settings['overrides'].items():
        try:
            cfg.SetOverride(key, value)
        except dbus.exceptions.DBusException as e:
            WARNING(f'Could not restore the override "{key}": '
                    f'{dbus_error_message(e)}')

    for tag in settings['tags']:
        cfg.AddTag(tag)

    # Must be the last step, no changes are possible afterwards
    if settings['readonly']:
        cfg.Seal()


def lock_imports():
    """
    Serializes imports of the calling user, so that concurrent runs (like
    a link opened twice) do not replace the same profile.  The lock is
    released when the returned file descriptor is closed.
    """

    rundir = os.getenv('XDG_RUNTIME_DIR')
    if not rundir:
        return None
    fd = os.open(os.path.join(rundir, 'openvpn3-uri-handler.lock'),
                 os.O_RDWR | os.O_CREAT | os.O_CLOEXEC, 0o600)
    fcntl.flock(fd, fcntl.LOCK_EX)
    return fd


def unique_name(cfgmgr, name):
    """Appends a number to the profile name, if it is already in use"""

    candidate = name
    count = 1
    while cfgmgr.LookupConfigName(candidate):
        count += 1
        candidate = f'{name} ({count})'
    return candidate


def import_profile(profile, identity, host):
    """
    Imports the profile, replacing any earlier imported version of it.
    Returns a tuple of the new Configuration object and a boolean flag
    indicating whether an existing profile was replaced.
    """

    key = f'{host.lower()}\n{identity}'
    identity_tag = TAG_URI_IMPORT_ID + hashlib.sha256(key.encode('utf-8')).hexdigest()
    cfgmgr = openvpn3.ConfigurationManager(dbus.SystemBus())

    lock = lock_imports()
    try:
        existing = find_existing_profiles(cfgmgr, identity_tag)
        if existing:
            settings = capture_settings(existing[0])
            paths = ', '.join(str(c.GetPath()) for c in existing)
            DEBUG(f'Replacing profile(s) {paths}; preserving settings: {settings}')
            name = settings['name']
        else:
            settings = None
            name = unique_name(cfgmgr, identity)

        cfg = cfgmgr.Import(name, profile, False,
                            settings['persistent'] if settings else True,
                            [TAG_URI_IMPORT, identity_tag])
        try:
            # Import() also accepts unusable profiles, refuse those
            cfg.Validate()
            if settings:
                apply_settings(cfg, settings)
            else:
                cfg.SetProperty('locked_down', True)
        except Exception:
            try:
                cfg.Remove()
            except dbus.exceptions.DBusException as e:
                WARNING(f'Could not remove the new profile {cfg.GetPath()}: '
                        f'{dbus_error_message(e)}')
            raise

        # The import succeeded, failing to remove an old profile is no error
        for old in existing:
            try:
                old.Remove()
            except dbus.exceptions.DBusException as e:
                WARNING(f'Could not remove the old profile {old.GetPath()}: '
                        f'{dbus_error_message(e)}')
    finally:
        if lock is not None:
            os.close(lock)

    return cfg, bool(existing)


def main():
    cmdparser = argparse.ArgumentParser(
        description='OpenVPN 3 handler for openvpn:// URIs',
        usage='%(prog)s openvpn://import-profile/https://...')
    cmdparser.add_argument('uri', metavar='URI',
                           help='The openvpn:// URI to process')
    opts = cmdparser.parse_args()

    notify = Notifier()
    try:
        url = parse_import_uri(opts.uri)
        profile, host = fetch_profile(url)
        identity = get_profile_identity(profile, host)

        cfg, replaced = import_profile(profile, identity, host)
        name = cfg.GetConfigName()

        DEBUG(f'Configuration path: {cfg.GetPath()}')
        notify.Success('OpenVPN profile imported',
                       f'The VPN profile "{name}" from {host} was '
                       f'{"updated" if replaced else "imported"} successfully')
        return 0

    except UriHandlerError as e:
        notify.Error('OpenVPN profile import failed', str(e))
    except dbus.exceptions.DBusException as e:
        notify.Error('OpenVPN profile import failed',
                     'Could not import the profile: ' + dbus_error_message(e))
    except RuntimeError as e:
        notify.Error('OpenVPN profile import failed', str(e))
    except Exception as e:
        # Started by a web browser, the traceback is not seen by anyone
        notify.Error('OpenVPN profile import failed',
                     f'Unexpected error: {e}')
        raise
    return 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        print()
        sys.exit(1)
