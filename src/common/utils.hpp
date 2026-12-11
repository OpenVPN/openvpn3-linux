//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C) 2017-  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C) 2017-  David Sommerseth <dazo@eurephia.org>
//

/**
 * @file   utils.hpp
 *
 * @brief  Misc utility functions
 */

#pragma once

#include <string>

void drop_root();

/**
 *  Get the version string used to identify the product, program
 *  and version.
 *
 *  If a git checkout is discovered, flags identifying if there are
 *  uncommitted changes will added.  These flags are identified by
 *  a double underbar (__) and a character per flag.
 *
 *  Flags used are:  m - files are modified
 *                   s - some files are modified and staged in the git index
 *
 *
 * @param component  An additional string identifying which component this
 *                   version reference belongs to.  Normally argv[0].
 * @param ext_dependencies
 *                   Include ASIO and GDBus++ versions in addition
 *
 * @return A pre-formatted std::string containing the version references
 */
std::string get_program_version(const std::string &component, bool ext_dependencies = false);


/**
 *  Returns a string contaiining only the release/git version
 *
 *  This value is typically used in the D-Bus services root
 *  object and represented in the 'version' property.
 *
 * @return const char* containing the version identifier.
 */
const char * get_package_version();

/**
 *  A variant of the get_program_version(), used
 *  in the OpenVPN protocol for the IV_GUI_VER peer-info
 *  field.
 *
 *  The format of this string must be:
 *     OpenVPN3/Linux/$VERSION
 *
 * @return std::string containing the string to be
 *         used in the IV_GUI_VER field.
 */
std::string get_guiversion();


/**
 *  Enables or disables the terminal input echo flag.  This
 *  is used to mask password input.
 *
 * @param echo  Boolean, if true the console input will be echoed to console
 */
void set_console_echo(bool echo);

static inline std::string simple_basename(const std::string &filename)
{
    return filename.substr(filename.rfind('/') + 1);
}


/**
 *  Checks if the currently available console/terminal is
 *  capable of doing colours.
 *
 * @return bool, true if it is expected the terminal output can handle
 *               colours; otherwise false
 */
bool is_colour_terminal();
