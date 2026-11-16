#!/bin/bash
# Writes the setup pages with sample data to tools/pages/out/*.html and screenshots them at phone size.
# Needs g++ and one device build first (pio run, for ArduinoJson); screenshots need a Chromium headless
# shell: $CHROME, or the one Playwright installs. H sets the page height (default 900).
set -euo pipefail
R=$(cd "$(dirname "$0")" && pwd); T=$(cd "$R/../.." && pwd)
AJ=$T/.pio/libdeps/m5stick-s3/ArduinoJson/src
O=$R/out; mkdir -p "$O"; cd "$O"
g++ -std=gnu++17 -O0 -w -I"$T/src" -I"$AJ" "$R/pages.cpp" "$T"/src/{portal_html,stocklist,netlist,timezones}.cpp -o pages
./pages
CHROME=${CHROME:-$(ls -d ~/.cache/ms-playwright/chromium_headless_shell-*/*/chrome-headless-shell 2>/dev/null | tail -1)}
[ -x "$CHROME" ] || { echo "no headless Chromium; HTML only in $O"; exit 0; }
for p in home wifi stocks display; do
  "$CHROME" --headless --hide-scrollbars --force-device-scale-factor=2 --window-size="390,${H:-900}" \
    --screenshot="$O/$p.png" "file://$O/$p.html" 2>/dev/null
done
ls "$O"/*.png
