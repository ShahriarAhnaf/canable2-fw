#!/bin/sh
set -eu
mkdir -p build
make -j4 GIT_REMOTE=github.com/normaldotcom/canable2-fw.git BUILD_DIR=build/rx GIT_VERSION=16e7497-rx1
make -j4 GIT_REMOTE=github.com/normaldotcom/canable2-fw.git BUILD_DIR=build/opt GIT_VERSION=16e7497-opt1 USER_DEFS='-D HSI48_VALUE=48000000 -D HSE_VALUE=16000000 -DSLIPSTREAM_ALLOW_ACTIVE'
for file in build/rx/*.bin build/opt/*.bin; do
    test "$(wc -c < "$file")" -le 65536
    shasum -a 256 "$file"
done
