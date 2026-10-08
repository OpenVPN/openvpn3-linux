#!/bin/bash
#  OpenVPN 3 Linux - Next generation OpenVPN
#
#  SPDX-License-Identifier: AGPL-3.0-only
#
#  Copyright (C) 2026-  OpenVPN Inc <sales@openvpn.net>
#  Copyright (C) 2026-  David Sommerseth <davids@openvpn.net>

set -eu

if [ $# -lt 1 ]; then
    echo "Usage: $0 <path-to-gettimestamp>"
    exit 2
fi

# Run the C++ test program and generate the same output using `date`
# and compare them.  The output is epected to be identical
testprog_out="$($1/getlocaltime)"
date_out="$(date '+Current Timestamp: %F %T ')"

if [ "${testprog_out}" != "${date_out}" ]; then
    echo "FAILED"
    echo "gettimestamp: |${testprog_out}|"
    echo "date:         |${date_out}|"
    exit 1
fi
echo "Success"
exit 0