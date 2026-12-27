#!/bin/sh
# Tests du module de sécurité sur ordinateur : sh test/host/run.sh
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
gcc -std=c99 -Wall -Wextra -Werror -pedantic -Iinclude \
    src/tmd_safety.c test/host/test_tmd_safety.c -o "$out/test"
"$out/test"
