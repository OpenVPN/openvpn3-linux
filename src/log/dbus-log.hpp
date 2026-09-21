//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2017-  David Sommerseth <davids@openvpn.net>
//

#pragma once

#include <ctime>
#include <exception>
#include <fstream>
#include <memory>
#include <string>
#include <utility>

#include <fmt/format.h>

#include <gdbuspp/connection.hpp>
#include <gdbuspp/signals/group.hpp>
#include <gdbuspp/signals/subscriptionmgr.hpp>

#include "events/status.hpp"
#include "logfilter.hpp"
#include "logwriter.hpp"


class LogSender : public DBus::Signals::Group,
                  public Log::EventFilter
{
  public:
    using Ptr = std::shared_ptr<LogSender>;

    LogSender(LogWriter *lgwr = nullptr);
    LogSender(DBus::Connection::Ptr dbuscon,
              const LogGroup lgroup,
              const std::string &objpath,
              const std::string &interf,
              const bool session_token = false,
              LogWriter *lgwr = nullptr);
    virtual ~LogSender() = default;

    const LogGroup GetLogGroup() const;

    /**
     *  Creates a new Events::Log object with the same LogGroup
     *  as this LogSender object is configured to use.
     *
     * @param catg     LogCategory to tag the log event with
     * @param msg      Pre-formatted std::string with log message
     *
     * @return Events::Log
     */

    virtual Events::Log NewEvent(LogCategory catg, const std::string &msg);

    /**
     *  Creates a new Events::Log object with the same LogGroup
     *  as this LogSender object is configured to use.
     *
     * @param catg     LogCategory to tag the log event with
     * @param msg      Pre-formatted std::string with log message
     *
     * @return Events::Log
     */
    virtual Events::Log NewEvent(LogCategory catg, const char *msg);

    /**
     *  Creates a new Events::Log object with the same LogGroup
     *  as this LogSender object is configured to use, using a
     *  fmt::format() style format string and arguments.
     *
     * @param catg     LogCategory to tag the log event with
     * @param fmtstr   fmt::format() compatible format string
     * @param args     Arguments to be used by fmtstr
     *
     * @return Events::Log
     */
    template <typename... Args> requires(sizeof...(Args) >= 1)
    Events::Log NewEvent(LogCategory catg, fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(catg, fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    /**
     *  Log the Events::Log() object
     *
     * This will send the log event both to the D-Bus based log service
     * as well as logging via the configured LogWriter object.
     *
     * If the no_duplicates flag is set to true, if the log event is
     * identical to the previous log event, it will be skipped.
     *
     * @param logev           Events::Log object to log
     * @param no_duplicates   (optional) Skip this log event if it is
     *                        identical to the previous one. Defaults to
     *                        not filter out duplicates.
     */
    virtual void Log(const Events::Log &logev, bool no_duplicates = false);

    //
    // Convenience wrappers that construct Events::Log and forward to
    // LogSender::Log().  Each name has two overloads:
    //
    //  - A virtual overload taking a plain std::string message.  This is
    //    the one meant to be overridden by specialised implementations,
    //    and it always receives a message that has already been
    //    formatted.
    //
    //  - A template facade, only viable when at least one format
    //    argument is supplied, which compile-time checks the format
    //    string, formats it, and forwards the resulting message to the
    //    virtual overload above.
    //

    virtual void Debug(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void Debug(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        Debug(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void Debug_wnl(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void Debug_wnl(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        Debug_wnl(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void LogVerb2(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogVerb2(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogVerb2(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void LogVerb1(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogVerb1(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogVerb1(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void LogInfo(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogInfo(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogInfo(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void LogWarn(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogWarn(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogWarn(fmt::vformat(fmt::string_view(fmtstr), fmt::make_format_args(args...)));
    }

    virtual void LogError(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogError(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogError(fmt::vformat(fmtstr, fmt::make_format_args(args...)));
    }

    virtual void LogCritical(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogCritical(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogCritical(fmt::vformat(fmt::string_view(fmtstr), fmt::make_format_args(args...)));
    }

    virtual void LogFATAL(const std::string &msg);
    template <typename... Args> requires(sizeof...(Args) >= 1)
    void LogFATAL(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        LogFATAL(fmt::vformat(fmt::string_view(fmtstr), fmt::make_format_args(args...)));
    }

    /**
     *  Retrieve the last Events::Log logged/sent
     *
     * @return Events::Log
     */
    Events::Log GetLastLogEvent() const;

    /**
     *  Retrieve a pointer to the configured LogWriter object
     *
     * @return LogWriter*
     */
    LogWriter *GetLogWriter();


  protected:
    LogWriter *logwr = nullptr;
    LogGroup log_group;


  private:
    Events::Log last_logevent;
};
