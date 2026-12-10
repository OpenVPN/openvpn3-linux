//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2024-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  David Sommerseth <davids@openvpn.net>
//

/**
 * @file   systemd-resolved-exception.hpp
 *
 * @brief  Shared exception class for systemd-resolved related exceptions
 */

#pragma once

#include <fmt/format.h>
#include <exception>
#include <string>

namespace NetCfg::DNS::resolved {

class Exception : public std::exception
{
  public:
    Exception(const std::string &err)
        : errmsg(err)
    {
    }


    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    Exception(fmt::format_string<Args...> fmtstr, Args &&...args)
        : errmsg(fmt::format(fmtstr, std::forward<Args>(args)...))
    {
    }


    virtual const char *what() const noexcept
    {
        return errmsg.c_str();
    }

  private:
    std::string errmsg;
};

} // namespace NetCfg::DNS::resolved
