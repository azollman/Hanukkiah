# Hanukkiah

Build a 3D-printable Hanukkiah with eight LED candles and a shamash. The printable model has a modular body that can be adjusted for height and taken apart for storage. The [Bambu Studio project](Hanukkiah.3mf) includes the base, vertical sections, arms, and candle stems.

An ESP8266 D1 mini controls the LEDs from a browser on your local Wi-Fi network. It can follow the Hanukkah lighting schedule for a U.S. ZIP code or let you switch each LED on and off by hand.

![Render of the assembled Hanukkiah](Hanukkiah.png)

## Printing

Open [Hanukkiah.3mf](Hanukkiah.3mf) as a project in Bambu Studio. The project is arranged for printing across four plates: **base**, **verticals**, **arms**, and **candle stems**. It was saved for a Bambu Lab H2D with 0.4 mm nozzles, PLA, and a 0.2 mm layer height. If you use a different printer or filament, select the matching profiles and review the plate previews before printing.

Print all four plates. The candle-stem plate contains eight identical stems, one for each arm. Keep track of which face of each main vertical section was against the print bed so you can align those faces during assembly.

To change the height, modify, add, or remove lower vertical sections. Keep the top vertical section as designed so the arms fit. Check that the assembled Hanukkiah is stable on its base and that all LED leads reach the board with enough slack to take the sections apart for storage.

## Assembly

Use 30 AWG insulated wire and super glue. Assemble the arms before joining the vertical body sections so you can thread the LED leads down into the base.

1. Feed the LED wires through each arm and up through its candle stem. Leave enough wire to reach the ESP board in the base, plus slack so the body sections can be pulled apart for storage without tugging on the wires or solder joints.
2. Super glue each candle stem to its arm. Keep glue out of the wire passage.
3. Solder the wires to the LED, checking polarity against the [wiring instructions](#wiring). Then super glue the LED into position on top of the stem.
4. Thread the shamash wires through its unique stem, leaving a long tail to reach the base. Super glue the shamash stem to the top of the upper vertical section. Solder or otherwise connect the wires to the shamash LED, checking polarity, then super glue the LED onto the stem.
5. Dry-fit the main vertical sections with their print-bed faces pointing in the same direction. As you assemble the body, thread the arm and shamash wire tails down through the vertical sections and into the base. Keep wires clear of the joints so they don’t get pinched. Leave the body sections unglued so they can be taken apart for storage.
6. With power disconnected, solder or otherwise connect the leads to the ESP board in the base using the pin mapping below. Test each candle and the shamash in Manual mode before closing the base.

## Wiring

The sketch uses active-low outputs. For a bare LED on the 3.3 V rail, put a current-limiting resistor in series with the LED, with the anode toward 3.3 V and the cathode toward the output pin. Use a 3.3 V-compatible driver for a 5 V load.

| LED | D1 mini pin |
| --- | --- |
| Shamash | D0 |
| Candle 1 | D1 |
| Candle 2 | D2 |
| Candle 3 | D3 |
| Candle 4 | D4 |
| Candle 5 | D5 |
| Candle 6 | D6 |
| Candle 7 | D7 |
| Candle 8 | TX (GPIO1) |

Leave D8 (GPIO15) clear so it stays low at reset. D3 and D4 need to stay high at normal boot. Candle 8 may flicker while the ESP8266 sends its startup log on TX. If the LED wiring interferes with flashing, disconnect it with power off and upload over USB.

## Build and upload

1. Install the [ESP8266 Arduino core](https://arduino-esp8266.readthedocs.io/en/stable/installing.html) and [ArduinoJson 7](https://arduinojson.org/v7/). The firmware was built with ESP8266 core 3.1.2 and ArduinoJson 7.4.2.
2. Copy `wifi_secrets.example.h` to `wifi_secrets.h` beside `Hanukkiah.ino`. Fill in your 2.4 GHz Wi-Fi network name and password. Keep that header and the compiled firmware private. The firmware contains the credentials used to connect.
3. Open `Hanukkiah.ino` in the Arduino IDE, select **LOLIN(WEMOS) D1 R2 & mini**, select the board's serial port, and upload.

With Arduino CLI, run these commands from the sketch directory after installing the core and library. Replace `COM6` with your board's port.

```sh
arduino-cli compile --fqbn esp8266:esp8266:d1_mini --output-dir build .
arduino-cli upload --fqbn esp8266:esp8266:d1_mini --input-dir build --port COM6 .
```

## Dashboard

Open [hanukkiah.local](http://hanukkiah.local/) from a device on the same network. If the hostname does not resolve, use the IP address shown for `hanukkiah` in your router's client list. The dashboard uses HTTP and has no login, so keep it on a trusted LAN.

- **Auto mode** follows the eight-night schedule for your saved five-digit U.S. ZIP code. At each lighting time, the board turns on the shamash and candles 1 through that night's number. It turns them off at the following sunrise.
- **Manual mode** lets each candle and the shamash stay on or off independently until you switch it again or return to Auto mode.
- **Settings** saves PWM, ZIP, and startup mode to flash. PWM defaults to `80`. The active-low scale runs from `0` (full on) to `100` (off). A blank ZIP pauses automatic lighting.

To choose how the board boots, open **Settings**, set **Startup mode** to **Auto** or **Manual**, and select **Save settings**. Auto is the default. Manual starts with all LEDs off. The saved choice takes effect on the next boot.

Auto mode syncs the clock via NTP and retrieves [candle-lighting times](https://www.hebcal.com/home/195/jewish-calendar-rest-api) and [sunrise times](https://www.hebcal.com/home/1663/zmanim-halachic-times-api) from Hebcal over HTTPS. It keeps the loaded schedule in memory while powered. After a restart, it needs Internet access to sync the clock and fetch the schedule again.

## Credits

I modeled the Hanukkiah by hand in Fusion 360 and designed the hardware. Codex wrote the firmware and web dashboard [and most of the README].
