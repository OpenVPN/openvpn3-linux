//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2017-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   gettimestamp.cpp
 *
 * @brief  Tests the GetLocaltime() function
 */

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "common/timestamp.hpp"


int main()
{
    fmt::print(FMT_COMPILE("Current Timestamp: {}\n"), GetLocaltime());
    return 0;
}
// ambiguous