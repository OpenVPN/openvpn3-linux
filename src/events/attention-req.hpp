//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2024-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   attention-req.hpp
 *
 * @brief  Provides the handling object for AttentionRequired signals
 */

#pragma once

#include <string>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <gdbuspp/glib2/utils.hpp>
#include <gdbuspp/signals/group.hpp>

#include "dbus/constants.hpp"


namespace Events {

struct AttentionReq
{
    ClientAttentionType type = ClientAttentionType::UNSET;
    ClientAttentionGroup group = ClientAttentionGroup::UNSET;
    std::string message = {};

    AttentionReq() = default;
    AttentionReq(ClientAttentionType att_type,
                 ClientAttentionGroup att_group,
                 const std::string &msg);
    AttentionReq(GVariant *params);
    ~AttentionReq() = default;

    static DBus::Signals::SignalArgList SignalDeclaration() noexcept;

    void reset();
    bool empty() const;

    std::string Type() const;
    std::string Group() const;
    std::string Message() const;

    GVariant *GetGVariant() const;

    friend std::ostream &operator<<(std::ostream &os, const AttentionReq &ev)
    {
        return os << fmt::format(FMT_COMPILE("AttentionReq('{:s}', '{:s}'): '{}'"),
                                 ev.type,
                                 ev.group,
                                 ev.message);
    }
};

} // namespace Events


/**
 *  {fmt} support for formatting Events::AttentionReq objects
 *
 *  Using {} on a ClientAttentionGroup type will use the string representation
 *  of the ClientAttentionType/ClientAttentionGroup values.
 *  Using {:n} will use the numeric representation of those value.
 *
 */
template <>
struct fmt::formatter<Events::AttentionReq> : fmt::formatter<std::string_view>
{
    bool print_num = false;

    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        auto it = ctx.begin();
        if (it != ctx.end() && *it == 'n')
        {
            print_num = true;
            ++it;
        }

        if (it != ctx.end() && *it != '}')
        {
            throw fmt::format_error("invalid format spec for ClientAttentionGroup");
        }

        return it;
    }

    template <typename FormatContext>
    auto format(Events::AttentionReq ev, FormatContext &ctx) const
    {
        if (print_num)
        {
            return fmt::format_to(ctx.out(),
                                  FMT_COMPILE("AttentionReq({}, {}): {:?}"),
                                  ev.type,
                                  ev.group,
                                  ev.message);
        }

        return fmt::format_to(ctx.out(),
                              FMT_COMPILE("AttentionReq('{:s}', '{:s}'): '{}'"),
                              ev.type,
                              ev.group,
                              ev.message);
    }
};