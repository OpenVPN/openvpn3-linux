//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2017-  David Sommerseth <davids@openvpn.net>
//

#include <string>
#include <cstring>
#include <iomanip>
#include <stdexcept>
#include <algorithm>
#include <string_view>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/printf.h>

#include <unistd.h>
#include <sys/types.h>
#include <grp.h>
#include <pwd.h>
#include <termios.h>

#include <glib.h>

#include "build-config.h"
#include "build-version.h"
#include "utils.hpp"

#include <asio/version.hpp>
#include <openvpn/legal/copyright.hpp>
#include <openvpn/common/platform_string.hpp>


#ifndef CONFIGURE_GIT_REVISION
constexpr char package_version[] = PACKAGE_GUIVERSION;
#else
constexpr char package_version[] = "git:" CONFIGURE_GIT_REVISION CONFIGURE_GIT_FLAGS;
#endif

namespace error {
class runtime : public std::runtime_error
{
  public:
    runtime(const std::string &error)
        : std::runtime_error(error)
    {
    }

    template <typename... Args>
        requires(sizeof...(Args) >= 1)
    runtime(fmt::format_string<Args...> fmtstr,
            Args &&...args)
        : std::runtime_error(fmt::format(fmtstr, std::forward<Args>(args)...))
    {
    }
};

} // namespace error



void drop_root()
{
    if (getegid() == 0)
    {
        fmt::println("[INFO] Dropping root group privileges to " OPENVPN_GROUP);

        // Retrieve the group information
        errno = 0;
        struct group *groupinfo = getgrnam(OPENVPN_GROUP);
        if (NULL == groupinfo)
        {
            if (errno == 0)
            {
                throw error::runtime("Could not find the group ID for " OPENVPN_GROUP);
            }
            throw error::runtime("An error occurred while calling getgrnam(): {}",
                                 strerror(errno));
        }
        gid_t gid = groupinfo->gr_gid;
        if (-1 == setresgid(gid, gid, gid))
        {
            throw error::runtime("Could not set the new process group ID ({}) for the group " OPENVPN_GROUP,
                                 gid);
        }

        // Remove any potential supplementary groups
        if (-1 == setgroups(0, NULL))
        {
            throw error::runtime("Could not remove supplementary groups");
        }
    }

    if (geteuid() == 0)
    {
        fmt::println("[INFO] Dropping root user privileges to " OPENVPN_USERNAME);

        // Retrieve the user information
        struct passwd *userinfo = getpwnam(OPENVPN_USERNAME);
        if (NULL == userinfo)
        {
            if (errno == 0)
            {
                throw error::runtime("Could not find the User ID for " OPENVPN_USERNAME);
            }
            throw error::runtime("An error occurred while calling getgrnam(): {}",
                                 strerror(errno));
        }

        uid_t uid = userinfo->pw_uid;
        if (-1 == setresuid(uid, uid, uid))
        {
            throw error::runtime("Could not set the new process user ID ({}) for the user " OPENVPN_USERNAME,
                                 uid);
        }
    }
}


std::string get_program_version(const std::string &component)
{
    std::string ver = fmt::format(
        FMT_COMPILE("{} {} ({})\n"
                    "ASIO version: {}.{}.{}\n"),
        PACKAGE_NAME,
        package_version,
        simple_basename(component),
        ASIO_VERSION / 100000,
        ASIO_VERSION / 100 % 1000,
        ASIO_VERSION / 100000);

#if defined(OPENVPN_TUN_BUILDER_BASE_H)
    ver.append(fmt::format(FMT_COMPILE("{}\n"), ClientAPI::OpenVPNClient::platform()));
#else
    ver.append(openvpn::platform_string());
#if defined(ENABLE_OVPNDCO)
    ver.append(" [DCO]");
#endif
#if defined(OPENVPN_DEBUG)
    ver.append(fmt::format(FMT_COMPILE(" built on {} {}"), __DATE__, __TIME__));
#endif // OPENVPN_DEBUG
#endif // OPENVPN_TUN_BUILDER_BASE_H
    ver.append(fmt::format(FMT_COMPILE("\n{}"), openvpn_copyright));

    return ver;
}


const char *get_package_version()
{
    return package_version;
}


std::string get_guiversion()
{
#ifdef CONFIGURE_GIT_REVISION
    return std::string(PACKAGE_NAME "#git:" CONFIGURE_GIT_REVISION CONFIGURE_GIT_FLAGS);
#else
    return std::string(PACKAGE_NAME "/" PACKAGE_GUIVERSION);
#endif
}


void set_console_echo(bool echo)
{
    struct termios console;
    tcgetattr(STDIN_FILENO, &console);
    if (echo)
    {
        console.c_lflag |= ECHO;
    }
    else
    {
        console.c_lflag &= ~ECHO;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &console);
}


bool is_colour_terminal()
{
    if (getenv("NO_COLOR"))
    {
        return false;
    }

    if (!((isatty(STDOUT_FILENO) > 0)
          && (isatty(STDERR_FILENO) > 0)))
    {
        return false;
    }

    const char *term_env = getenv("TERM");
    std::string term(term_env ? term_env : "");
    if (term.empty() || term == "dumb")
    {
        return false;
    }
    return getenv("COLORTERM") != 0;
}
