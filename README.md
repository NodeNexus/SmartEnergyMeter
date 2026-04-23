# Smart energy meter

Measures what an appliance really uses: volts, amps, watts, power factor and kilowatt-hours.

**[Try it in your browser](https://nodenexus.github.io/SmartEnergyMeter/)**

[![Smart energy meter, shown in its browser demo](https://nodenexus.github.io/SmartEnergyMeter/preview.png)](https://nodenexus.github.io/SmartEnergyMeter/)

> [!WARNING]
> Mains voltage can kill. Use the isolated voltage module, an enclosure and a fuse, and never bring mains to the ESP32 through resistors.

## What it does

- Samples voltage and current together for whole mains cycles, so watts are real power, not volts times amps.
- Works out the power factor, which shows how a motor differs from a heater.
- Adds up the energy used and stores the total every ten minutes.
- Works at 50 Hz and 60 Hz.

## Parts

- ESP32 dev board
- ZMPT101B isolated AC voltage module
- ACS712 current sensor (30 A version by default)
- Two 10 kΩ and two 20 kΩ resistors
- Enclosure and fuse

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| ACS712 | OUT | GPIO34 | through a 10 kΩ / 20 kΩ divider |
| ZMPT101B | OUT | GPIO35 | through a 10 kΩ / 20 kΩ divider |

Both sensors to 5 V, all grounds together.

## Build it

1. Open `SmartEnergyMeter.ino` in the Arduino IDE and change `AP_PASSWORD` near the top (8 characters or more).
2. Choose the board **ESP32 Dev Module** and upload.
3. Join the Wi-Fi network `EnergyMeter-ESP32` with your phone and open <http://192.168.4.1>.
4. Compare the page with a meter you trust and adjust `MAINS_VOLTS_PER_MV` and `SENSOR_MV_PER_AMP` until they agree.

Libraries, from the Arduino Library Manager: ESP Async WebServer 3.12.1, Async TCP 3.6.1, ArduinoJson 7.4.3.

## Settings

At the top of `SmartEnergyMeter.ino`:

| Setting | Default | What it does |
|---|---|---|
| `SENSOR_MV_PER_AMP` | 66 | 185 for the 5 A sensor, 100 for 20 A, 66 for 30 A. |
| `MAINS_VOLTS_PER_MV` | 0.45 | Voltage scale. Set it with the module's trimmer in its final position. |
| `NOISE_AMPS` | 0.15 | Smaller currents count as zero. The sensor reads this much with nothing connected. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- Readings are only as good as the calibration. Do not use them for billing.
- Up to ten minutes of energy can be lost in a power cut, which spares the flash memory.

## Licence

[MIT](LICENSE)
