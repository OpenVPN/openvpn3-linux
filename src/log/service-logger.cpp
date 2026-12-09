//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

/**
 *  @file log/service-logger.cpp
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

#include "service-logger.hpp"

namespace LogService {

namespace {
std::mutex logger_dupl_mtx;  //< mutex used by the log event duplicate check
}

Logger::Logger(LogWriter::Ptr logwr_,
               const LogGroup lgrp,
               Log::EventFilter::Ptr fltr)
    : logwr(logwr_), loggroup(lgrp), filter(fltr)
{
}


void Logger::Log(const Events::Log &logev,
                 LogMetaData::Ptr metadata,
                 const bool duplicate_check)
{
    {
        // Keep a small as possible lock window for
        // tracking the last sent log event
        std::lock_guard<std::mutex> lguard(logger_dupl_mtx);

        if (duplicate_check && logev == last_log)
        {
            // If duplicate check is enabled, we skip this log event if
            // it's identical to the last previously logged event
            return;
        }
        last_log = logev;
    }

    // A local copy is needed, to set the indent level.
    // And last_log should not be used unless it is being
    // locked by a mutex - otherwise another thread may change it.
    Events::Log local_ev = logev;
    local_ev.SetIndent(11);

    if (filter && !filter->Allow(local_ev))
    {
        // Only perform the logging if the log event is within the log level
        // scope of this logger service
        return;
    }

    if (metadata)
    {
        logwr->AddMetaCopy(metadata);
    }

    logwr->Write(local_ev);
}


void Logger::Debug(const std::string &msg,
                   LogMetaData::Ptr md,
                   const bool duplicate_check)
{
    Log(Events::Log(loggroup, LogCategory::DEBUG, msg), md, duplicate_check);
}


void Logger::LogVerb2(const std::string &msg,
                      LogMetaData::Ptr md,
                      const bool duplicate_check)
{
    Log(Events::Log(loggroup, LogCategory::VERB2, msg), md, duplicate_check);
}


void Logger::LogVerb1(const std::string &msg,
                      LogMetaData::Ptr md,
                      const bool duplicate_check)
{
    Log(Events::Log(loggroup, LogCategory::VERB1, msg), md, duplicate_check);
}


void Logger::LogInfo(const std::string &msg,
                     LogMetaData::Ptr md,
                     const bool duplicate_check)
{
    Log(Events::Log(loggroup, LogCategory::INFO, msg), md, duplicate_check);
}


void Logger::LogWarn(const std::string &msg,
                     LogMetaData::Ptr md,
                     const bool duplicate_check)
{
    Log(Events::Log(loggroup, LogCategory::WARN, msg), md, duplicate_check);
}


void Logger::LogError(const std::string &msg, LogMetaData::Ptr md)
{
    Log(Events::Log(loggroup, LogCategory::ERROR, msg), md, false);
}


void Logger::LogCritical(const std::string &msg, LogMetaData::Ptr md)
{
    Log(Events::Log(loggroup, LogCategory::CRIT, msg), md, false);
}


void Logger::LogFATAL(const std::string &msg, LogMetaData::Ptr md)
{
    Log(Events::Log(loggroup, LogCategory::FATAL, msg), md, false);
    // TODO: Consider to throw a LogService exception here
}


LogWriter::Ptr Logger::GetLogWriter() const noexcept
{
    return logwr;
}

} // namespace LogService
