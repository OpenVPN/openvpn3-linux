//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//  Copyright (C)  Lev Stipakov <lev@openvpn.net>
//

/**
 * @file   request-queue-client.cpp
 *
 * @brief  Simple client side unit test of the RequestQueue class.  This
 *         will attempt to connect to the D-Bus service provided by
 *         request-queue-server on the session bus.  It will query for
 *         all unresolved requests prepared by the server side and generate
 *         test data it will provide back to the service.  To check
 *         if this was done correctly, check the server side console as
 *         the generated data will be present there only (by design).
 *         This test will stress the server, by sending 250 requests
 *         rapidly, where it will tell the server to do a reset between
 *         each iteration.
 */

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "common/requiresqueue.hpp"
#include "dbus/requiresqueue-proxy.hpp"


void dump_requires_slot(struct RequiresSlot &reqdata, unsigned int id)
{
    fmt::print(FMT_COMPILE(
                   "          Id: ({}) {}\n"
                   "        Name: {}\n"
                   "       Value: {}\n"
                   " Description: {}\n"
                   "Hidden input: {}\n"
                   "    Provided: {}\n"
                   "------------------------------------------------------------\n"),
               id,
               reqdata.id,
               reqdata.name,
               reqdata.value,
               reqdata.user_description,
               reqdata.hidden_input,
               reqdata.provided);
}


int main(int argc, char **argv)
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

    int iterations = 250;
    if (argc == 2)
    {
        int it = ::atoi(argv[1]);
        iterations = (it > 0 ? it : iterations);
    }


    for (int i = 0; i < iterations; i++)
    {
        r = proxy->Call(prxtgt, "Init");
        g_variant_unref(r);

        auto res = queue.QueueCheckTypeGroup();
        if (res.empty())
        {
            fmt::print("-- ERROR -- | empty response from queue.QueueCheckTypeGroup() |\n");
            return 1;
        }
        bool up, cs, cd, pk, ap;
        up = cs = cd = pk = ap = false;
        uint32_t chkval = rand() + 1;
        for (auto &type_group : res)
        {
            ClientAttentionType type;
            ClientAttentionGroup group;
            std::tie(type, group) = type_group;
            switch (group)
            {
            case ClientAttentionGroup::USER_PASSWORD:
                up = true;
                break;

            case ClientAttentionGroup::CHALLENGE_STATIC:
                cs = true;
                break;

            case ClientAttentionGroup::CHALLENGE_DYNAMIC:
                cd = true;
                break;

            case ClientAttentionGroup::PK_PASSPHRASE:
                pk = true;
                break;

            case ClientAttentionGroup::CHALLENGE_AUTH_PENDING:
                ap = true;
                break;

            default:
                fmt::print(stderr, FMT_COMPILE("-- ERROR -- | unknown group {}|\n"), group);
                return 1;
            }

            for (auto &id : queue.QueueCheck(type, group))
            {
                try
                {
                    struct RequiresSlot reqdata;
                    reqdata = queue.QueueFetch(type, group, id);

                    dump_requires_slot(reqdata, id);

                    uint32_t val_id = reqdata.id + chkval;
                    reqdata.value = fmt::format(FMT_COMPILE("generated-data_{}_{}"), reqdata.name, val_id);
                    queue.ProvideResponse(reqdata);
                    fmt::print(FMT_COMPILE("Provided: '{}' = '{}'\n"), reqdata.name, reqdata.value);
                }
                catch (const DBus::Exception &excp)
                {
                    fmt::print(stderr, FMT_COMPILE("-- ERROR -- |{}|\n"), excp.GetRawError());
                    return 1;
                }
            }
        }

        if (!up || !cs || !cd || !pk || !ap)
        {
            fmt::print(stderr, "-- ERROR -- | one of type groups is missing |\n");
            return 1;
        }

        GVariantBuilder *params = glib2::Builder::Create("(su)");
        glib2::Builder::Add<std::string>(params, "generated-data_");
        glib2::Builder::Add<uint32_t>(params, chkval);
        r = proxy->Call(prxtgt, "Validate", glib2::Builder::Finish(params));
        auto chk = glib2::Value::Extract<bool>(r, 0);
        g_variant_unref(r);
        if (!chk)
        {
            fmt::print(stderr, "-- ERROR -- | Validation failed\n");
            return 1;
        }
        r = proxy->Call(prxtgt, "ServerDumpResponse");
        g_variant_unref(r);
    }
    fmt::print("Done\n");
    return 0;
}
