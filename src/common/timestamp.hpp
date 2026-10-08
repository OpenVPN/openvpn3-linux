//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   timestamp.hpp
 *
 * @brief  Simple functions for retriveving time/date related information
 *
 */

#pragma once

#include <string>

/**
 *  Get a timestamp of the current date and time for the local
 *  time zone.  Format is the ISO standard without time zone
 *  - YYYY-MM-DD HH:MM:SS
 *
 * @return  Returns a string with the date and time
 */
std::string GetLocaltime();
