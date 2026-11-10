//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2026-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file feature-flags.hpp
 *
 * @brief Generic implementation for handling feature flags defined
 *        in an enum class.
 *
 */

#pragma once

#include <array>
#include <bitset>
#include <cassert>
#include <exception>
#include <fmt/compile.h>
#include <mutex>
#include <string>
#include <type_traits>
#include <vector>
#include <fmt/format.h>
#include <fmt/ranges.h>


namespace FeatureOptions {

class Exception : public std::exception
{
  public:
    template <typename... Args>
    Exception(fmt::format_string<Args...> fmtstr, Args &&...args)
        : error_(fmt::format(fmtstr, std::forward<Args>(args)...))
    {
    }

    const char *what() const noexcept override
    {
        return error_.c_str();
    }

  private:
    std::string error_;
};



/**
 * Store of binary feature flags indexed by enum value.
 */
template <typename T, size_t SIZE>
class Flags
{
    static_assert(std::is_enum_v<T>, "T must be an enum type");

  public:
    /**
     *  Initialize flags and their display names.
     *
     * @param feature_names  Display names indexed by enum value.
     */
    explicit Flags()
    {
    }


    std::bitset<SIZE> Get() const
    {
        return features_;
    }


    void Set(const std::bitset<SIZE> &feats)
    {
        std::lock_guard lock(mtx_);
        features_ = feats;
    }


    /**
     *  Enable a feature (runtime checked).
     *
     * @param feat  Feature to enable.
     * @throws Exception  if the feature index has no name entry.
     */
    void Set(T feat)
    {
        std::lock_guard lock(mtx_);
        features_.set(get_idx(feat));
    }


    /**
     *  Disable a feature (runtime checked).
     *
     * @param feat  Feature to disable.
     *
     * @throws Exception  if the feature index has no name entry.
     */
    void Unset(T feat)
    {
        std::lock_guard lock(mtx_);
        features_.reset(get_idx(feat));
    }


    /**
     *  Query whether a feature is enabled.
     *
     * @param feat  Feature to query.
     * @return True if enabled.
     * @throws Exception  if the feature index has no name entry.
     */
    bool CheckFeature(T feat) const
    {
        std::lock_guard lock(mtx_);
        return features_.test(get_idx(feat));
    }


    /**
     *  Return the bitset as a binary string.
     *
     * @return '0'/'1' string representing the flag state.
     */
    std::string to_string() const
    {
        std::lock_guard lock(mtx_);
        return features_.to_string();
    }


  private:
    mutable std::mutex mtx_;
    std::bitset<SIZE> features_{};

    static size_t get_idx(T feat)
    {
        auto idx = static_cast<size_t>(feat);
        if (idx > SIZE)
        {
            throw FeatureOptions::Exception("Feature option value {} is out of range (max: {})",
                                            idx,
                                            SIZE);
        }
        return idx;
    }
};
} // namespace FeatureOptions
