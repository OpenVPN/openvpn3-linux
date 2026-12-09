#  OpenVPN 3 Linux client -- Next generation OpenVPN client
#
#  SPDX-License-Identifier: AGPL-3.0-only
#
#  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
#

"""Tests that the openvpn3 Python module and its submodules can be imported.

The package needs the generated constants.py, so these tests run against
the built module, either installed or from the build directory:

    pytest src/tests/python/test_imports.py                 # installed module
    PYTHONPATH=build/src/python pytest src/tests/python/test_imports.py
"""

import importlib

import pytest


SUBMODULES = [
    'openvpn3.constants',
    'openvpn3.ConfigParser',
    'openvpn3.ConfigManager',
    'openvpn3.NetCfgManager',
    'openvpn3.SessionManager',
]


def test_import_package():
    importlib.import_module('openvpn3')


@pytest.mark.parametrize('name', SUBMODULES)
def test_import_submodule(name):
    importlib.import_module(name)


@pytest.mark.parametrize('name', importlib.import_module('openvpn3').__all__)
def test_all_names_exist(name):
    openvpn3 = importlib.import_module('openvpn3')
    assert hasattr(openvpn3, name), f'openvpn3.__all__ lists missing {name!r}'


def test_star_import():
    exec('from openvpn3 import *', {})
