//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   config-override-selftest.cpp
 *
 * @brief  Imports a minimalistic configuration profile and tests the various
 *         overrides available
 */

#include <algorithm>
#include <exception>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/printf.h>
#include <fmt/ranges.h>
#include <gdbuspp/connection.hpp>
#include <gdbuspp/object/path.hpp>

#include "configmgr/proxy-configmgr.hpp"



bool check_override_value(const Override ov, bool expect)
{
    if (!std::holds_alternative<bool>(ov.value))
    {
        return false;
    }

    return expect == std::get<bool>(ov.value);
}


bool check_override_value(const Override ov, std::string expect)
{
    if (!std::holds_alternative<std::string>(ov.value))
    {
        return false;
    }

    return expect == std::get<std::string>(ov.value);
}


int run_test_expect_failure(const std::string &test_descr,
                            const std::string exception_string,
                            std::function<void()> &&test_func)
{
    fmt::print(FMT_COMPILE(".. Testing {} ... "), test_descr);
    try
    {
        test_func();
        fmt::print("FAIL\n");
    }
    catch (const DBus::Exception &excp)
    {
        std::string e(excp.what());
        if (e.find(exception_string) != std::string::npos)
        {
            fmt::print("PASS\n");
            return 0;
        }

        fmt::print(FMT_COMPILE("ERROR:{}\n"), excp.what());
    }
    return 1;
}


int run_test_expect_success(const std::string &test_descr,
                            std::function<bool()> &&test_func)
{
    fmt::print(FMT_COMPILE(".. {} ... "), test_descr);
    try
    {
        if (test_func())
        {
            fmt::print("PASS\n");
            return 0;
        }
        fmt::print("FAIL\n");
    }
    catch (const DBus::Exception &excp)
    {
        fmt::print(FMT_COMPILE("EXCEPTION: {}\n"), excp.what());
    }
    return 1;
}



int main(int argc, char **argv)
{
    DBus::BusType bus = DBus::BusType::SYSTEM;
    if (argc > 1 && std::string(argv[1]) == "--use-session-bus")
    {
        bus = DBus::BusType::SESSION;
    }

    auto conn = DBus::Connection::Create(bus);

    OpenVPN3ConfigurationProxy::Ptr cfgmgr = nullptr;
    try
    {
        cfgmgr = OpenVPN3ConfigurationProxy::Create(conn,
                                                    Constants::GenPath("configuration"));
        cfgmgr->Ping();
        if (!cfgmgr->CheckObjectExists())
        {
            throw std::runtime_error("Service unavailable");
        }
    }
    catch (const std::exception &)
    {
        // Skip this test if the config manager service is unavailable
        return 77;
    }

    std::string profile = fmt::format(FMT_COMPILE("{}\n{}\n{}\n"),
                                      "dev tun",
                                      "remote localhost",
                                      "client");
    DBus::Object::Path cfgpath = cfgmgr->Import("selftest:overrides",
                                                profile,
                                                false,
                                                false);

    OpenVPN3ConfigurationProxy cfgobj(conn, cfgpath);
    unsigned int failed = 0;

    failed += run_test_expect_failure(
        "unsetting an unset override",
        "Override \"ipv6\" has not been set",
        [&cfgobj]()
        {
            auto ov = GetConfigOverride("ipv6");
            cfgobj.UnsetOverride(*ov);
        });

    failed += run_test_expect_failure(
        "unsetting an invalid override",
        "Override \"non-existing-override\" has not been set",
        [&cfgobj]()
        {
            Override ov = {"non-existing-override",
                           std::string{},
                           "Non-existing override"};
            cfgobj.UnsetOverride(ov);
        });

    failed += run_test_expect_failure(
        "setting an invalid override",
        "Invalid override key \"non-existing-override\"",
        [&cfgobj]()
        {
            const Override ov = {"non-existing-override",
                                 std::string{},
                                 "Non-existing override"};
            cfgobj.SetOverride(ov, std::string("string-value"));
        });

    failed += run_test_expect_failure(
        "setting an override with invalid type [bool:string] (1)",
        "Invalid override data type for \"dns-sync-lookup\"",
        [&cfgobj]()
        {
            auto ov = GetConfigOverride("dns-sync-lookup");
            cfgobj.SetOverride(*ov, std::string("string-value"));
        });

    failed += run_test_expect_failure(
        "setting an override with invalid type [bool:string] (2)",
        "Invalid override data type for \"dns-sync-lookup\"",
        [&cfgobj]()
        {
            auto ov = GetConfigOverride("dns-sync-lookup");
            ov->value = std::string{};
            cfgobj.SetOverride(*ov, std::string("string-value"));
        });

    failed += run_test_expect_failure(
        "setting an override with invalid type [string:bool] (1)",
        "Invalid override data type for \"server-override\"",
        [&cfgobj]()
        {
            auto ov = GetConfigOverride("server-override");
            cfgobj.SetOverride(*ov, true);
        });

    failed += run_test_expect_failure(
        "setting an override with invalid type [string:bool] (2)",
        "Invalid override data type for \"server-override\"",
        [&cfgobj]()
        {
            const Override ov = {"server-override",
                                 false,
                                 "Non-existing override"};
            cfgobj.SetOverride(ov, true);
        });

    failed += run_test_expect_success(
        "Testing setting a string override with ASCII control chars (need to be removed by service)",
        [&cfgobj]() -> bool
        {
            const Override ov = {"server-override",
                                 true,
                                 "Value containing ctrl chars"};
            cfgobj.SetOverride(ov, std::string("abc\x01\x02\x03\ndef\n\nghi\r\n"));
            auto chk = cfgobj.GetOverrideValue(ov.key);
            bool res = "abcdefghi" == std::get<std::string>(chk.value);
            cfgobj.UnsetOverride(ov);
            return res;
        });

    failed += run_test_expect_success(
        "Checking all overrides are unset",
        [&cfgobj]() -> bool
        {
            std::vector<Override> overrides = cfgobj.GetOverrides();
            return overrides.size() == 0;
        });


    // Set all overrides to some values
    std::vector<std::string> failed_overrides;
    for (auto &cfgoverride : configProfileOverrides)
    {
        if (std::holds_alternative<std::string>(cfgoverride.value))
        {
            auto override_str = std::string("override:").append(cfgoverride.key);
            int res = run_test_expect_success(
                fmt::format(FMT_COMPILE("Setting override [type string] '{}' = '{}'"),
                            cfgoverride.key,
                            override_str),
                [&cfgobj, &cfgoverride, &override_str]() -> bool
                {
                    cfgobj.SetOverride(cfgoverride, override_str);
                    return true;
                });

            if (res != 0)
            {
                failed_overrides.push_back(cfgoverride.key);
            }
        }
        else
        {
            int res = run_test_expect_success(
                fmt::format(FMT_COMPILE("Setting override: [type boolean] '{}' = true"),
                            cfgoverride.key),
                [&cfgobj, &cfgoverride]() -> bool
                {
                    cfgobj.SetOverride(cfgoverride, true);
                    return true;
                });
            if (res != 0)
            {
                failed_overrides.push_back(cfgoverride.key);
            }
        }
    }
    failed += failed_overrides.size();

    // Get all the overrides, and check if the value is what we expects
    std::vector<Override> chkov = cfgobj.GetOverrides();
    for (const auto &cfgoverride : configProfileOverrides)
    {
        // Don't test a known failed override
        if (std::find(failed_overrides.begin(), failed_overrides.end(), cfgoverride.key) != failed_overrides.end())
        {
            fmt::print(FMT_COMPILE(".. SKIPPING checking override '{}' (already failed)\n"),
                       cfgoverride.key);
            continue;
        }

        failed += run_test_expect_success(
            fmt::format(FMT_COMPILE("Checking override '{}'"), cfgoverride.key),
            [&chkov, &cfgoverride]() -> bool
            {
                for (const auto &cov : chkov)
                {
                    if (cov.key != cfgoverride.key)
                    {
                        continue;
                    }

                    if (cov.value.index() != cfgoverride.value.index())
                    {
                        fmt::print("[Error: Type mismatch]");
                        return false;
                    }
                    else if (std::holds_alternative<std::string>(cov.value))
                    {
                        auto expect = std::string("override:").append(cov.key);
                        if (!check_override_value(cov, expect))
                        {
                            fmt::print("[Error: incorrect override string value]");
                            return false;
                        }
                        return true;
                    }
                    else
                    {
                        if (!check_override_value(cov, true))
                        {
                            fmt::print("[Error: incorrect override bool value]");
                            return false;
                        }
                        return true;
                    }
                }
                fmt::print("[Error: No matching override found]");
                return false;
            });
    }

    if (0 == failed)
    {
        // Unset all overrides
        for (const auto &cfgoverride : configProfileOverrides)
        {
            fmt::print(FMT_COMPILE(".. Unsetting override: {}\n"), cfgoverride.key);
            cfgobj.UnsetOverride(cfgoverride);
        }

        // Check all overrides are once again unset
        run_test_expect_success("Checking all unset overrides are unset",
                                [&cfgobj]() -> bool
                                {
                                    std::vector<Override> unset = cfgobj.GetOverrides();
                                    return unset.size() == 0;
                                });

        // Cleanup and remove the test configuration
        cfgobj.Remove();
    }

    fmt::print(FMT_COMPILE("\nOVERALL TEST RESULT: {}{}\n"),
               (failed == 0 ? "PASS" : "FAIL"),
               (failed > 0 ? fmt::format(FMT_COMPILE(" ({} failed)"), failed) : ""));

    if (failed_overrides.size() > 0)
    {
        fmt::print(FMT_COMPILE("Failed overrides: {}\n"), fmt::join(failed_overrides, ", "));
    }
    return (0 == failed ? 0 : 2);
}
