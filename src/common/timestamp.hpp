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

#include <ctime>
#include <string>

/**
 *  Get a timestamp of the current date and time for the local
 *  time zone.  Format is the ISO standard without time zone
 *  - YYYY-MM-DD HH:MM:SS
 *
 * @return  Returns a string with the date and time
 */
std::string GetLocaltime();


/**
 *  Converts a time_t (epoch) value to a human readable
 *  date/time string, based on the local time zone.
 *
 * @param epoch         time_t value to convert
 * @return std::string containing the human readable representation
 */
std::string ConvertToLocaltime(std::time_t epoch);
