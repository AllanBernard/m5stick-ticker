# M5StickS3 Stock Ticker

![Quote, week, year and pinned views](docs/screenshots/cover.png)

A desk stock ticker for the M5StickS3. It shows the price, day change and 1-week and 1-year charts of your
own list of stocks, fetched from Yahoo Finance over Wi-Fi. You set up the Wi-Fi and the stocks from your
phone; no app or account is needed.

## What you need

- An M5StickS3.
- A 2.4 GHz Wi-Fi network or a phone hotspot with internet access.
- USB power: the screen stays on all the time.

## First start

1. The stick shows **No stocks yet**. Hold the side button for 5 seconds; the menu opens.
2. **Phone setup** is selected: press the blue button. The stick starts a Wi-Fi hotspot called
   `Ticker-Setup` and shows a QR code and the hotspot password.
3. Scan the QR code with your phone camera to join the hotspot. The setup page opens by itself (if it does
   not, scan the new QR code the stick then shows, or browse to `192.168.4.1`).
4. On the setup page:
   - **Wi-Fi**: add your network or phone hotspot and its password.
   - **Stocks**: search by company name, ticker or ISIN and add what you want to follow.
   - **Display**: choose your time zone and whether stocks and views change by themselves.
5. Tap **Done**. The stick joins your Wi-Fi and starts showing prices.

## Buttons

| Button | Does |
|---|---|
| Blue (front) | Next stock, in the same view. In the Pinned view: refresh now. |
| Side, short press | Next view: Quote, Week, Year, Pinned |
| Side, held 5 s | Opens the menu (a countdown appears after 1 s). In the menu or setup: closes it. |

A press always restarts the timer of the automatic rotation.

## Views

- **Quote**: price and currency, change since yesterday's close (green up, red down), market status
  (PRE, OPEN, AFTER, CLOSED) and, outside regular hours, the pre- or after-market price. Bottom right is
  the time of the last update; `stale` in amber means no fresh data for over 10 minutes.
- **Week**: the last 5 trading days, one faint line between days, with the high and low.
- **Year**: 12 months of daily closes with the highest and lowest marked, and the 52-week range with
  today's position.
- **Pinned**: up to three stocks on one screen, each with a week sparkline.

The dots at the bottom show which stock is on screen (`7/14` for long lists), and a faint line along the
bottom edge fills up until the next automatic change. A small spinning ring bottom right means new data for
the screen is on its way. `NO WIFI` in red means the stick has lost the network: it keeps showing the last
data and reconnects by itself.

## Menu

Hold the side button for 5 seconds. Short side presses move down the list, blue selects.

- **Phone setup**: the hotspot and setup page described above.
- **Rotate stocks**: ON moves to the next stock every 5 minutes.
- **Rotate views**: ON shows the Quote view for 2 minutes, then Week, Year and Pinned for 1 minute each.
  With both on, each stock goes through its views before the next stock starts.
- **Close**: back to the ticker. The menu also closes after 30 seconds without a press.

## Setup page

| Home | Wi-Fi | Stocks | Display |
|---|---|---|---|
| ![Setup home](docs/screenshots/setup-home.png) | ![Wi-Fi](docs/screenshots/setup-wifi.png) | ![Stocks](docs/screenshots/setup-stocks.png) | ![Display](docs/screenshots/setup-display.png) |

**Wi-Fi.** Up to 8 networks. The stick joins the strongest saved network in range and keeps looking when
none is. For a phone hotspot, type its name exactly as the phone shows it, with its password; it does not
need to be on while you set it up. The stick uses 2.4 GHz only: on an iPhone turn on **Maximize
Compatibility** under Personal Hotspot; on Android choose the 2.4 GHz band. The **Open networks** switch
(off by default) lets the stick join the strongest open network when no saved one is in range.

**Stocks.** Up to 50 stocks, shown in list order. Pin up to three with the star: pinned stocks sit at the
top and fill the Pinned view, which is topped up from the rest of the list. When the stick has no internet
during setup, what you type is saved as is and looked up once it is online.

**Display.** The two rotation switches (also in the menu) and the time zone of the update time.

Setup ends when you tap Done, press the blue button, hold the side button for 5 seconds, or after 10
minutes without using the page. The hotspot password is new every time.

## Data and privacy

Prices come from Yahoo Finance's public chart and search endpoints, which need no key. They are not an
official API: Yahoo can change or limit them at any time, and prices may be delayed. This project is not
affiliated with Yahoo. Nothing shown is investment advice.

The stick connects only to `query1.finance.yahoo.com` (HTTPS with certificate checks), `pool.ntp.org` for
the time and, when it joins an open network, `connectivitycheck.gstatic.com` to check that the network
reaches the internet. Wi-Fi passwords and the stock list are kept unencrypted in the stick's flash memory;
erase the stick before giving it away.

## Troubleshooting

- **Stuck on `Joining ...` or `No usable Wi-Fi in range`**: check that the network is 2.4 GHz and the
  password is right (setup page, Wi-Fi).
- **A stock shows `Not found` on the setup page**: Yahoo has no match for what was typed. Delete it and
  search again, for example by ticker.
- **The update time is off by hours**: set the time zone on the setup page, under Display.

## Source and license

Building from source: `DEVELOPING.md` in the source repository.

MIT License, see `LICENSE`. The firmware includes M5Unified and M5GFX (MIT; M5GFX contains LovyanGFX, FreeBSD
license), ArduinoJson (MIT) and the Arduino core for the ESP32 (LGPL 2.1).
