#!/bin/sh
set -eu
make clean
make CC="${X_SAN_CC:-${SAN_CC:-clang}}" CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" test
