//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   request-queue-client2.cpp
 *
 * @brief  This is a similar test client as request-queue-client, but it will
 *         only to a single iteration.
 */

#include <vector>
#include <fmt/compile.h>
#include <fmt/printf.h>
#include <gdbuspp/connection.hpp>
#include <gdbuspp/proxy.hpp>

#include "common/requiresqueue.hpp"
#include "dbus/requiresqueue-proxy.hpp"


void dump_requires_slot(ClientAttentionType type, ClientAttentionGroup group, struct RequiresSlot &reqdata)
{
    fmt::print(FMT_COMPILE(
                   "        Type: [{}] {:s}\n"
                   "       Group: [{}] {:s}\n"
                   "          Id: {}\n"
                   "        Name: {}\n"
                   "       Value: {}\n"
                   " Description: {}\n"
                   "    Provided: {}\n"
                   "------------------------------------------------------------\n"),
               type,
               type,
               group,
               group,
               reqdata.id,
               reqdata.name,
               reqdata.value,
               reqdata.user_description,
               reqdata.provided);
}



int main()
{
    auto conn = DBus::Connection::Create(DBus::BusType::SESSION);
    DBusRequiresQueueProxy queue(conn,
                                 "net.openvpn.v3.tests.requiresqueue",
                                 "net.openvpn.v3.tests.requiresqueue",
                                 "/net/openvpn/v3/tests/features/requiresqueue",
                                 "t_QueueCheckTypeGroup",
                                 "t_QueueFetch",
                                 "t_QueueCheck",
                                 "t_ProvideResponse");
    auto proxy = DBus::Proxy::Client::Create(conn, "net.openvpn.v3.tests.requiresqueue");
    auto prxtgt = DBus::Proxy::TargetPreset::Create("/net/openvpn/v3/tests/features/requiresqueue",
                                                    "net.openvpn.v3.tests.requiresqueue");

    GVariant *r = proxy->Call(prxtgt, "ServerDumpResponse");
    g_variant_unref(r);

    try
    {
        for (auto &type_group : queue.QueueCheckTypeGroup())
        {
            ClientAttentionType type;
            ClientAttentionGroup group;
            std::tie(type, group) = type_group;

            std::vector<struct RequiresSlot> slots;
            queue.QueueFetchAll(slots, type, group);

            for (auto &s : slots)
            {
                dump_requires_slot(type, group, s);
            }
        }
    }
    catch (const DBus::Exception &excp)
    {
        fmt::print(stderr, FMT_COMPILE("-- ERROR -- |{}|\n"), excp.GetRawError());
        return 1;
    }
    return 0;
};
