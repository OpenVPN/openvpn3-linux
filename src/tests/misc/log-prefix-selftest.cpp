//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018 - 2023  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018 - 2023  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   log-prefix-selftest.cpp
 *
 * @brief  Simple test of the LogPrefix() function
 */

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "build-config.h"
#include "log/log-helpers.hpp"


int main(int argc, char **argv)
{
    for (int group = 0; group <= LogGroupCount; group++)
    {
        for (int catg = 0; catg <= 9; catg++)
        {
            try
            {
                fmt::print(FMT_COMPILE("[{:2}, {:2}] {}\n"),
                           group,
                           catg,
                           LogPrefix((LogGroup)group, (LogCategory(catg))));
            }
            catch (LogException &e)
            {
                fmt::print(stderr, FMT_COMPILE("Failed: {}\n"), e.what());
            }
        }
    }
    return 0;
}
