# I2C_Tester

<a href="https://powershell.one/I2C_Tester/"><img src="images/install-firmware.png" alt="Install Firmware" width="300"></a>

Ever wondered whether an I2C device was defective, or which I2C address it uses? Ever been concerned whether a cheap board you ordered has a genuine chip? Ever came across a pile of modules where you don't really remember what they do?

Here is a little tool that can help:

* identifies the active I2C address
* identifies the type of device/chip it uses

## Overview

I am sharing here my own tools that I use daily and that help me. This is not a commercial product, so there always is room for improvement. That said, I made it as simple as possible for you to build this tester.

It uses a cheap ESP32-C3 with a built-in 0.42" OLED display. There is no particular reason for this specific board, I just had one to spare, it is small, and the screen is sufficient for what we need here. You can of course use any other board as well, but then you need to adjust the source code yourself and compile and upload it with your own tool chain.

If you get your hands on such a board, simply connect it via USB-C to your Chrome browser, then click "Install Firmware".

<a href="https://powershell.one/I2C_Tester/"><img src="images/install-firmware.png" alt="Install Firmware" width="300"></a>

The firmware is automatically uploaded to your board - no tools, no compilation, no headaches required.

The installer uses the firmware published from the default branch by the **Publish firmware installer** workflow. Source changes trigger it automatically. It can also be run manually from **Actions**.

**IMPORTANT:**  Currently, the tester identifies the boards I deal with. For any other board, you just get its I2C address which is already a good value. I'll expand the device list as I come across new devices, but like said, this is just *my little tool* so I cannot invest huge resourcs in adding devices I don't own. That said, if you want me to support more devices, simply open an **Issue** and provide me with the information: I2C address (the tester tells you) and suggested actions to further identify (if any).

## Prerequisites

- ESP32-C3 SuperMini with a 72×40 SSD1306 OLED and a USB data cable.
- An isolated, 3.3 V-compatible I²C breakout. For the Adafruit INA228, connect logic VIN to 3V3, GND to GND, SDA to GPIO8, and SCL to GPIO9. Leave VIN+, VIN−, and VBUS disconnected.

The built-in OLED uses SDA GPIO5, SCL GPIO6, and address `0x3C`. The sketch drives GPIO10 high to match the original scanner's board configuration. GPIO9 is both the external bus clock and BOOT, so testing starts after the button is released. [Adafruit pinout](https://learn.adafruit.com/adafruit-ina228-i2c-power-monitor/pinouts) · [ESP32-C3 boot mode](https://docs.espressif.com/projects/esptool/en/latest/esp32c3/advanced-topics/boot-mode-selection.html)

## Build from source

You do not need to build the sources yourself. Simply use the web based installer:

<a href="https://powershell.one/I2C_Tester/"><img src="images/install-firmware.png" alt="Install Firmware" width="300"></a>

If you do want to build yourself, i.e. to adjust to other boards or add more devices:

### PlatformIO

Open the repository folder in VS Code with the PlatformIO IDE extension installed. Connect your board over USB and choose **Upload** in the PlatformIO toolbar to compile and upload the firmware. [PlatformIO IDE for VS Code](https://docs.piolabs.com/guides/ide/vscode)

The repository includes this [platformio.ini](platformio.ini). The GitHub Pages installer uses the same configuration.

```text
[platformio]
default_envs = c3
; Share the sketch directory with Arduino IDE.
src_dir = INA228Check

[env:c3]
platform = espressif32@6.12.0
; Use the 4 MB ESP32-C3 profile. The sketch sets the SuperMini OLED and I2C pins.
board = esp32-c3-devkitm-1
framework = arduino
board_build.flash_mode = dio
upload_speed = 115200
monitor_speed = 115200
lib_deps = olikraus/U8g2@2.36.12
; Route Arduino Serial through the ESP32-C3's native USB Serial/JTAG port.
build_flags =
    -D ARDUINO_USB_MODE=1
    -D ARDUINO_USB_CDC_ON_BOOT=1
```

Alternatively, run these PlatformIO commands from a terminal in the repository folder.

```sh
pio run -t upload
pio run
pio device monitor
```

### Arduino IDE

1. Install Espressif's **esp32** package in Boards Manager and **U8g2** in Library Manager. The firmware was bench-tested with Arduino-ESP32 2.0.17 and U8g2 2.36.12.
2. Open [INA228Check/INA228Check.ino](INA228Check/INA228Check.ino) in Arduino IDE.
3. Select **ESP32C3 Dev Module** and the board's USB port. Set **USB CDC On Boot** to **Enabled**, **Flash Mode** to **DIO**, and **Flash Size** to **4MB**.
4. Upload the sketch. Open Serial Monitor at 115200 baud for detailed results.

If either IDE cannot connect to the board, hold **BOOT**, press and release **RST**, then release **BOOT** and select the USB port again. [Espressif USB setup](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html)

## Use

The tool scans the external bus at startup and when you press and release **BOOT**. It shows each detected address for two seconds in large Logisoso text, then shows the detected device name (or **UNKNOWN**) with a short purpose on the next line, such as **POWER** for INA228 or **ADC** for ADS1115. It shows **N/A** first if no address responds. The result stays on screen until the next test. [Espressif USB setup](https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/cdc_dfu_flash.html)

The firmware matches documented ID registers for the devices marked implemented in [IDENTIFICATION.MD](IDENTIFICATION.MD). A shared ID can produce a family label such as **ADXL-E5**, **BME68x**, or **LPS25Hx**. The first matching device is shown.

The [catalog review batches](IDENTIFICATION.MD#catalog-review-batches) list additional probes checked against manufacturer datasheets, including the addresses and register values used by the firmware.

The INA228 detector checks the chip IDs, exercises the accumulator clear command, and runs single-shot conversions with different timing, averaging and delay settings. It also checks voltage register format and looks for accumulator activity without an external load. Test one module at a time. The OLED shows **GENUINE** below **INA228** and **POWER** when the verification criteria are met. It replaces **POWER** with **FAKE** when it observes a documented behavior mismatch with communication and restoration verified. USB serial reports the measured timing, individual outcomes and whether configuration restoration was verified. Quiet inputs can make voltage and accumulator observations inconclusive.

Use an isolated bench breakout. The probe deliberately erases stored charge and energy counts, can clear latched alerts and overflow flags, and interrupts conversions while checking and restoring settings. Successful verification supports functional compatibility. Breakout provenance requires separate evidence. See [the detailed INA228 checks and bench procedure](IDENTIFICATION.MD#ina228-behavior-checks).

If no fingerprint matches and a device still responds, the OLED previews the first three alphabetical candidates for the first responding address, each with a trailing **?**, then holds the total count with a **?**. The address appears below each preview and the count. USB serial at 115200 baud lists every candidate for each responding address. These are address-only possibilities. The list is alphabetical and makes no ranking by likelihood.

For a bench ADS1115 with default settings, the tester samples the analog inputs and checks the low four result bits. An unresolved shared ADS signature is shown as **ADS1x15?**. The address by itself is only a candidate, as several models can respond at `0x48`.

See [IDENTIFICATION.MD](IDENTIFICATION.MD) for the INA228 sequence and documented probes for future detectors.
