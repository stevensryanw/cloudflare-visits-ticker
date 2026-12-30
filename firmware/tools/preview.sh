#!/bin/sh
# Usage: tools/preview.sh LVGL_FOLDER OUTPUT_FOLDER
set -e
cd "$(dirname "$0")/.."
lvgl=$1; out=$2; mkdir -p "$out/obj"
flags="-O1 -w -DLV_CONF_INCLUDE_SIMPLE -Iinclude -I$lvgl -Ilib/ticker -Ilib/ticker_screen"
if [ ! -f "$out/liblvgl.a" ] || [ include/lv_conf.h -nt "$out/liblvgl.a" ]; then
  here=$PWD
  find "$lvgl/src" -name '*.c' | (cd "$out/obj" && xargs -P 6 -n 40 clang -c -O1 -w -DLV_CONF_INCLUDE_SIMPLE "-I$here/include" "-I$lvgl")
  rm -f "$out/liblvgl.a"; ar -rcs "$out/liblvgl.a" "$out"/obj/*.o
fi
clang++ -std=gnu++17 $flags lib/ticker/Format.cpp lib/ticker/Sample.cpp lib/ticker/Page.cpp lib/ticker_screen/Layout.cpp tools/preview.cpp "$out/liblvgl.a" -o "$out/preview"
"$out/preview" "$out"
