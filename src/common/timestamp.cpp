//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   timestamp.cpp
 *
 * @brief  Simple functions for retriveving time/date related information
 */

#include <ctime>
#include <fmt/chrono.h>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <string>


std::string GetLocaltime()
{
    auto now = std::time(nullptr);
    std::tm ltm{};
    localtime_r(&now, &ltm); // POSIX; thread-safe reentrant variant

    return fmt::format("{:%F %T} ", ltm);
}


std::string ConvertToLocaltime(std::time_t epoch)
{
    if (epoch > 0)
    {
        std::tm ltm{};
        localtime_r(&epoch, &ltm);
        return fmt::format("{:%F %X}", ltm);
    }
    return "";
}
