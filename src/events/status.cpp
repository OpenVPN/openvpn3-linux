//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   backendstatus.cpp
 *
 * @brief  Implements the StatusEvent object, which includes a D-Bus GVariant
 *         value parser
 */

#include <algorithm>
#include <cstdint>
#include <glib.h>
#include <gdbuspp/exceptions.hpp>
#include <gdbuspp/glib2/utils.hpp>
#include <gdbuspp/signals/group.hpp>

#include "dbus/constants.hpp"
#include "status.hpp"


namespace Events {

Status::Status(StatusMajor maj, StatusMinor min, const std::string &msg)
{
    reset();
    major = maj;
    minor = min;
    message = msg;
}

Status::Status()
{
    reset();
}


Status::Status(GVariant *status)
{
    reset();
    if (nullptr != status)
    {
        std::string g_type = glib2::DataType::Extract(status);
        if ("(uus)" == g_type)
        {
            parse_tuple(status);
        }
        else if ("a{sv}" == g_type)
        {
            parse_dict(status);
        }
        else
        {
            throw DBus::Exception("StatusEvent", "Invalid status data");
        }
    }
}


DBus::Signals::SignalArgList Status::SignalDeclaration() noexcept
{
    return {{"code_major", glib2::DataType::DBus<StatusMajor>()},
            {"code_minor", glib2::DataType::DBus<StatusMinor>()},
            {"message", glib2::DataType::DBus<std::string>()}};
}


void Status::reset()
{
    major = StatusMajor::UNSET;
    minor = StatusMinor::UNSET;
    message.clear();
    print_mode = PrintMode::ALL;
#ifdef DEBUG_CORE_EVENTS
    show_numeric_status = true;
#else
    show_numeric_status = false;
#endif
}


bool Status::empty() const
{
    return (StatusMajor::UNSET == major)
           && (StatusMinor::UNSET == minor)
           && message.empty();
}


Status &Status::SetPrintMode(Status::PrintMode m)
{
    print_mode = m;
    return *this;
}


bool Status::Check(const StatusMajor maj, const StatusMinor min) const
{
    return (maj == major) && (min == minor);
}


bool Status::Check(StatusMajor maj, std::vector<StatusMinor> min) const
{
    if (maj != major)
    {
        return false;
    }
    return std::find(min.begin(), min.end(), minor) != min.end();
}


GVariant *Status::GetGVariantTuple() const
{
    GVariantBuilder *bld = glib2::Builder::Create("(uus)");
    glib2::Builder::Add(bld, major);
    glib2::Builder::Add(bld, minor);
    glib2::Builder::Add(bld, message);
    return glib2::Builder::Finish(bld);
}


GVariant *Status::GetGVariantDict() const
{
    GVariantDict *dict = glib2::Dict::Create();
    glib2::Dict::Add(dict, "major", glib2::Value::Create(major));
    glib2::Dict::Add(dict, "minor", glib2::Value::Create(minor));
    glib2::Dict::Add(dict, "status_message", glib2::Value::Create(message));
    return glib2::Dict::Finish(dict);
}


std::string Status::str() const
{
    if ((StatusMajor::UNSET == major)
        && (StatusMinor::UNSET == minor)
        && message.empty())
    {
        return "(No status)";
    }

    std::string status_num;
    std::string status_str;

    status_num = "[";
    if (print_mode & Status::PrintMode::MAJOR)
    {
        status_num += fmt::format(FMT_COMPILE("{}"), static_cast<uint8_t>(major));
        status_str += StatusMajor_str[static_cast<uint8_t>(major)];
    }
    if (print_mode == Status::PrintMode::ALL)
    {
        status_num += ",";
        status_str += ", ";
    }
    if (print_mode & Status::PrintMode::MINOR)
    {
        status_num += fmt::format(FMT_COMPILE("{}"), static_cast<uint8_t>(minor));
        status_str += StatusMinor_str[static_cast<uint8_t>(minor)];
    }
    status_num += "] ";

    return fmt::format(
        FMT_COMPILE("{}{}{}{}"),
        (show_numeric_status ? status_num : ""),
        status_str,
        (print_mode != Status::PrintMode::NONE
                 && !message.empty()
             ? ": "
             : ""),
        (!message.empty() ? message : ""));
}


bool Status::operator==(const Status &compare) const
{
    return ((compare.major == (const StatusMajor)major)
            && (compare.minor == (const StatusMinor)minor)
            && (0 == compare.message.compare(message)));
}


bool Status::operator!=(const Status &compare) const
{
    return !(this->operator==(compare));
}


void Status::parse_dict(GVariant *status)
{
    reset();
    major = glib2::Dict::Lookup<StatusMajor>(status, "major");
    minor = glib2::Dict::Lookup<StatusMinor>(status, "minor");
    message = glib2::Dict::Lookup<std::string>(status, "status_message");
}


void Status::parse_tuple(GVariant *status)
{
    reset();
    major = glib2::Value::Extract<StatusMajor>(status, 0);
    minor = glib2::Value::Extract<StatusMinor>(status, 1);
    message = glib2::Value::Extract<std::string>(status, 2);
}


bool Status::check_print_mode(Status::PrintMode mode) const
{
    return (static_cast<uint8_t>(print_mode) & static_cast<uint8_t>(mode)) > 0;
}


} // namespace Events


bool operator&(Events::Status::PrintMode a, Events::Status::PrintMode b)
{
    return (static_cast<uint8_t>(a) & static_cast<uint8_t>(b)) != 0;
}
