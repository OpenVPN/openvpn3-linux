#  OpenVPN 3 Linux - Next generation OpenVPN
#
#  SPDX-License-Identifier: AGPL-3.0-only
#
#  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>


uri_handler_bindir = get_option('prefix') / get_option('bindir')
uri_handler_appdir = get_option('prefix') / get_option('datadir') / 'applications'

custom_target('openvpn3-uri-handler',
    input: 'openvpn3-uri-handler.py',
    output: 'openvpn3-uri-handler',
    command: [cp_prog, '@INPUT@', '@OUTPUT@'],
    install: true,
    install_mode: 'rwxr-xr-x',
    install_dir: uri_handler_bindir,
)

configure_file(
    input: 'openvpn3-uri-handler.desktop.in',
    output: 'openvpn3-uri-handler.desktop',
    configuration: configuration_data({
        'BINDIR': uri_handler_bindir,
    }),
    install: true,
    install_dir: uri_handler_appdir,
)

# Register the openvpn:// URI scheme handler in the desktop database.
# This is skipped for staged (DESTDIR) installs; distribution packages
# are expected to handle this via their own install triggers.
update_desktop_db = find_program('update-desktop-database', required: false)
if update_desktop_db.found()
    meson.add_install_script(update_desktop_db, '-q', uri_handler_appdir,
                             skip_if_destdir: true)
endif
