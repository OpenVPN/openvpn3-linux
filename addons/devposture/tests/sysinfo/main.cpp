//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  Răzvan Cojocaru <razvan.cojocaru@openvpn.com>
//

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "sysinfo.hpp"


int main()
{
    try
    {
        DevPosture::SysInfo info;
        fmt::print(FMT_COMPILE("Platform:\n{}\n"), info);

        DevPosture::DateTime dt;
        fmt::print(FMT_COMPILE("Date/time:\n{}\n"), dt);
    }
    catch (const std::exception &e)
    {
        fmt::print(stderr, FMT_COMPILE("Exception caught: {}\n"), e.what());
        return 1;
    }
}
