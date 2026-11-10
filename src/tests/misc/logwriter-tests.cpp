//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   logwriter-tests.cpp
 *
 * @brief  Simple independent unit test for the LogWriter interfaces.
 */

#include <unistd.h>
#include <fmt/compile.h>
#include <fmt/printf.h>

#include "build-config.h"
#include "log/ansicolours.hpp"
#include "log/logwriter.hpp"
#include "log/logwriters/implementations.hpp"

/**
 *  Tests the Write(std::string) method of the LogWriter implementation.
 *  This test will also toggle the timestamp off and on and write
 *  a log line without a timestamp.  This will not cause a difference in
 *  loggers who prepends the timestamp regardless of the input log data
 *  (like syslog).
 *
 * @param w  LogWriter instance to run tests on
 *
 */
void run_test_1(LogWriter &w)
{
    w.Write("**** run_test_1()");
    w.Write("Log line 1 with timestamp");
    w.Write("Log line 2 with timestamp");
    sleep(1);
    w.Write("Log line 3 - 3 seconds later");
    w.EnableTimestamp(false);
    w.Write("Log line 4 - without timestamp");
    w.EnableTimestamp(true);
    w.AddMeta("pri", "[PREPENDED]");
    w.EnableMessagePrepend(true);
    w.Write("Log line 5 - with timestamp again");
}


/**
 *  Tests the Write(LogGroup, LogCategory, std::string) method and will
 *  run a two loops ensuring all valid combinations of LogGroup and
 *  LogCategory are tested.
 *
 * @param w LogWriter instance to run tests on
 */
void run_test_2(LogWriter &w)
{
    w.Write("**** run_test_2()");
    w.EnableLogMeta(true);
    for (int group = 1; group < LogGroupCount; group++)
    {
        for (int catg = 1; catg < 9; catg++)
        {
            if ((catg % 3) == 0)
            {
                w.AddMeta("prepend", "!! ---> Prepended data <--- ");
                w.EnableMessagePrepend(true);
            }
            w.Write((LogGroup)group,
                    (LogCategory)catg,
                    fmt::format(
                        FMT_COMPILE("LogGroup/LogCategory test line: {}:{}"),
                        group,
                        catg));
        }
    }
}


/**
 *  Tests the Write(LogEvent(...)) method and will
 *  run a two loops ensuring all valid combinations of LogGroup and
 *  LogCategory are tested.
 *
 * @param w LogWriter instance to run tests on
 */
void run_test_3(LogWriter &w)
{
    w.Write("**** run_test_3()");
    w.EnableLogMeta(true);
    for (int group = 1; group < LogGroupCount; group++)
    {
        for (int catg = 1; catg < 9; catg++)
        {
            if ((catg % 3) == 0)
            {
                w.EnableMessagePrepend((catg % 2) == 0);
                w.AddMeta("prepend",
                          fmt::format(FMT_COMPILE("!! ---> Prepended data <--- {}"),
                                      ((catg % 2) == 0 ? "[with meta prepend] " : "")));
            }
            Events::Log ev(static_cast<LogGroup>(group),
                           static_cast<LogCategory>(catg),
                           "LogEvent() test line: {}:{}",
                           group,
                           catg);
            w.AddMeta("meta",
                      fmt::format(FMT_COMPILE("Meta data for test line: {}:{}"),
                                  group,
                                  catg));
            w.Write(ev);
        }
    }
}


/**
 *  Tests turning on and off the meta line logging
 */
void run_test_4(LogWriter &w)
{
    w.Write("**** run_test_4() - every other line has a meta log line");
    for (int i = 1; i < 10; i++)
    {
        w.EnableLogMeta((i % 2) == 0);
        w.AddMeta(fmt::format(FMT_COMPILE("metaline_{}"), i),
                  fmt::format(FMT_COMPILE("Meta data for line #{}"), i));
        w.Write(fmt::format(FMT_COMPILE("Log data for line #{}"), i));
    }
    w.EnableLogMeta(true);
}

int main(int argc, char **argv)
{
    // Simple text/plain log writer, logging to stdout
    fmt::print("Testing LogWriter\n"
               "----------------------------------------------------------\n");
    StreamLogWriter lfw(std::cout);
    run_test_1(lfw);
    run_test_2(lfw);
    run_test_3(lfw);
    run_test_4(lfw);
    fmt::print("\n\n");

    // Similar to the previous text/plain test, but uses the colours variant.
    // Still logging to stdout
    fmt::print("Testing ColourWriter, mode: by category\n"
               "----------------------------------------------------------\n");
    auto colours = new ANSIColours();
    ColourStreamWriter cfw(std::cout, colours);
    run_test_1(cfw);
    run_test_2(cfw);
    run_test_3(cfw);
    run_test_4(cfw);
    fmt::print("\n\n");

    fmt::print("Testing ColourWriter, mode: by group\n"
               "----------------------------------------------------------\n");
    colours->SetColourMode(ColourEngine::ColourMode::BY_GROUP);
    run_test_2(cfw);
    run_test_3(cfw);

#if DISABLED_SYSLOG_TEST
    // Test the syslog implementation of LogWriter.  To validate these
    // log entries, the syslog log files needs to be evaluated.
    fmt::print("Testing SyslogWriter\n"
               "----------------------------------------------------------\n");
    SyslogWriter slw("logwriter:syslog", LOG_LOCAL1);
    run_test_1(slw);
    run_test_2(slw);
    run_test_3(slw);
    run_test_4(slw);
    fmt::print("Check the syslog for results\n\n");
#endif // DISABLED_SYSLOG_TEST

#if DISABLED_JOURNALD_TEST
    // Test the systemd-journald implementation of LogWriter.  To validate these
    // log entries, the journalctl needs to be evaluated.
    fmt::print("Testing JournaldWriter\n"
               "----------------------------------------------------------\n");
    JournaldWriter jlw;
    run_test_1(jlw);
    run_test_2(jlw);
    run_test_3(jlw);
    run_test_4(jlw);
    fmt::format("Check the systemd-journald for results\n\n");
#endif // DISABLED_JOURNALD_TEST

    fmt::print("All tests done\n\n");
    return 0;
}
