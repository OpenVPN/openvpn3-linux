//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2022-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2022-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file journal-log-parse-test.cpp
 *
 * @brief  Simple command line tool to test the Log::Journald::Parser API
 *
 */

#include "build-config.h"

#include <map>
#include <string>
#include <vector>
#include <fmt/compile.h>
#include <fmt/printf.h>

#include "log/journal-log-parse.hpp"

using namespace Log::Journald;


/**
 *  libfmt / fmt::format support, wrapping
 *  Json::Value::operator<<()
 */
template <>
struct fmt::formatter<Json::Value> : fmt::ostream_formatter
{
};


int main(int argc, char **argv)
{
    std::vector<std::string> args(argv + 1, argv + argc);
    const bool json_format = !args.empty() && args.front() == "--json";
    if (json_format)
    {
        args.erase(args.begin());
    }

    if (args.size() % 2 != 0)
    {
        fmt::print(stderr,
                   FMT_COMPILE("Usage: {} [--json] <filter_mode> <filter_value> [<filter_mode> <filter_value> ...]\n\n"
                               "filter_mode = timestamp, logtag, session-token, path, sender, interface\n\n"),
                   argv[0]);
        return 1;
    }

    const std::map<std::string, Parse::FilterType> filter_modes = {
        {"timestamp", Parse::FilterType::TIMESTAMP},
        {"logtag", Parse::FilterType::LOGTAG},
        {"session-token", Parse::FilterType::SESSION_TOKEN},
        {"path", Parse::FilterType::OBJECT_PATH},
        {"sender", Parse::FilterType::SENDER},
        {"interface", Parse::FilterType::INTERFACE}};

    Parse journal_parser;
    for (size_t i = 0; i < args.size(); i += 2)
    {
        const auto mode = filter_modes.find(args[i]);
        if (mode == filter_modes.end())
        {
            fmt::print(stderr, FMT_COMPILE("** ERROR **   Unknown filter mode: {}\n"), args[i]);
            return 2;
        }
        journal_parser.AddFilter(mode->second, args[i + 1]);
    }

    LogEntries l = journal_parser.Retrieve();
    if (json_format)
    {
        fmt::print(FMT_COMPILE("{}\n"), l.GetJSON());
    }
    else
    {
        fmt::print(FMT_COMPILE("{}\n"), l);
    }
    return 0;
}
