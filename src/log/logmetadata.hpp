//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   logmetadata.hpp
 *
 * @brief  Declaration of LogMetaData and LogMetaDataValue classes
 */

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <ostream>
#include <ranges>
#include <vector>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/ostream.h>
#include <fmt/ranges.h>

#include "common/feature-flags.hpp"
#include "logtag.hpp"


/**
 *  The LogMetaDataValue is a container for a single labelled meta data value.
 *
 *  The value can be int32_t, uint32_t, std::string or a LogTag object
 */
struct LogMetaDataValue
{
    enum class Type
    {
        LOGMETA_STRING,
        LOGMETA_LOGTAG
    };

    const Type type;
    const std::string label;
    const std::string str_value;
    const LogTag::Ptr logtag;
    const bool skip;

    using Ptr = std::shared_ptr<LogMetaDataValue>;

    /**
     *  This is a static helper method to create a LogMetaDataValue::Ptr object
     *  with the right constructor.
     *
     * @tparam T  The type can be either std::string or LogTag
     * @param  l  std::string carrying the label (key) of the meta data value
     * @param  v  A std::string or LogTag object carrying the meta data value
     * @param  s  bool flag to indicate if this value should be skipped when
     *            the LogMetaData::operator<<() is used.
     *
     * @return Returns a LogMetaData::Ptr (std::shard_ptr) to the LogMetaDataValue
     *         object created.
     */
    template <typename T>
    [[nodiscard]] static LogMetaDataValue::Ptr Create(const std::string &l,
                                                      const T &v,
                                                      bool s = false)
    {
        return LogMetaDataValue::Ptr(new LogMetaDataValue(l, v, s));
    }

    ~LogMetaDataValue() noexcept = default;

    /**
     *  Retrieve the value of this meta data as a std::string, regardless of
     *  how this LogMetaDataValue object was created.
     *
     * @param logtag_encaps  If this object carries a LogTag value, setting this
     *                       to true will encapsulate the tag hash value with
     *                       "{tag:......}"
     *
     * @return  Returns a std::string of this objects value
     */
    std::string GetValue(const bool logtag_encaps = true) const;

    std::string str() const;

    operator std::string() const;

    friend std::ostream &operator<<(std::ostream &os, const LogMetaDataValue::Ptr mdv)
    {
        return os << mdv->str();
    }


  private:
    LogMetaDataValue(const std::string &l, const std::string &v, bool s);
    LogMetaDataValue(const std::string &l, const uint32_t v, bool s);
    LogMetaDataValue(const std::string &l, const int32_t v, bool s);
    LogMetaDataValue(const std::string &l, LogTag::Ptr v, bool s);
};

template <>
struct fmt::formatter<LogMetaDataValue> : fmt::ostream_formatter
{
};

template <>
struct fmt::formatter<LogMetaDataValue::Ptr>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const LogMetaDataValue::Ptr &v, FormatContext &ctx) const
    {
        if (!v)
        {
            return fmt::format_to(ctx.out(), "<null>");
        }
        if (v->skip)
        {
            return ctx.out();
        }
        return fmt::format_to(ctx.out(), "{}", v->str());
    }
};


/**
 *  The LogMetaData class is a container for LogMetaDataValue objects
 */
class LogMetaData
{
  public:
    using Ptr = std::shared_ptr<LogMetaData>;
    using Records = std::vector<std::string>;

    enum class Flags
    {
        LOGTAG_PREFIX,
        LABEL_UPCASE
    };

    /**
     *  Create a new LogMetaData container for LogMetaDataValue objects
     *
     * @return Returns a LogMetaData::Ptr (std::shared_ptr) to the new container
     */
    [[nodiscard]] static LogMetaData::Ptr Create()
    {
        return LogMetaData::Ptr(new LogMetaData);
    }

    /**
     *  Create a duplicate (copy) of this LogMetaData container
     *
     *  NOTE: This will not duplicate the LogMetaDataValue records
     *        stored in this LogMetaData container, they will be
     *        shared between the source and the copy.
     *
     *        However, any modifications (adding new values, clearing
     *        all values) to either source or copy
     *        will be local to the modified object
     *
     * @return LogMetaData::Ptr to the new LogMetaData container with the
     *         same LogMetaDataValue elements as this container has.
     */
    LogMetaData::Ptr Duplicate()
    {
        return LogMetaData::Ptr(new LogMetaData(*this));
    }

    ~LogMetaData() noexcept = default;

    /**
     *  Enables prefixing log lines with the log tag
     *  wrapped with a {tag:....}
     *
     * @param enabled
     * @return LogMetaData&
     */
    LogMetaData &LogTagPrefix(bool enabled);

    /**
     *  Set upcasing of the label/key of the stored
     *  metadata variable
     *
     * @param enabled
     * @return LogMetaData&
     */
    LogMetaData &UpcaseLabel(bool enabled);

    /**
     *  Adds a new key/value based meta data to the LogMetaData container
     *
     * @tparam T   The type must be either std::string or LogTag
     * @param  l   std::string of the label (key) of this meta data value
     * @param  v   std::string or LogTag object carrying the meta data value
     * @param  s   bool flag to indicate if this value should be skipped when
     *             the LogMetaData::operator<<() is used.
     */
    template <typename T>
    void AddMeta(const std::string &l, const T &v, bool skip = false)
    {
        auto mdv = LogMetaDataValue::Create(l, v, skip);
        metadata.push_back(mdv);
    }


    /**
     *   Retrieve the meta data value as a string for a specific meta data
     *   label (key).
     *
     * @param label         std::string carrying the label/key to look up
     * @param postfix       std::string to be added after the value extraction.
     *                      Defaults to " ".
     *
     * @return Returns a std::string of the meta data value
     */
    std::string GetMetaValue(const std::string &label, const std::string &postfix = " ") const;


    /**
     *  Retrieve all collected meta data values, formatted as "key=value" pairs
     *
     * @return  Returns LogMetaData::Records (std::vector<std::string>) of all
     *          collected meta data values as key/value pairs.
     */
    Records GetMetaDataRecords() const;


    /**
     *  Retrieve how many meta data values has been collected
     */
    size_t size() const;


    /**
     *  Check if any meta data values has been collected yet
     */
    bool empty() const;


    /**
     *  Clear all collected meta data values
     */
    void clear();

    std::string str() const;

    operator std::string() const;

    friend std::ostream &operator<<(std::ostream &os, const LogMetaData::Ptr mdc)
    {
        return os << mdc->str();
    }


  private:
    std::vector<LogMetaDataValue::Ptr> metadata = {};
    FeatureOptions::Flags<Flags, 2> options;

    LogMetaData();


    /**
     *  Private copy constructor
     *
     *  NOTE: This will not duplicate the LogMetaDataValue records
     *        stored in this LogMetaData container, they will be
     *        shared between the source and the copy.
     *
     *        However, any modifications (adding new values, clearing
     *        all values) to either source or copy
     *        will be local to the modified object
     *
     * @param src  Source LogMetaData object to copy elements from
     */
    LogMetaData(const LogMetaData &src);
};

template <>
struct fmt::formatter<LogMetaData> : fmt::ostream_formatter
{
};

template <>
struct fmt::formatter<LogMetaData::Ptr> : fmt::formatter<LogMetaData>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const LogMetaData::Ptr &v, FormatContext &ctx) const
    {
        if (!v)
        {
            return fmt::format_to(ctx.out(), "<null>");
        }
        return fmt::format_to(ctx.out(), "{}", v->str());
    }
};
