//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  Răzvan Cojocaru <razvan.cojocaru@openvpn.com>
//

#pragma once

#include <string>
#include <fmt/compile.h>
#include <fmt/format.h>


namespace DevPosture {

struct SysInfo
{
    SysInfo();

    struct Uname
    {
        std::string sysname;
        std::string machine;
        std::string version;
        std::string release;
    };

    struct OSRelease
    {
        std::string version_id;
        std::string id;
        std::string cpe;
        std::string extra_version;
    };

    std::string str() const;
    operator std::string() const;

    Uname uname;
    OSRelease os_release;
};

struct DateTime
{
    DateTime();

    std::string str() const;
    operator std::string() const;

    std::string date;
    std::string time;
    std::string timezone;
};

} // namespace DevPosture



template <>
struct fmt::formatter<DevPosture::SysInfo>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const DevPosture::SysInfo &si, FormatContext &ctx) const
    {
        std::string s = si.str();
        return std::copy(s.begin(), s.end(), ctx.out());
    }
};


template <>
struct fmt::formatter<DevPosture::DateTime>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const DevPosture::DateTime &dt, FormatContext &ctx) const
    {
        std::string s = dt.str();
        return std::copy(s.begin(), s.end(), ctx.out());
    }
};
