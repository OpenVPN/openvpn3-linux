//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2026-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file feature-flags.cpp
 *
 * @brief Generic implementation for handling feature flags via
 *
 *
 */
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


namespace Features {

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


template <typename T, size_t SIZE>
class Flags
{
    static_assert(std::is_enum_v<T>, "T must be an enum type");

  public:
    /**
     * @param names  Human-readable names, index-aligned with E's enumerators.
     */
    explicit Flags(std::array<std::string, SIZE> feature_names)
        : feature_names_(std::move(feature_names))
    {
    }

    template <T feat>
    void Set()
    {
        static_assert(static_cast<size_t>(feat) < SIZE, "feature has no name entry");
        std::lock_guard lock(mtx_);
        features_.set(static_cast<size_t>(feat));
    }

    void Set(T feat)
    {
        size_t idx = get_idx(feat);
        std::lock_guard lock(mtx_);
        features_.set(idx);
    }


    template <T feat>
    void Unset()
    {
        static_assert(static_cast<size_t>(feat) < SIZE, "feature has no name entry");
        std::lock_guard lock(mtx_);
        features_.reset(static_cast<size_t>(feat));
    }

    void Unset(T feat)
    {
        size_t idx = get_idx(feat);
        std::lock_guard lock(mtx_);
        features_.reset(idx);
    }

    [[nodiscard]] bool CheckFeature(T feat) const
    {
        size_t idx = get_idx(feat);
        std::lock_guard lock(mtx_);
        return features_.test(idx);
    }

    [[nodiscard]] std::vector<std::string> EnabledFeatures() const
    {
        std::bitset<SIZE> tmp;
        {
            std::lock_guard lock(mtx_);
            tmp = features_;
        }
        std::vector<std::string> result;
        result.reserve(SIZE);
        for (size_t i = 0; i < SIZE; ++i)
        {
            if (tmp.test(i))
                result.push_back(feature_names_[i]);
        }
        return result;
    }


    [[nodiscard]] std::string to_string() const
    {
        std::lock_guard lock(mtx_);
        return features_.to_string();
    }


  private:
    mutable std::mutex mtx_;
    std::bitset<SIZE> features_{};
    std::array<std::string, SIZE> feature_names_;

    static size_t get_idx(T feat)
    {
        const auto idx = static_cast<size_t>(feat);
        if (idx >= SIZE)
        {
            throw Exception("Feature index '{}' is out-of-range for the "
                            "array of string representations. Number of available "
                            "elements is {}",
                            idx,
                            SIZE);
        }
        return idx;
    }
};
} // namespace Features

template <typename T, size_t SIZE>
struct fmt::formatter<Features::Flags<T, SIZE>>
{
    constexpr auto parse(fmt::format_parse_context &ctx)
    {
        return ctx.end();
    }

    template <typename FormatContext>
    auto format(const Features::Flags<T, SIZE> &fs, FormatContext &ctx) const
    {
        auto names = fs.EnabledFeatures();
        if (names.empty())
        {
            return fmt::format_to(ctx.out(), "(none)");
        }
        return fmt::format_to(ctx.out(), "{}", fmt::join(names, ", "));
    }
};
