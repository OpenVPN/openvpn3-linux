//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//  Copyright (C)  Arne Schwabe <arne@openvpn.net>
//  Copyright (C)  Lev Stipakov <lev@openvpn.net>
//

#pragma once

#include <cstdint>
#include <string>
#include <array>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/ostream.h>

// Optional; Defined in glib-2.0/glib/gvariant.h and indirectly
// imported if GDBus++ headers are already included.  Without them
// D-Bus related helper functions are unavailable
#ifdef G_VARIANT_PARSE_ERROR
#include <gdbuspp/glib2/utils.hpp>
#endif


class LogException : public std::exception
{
  public:
    LogException(const std::string &err) noexcept
        : errorstr(err)
    {
        details = errorstr;
    }

    virtual ~LogException() noexcept = default;

    virtual const char *what() const noexcept
    {
        return details.c_str();
    }

  private:
    std::string errorstr;
    std::string details;
};



/**
 * Log groups is used to classify the source of log events
 */
const uint8_t LogGroupCount = 10;
enum class LogGroup : std::uint8_t
{
    UNDEFINED,    /**< Default - should not be used in code, but is here to detect errors */
    MASTERPROC,   /**< Master process (main openvpn-manager) */
    CONFIGMGR,    /**< Configuration Manager process (child of openvpn-manager)*/
    SESSIONMGR,   /**< Session manager process (child of openvpn-manager) */
    BACKENDSTART, /**< Backend starter process (openvpn3-service-backendstart) */
    LOGGER,       /**< Logger process (child of openvpn-manager) */
    BACKENDPROC,  /**< Session process (openvpn-service-client) */
    CLIENT,       /**< OpenVPN 3 Core tunnel object in the session process */
    NETCFG,       /**< Network Configuration service (openvpn3-service-netcfg)*/
    EXTSERVICE    /**< External services integrating with openvpn3-service-log */
};

const std::array<const std::string, LogGroupCount> LogGroup_str = {
    {"[[UNDEFINED]]",
     "Master Process",
     "Config Manager",
     "Session Manager",
     "Backend Starter",
     "Logger",
     "Backend Session Process",
     "Client",
     "Network Configuration",
     "External Service"}};

#ifdef G_VARIANT_PARSE_ERROR // Optional; only available if GDBus++/glib headers are included
template <>
inline const char *glib2::DataType::DBus<LogGroup>() noexcept
{
    return "u";
}

template <>
inline LogGroup glib2::Value::Get<LogGroup>(GVariant *v) noexcept
{
    return static_cast<LogGroup>(glib2::Value::Get<uint32_t>(v));
}

template <>
inline LogGroup glib2::Value::Extract<LogGroup>(GVariant *v, int elm) noexcept
{
    return static_cast<LogGroup>(glib2::Value::Extract<uint32_t>(v, elm));
}
#endif // G_VARIANT_PARSE_ERROR

template <>
struct fmt::formatter<LogGroup> : fmt::ostream_formatter
{
};


enum class LogCategory : uint8_t
{
    UNDEFINED, /**< Undefined/not set */
    DEBUG,     /**< Debug messages */
    VERB2,     /**< Even more details */
    VERB1,     /**< More details */
    INFO,      /**< Informational messages */
    WARN,      /**< Warnings - important issues which might need attention*/
    ERROR,     /**< Errors - These must be fixed for successful operation */
    CRIT,      /**< Critical - These requires users attention */
    FATAL      /**< Fatal errors - The current operation is going to stop */
};


#ifdef G_VARIANT_PARSE_ERROR // Optional; only available if GDBus++/glib headers are included
template <>
inline const char *glib2::DataType::DBus<LogCategory>() noexcept
{
    return "u";
}

template <>
inline LogCategory glib2::Value::Get<LogCategory>(GVariant *v) noexcept
{
    return static_cast<LogCategory>(glib2::Value::Get<uint32_t>(v));
}

template <>
inline LogCategory glib2::Value::Extract<LogCategory>(GVariant *v, int elm) noexcept
{
    return static_cast<LogCategory>(glib2::Value::Extract<uint32_t>(v, elm));
}
#endif // G_VARIANT_PARSE_ERROR

template <>
struct fmt::formatter<LogCategory> : fmt::ostream_formatter
{
};


const std::array<const std::string, 9> LogCategory_str = {
    {
        "[[UNDEFINED]]",   // LogCategory::UNDEFINED
        "DEBUG",           // LogFlags::DEBUG
        "VERB2",           // LogFlags::VERB2
        "VERB1",           // LogFlags::VERB1
        "INFO",            // LogFlags::INFO
        "WARNING",         // LogFlags::WARN
        "-- ERROR --",     // LogFlags::ERROR
        "!! CRITICAL !!",  // LogFlags::CRIT
        "**!! FATAL !!**", // LogFlags::FATAL
    }};



inline std::string LogPrefix(LogGroup group, LogCategory catg)
{
    if (LogGroup::UNDEFINED == group && LogCategory::UNDEFINED == catg)
    {
        return std::string();
    }

    std::string ret;
    if (LogGroup::UNDEFINED != group)
    {
        auto grp = static_cast<uint8_t>(group);
        ret.append((grp >= LogGroupCount ? fmt::format(FMT_COMPILE("[group:{}]"), grp) : LogGroup_str[grp]));
    }

    if (LogCategory::UNDEFINED != catg)
    {
        if (LogGroup::UNDEFINED != group)
        {
            // Add a space between LogGroup and LogCategory strings
            ret.append(" ");
        }
        auto ctg = static_cast<uint8_t>(catg);
        ret.append((ctg > 8 ? fmt::format(FMT_COMPILE("[category:{}]"), ctg) : LogCategory_str[ctg]));
    }

    return ret.append(": ");
}
