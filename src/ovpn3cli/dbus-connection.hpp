//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2026-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   dbus-connection.hpp
 *
 * @brief  Declares global variables used for D-Bus connections
 */

#pragma once

#include <gdbuspp/connection.hpp>


/**
 *  Global variable setting the D-Bus type to use.
 *
 *  This can be changed by setting the O3_CLI_USE_DBUS_SESSION
 *  environment.  The value is insignifiant
 *
 *  Any commands connecting to the D-Bus MUST use the
 *  CLI_DEFAULT_BUSTYPE variable.
 *
 *  This variable is defined in ovpn3cli.hpp and can only
 *  be modified if built with debug options (OPENVPN_DEBUG)
 */
extern DBus::BusType CLI_DBUS_BUSTYPE;
