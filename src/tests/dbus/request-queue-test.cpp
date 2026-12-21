//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2024-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  David Sommerseth <davids@openvpn.net>

/**
 * @file   request-queue-test.cpp
 *
 * @brief  This is a combination of request-queue-client1 and
 *         request-queue-client2, with the purpose of being used as an
 *         automated test via Meson
 */

#include <fmt/compile.h>
#include <fmt/printf.h>
#include <thread>
#include <unistd.h>

#include "common/requiresqueue.hpp"
#include "dbus/requiresqueue-proxy.hpp"


int main(int argc, char **argv)
{
    int iterations = 100;
    if (argc < 2)
    {
        fmt::print(stderr, FMT_COMPILE("{}: path/to/request-queue-service [iterations]\n"), argv[0]);
        return 2;
    }
    std::string service_exe(argv[1]);

    if (argc == 3)
    {
        int it = ::atoi(argv[2]);
        iterations = (it > 0 ? it : iterations);
    }

    pid_t service_pid = -1;
    std::thread req_service(
        [&service_pid, &service_exe]()
        {
            service_pid = fork();
            if (0 == service_pid)
            {
                std::string logf = fmt::format(
                    FMT_COMPILE("request-queue-service-{}.log"),
                    getpid());
                const char *argv[] = {"request-queue-service",
                                      logf.c_str(),
                                      nullptr};
                execv(service_exe.c_str(), (char *const *)argv);
                throw std::runtime_error("Failed starting request-queue-service");
            }
            // fmt::print("-- request-queue-service pid: {}\n", service_pid);
        });
    usleep(50000);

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


    int test_result = 0;
    for (int i = 0; i < iterations; i++)
    {
        r = proxy->Call(prxtgt, "Init");
        g_variant_unref(r);

        auto res = queue.QueueCheckTypeGroup();
        if (res.empty())
        {
            fmt::print(stderr, "-- ERROR -- | empty response from queue.QueueCheckTypeGroup() |\n");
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
                fmt::print(stderr, "-- ERROR -- | unknown group {}\n", group);
                return 1;
            }

            for (auto &id : queue.QueueCheck(type, group))
            {
                try
                {
                    struct RequiresSlot reqdata;
                    reqdata = queue.QueueFetch(type, group, id);

                    uint32_t val_id = reqdata.id + chkval;
                    if (ClientAttentionGroup::CHALLENGE_AUTH_PENDING == reqdata.group)
                    {
                        // Inject some control characters which should be filtered
                        // out at the service side receiving the value
                        reqdata.value = fmt::format(
                            FMT_COMPILE("generated-data_{}\x0a\x0b_\r\n{}"),
                            reqdata.name,
                            val_id);
                    }
                    else
                    {
                        reqdata.value = fmt::format(
                            FMT_COMPILE("generated-data_{}_{}"),
                            reqdata.name,
                            val_id);
                    }

                    queue.ProvideResponse(reqdata);
                    // fmt::print(FMT_COMPILE("Provided: '{}' = '{}'\n"), reqdata.name, reqdata.value);
                }
                catch (const DBus::Exception &excp)
                {
                    fmt::print(stderr,
                               FMT_COMPILE("-- ERROR -- |{}|\n"),
                               excp.GetRawError());
                    test_result = 1;
                    throw;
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
    }

    // Stop the request-queue-server process started in the beginning
    kill(service_pid, SIGTERM);
    if (req_service.joinable())
    {
        req_service.join();
    }
    return test_result;
}
