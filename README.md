# Shutter Control

Shutter Control lets you open and close radio-controlled roller shutters from your phone, and on a weekly schedule, without changing the shutters or their motors. It is a small hub (an ESP32 board and a CC1101 radio) that records each room's remote once, then sends the same buttons on command. The phone page opens at http://hub.local on your home Wi-Fi, in English or French. It works with V2 Proteo and V2 DUO remotes (434.15 MHz). For other remotes, see [Other remotes](#other-remotes).

<table>
  <tr>
    <td align="center" valign="top"><img src="docs/phone-page.png" alt="The phone page: Open all and Close all, each room's buttons, the schedule and recent presses" width="260"><br><sub><b>The phone page.</b> A room's buttons, its weekly schedule and the latest presses.</sub></td>
    <td align="center" valign="top"><img src="docs/remotes.png" alt="The supported remotes: V2 DUO (left) and V2 Proteo (right)" width="300"><br><sub><b>Supported remotes.</b> V2 DUO (left) and V2 Proteo (right), 434.15 MHz.</sub><br><br><img src="docs/wiring.png" alt="CC1101 to ESP32 wiring" width="460"><br><sub><b>Wiring.</b> The CC1101 radio (left) connects to the ESP32 board (right) with 8 wires. Details in <a href="#wiring">Wiring</a>.</sub></td>
  </tr>
</table>

To build the hub, get the [Hardware](#hardware), follow [Wiring](#wiring) and [Setup on a new computer](#setup-on-a-new-computer). To add a room, follow [Add a room](#add-a-room). To use it from your phone, follow [Wi-Fi and the phone page](#wi-fi-and-the-phone-page).

## Add a room

Use the room's own remote. Every remote has its own ID, so one room's remote won't control another room's shutter. The steps use `bedroom` as an example. Room names use lowercase letters and digits, with hyphens between words, such as `living-room` or `dining-room`. A room with two shutters and two remotes is recorded as two rooms, one per window.

**1. Plug in the ESP32 and check it answers.**

```sh
make tool
bin/shutterctl status        # prints: READY RadioLib, and the Wi-Fi state
```

**2. Record the three buttons.**

```sh
./record-room.sh bedroom
```

The script asks for UP, then STOP, then DOWN. For each one:

1. Press Enter. You have 8 seconds.
2. Hold the remote about 30 cm from the radio and press the button **once**, briefly. The real shutter will move.
3. The script saves the capture and turns it into a waveform:

   ```
   bedroom up: remote 1A 2B 3C 4D, button code 01, 9 frames. Wrote firmware/waveforms/bedroom_up.h
   ```

If anything goes wrong, the script says why and asks for that button again. See [Troubleshooting](#troubleshooting).

**Check the remote ID** in those three lines. It should be the same for all three buttons and **different from every room you recorded before**. If it matches another room, you recorded that room's remote.

**3. Put the new buttons on the ESP32.**

```sh
make upload
bin/shutterctl list          # bedroom down / bedroom stop / bedroom up, plus your other rooms
```

`make upload` builds every waveform in `firmware/waveforms/` into the firmware, so the rooms you added before keep working.

**4. Test it.** Start the shutter moving with the real remote, then:

```sh
bin/shutterctl replay bedroom stop
```

The shutter should stop. Then try `replay bedroom up` and `replay bedroom down`. If it doesn't react, see [Troubleshooting](#troubleshooting).

**5. Save the work.** Commit `recordings/bedroom/` and the new files in `firmware/waveforms/`.

## Wi-Fi and the phone page

**1. Connect the ESP32 to your Wi-Fi** (once; it remembers the network across restarts and uploads):

```sh
bin/shutterctl wifi "MyHomeWifi"      # asks for the password, which is not shown
```

It prints `connected to MyHomeWifi, http://hub.local (192.168.1.23)`. If the password is wrong or the network is out of reach, it says so and saves nothing. Run it again to switch networks. The ESP32 only supports 2.4 GHz networks.

**2. Open http://hub.local** on a phone on the same Wi-Fi. If the name doesn't resolve (some Android phones), use the IP address from step 1.

**3. Add it to the Home Screen**, so it opens like an app:

- **iPhone:** open http://hub.local in **Safari** (not Chrome). Tap the Share button (the square with an arrow pointing up), scroll down, tap _Add to Home Screen_, then _Add_. A **Shutters** icon appears; it opens full screen, without the Safari bars.
- **Android:** open it in Chrome, tap the ⋮ menu, then _Add to Home screen_.

If you renamed the page or changed its icon, remove the old icon and add it again; the Home Screen keeps the name and icon from when it was added.

The page (pictured at the top) shows an _Open all_ / _Close all_ row, each room's Open, Stop and Close buttons, the schedule, and the last presses (from the page, the schedule or USB, with any error). It follows the phone's light or dark mode.

### Schedule

On the page, under a room, tap _Add a time_, pick the time, the button and the days, then _Save_. Tap − to remove one. The ESP32 presses that button at that minute on those days and keeps the schedule across restarts. It gets the time from the internet (Central European time, summer time included), so the schedule only runs while it is on Wi-Fi and has the time; the page shows `Hub clock not set yet, schedule paused` until then.

## Troubleshooting

| Message or symptom                                  | What to do                                                                                                                        |
| --------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| `corrupted USB data, nothing saved. Try again`      | The USB link lost a byte. This is rare (60 test captures in a row were clean). Just record again.                                 |
| `no button press with 3 clean frames in a row`      | The radio didn't hear the remote clearly. Hold it closer, press once, and wait for the shutter to react before the 8 seconds end. |
| `this is the STOP button, not DOWN`                 | The wrong button was pressed. Record that button again. Nothing was overwritten.                                                  |
| `no waveform named "bedroom up" in this firmware`   | Run `make upload` after recording. `bin/shutterctl list` shows what's on the ESP32.                                               |
| `replay` prints `DONE` but the shutter doesn't move | `DONE` only means the radio sent it. Move the ESP32 closer to the shutter or improve its antenna, then try again.                 |
| `/dev/ttyUSB0: permission denied`, or `make upload` says `Permission denied: '/dev/ttyUSB0'` | Run `sudo usermod -aG dialout $USER`, then log out and back in. Already in `dialout` (check with `id`)? Just log out and back in. |
| `/dev/ttyUSB0: no such file or directory`           | The ESP32 is unplugged or has another name. Check `ls /dev/ttyUSB*` and pass it with `bin/shutterctl --port /dev/ttyUSB1 status`. |
| `bin/shutterctl wifi` says `could not join`         | Check the password and that the network is 2.4 GHz. Nothing was saved.                                                            |
| http://hub.local doesn't open                       | Phone on the same Wi-Fi? `bin/shutterctl status` shows the IP address; open that instead.                                         |
| The page takes seconds to load, or the Home Screen app hangs | The hub's Wi-Fi link is losing packets. Keep it away from computers (USB 3 ports disturb 2.4 GHz), power it from a phone charger, and move it closer to the router. |
| The page shows no time / the schedule doesn't run   | The ESP32 hasn't got the time from the internet yet. Check its Wi-Fi with `bin/shutterctl status`.                                |
| `make upload` fails to connect                      | Close anything else using the port, and hold the ESP32's BOOT button while it says `Connecting...`.                               |

### Redoing one button by hand

`record-room.sh` runs these two commands for each button. Use them to redo a single button without recording the whole room again:

```sh
bin/shutterctl capture --seconds 8 recordings/bedroom/stop.csv
bin/shutterctl waveform bedroom stop
make upload
```

`waveform` reads `recordings/ROOM/BUTTON.csv`, writes `firmware/waveforms/ROOM_BUTTON.h`, and updates the list in `firmware/waveforms/waveforms.h`. It doesn't need the ESP32. Button names other than `up`, `stop` and `down` work too, for a remote with extra buttons.

## Limits

- **Memory.** Each button takes about 2.6 KB of the ESP32's flash (copied to RAM only while it is sent). About 750 KB of flash is free, so there is room for a few hundred buttons.
- The transmit power is +10 dBm (`firmware/radio.cpp`), the radio's maximum and the legal limit for this band in Europe. Through a room or two this should reach the shutter; if it doesn't, try a better antenna before anything else.

## Other remotes

Only V2 Proteo and V2 DUO remotes are supported. To add another remote, fork the project and change these:

- **Frequency.** The radio is fixed at 434.15 MHz (`kFrequencyHz` in `firmware/radio.cpp`). Many remotes use 433.92 MHz. Remotes on 868 MHz also need an 868 MHz CC1101 module and antenna.
- **Frame format.** `shutterctl/proteo.go` decodes the V2 frames (72 bits for Proteo, 64 for DUO) to find a clean button press in a capture. Another remote needs its own decoder there, or `waveform` reports `no button press with 3 clean frames in a row`.
- **Rolling codes.** V2 motors accept the same recording every time. Remotes with rolling codes, such as Somfy RTS, send a new code on every press and their motors ignore a replayed one, so they can't be supported this way.

Start with `bin/shutterctl capture` to see what your remote sends.

## Commands

`--port DEVICE` goes before the command and defaults to `/dev/ttyUSB0`.

| Command                                     | What it does                                                                            |
| ------------------------------------------- | --------------------------------------------------------------------------------------- |
| `bin/shutterctl status`                     | Checks the firmware is running and the radio is ready                                   |
| `bin/shutterctl capture [--seconds N] FILE` | Records whatever the radio hears to a CSV. It saves only if the capture arrived intact. |
| `bin/shutterctl waveform ROOM BUTTON`       | Turns `recordings/ROOM/BUTTON.csv` into a firmware waveform                             |
| `bin/shutterctl list`                       | Lists the waveforms in the flashed firmware                                             |
| `bin/shutterctl replay ROOM BUTTON`         | Transmits one waveform once                                                             |
| `bin/shutterctl wifi NAME`                  | Joins and saves a Wi-Fi network (asks for the password)                                 |

## Setup on a new computer

You need Go, `curl`, and the ESP32 on USB. Then:

```sh
make setup     # downloads arduino-cli 1.6.0 into tools/ and installs ESP32 core 4.0.0
make tool      # builds bin/shutterctl
make upload    # builds and flashes the firmware
```

## Project layout

| Path                  | What it is                                                                                                                                                                                                                                                                         |
| --------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `record-room.sh`      | Records a room's three buttons and builds their waveforms                                                                                                                                                                                                                          |
| `recordings/ROOM/`    | Raw captures as CSV, one per button.                                                                                                                                                                                               |
| `firmware/`           | Arduino sketch for the ESP32. `firmware.ino` handles the USB commands, `radio.cpp` drives the CC1101, `capture.cpp`/`replay.cpp` record and send, `network.cpp` joins Wi-Fi, `web.cpp` and `web_page.h` serve the phone page, `schedule.cpp` and `wallclock.cpp` run the schedule. |
| `firmware/waveforms/` | One file per recorded button, plus the generated list `waveforms.h`. `office_up.h` was cut by hand; the rest come from `shutterctl waveform`.                                                                                                                                      |
| `shutterctl/`         | The Go USB tool, one file per command. `proteo.go` describes the radio protocol.                                                                                                                                                                                                   |
| `deps/radiolib/`      | The copy of RadioLib the firmware is built with                                                                                                                                                                                                                                    |
| `tools/`, `bin/`      | Downloaded and built tools (not in git)                                                                                                                                                                                                                                            |
| `docs/wiring.png`     | Wiring picture                                                                                                                                                                                                                                                                     |
| `docs/phone-page.png` | Screenshot of the phone page |
| `docs/remotes.png`    | The supported remotes, V2 DUO and V2 Proteo |

## Hardware

| Part | What to look for | Notes |
| ---- | ---------------- | ----- |
| ESP32 board | ESP32-WROOM-32D development board, 30 pins, CH340 USB chip, USB-C | Other ESP32 boards work if they expose the same GPIOs. The CH340 driver is built into Linux. |
| CC1101 radio | CC1101 module for **433 MHz**, with an SMA antenna | Powered at 3.3 V over SPI. Pick the 433 MHz version, not 868 or 915 MHz. |
| Jumper wires | 8 female-to-female Dupont wires, about 20 cm | Both boards have header pins, so no soldering is needed. |
| USB cable | USB-C data cable | Some cables only charge; those won't show up as `/dev/ttyUSB0`. |

The parts used for this project were an Ulegqin ESP32-WROOM-32D 30-pin CH340 USB-C board, a Binghe CC1101 433 MHz module with SMA antenna, and an MMOBIEL Dupont wire kit.

## Wiring

Unplug the USB cable while wiring. The wiring picture at the top shows the CC1101 from its pin side and the ESP32 with its USB port on the left. All eight pins of the CC1101 are used.

| CC1101 | ESP32             |
| ------ | ----------------- |
| VCC    | 3V3               |
| GND    | GND               |
| CSN    | GPIO5             |
| SCK    | GPIO18            |
| MISO   | GPIO19            |
| MOSI   | GPIO23            |
| GDO0   | GPIO27 (transmit) |
| GDO2   | GPIO26 (receive)  |

## License

MIT, see [LICENSE](LICENSE). RadioLib in `deps/radiolib/` keeps its own license.
