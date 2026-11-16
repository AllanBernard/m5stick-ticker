#!/bin/bash
# Draws the views on the PC from saved Yahoo responses, as PNGs in tools/render/out/.
# Usage: tools/render/build.sh [epoch]   (default 1794780000, a Saturday: market closed)
# Linux only (M5GFX's framebuffer back end); needs g++, python3 and one device build first (pio run), which
# puts M5GFX and ArduinoJson in .pio/libdeps.
set -euo pipefail
R=$(cd "$(dirname "$0")" && pwd); T=$(cd "$R/../.." && pwd)
L=$T/.pio/libdeps/m5stick-s3/M5GFX/src; AJ=$T/.pio/libdeps/m5stick-s3/ArduinoJson/src
CXX=(g++ -std=gnu++17 -O0 -DLGFX_LINUX_FB -w -I"$L" -I"$T/src" -I"$AJ")
O=$R/out; mkdir -p "$O/obj"; cd "$O/obj"
if [ ! -f LGFXBase.o ]; then  # the library, once
  "${CXX[@]}" -c "$L"/lgfx/v1/{LGFXBase,lgfx_v1,lgfx_fonts,lgfx_v1_platforms,lgfx_v1_panel}.cpp
  while IFS= read -r f; do gcc -O0 -w -I"$L" -c "$f" -o "lib_$(basename "$f" .c).o"; done \
    < <(find "$L/lgfx/Fonts" "$L/lgfx/utility" -name '*.c')
fi
rm -f render.o views.o market.o yahoo.o stocklist.o carousel.o menu.o timezones.o
"${CXX[@]}" -c "$R/render.cpp" "$T"/src/{views,market,yahoo,stocklist,carousel,menu,timezones}.cpp
g++ ./*.o -lpthread -o ../render
cd "$O" && ./render "$T/test/fixtures" "$R/data" "${1:-1794780000}" && python3 -I "$R/topng.py" && rm -f ./*.ppm
ls "$O"/*.png
