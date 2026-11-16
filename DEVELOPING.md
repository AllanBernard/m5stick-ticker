# Developing

The firmware is a PlatformIO project (Arduino core 3.x for the ESP32-S3, M5Unified/M5GFX, ArduinoJson).
Install [PlatformIO](https://platformio.org/install), Core or the IDE extension; the versions are pinned in
`platformio.ini`.

## Build, flash, test

```bash
pio run -t upload
```

builds and flashes over USB, keeping the saved Wi-Fi and stock list. With several sticks plugged in, add
`--upload-port <port>`. If the stick does not answer, hold the side button while plugging it in (download
mode, black screen) and run it again.

```bash
pio device monitor
```

shows the log (115200 baud): fetch failures, lookups, Wi-Fi joins.

```bash
pio test -e native
```

runs the unit tests on the PC (needs a host C++ compiler). They cover the pure modules: market logic and
refresh scheduling, the Yahoo parser against saved responses in `test/fixtures/`, the stock list, network
choice, carousel, menu and setup page.

## Release image

`pio run` also writes `.pio/build/m5stick-s3/firmware.factory.bin`: bootloader, partition table and app in
one image for address `0x0`. This is the file for M5Burner and web flashers, or:

```bash
esptool --chip esp32s3 write-flash 0x0 firmware.factory.bin
```

Writing it at `0x0` erases the saved settings. The version is `FW_VERSION` in `src/config.h`; it shows on
the boot screen and the setup page.

## How it works

- **Main loop** (`src/main.cpp`): buttons, carousel, menu, setup mode and drawing. It never waits for the
  network.
- **Fetching**: `src/fetcher.*` runs one HTTPS GET at a time on a background task. `src/store.*` decides what
  to fetch next (the stock on screen, the next one, the Pinned rows) and takes results in; how soon a series
  is fetched again is `nextFetch` in `src/market.cpp`: 60 s while a session is open, 15 min when closed (but
  not past the next session start), week 30 min, year 6 h, and a 30 s to 5 min backoff after failures.
- **Wi-Fi** (`src/wifimgr.*`, choice logic in `src/netlist.*`): its own scan-and-join state machine over the
  saved list, with the optional open-network fallback.
- **Setup mode** (`src/portal.*`, pages in `src/portal_html.*`): WPA2 hotspot with a random password,
  captive DNS and a web server that answers hotspot clients only. The station link stays up, so stock search
  works during setup.
- **Settings** live in NVS: the stock list and display settings as one JSON blob (`src/stocks_nvs.*`), the
  networks as another (`src/wifimgr.cpp`).

Pure modules (no Arduino dependencies, unit-tested): `market`, `yahoo`, `stocklist`, `netlist`, `carousel`,
`menu`, `portal_html`, `timezones`.

## Checking layouts on the PC

Both tools run on Linux with g++ and python3, after one `pio run` (they take M5GFX and ArduinoJson from
`.pio/libdeps`).

```bash
tools/render/build.sh
```

draws every screen from saved Yahoo responses into `tools/render/out/*.png` (3x), with the same drawing code
and fonts as the stick, plus `cover.png`. Pass an epoch to render another moment.

```bash
tools/pages/build.sh
```

writes the setup pages with sample data to `tools/pages/out/` and screenshots them at phone size with a
headless Chromium (`$CHROME`, or the one Playwright installs).

The pictures in `docs/screenshots/` come from these two scripts.
