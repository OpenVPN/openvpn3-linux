//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

#pragma once

/**
 *  @file log/service-logger.hpp
 *
 *  @brief This is a wrapper around the LogWriter object to provide
 *         a logging API similar to what LogSender provides.  LogSender
 *         will send log events over a D-Bus connection.  But for the
 *         net.openvpn.v3.log, it is expected to receive such log events
 *         and log it to the log destination configured in the LogWriter.
 *
 *         Thus there is no API for the log service itself to write log
 *         entries in a simpler way than LogWriter + Events::Log.  This
 *         is the gap this LogService::Logger API fills
 */

#include "events/log.hpp"
#include "logfilter.hpp"
#include "logmetadata.hpp"
#include "logwriter.hpp"

namespace LogService {

class Logger
{
  public:
    using Ptr = std::shared_ptr<Logger>;

    [[nodiscard]] static Logger::Ptr Create(LogWriter::Ptr logwr,
                                            const LogGroup lgrp,
                                            Log::EventFilter::Ptr filter)
    {
        return Logger::Ptr(new Logger(logwr, lgrp, filter));
    }


    void Log(const Events::Log &logev,
             LogMetaData::Ptr metadata = nullptr,
             const bool duplicate_check = false);

    [[nodiscard]] Events::Log NewEvent(LogCategory catg, const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log NewEvent(LogCategory catg, fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(catg, fmt::format(fmtstr, std::forward<Args>(args)...));
    }

    [[nodiscard]] Events::Log Debug(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Debug(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::DEBUG, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Verb2(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Verb2(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::VERB2, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Verb1(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Verb1(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::VERB1, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Info(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Info(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::INFO, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Warn(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Warn(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::WARN, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Error(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Error(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::ERROR, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log Critical(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log Critical(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::CRIT, fmtstr, std::forward<Args>(args)...);
    }

    [[nodiscard]] Events::Log FATAL(const std::string &msg);
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    [[nodiscard]] Events::Log FATAL(fmt::format_string<Args...> fmtstr, Args &&...args)
    {
        return NewEvent(LogCategory::FATAL, fmtstr, std::forward<Args>(args)...);
    }


    LogWriter::Ptr GetLogWriter() const noexcept;

  private:
    LogWriter::Ptr logwr = nullptr;
    const LogGroup loggroup = LogGroup::UNDEFINED;
    Log::EventFilter::Ptr filter = nullptr;
    Events::Log last_log = {};

    Logger(LogWriter::Ptr logwr_,
           const LogGroup lgrp,
           Log::EventFilter::Ptr fltr);
};

} // namespace LogService
