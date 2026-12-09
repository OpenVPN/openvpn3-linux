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
    void Debug(const std::string &msg,
               LogMetaData::Ptr md = nullptr,
               const bool duplicate_check = false);
    void LogVerb2(const std::string &msg,
                  LogMetaData::Ptr md = nullptr,
                  const bool duplicate_check = false);
    void LogVerb1(const std::string &msg,
                  LogMetaData::Ptr md = nullptr,
                  const bool duplicate_check = false);
    void LogInfo(const std::string &msg,
                 LogMetaData::Ptr md = nullptr,
                 const bool duplicate_check = false);
    void LogWarn(const std::string &msg,
                 LogMetaData::Ptr md = nullptr,
                 const bool duplicate_check = false);
    void LogError(const std::string &msg, LogMetaData::Ptr md = nullptr);
    void LogCritical(const std::string &msg, LogMetaData::Ptr md = nullptr);
    void LogFATAL(const std::string &msg, LogMetaData::Ptr md = nullptr);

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
