# Cloudflare Visits Ticker

**A tiny AMOLED desk display for your websites: real visits, AI crawlers, and which way both are heading.**

![The ticker on a desk, showing visits and AI bot requests for all sites](images/ticker-front.jpg)

You could open the Cloudflare dashboard, pick a site, find the analytics tab, change the date range, and do it all again for the next site.

Or you could press a button.

The ticker sits on your desk and sleeps. Tap it and about a second later you have your last saved numbers for every site you own, with fresh ones following over Wi-Fi. It tracks something most dashboards bury, too: **how often AI companies are crawling you.** That's the yellow line. It may surprise you.

- **No soldering, no server, no app.** One board, one battery with a plug on it, one printed case.
- **Set up from your phone.** Scan a code, join your Wi-Fi, click *Deploy to Cloudflare*, tick your sites.
- **Yours all the way down.** The numbers go from your Cloudflare account to your Worker to your desk. No third party sees them.

![The ticker sliding through sites and views](images/demo.webp)

![The ticker from the other side, on its 7-day view](images/ticker-side.jpg)

<sub>Pictures are renders of the actual case files with the actual screen output. The websites and numbers are made up. Nobody has a noodle site doing this well.</sub>

## What you see

| 24 hours, over a 7-day graph | 7 days, over a 30-day graph | 30 days, over a 90-day graph |
|---|---|---|
| ![24-hour view](images/view-day.png) | ![7-day view](images/view-week.png) | ![30-day view](images/view-month.png) |

Blue is visits. Yellow is requests from 18 known AI crawlers. Each has its change against the period before. The first slide adds up all your chosen sites, then each site gets its own, sliding every 3 seconds.

## What you need

| Part | Notes |
|---|---|
| **[LilyGO T-Display-S3 AMOLED, 1.91"](https://lilygo.cc/products/t-display-s3-amoled?variant=42837728526517)** | Choose **V1.0 Non-Soldered Pin [H619]**. The link selects it for you, but check before you order, because the V2.0 and touch boards look alike. |
| **[Rokland 3.7 V LiPo, Micro JST 1.25 plug](https://store.rokland.com/products/3-7v-1100mah-lithium-rechargeable-battery-1s-1c-lipo-battery-with-protection-board-with-micro-jst-1-25-plug?variant=43264927694931)** | The **4000 mAh** one. Check that it's selected. Optional: it also runs on USB-C alone. |
| **Printed case** | About 50 g of filament and 1 h 45 min on a Bambu X1C. No supports. |
| **2 × M3 × 8 mm screws**, [button head](https://www.mcmaster.com/94500A222) or pan head | Use exactly 8 mm: longer ones could reach the battery. |
| **2 × M3 heat-set inserts**, 4 mm long, for a 4 mm hole | Optional. The case comes in [two versions](docs/build.md#screws-inserts-and-feet): one where the screws grip the plastic, and one with threaded inserts. |
| **4 × stick-on rubber feet, 8 mm wide and about 2 mm high** | For example [3M Bumpon SJ5302](https://www.digikey.com/en/products/detail/3m/SJ5302-BLISTERPACK/7243455). Any "8 mm clear cabinet door bumpers" from a hardware store will do. |
| **Thin double-sided tape** | Two strips, to stop the battery sliding |
| **Multimeter and small screwdriver** | The multimeter isn't optional if you fit a battery. |
| **A Cloudflare account with a site on it, and a free GitHub or GitLab account** | Cloudflare keeps your copy of the Worker's code there. |

## Build it

1. **Flash the board** over USB-C. [Instructions below](#flash-it).
2. **Join your Wi-Fi.** Scan the code on the screen and pick your 2.4 GHz network.
3. **Connect Cloudflare.** Scan the next code. The page walks you through a read-only token, a device key, and the one-click Worker.
4. **Tick your sites** and check the time zone. Your numbers appear.
5. **Print the case** and [put it together](docs/build.md), after checking the battery.

Do steps 1 to 4 on the bare board first. It's quick, and you'll know that everything works before it goes in a box.

### Flash it

You need [Python](https://www.python.org/downloads/) and a USB-C **data** cable.

```bash
pip install esptool
```

Download `ticker-full.bin` from the [latest release](../../releases/latest). Plug in the board and find its port: `/dev/cu.usbmodem…` on a Mac, `/dev/ttyACM…` on Linux, `COM…` on Windows. Then, with your own port:

```bash
esptool --chip esp32s3 --port YOUR_PORT write-flash 0x0 ticker-full.bin
```

If other ESP32 boards are plugged in, unplug them first so you don't flash the wrong one. If the port doesn't appear, hold **BOOT**, tap **RES**, and let go of BOOT.

**Updating later?** Use `ticker-update.bin` at `0x10000` instead, which keeps your Wi-Fi, key and sites. Hold one button for 3 seconds first so that the board stays awake.

```bash
esptool --chip esp32s3 --port YOUR_PORT write-flash 0x10000 ticker-update.bin
```

### Connect Cloudflare

The setup page opens by itself after Wi-Fi. It gives you:

1. A link that creates a **read-only** API token (Zone Read and Analytics Read) with the permissions already filled in.
2. A **device key**, so that only your ticker can read your Worker.
3. A **Deploy to Cloudflare** button for the [Worker template](https://github.com/stevensryanw/visits-ticker-template). Tick *Create private Git repository* and paste in the token and the key.
4. A box for your new Worker's address, then a checklist of your sites.

Your sites' last 24 hours show up straight away. Up to 30 days of history load in the background. Cloudflare only promises about a month of it, so the 90-day graph fills in as the days go by.

## Buttons

With USB-C on the left:

| Do this | And it |
|---|---|
| Press either while it's asleep | Wakes for 30 seconds, in the view you last used |
| Press the upper or lower one | Shows the previous or next site |
| Press both together | Changes view: 24 hours, 7 days, 30 days |
| Hold one for 3 seconds | Stays awake, or stops staying awake |
| Hold one for 10 seconds | Opens setup |
| Hold both for 10 seconds | Restarts |

## How it works

```mermaid
flowchart LR
  A[Cloudflare Analytics] -->|read-only token| B[Your Worker]
  B <-->|daily totals, up to 90 days| C[(Workers KV)]
  B -->|HTTPS + device key| D[Ticker]
```

The good bits, if you like this sort of thing:

- **The token never touches the device.** It lives in your Worker as a secret. The ticker only holds a key that can read these numbers and nothing else.
- **Waking feels instant.** Deep sleep wipes most of an ESP32's memory, so the 24-hour view lives in the sliver that stays powered, and the longer views are kept in flash. First screen in about 1.2 seconds, before Wi-Fi has even connected.
- **It's gentle on flash.** The long views are written only when their numbers change, about once a day, with a checksum so that a half-finished save is never shown.
- **It's gentle on quotas.** The Worker saves finished days once and never asks for them again. It's built to fit inside Cloudflare's free plan.
- **It looks after itself.** A watchdog restarts it if the software freezes, and failed updates are retried after 15 seconds while your last numbers stay on screen.

**Built with** an ESP32-S3, a 536 × 240 AMOLED, LVGL 9, and a TypeScript Worker.

### What the numbers mean

- **Visits** are Cloudflare's own estimate, so they can include some bots.
- **AI bots** are requests, not visits, from crawlers that give their name. Crawlers that hide aren't counted, and a few could be faking.
- A lot of yellow means that AI companies are reading your site. It doesn't prove that you appear in their answers.

## Where it stands

Being straight with you, because you're the one buying parts:

| | |
|---|---|
| ✅ Screen, buttons, sleep, Wi-Fi, Cloudflare setup, all three views | Working on a real H619 board with real sites |
| 🧪 Case | Designed from LilyGO's CAD files and photos, **not test-printed yet**. Print the bracket and button caps first to check the fit. |
| 🧪 Battery | **Not tested yet**, including the percentage and charging |
| 🧮 Battery life | Estimated at about 20 weeks with 20 wakes a day, or 8 weeks with 60. Not measured. |

If you build one before these are ticked off, please [open an issue](../../issues) and say how it went.

> [!WARNING]
> A lithium battery can catch fire if it's reversed, shorted, crushed or pierced, and this board has no protection against one wired backwards. Follow [the battery checks](docs/build.md#check-the-battery-first), and have someone who knows lithium batteries look over your build before you leave it charging unattended.

## Good to know

- The setup page is plain HTTP on your own network, so set it up on Wi-Fi that you trust.
- Your Wi-Fi password and device key are stored unencrypted on the board. Erase it before giving it away: `esptool --chip esp32s3 --port YOUR_PORT erase-flash`
- Only 2.4 GHz Wi-Fi works. That's the chip, not a choice.

## Troubleshooting

| You see | Try |
|---|---|
| **No Wi-Fi** | Give it 30 seconds, then move it closer to the router. To change networks, hold one button for 10 seconds. |
| **The Worker refused the key** | The device key in Cloudflare must match the one on the setup page. |
| **An error about the token** | Create it again from the setup page's link, so that both permissions are included. |
| **Still collecting** | The Worker is loading your history. Give it a minute or two. |
| **A blank screen** | It's probably asleep. Press a button. |

## Hack on it

The firmware uses [PlatformIO](https://platformio.org/). Run these in `firmware/`:

```bash
pio test -e native
pio run -e ticker -t upload --upload-port YOUR_PORT
```

| Folder | What's in it |
|---|---|
| [`firmware/`](firmware) | The display's software and tests. `ticker-battery` is the version for a fitted battery, and `hwtest` checks a new board. |
| [`case/`](case) | STLs for both versions, and a ready-made Bambu Studio project for the one without inserts |
| [`docs/build.md`](docs/build.md) | Printing, battery checks and assembly |
| [Worker template](https://github.com/stevensryanw/visits-ticker-template) | The Cloudflare side |

Uses [LVGL](https://github.com/lvgl/lvgl), [ArduinoJson](https://github.com/bblanchon/ArduinoJson), [LilyGo-AMOLED-Series](https://github.com/Xinyuan-LilyGO/LilyGo-AMOLED-Series), [SensorLib](https://github.com/lewisxhe/SensorLib) and [Arduino-ESP32](https://github.com/espressif/arduino-esp32). Their licenses are in [THIRD_PARTY.md](THIRD_PARTY.md). This is an independent project, not affiliated with Cloudflare or LilyGO.

## License

[MIT](LICENSE): build it, change it, share it. That covers the code, the case and the docs. The libraries keep [their own licenses](THIRD_PARTY.md).
