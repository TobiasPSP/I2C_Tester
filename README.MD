# I2C_Tester

<a href="https://tobiaspsp.github.io/I2C_Tester/"><img src="images/install-firmware.png" alt="Install Firmware" width="300"></a>

Open the installer in desktop Chrome or Edge and connect the tester with a USB data cable. The installer uses the firmware published from the default branch by the **Publish firmware installer** workflow. Source changes trigger it automatically. It can also be run manually from **Actions**.


A handheld I²C scanner and chip identifier for the ESP32-C3 SuperMini with a 0.42-inch OLED.

## Prerequisites

- ESP32-C3 SuperMini with a 72×40 SSD1306 OLED and a USB data cable.
- An isolated, 3.3 V-compatible I²C breakout. For the Adafruit INA228, connect logic VIN to 3V3, GND to GND, SDA to GPIO8, and SCL to GPIO9. Leave VIN+, VIN−, and VBUS disconnected.
- Arduino IDE, Espressif's **esp32** board support, and **U8g2**. The build was bench-tested with Arduino-ESP32 2.0.17 and U8g2 2.36.12.

The built-in OLED uses SDA GPIO5, SCL GPIO6, and address `0x3C`. The sketch drives GPIO10 high to match the original scanner's board configuration. GPIO9 is both the external bus clock and BOOT, so testing starts after the button is released. [Adafruit pinout](https://learn.adafruit.com/adafruit-ina228-i2c-power-monitor/pinouts) · [ESP32-C3 boot mode](https://docs.espressif.com/projects/esptool/en/latest/esp32c3/advanced-topics/boot-mode-selection.html)

## Build and use

1. Open [INA228Check/INA228Check.ino](INA228Check/INA228Check.ino) in Arduino IDE.
2. Select **ESP32C3 Dev Module** and the board's port. Enable **USB CDC On Boot** when using native USB.
3. Upload the sketch. Open Serial Monitor at 115200 baud for detailed results.

The tool scans the external bus at startup and when you press and release **BOOT**. It shows each detected address for two seconds in large Logisoso text, then shows the detected device name (or **UNKNOWN**) with a short purpose on the next line, such as **POWER** for INA228 or **ADC** for ADS1115. It shows **N/A** first if no address responds. The result stays on screen until the next test. [Espressif USB setup](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html)

The firmware matches documented ID registers for the devices marked implemented in [IDENTIFICATION.MD](IDENTIFICATION.MD). A shared ID can produce a family label such as **ADXL34x**, **BME68x**, or **LPS25Hx**. The first matching device is shown.

The INA228 detector checks the chip IDs, exercises the accumulator clear command, and runs a single-shot temperature conversion. Use it on an isolated bench breakout. It deliberately erases stored charge and energy counts and can clear latched alerts. An INA228 result verifies the tested behavior. Breakout provenance requires separate evidence.

For a bench ADS1115 with default settings, the tester samples the analog inputs and checks the low four result bits. An unresolved shared ADS signature is shown as **ADS1x15?**. The address by itself is only a candidate, as several models can respond at `0x48`.

See [IDENTIFICATION.MD](IDENTIFICATION.MD) for the INA228 sequence and documented probes for future detectors.
