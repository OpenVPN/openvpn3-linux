//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2024-  Răzvan Cojocaru <razvan.cojocaru@openvpn.com>
//


#include <chrono>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <fstream>
#include <regex>
#include <stdexcept>
#include <sys/utsname.h>

#include <fmt/chrono.h>
#include <fmt/compile.h>
#include <fmt/format.h>

#include "sysinfo.hpp"


namespace {

std::string search_os_release(const std::string &key, const std::string &contents)
{
    const std::regex REG{R"-((^|\n))-" + key + R"-(\s*=\s*"?([^"^\n]*)"?)-"};
    std::smatch m;

    if (std::regex_search(contents, m, REG))
    {
        return m[2];
    }

    return {};
}

} // end of anonymous namespace

namespace DevPosture {

SysInfo::SysInfo()
{
    utsname un{};

    if (::uname(&un))
    {
        throw std::runtime_error(fmt::format(
            FMT_COMPILE("Failed to retrieve OS information: {}"),
            strerror(errno)));
    }

    uname = {un.sysname, un.machine, un.version, un.release};
    os_release.extra_version = un.release;

    std::ifstream oi("/etc/os-release");

    // It's fine, we have uname() fallbacks.
    if (!oi)
    {
        return;
    }

    const std::string contents((std::istreambuf_iterator<char>(oi)),
                               std::istreambuf_iterator<char>());

    os_release.version_id = search_os_release("VERSION_ID", contents);
    os_release.id = search_os_release("ID", contents);
    os_release.cpe = search_os_release("CPE_NAME", contents);

    std::string tentative_version = search_os_release("VERSION", contents);
    if (!tentative_version.empty())
    {
        os_release.extra_version = tentative_version;
    }
}


std::string SysInfo::str() const
{
    return fmt::format(FMT_COMPILE(
                           "{{\n"
                           " {{ '{}', '{}', '{}', '{}' }},\n"
                           " {{ '{}', '{}', '{}', '{}' }}"
                           "\n}}"),
                       uname.sysname,
                       uname.machine,
                       uname.version,
                       uname.release,
                       os_release.version_id,
                       os_release.id,
                       os_release.cpe,
                       os_release.extra_version);
}


SysInfo::operator std::string() const
{
    return str();
}


DateTime::DateTime()
{
    auto now = std::chrono::system_clock::now();
    auto now_time_t = std::chrono::system_clock::to_time_t(now);
    std::tm *local = std::localtime(&now_time_t);

    date = fmt::format(FMT_COMPILE("{:%F}"), *local);
    time = fmt::format(FMT_COMPILE("{:%T}"), *local);
    timezone = fmt::format(FMT_COMPILE("{:%z}"), *local);
}



std::string DateTime::str() const
{
    return fmt::format(FMT_COMPILE("{{ '{}', '{}', '{}' }}"),
                       date,
                       time,
                       timezone);
}

DateTime::operator std::string() const
{
    return str();
}

} // namespace DevPosture
