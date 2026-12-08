#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_binary=$(mktemp /tmp/betadisk-fdc-test.XXXXXX)
trap 'rm -f "$test_binary"' EXIT HUP INT TERM
${CC:-clang} -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
    tests/betadisk_fdc_test.c storage/betadisk_fdc.c -o "$test_binary"
"$test_binary"
