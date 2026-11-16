//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   streamwriter.cpp
 *
 * @brief  Implementation of StreamLogWriter and ColourStreamWriter
 */

#include <string>
#include <fmt/compile.h>
#include <fmt/format.h>

#include "common/timestamp.hpp"
#include "../logwriter.hpp"
#include "streamwriter.hpp"


//
//  StreamLogWriter - implementation
//

StreamLogWriter::StreamLogWriter(std::ostream &dst)
    : LogWriter(), dest(dst)
{
}

StreamLogWriter::~StreamLogWriter()
{
    dest.flush();
}


std::string StreamLogWriter::GetLogWriterInfo() const
{
    return "StreamWriter";
}


void StreamLogWriter::WriteLogLine(LogTag::Ptr logtag,
                                   const std::string &data,
                                   const std::string &colour_init,
                                   const std::string &colour_reset)
{
    std::string tstamp = (timestamp ? GetLocaltime() : "");
    std::string ltag = (logtag ? logtag->str(true).append(" ") : "");

    std::string metastr;
    if (log_meta && metadata && !metadata->empty())
    {
        metastr = fmt::format(
            FMT_COMPILE("{} {}{}{}{}\n"),
            tstamp,
            colour_init,
            (prepend_prefix ? ltag : ""),
            metadata,
            colour_reset);
    }

    dest << fmt::format(
        FMT_COMPILE("{}{} {}{}{}{}\n"),
        metastr,
        tstamp,
        colour_init,
        ltag,
        data,
        colour_reset);

    if (metadata)
    {
        metadata->clear();
    }
}



//
//  ColourStreamWriter - implementation
//
ColourStreamWriter::ColourStreamWriter(std::ostream &dst, ColourEngine *ce)
    : StreamLogWriter(dst), colours(ce)
{
}


std::string ColourStreamWriter::GetLogWriterInfo() const
{
    return std::string("ColourStreamWriter");
}


void ColourStreamWriter::WriteStatus(const Events::Status &status,
                                     const std::string &prefix_override)
{
    Events::Status ev(status);
    ev.SetPrintMode(Events::Status::PrintMode::ALL);

    LogWriter::Write(
        fmt::format(
            FMT_COMPILE("{}{}{}"),
            prefix_override,
            (!prefix_override.empty() ? " " : ""),
            ev),
        colours->Set(ColourEngine::Colour::BRIGHT_WHITE,
                     ColourEngine::Colour::BLUE),
        colours->Reset());
}


void ColourStreamWriter::WriteLogLine(LogTag::Ptr logtag,
                                      const LogGroup grp,
                                      const LogCategory ctg,
                                      const std::string &data,
                                      const std::string &colour_init,
                                      const std::string &colour_reset)
{
    switch (colours->GetColourMode())
    {
    case ColourEngine::ColourMode::BY_CATEGORY:
        LogWriter::WriteLogLine(logtag,
                                grp,
                                ctg,
                                data,
                                colours->ColourByCategory(ctg),
                                colours->Reset());
        return;

    case ColourEngine::ColourMode::BY_GROUP:
        {
            std::string grpcol = colours->ColourByGroup(grp);
            // Highlights parts of the log event which are higher
            // than LogCategory::INFO
            std::string ctgcol = (LogCategory::INFO < ctg
                                      ? colours->ColourByCategory(ctg)
                                      : grpcol);
            LogWriter::WriteLogLine(logtag,
                                    grp,
                                    ctg,
                                    fmt::format(FMT_COMPILE("{}{}"), grpcol, data),
                                    ctgcol,
                                    colours->Reset());
        }
        break;

    default:
        LogWriter::Write(grp, ctg, data);
        return;
    }
}
