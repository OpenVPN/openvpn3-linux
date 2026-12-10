//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018 - 2023  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018 - 2023  David Sommerseth <davids@openvpn.net>
//  Copyright (C) 2019 - 2023  Lev Stipakov <lev@openvpn.net>
//

/**
 * @file   netcfg-changeevent.hpp
 *
 * @brief  Defines constants and provides structs/object capable of handling
 *         network change events from net.openvpn.v3.netcfg
 */

#pragma once

#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <fmt/ostream.h>
#include <ostream>
#include <vector>
#include <gdbuspp/signals/group.hpp>

#include "netcfg-exception.hpp"
#include "netcfg-changetype.hpp"


struct NetCfgChangeEvent
{
    NetCfgChangeEvent(const NetCfgChangeType &t,
                      const std::string &dev,
                      const NetCfgChangeDetails &d) noexcept;
    NetCfgChangeEvent(GVariant *params);
    NetCfgChangeEvent() noexcept;

    void reset() noexcept;
    bool empty() const noexcept;


    static DBus::Signals::SignalArgList SignalDeclaration() noexcept
    {
        return {{"type", glib2::DataType::DBus<NetCfgChangeType>()},
                {"device", glib2::DataType::DBus<std::string>()},
                {"details", "a{ss}"}};
    }


    static std::string TypeStr(NetCfgChangeType type,
                               bool tech_form = false) noexcept;

    static std::vector<std::string> FilterMaskList(const uint32_t mask,
                                                   bool tech_form = false);


    static std::string FilterMaskStr(const uint16_t mask,
                                     bool tech_form = false,
                                     const std::string &separator = ", ")
    {
        return fmt::format(FMT_COMPILE("{}"),
                           fmt::join(FilterMaskList(mask, tech_form), separator));
    }


    GVariant *GetGVariant() const;

    std::string str() const;
    operator std::string() const;

    friend std::ostream &operator<<(std::ostream &os, const NetCfgChangeEvent &s)
    {
        return os << s.str();
    }

    bool operator==(const NetCfgChangeEvent &compare) const;
    bool operator!=(const NetCfgChangeEvent &compare) const;


    NetCfgChangeType type;
    std::string device;
    NetCfgChangeDetails details;
};


template <>
struct fmt::formatter<NetCfgChangeEvent> : fmt::ostream_formatter
{
};