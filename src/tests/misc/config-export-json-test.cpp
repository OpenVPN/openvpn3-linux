//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018 - 2023  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018 - 2023  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   config-export-json-test.cpp
 *
 * @brief  Simple test program reading an OpenVPN configuration file
 *         from stdin, parsing it with OptionListJSON and exporting it
 *         to stdout as JSON.
 */

#include "build-config.h"

#include <fstream>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/printf.h>

#include <openvpn/log/logsimple.hpp>
#include "common/core-extensions.hpp"

using namespace openvpn;


int main(int argc, char **argv)
{
    std::string conf;

    if (argc < 2)
    {
        fmt::print(stderr, "Reading configuration from stdin\n");

        conf.assign((std::istreambuf_iterator<char>(std::cin)),
                    std::istreambuf_iterator<char>());
    }
    else
    {
        fmt::print(stderr, FMT_COMPILE("Reading configuration from {}\n"), argv[1]);

        std::ifstream file(argv[1], std::ios::binary);
        if (!file.is_open())
        {
            fmt::print(stderr, FMT_COMPILE("Failed to open file: {}\n"), argv[1]);
            return EXIT_FAILURE;
        }

        conf.assign((std::istreambuf_iterator<char>(file)),
                    std::istreambuf_iterator<char>());
    }

    ProfileMergeFromString pm(conf,
                              "",
                              ProfileMerge::FOLLOW_FULL,
                              ProfileParseLimits::MAX_LINE_SIZE,
                              ProfileParseLimits::MAX_PROFILE_SIZE);

    OptionList::Limits limits("profile is too large",
                              ProfileParseLimits::MAX_PROFILE_SIZE,
                              ProfileParseLimits::OPT_OVERHEAD,
                              ProfileParseLimits::TERM_OVERHEAD,
                              ProfileParseLimits::MAX_LINE_SIZE,
                              ProfileParseLimits::MAX_DIRECTIVE_SIZE);
    OptionListJSON options;
    options.parse_from_config(pm.profile_content(), &limits);
    options.parse_meta_from_config(pm.profile_content(), "OVPN_ACCESS_SERVER", &limits);
    fmt::print(FMT_COMPILE("{}\n"), options.json_export());
    return 0;
}
