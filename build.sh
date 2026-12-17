#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Compila o firmware: app/build/batuquebr.fwsc. Na primeira vez baixa a toolchain (hashes conferidos) em base/.toolchain.
set -e
cd "$(dirname "$0")"
[ -d base/.toolchain/jieli ] && [ -x base/.venv/bin/python ] ||
    sh base/tools/setup_toolchain.sh --only jieli,ac79-sdk,node,uv,python,fm1-reader
exec base/.venv/bin/python base/tools/build.py app "$@"
