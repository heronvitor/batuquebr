#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Todos os testes: o sequenciador isolado e o aplicativo inteiro no simulador.
set -e
cd "$(dirname "$0")/.."
mkdir -p build
cc -O2 -ffp-contract=off -std=gnu99 -Wall -Wextra -DSEQ_TESTE -fsanitize=undefined,address -fno-sanitize=shift -Iapp/dsp -Ibase/include \
    -o build/seq_test tests/seq_test.c app/dsp/*.c -lm
./build/seq_test
PY=base/.venv/bin/python; [ -x "$PY" ] || PY=python3
"$PY" base/tools/build.py app --host
for t in app/tests/*.txt; do
    echo "== $t"
    app/build/host/batuquebr_host "$t" app/build/host
done
