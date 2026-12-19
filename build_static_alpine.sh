#!/bin/sh
set -e

apk add --no-cache build-base cmake openssl-dev openssl-libs-static linux-headers
cmake -B ./build -DCMAKE_BUILD_TYPE=Release -DSTATIC_BINARY=true .
cmake --build ./build -j "$(nproc)"
