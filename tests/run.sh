#!/bin/sh
# Собирает стресс-тесты и запускает 13 групп параллельно (не больше 4 сразу)
cd "$(dirname "$0")/.." || exit 1
bin=$(mktemp -d)/stress
${CXX:-c++} -std=c++17 -O2 -Wall -Wextra ${FLAGS} tests/stress.cpp -o "$bin" || exit 1
seq 0 12 | xargs -P 4 -I{} "$bin" {}
