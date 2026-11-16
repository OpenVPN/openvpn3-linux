//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2018-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2018-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   events/log.hpp
 *
 * @brief  [enter description of what this file contains]
 */

#pragma once

#include <algorithm>
#include <iomanip>
#include <string>
#include <utility>
#include <fmt/format.h>
#include <fmt/ostream.h>
#include <gdbuspp/signals/group.hpp>

#include "log/log-helpers.hpp"
#include "log/logtag.hpp"


namespace Events {

/**
 *  Basic Log Event container
 */
struct Log
{
    enum class Format : uint8_t
    {
        AUTO,
        NORMAL,
        SESSION_TOKEN
    };

    static DBus::Signals::SignalArgList SignalDeclaration(bool with_session_token = false) noexcept;

    /**
     *  Initializes an empty Events::Log object.
     */
    Log();

    /**
     *  Initialize the Events::Log object with the provided details.
     *  The message is stored as-is; use KeepNL() to preserve newlines
     *  in str() output, otherwise newlines are filtered.
     *
     * @param grp  LogGroup value to use.
     * @param ctg  LogCategory value to use.
     * @param msg  std::string containing the log message to use.
     */
    Log(LogGroup grp,
        LogCategory ctg,
        const std::string &msg);

    /**
     *  Initialize the Events::Log object with the provided details.
     *  The message is stored as-is; use KeepNL() to preserve newlines
     *  in str() output, otherwise newlines are filtered.
     *
     * @param grp  LogGroup value to use.
     * @param ctg  LogCategory value to use.
     * @param msg  char * containing the log message to use.
     */
    Log(LogGroup grp,
        LogCategory ctg,
        const char *msg);

    /**
     *  Initialize the Events::Log object from an already type-erased
     *  fmt::format_args, using fmt::vformat() to build the message.
     *
     *  This is the non-template counterpart to the fmt::format_string
     *  constructor below - useful for callers that already received a
     *  (fmt::string_view, fmt::format_args) pair from their own
     *  caller and simply want to forward it on, without needing to
     *  call fmt::vformat() themselves or re-introduce a template.
     *
     * @param grp     LogGroup value to use.
     * @param ctg     LogCategory value to use.
     * @param fmtstr  Plain message, or fmt::format() compatible format string.
     * @param args    Type-erased arguments used to populate fmtstr, if any.
     */
    Log(LogGroup grp,
        LogCategory ctg,
        fmt::string_view fmtstr,
        fmt::format_args args);

    /**
     *  Initialize the Events::Log object using a fmt::format() styled
     *  format string and arguments.
     *
     *  This overload only participates in overload resolution when at
     *  least one formatting argument is provided; plain messages (with
     *  no extra arguments) continue to use the std::string/char*
     *  constructors above, avoiding any need to escape literal '{' or
     *  '}' characters in ordinary log messages.
     *
     * @param grp     LogGroup value to use.
     * @param ctg     LogCategory value to use.
     * @param fmtstr  fmt::format() compatible format string.
     * @param args    Arguments used to populate the format string.
     */
    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    Log(LogGroup grp,
        LogCategory ctg,
        fmt::format_string<Args...> fmtstr,
        Args &&...args)
        : Log(grp, ctg, fmt::format(fmtstr, std::forward<Args>(args)...))
    {
    }

    Log(const Log &logev);

    /**
     *  Preserve newline characters when str() formats the log message.
     *  By default str() filters out newline characters.
     *
     * @return Reference to this object, for call chaining.
     */
    Log &KeepNL() noexcept;

    /**
     *  Retrieve the log message
     *
     *  This is the plain message input filtered for various
     *  control characters.  Newline handling depends
     *  if Events::Log::KeepNL() has been called.
     *
     * @return std::string
     */
    std::string GetMessage() const;


    /**
     *  Similar to GetMessage(), but each message line
     *  is a single std::string element in a std::vector.
     *
     * @return std::vector<std::string>
     */
    std::vector<std::string> GetMessageLines() const;

    /**
     *  Attach a session token to the log event
     *
     *  This changes the log output to include the session token.
     *  Session token is retained by the copy constructor.
     *
     * @param session_token  std::string containing the session token.
     *
     * @return Reference to this object, for call chaining.
     */
    Log &SetToken(const std::string &session_token);

    /**
     *  Remove the session token from the current log event
     *
     *  This results in the Log::str() and operator<<() functions not
     *  appending the session token to the string output.
     */
    void RemoveToken();

    /**
     *  Attach meta information about the D-Bus sender of the log event.
     *  This can only be called once.  Additional calls will be silently
     *  ignored.
     *
     *  @param sender  DBus::Signals::Target object containing the sender details
     */
    void SetDBusSender(DBus::Signals::Target::Ptr sender);

    /**
     *  Adds a LogTag which will prefix the log message
     *
     * @param tag  LogTag object to use
     *
     * @return Log
     */
    Log &AddLogTag(LogTag::Ptr tag) noexcept;

    /**
     *  Retrieve the currently set LogTag object
     *
     * @return LogTag::Ptr of the LogTag object; nullptr if not set
     */
    LogTag::Ptr GetLogTag() const noexcept;

    /**
     *  Create a GVariant object containing a tuple formatted object for
     *  a Log signal of the current Events::Log.
     *
     * @return  Returns a pointer to a GVariant object with the formatted
     *          data
     */
    GVariant *GetGVariantTuple() const;

    /**
     *  Create a GVariant object containing a dictionary formatted object
     *  for a Log a signal of the current Events::Log.
     *
     * @return  Returns a pointer to a GVariant object with the formatted
     *          data
     */
    GVariant *GetGVariantDict() const;

    /**
     *  Retrieve a string describing the Log Group of this Events::Log
     *
     * @return std::string with the log group description
     */
    std::string GetLogGroupStr() const;

    /**
     *  Retrieve a string describing the Log Category of this Events::Log
     *
     * @return std::string with the log category description
     */
    std::string GetLogCategoryStr() const;

    /**
     *  Resets the Events::Log struct to a known and empty state
     */
    void reset();

    /**
     *  Checks if the Events::Log object is empty
     *
     * @param only_message (optional) If true, only consider the
     *                     message field and ignore log category/group
     *                     values
     * @return Returns true if it is empty/unused
     */
    bool empty(bool only_message = false) const;


    Log &SetIndent(uint8_t spaces);

    /**
     *  Extract a formatted std::string of the log event.
     *
     *  The optional prefix argument enables or disables the
     *  log group and category string added before the log
     *  message.  The default is to enable this prefix.
     *
     * @param prefix              bool enabling/disabling log group/category prefix
     * @return const std::string  Returns a formatted string of the log event.
     */
    std::string str(bool prefix = true) const;

    bool operator==(const Log &compare) const;
    bool operator!=(const Log &compare) const;


    /**
     *  std::string operator()
     *
     *  Retrieve a human readable string when this object is treated as
     *  a std::string
     *
     * @return std::string
     */
    operator std::string() const;

    /**
     *  Makes it possible to write Events::Log in a readable format
     *  via iostreams, such as 'std::cout << event', where event is a
     *  Events::Log object.
     *
     * @param os  std::ostream where to write the data
     * @param ev  Events::Log to write to the stream
     *
     * @return  std::ostream
     */
    friend std::ostream &operator<<(std::ostream &os, const Log &ev)
    {
        return os << ev.str();
    }

    LogGroup group = LogGroup::UNDEFINED;
    LogCategory category = LogCategory::UNDEFINED;
    std::string session_token = {};
    DBus::Signals::Target::Ptr sender = nullptr;
    LogTag::Ptr logtag = nullptr;
    Format format = Format::AUTO;

  private:
    bool keep_nl_ = false;
    uint8_t indent_ = 0;
    std::string message_;
};


/**
 *  Helper function to generate a Log event where the group and category
 *  fields are passed as strings and parsed into LogGroup and LogCategory
 *  types.
 *
 * @param grp_s       std::string containing the LogGroup string representation
 * @param ctg_s       std::string containing the LogCategory string representation
 * @param sess_token  std::string containing the session token value
 * @param msg         std::string containing the log message
 */
[[nodiscard]] Log ParseLog(const std::string &grp_s,
                           const std::string &ctg_s,
                           const std::string &sess_token,
                           const std::string &msg);


/**
 *  Helper function to generate a Log event where the group and category
 *  fields are passed as strings and parsed into LogGroup and LogCategory
 *  types.
 *
 * @param grp_s  std::string containing the LogGroup string representation
 * @param ctg_s  std::string containing the LogCategory string representation
 * @param msg    std::string containing the log message
 */
[[nodiscard]] Log ParseLog(const std::string &grp_s,
                           const std::string &ctg_s,
                           const std::string &msg);


/**
 *  Helper function parsing a GVariant object containing
 *  a Log signal into an Event::Log object.  It supports both tuple based and
 *  dictionary based Log signals. See @parse_dict() and @parse_tuple for more
 *  information.
 *
 * @param logev  Pointer to a GVariant object containing the the Log event
 * @param sender (optional) DBus::Signals::Target object with details about
 *               the signal sender
 * @throws LogException on invalid input data
 */
[[nodiscard]] Log ParseLog(GVariant *logev, DBus::Signals::Target::Ptr sender = nullptr);


} // namespace Events


/**
 *  libfmt / fmt::format support, wrapping
 *  Events::Status::operator<<()
 */
template <>
struct fmt::formatter<Events::Log> : fmt::ostream_formatter
{
};