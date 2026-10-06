//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018 - 2023  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018 - 2023  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   json-config-import-test.cpp
 *
 * @brief  Simple test program reading a JSON blob from stdin, parses it
 *         with the ProfileMergeJSON class and exports the parsed
 *         configuration as a text/plain OpenVPN configuration profile.
 */

#include "build-config.h"

#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/printf.h>

#include <openvpn/log/logsimple.hpp>

#include "common/core-extensions.hpp"

using namespace openvpn;


int main(int argc, char **argv)
{
    // Read stdin or file into a plain std::string
    std::string input;
    if (argc < 2)
    {
        fmt::print(stderr, "Reading configuration from stdin\n");

        input.assign((std::istreambuf_iterator<char>(std::cin)),
                     std::istreambuf_iterator<char>());
    }
    else
    {
        fmt::print(stderr, "Reading configuration from {}\n", argv[1]);

        std::ifstream file(argv[1], std::ios::binary);
        if (!file.is_open())
        {
            fmt::print(stderr, "Failed to open file: {}\n", argv[1]);
            return EXIT_FAILURE;
        }

        input.assign((std::istreambuf_iterator<char>(file)),
                     std::istreambuf_iterator<char>());
    }

    // Parse the string to Json::Value
    Json::CharReaderBuilder builder;
    builder["collectComments"] = true;
    const auto reader = builder.newCharReader();

    Json::Value jsondata;
    std::string err;
    if (!reader->parse(input.data(), input.data() + input.size(), &jsondata, &err))
    {
        fmt::print(stderr, FMT_COMPILE("JSON Parse error: {}\n"), err);
        return EXIT_FAILURE;
    }

    OptionListJSON opts;
    opts.json_import(jsondata);
    fmt::print(FMT_COMPILE("{}\n"), opts.string_export());
    return 0;
}
