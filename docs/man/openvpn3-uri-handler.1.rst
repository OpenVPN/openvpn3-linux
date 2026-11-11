====================
openvpn3-uri-handler
====================

------------------------------------------
OpenVPN 3 handler for ``openvpn://`` URIs
------------------------------------------

:Manual section: 1
:Manual group: OpenVPN 3 Linux

SYNOPSIS
========
| ``openvpn3-uri-handler`` ``openvpn://import-profile/https://...``
| ``openvpn3-uri-handler`` ``-h`` | ``--help``


DESCRIPTION
===========
This utility processes ``openvpn://`` URIs.  It is registered as the
handler for the ``x-scheme-handler/openvpn`` MIME type through the
``openvpn3-uri-handler.desktop`` file, which lets a web browser hand
``openvpn://`` links over to OpenVPN 3 Linux.

The typical use case is importing a configuration profile from a web
portal, after logging in with the web browser.
The URI can also be passed on the command line.

The result is printed on the console and, if a desktop session is
available, also shown as a desktop notification.


SUPPORTED URIS
==============

``openvpn://import-profile/``\ *DOWNLOAD-URL*
                      Downloads the configuration profile from
                      *DOWNLOAD-URL* and imports it as a persistent,
                      locked down profile owned by the calling user.

                      Only ``https://`` URLs with a valid server certificate
                      are accepted, also for redirects.  A ``tls-crypt-v2``
                      profile is requested.  The download is limited to
                      1 MiB and 60 seconds.  Profiles the Configuration
                      Manager considers invalid are refused.

                      The profile is named after its
                      ``OVPN_ACCESS_SERVER_PROFILE`` meta option.  Profiles
                      lacking this option are named after the server name,
                      so only one such profile per server can be imported.
                      If the name is already in use, a number is appended.


RE-IMPORTING PROFILES
=====================
Imported profiles get the system tags ``system:openvpn3-uri-import``
and ``system:uri-import=``\ *HASH*, where *HASH* is the SHA-256 hash of
the server name and the ``OVPN_ACCESS_SERVER_PROFILE`` value.

Importing the same profile again from the same server replaces the
calling user's profiles carrying the same *HASH* tag.  No other profiles
are replaced, also not those with the same name.

The new profile keeps the name, persistence, overrides, access control
list, user tags and the ``locked_down``, ``transfer_owner_session``,
``public_access`` and ``dco`` settings of the old one, and is sealed if
the old one was.  The old profile is only removed after the new one was
imported successfully.


EXIT STATUS
===========
``0`` on success, ``1`` on failure.


ENVIRONMENT
===========

``OPENVPN3_DEBUG``
                      If set, debug information is printed on the console.


SEE ALSO
========

``openvpn3``\(1)
``openvpn3-as``\(1)
``openvpn3-config-manage``\(1)
``openvpn3-configs-list``\(1)
``openvpn3-desktop-session-watcher``\(1)
