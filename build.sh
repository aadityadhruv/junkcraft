#!/bin/bash
set -o pipefail

make -C build
export DRI_PRIME=1
./build/src/junkcraft
