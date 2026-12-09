//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2026-  David Sommerseth <dazo@eurephia.org>
//

/**
 * @file   ansi-colour-test.cpp
 *
 * @brief  Simple independent test for the ANSIColours class.  This just iterates
 *         through all the colour combinations possible.
 */

#include <fmt/compile.h>
#include <fmt/printf.h>

#include "build-config.h"
#include "log/ansicolours.hpp"


struct test_colours
{
    ColourEngine::Colour colour;
    std::string descr;
};


int main()
{
    std::array<test_colours, 17> colours = {
        {
            {ColourEngine::Colour::NONE, "Colour::NONE"},
            {ColourEngine::Colour::BLACK, "Colour::BLACK"},
            {ColourEngine::Colour::RED, "Colour::RED"},
            {ColourEngine::Colour::GREEN, "Colour::GREEN"},
            {ColourEngine::Colour::YELLOW, "Colour::YELLOW"},
            {ColourEngine::Colour::BLUE, "Colour::BLUE"},
            {ColourEngine::Colour::MAGENTA, "Colour::MAGENTA"},
            {ColourEngine::Colour::CYAN, "Colour::CYAN"},
            {ColourEngine::Colour::WHITE, "Colour::WHITE"},
            {ColourEngine::Colour::BRIGHT_BLACK, "Colour::BRIGHT_BLACK"},
            {ColourEngine::Colour::BRIGHT_RED, "Colour::BRIGHT_RED"},
            {ColourEngine::Colour::BRIGHT_GREEN, "Colour::BRIGHT_GREEN"},
            {ColourEngine::Colour::BRIGHT_YELLOW, "Colour::BRIGHT_YELLOW"},
            {ColourEngine::Colour::BRIGHT_BLUE, "Colour::BRIGHT_BLUE"},
            {ColourEngine::Colour::BRIGHT_MAGENTA, "Colour::BRIGHT_MAGENTA"},
            {ColourEngine::Colour::BRIGHT_CYAN, "Colour::BRIGHT_CYAN"},
            {ColourEngine::Colour::BRIGHT_WHITE, "Colour::BRIGHT_WHITE"},
        }};

    ANSIColours ansi;

    fmt::print(FMT_COMPILE("{} Reset done\n"), ansi.Reset());

    for (const auto &bg : colours)
    {
        for (const auto &fg : colours)
        {
            fmt::print(FMT_COMPILE("| Foreground: {:<23} - Background: {:<23} ::: <{}Example text{}>|\n"),
                       fg.descr,
                       bg.descr,
                       ansi.Set(fg.colour, bg.colour),
                       ansi.Reset());
        }
    }
    fmt::print("{}\n", ansi.Reset());

    return 0;
}