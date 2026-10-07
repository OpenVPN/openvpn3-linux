//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2021 - 2023  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2021 - 2023  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   machineid-test.cpp
 *
 * @brief  Simple stand-alone test program for MachineID
 */

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "build-config.h"
#include "common/machineid.hpp"


int main()
{
    try
    {
        MachineID machine_id;
        fmt::print(FMT_COMPILE("Machine ID: {}\n"), machine_id);
        machine_id.success();
    }
    catch (const MachineIDException &excp)
    {
        fmt::print(stderr, FMT_COMPILE("** ERROR **  {}\n"), excp.GetError());
        return 2;
    }
    return 0;
}
