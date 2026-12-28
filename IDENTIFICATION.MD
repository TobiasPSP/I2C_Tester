# I²C device identification

Addresses are 7-bit. An acknowledgement establishes that an address is occupied. Identify the chip by comparing its documented response. For register reads, select the register pointer and read the indicated number of bytes using the datasheet's transaction. The ID words are most-significant byte first unless the row specifies a different order. INA228, INA226 and ADS1115 have been checked on hardware. Other implemented signatures still need device-by-device bench verification.

**Reference** entries have a datasheet-backed sequence. **Upstream probe** entries summarize BitBang_I2C’s code, including state-dependent heuristics. **Upstream driver** entries describe what SparkFun calls at the wrapper level. A successful driver initialization can change settings and may provide less evidence than a chip ID. The addresses in these upstream entries are the projects’ probe scope, supplemented where labeled by the [Adafruit address catalog](https://github.com/adafruit/I2C_Addresses). An unfiltered address means the upstream branch applies to any responding address and the chip’s actual address remains to be confirmed. Neither upstream status indicates implementation or bench testing in this firmware.

| Device | I²C address or upstream probe scope | Verification sequence or upstream behavior | Firmware status |
|---|---|---|---|
| 24AAXXXE64 EEPROM family | `0x50–0x57` | Read three bytes starting at 0xF8 and compare with the OUI prefixes recognized by the upstream detector. OUI match is family-level evidence. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| ADS122C04 | `0x45`, `0x44`, `0x41`, `0x40` | Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_ADS122C04.h) | Upstream driver |
| ADS1115 | `0x48–0x4B` | Read two bytes from `0x02` and `0x03`. Require default thresholds `0x8000` and `0x7FFF`. With idle reset config `0x8583`, sample up to four times per analog input and restore and verify the config. A nonzero low nibble supports ADS1115-style 16-bit conversion. An all-zero low nibble is inconclusive, shown as `ADS1x15?`. Floating inputs are allowed but may produce stable or zero codes. [TI ADS1115 datasheet](https://www.ti.com/lit/ds/symlink/ads1115.pdf) · [TI ADS1015 datasheet](https://www.ti.com/lit/ds/symlink/ads1015.pdf) | Implemented and bench-tested |
| AHT20 | `0x38` | Upstream reads one byte with 0x71 and compares the low seven bits with 0x18 or 0x1C. Status heuristic. SparkFun delegates to its AHT20 driver. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_AHT20.h) · [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| Analog Devices ADXL312 / ADXL343 / ADXL345 / ADXL375 | `0x53` or `0x1D` | Read one byte from `0x00` and expect `0xE5`. These parts share the address options and ID, so the tester shows `ADXL-E5`. [ADXL312](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl312.pdf) · [ADXL343](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl343.pdf) · [ADXL345](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl345.pdf) · [ADXL375](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl375.pdf) | Implemented |
| AXP192 | `0x34`, `0x35` | Read one byte from 0x03 and compare with 0x03. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| AXP202 | `0x34`, `0x35` | Read one byte from 0x03 and compare with 0x41. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| BM8563 | `0x51` | Check status registers 0x00 and 0x01 and seconds register 0x02. Upstream masks with 0xDF, 0xE0 and 0x80 respectively and expects all three results to be zero. Status heuristic. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| BME680 | `0x76`, `0x77` | Read one byte from `0xD0` and expect `0x61`. Bosch uses the same ID across the BME68x family, so the tester shows `BME68x`. [Bosch sensor API definitions](https://github.com/BoschSensortec/BME68x_SensorAPI/blob/master/bme68x_defs.h) | Implemented |
| Bosch BMP085 / BMP180 | `0x77` | Read one byte from `0xD0` with a repeated START and require `0x55`. The tester displays `BMP ID55` because both parts share this signature. [BMP180 datasheet](https://www.mouser.com/datasheet/2/783/BST-BMP180-DS000-1509579.pdf) · [BMP085 datasheet](https://cdn.sparkfun.com/assets/6/f/3/9/4/BST-BMP085-DS000-05.pdf) · [Bosch Sensortec Linux driver](https://android.googlesource.com/kernel/common/%2B/refs/tags/ASB-2020-06-05_3.18/drivers/misc/bmp085.c) · [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Implemented, bench validation pending |
| BMP384 / BMP388 | `0x76`, `0x77` | Read one byte from `0x00` and expect `0x50`. The two parts share this signature and display as **BMP38x**. [BMP384](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp384-ds003.pdf) · [BMP388](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp388-ds001.pdf) | Implemented |
| BMP390 | `0x76`, `0x77` | Read one byte from `0x00` and expect `0x60`. [BMP390 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp390-ds002.pdf) | Implemented, bench validation pending |
| BNO055 | `0x28`, `0x29` | Read `0x07` and require page zero, then read one byte from `0x00` and expect `0xA0`. The tester leaves the register page as found. [Bosch datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bno055-ds000.pdf) | Implemented |
| Bosch BME280 | `0x76` or `0x77` | Read one byte from `0xD0` after power-on reset. Expect `0x60`. [Bosch datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) | Implemented |
| Bosch BMP280 | `0x76` or `0x77` | Read one byte from `0xD0` after power-on reset. Expect `0x58` for a production part. Bosch lists `0x56` and `0x57` for samples. [Bosch BMP280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf) · [Bosch comparison, Table 17](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf#page=26) | Implemented |
| CCS811 | `0x5A`, `0x5B` | With nWAKE asserted by the breakout, read `0x20` and expect `0x81`, then read `0x21` and require bits 7:4 to equal `1`. [ams datasheet](https://cdn.sparkfun.com/assets/learn_tutorials/1/4/3/CCS811_Datasheet-DS000459.pdf) | Implemented |
| DS1307 | `0x68` | Read one byte from 0x07 and compare with 0x03. Upstream uses a control-register value, which can change. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| DS3231 | `0x68` | Read one byte from 0x0E and compare with 0x1C. Upstream uses a control-register value, which can change. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| FT6236G | `0x38` | Read one byte from 0xA0 and compare with 0x00 after the upstream AHT20 check. Low-specificity signature. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| FT6336G | `0x38` | Read one byte from 0xA0 and compare with 0x01 after the upstream AHT20 check. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| FT6336U | `0x38` | Read one byte from 0xA0 and compare with 0x02 after the upstream AHT20 check. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| FT6436 | `0x38` | Read one byte from 0xA0 and compare with 0x03 after the upstream AHT20 check. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| HDC1050 / HDC1080 | `0x40` | Read two bytes from `0xFE` and expect `0x5449`, then read two from `0xFF` and expect `0x1050`. The two parts share this signature and display as **HDC10x0**. [HDC1050](https://www.ti.com/lit/ds/symlink/hdc1050.pdf) · [HDC1080](https://www.ti.com/lit/ds/symlink/hdc1080.pdf) | Implemented |
| HTS221 | `0x5F` | Read one byte from `0x0F` and expect `0xBC`. [ST datasheet](https://www.st.com/resource/en/datasheet/hts221.pdf) | Implemented |
| INA219 | `0x40–0x4F` | Read two bytes from 0x00 and compare with 0x399F. Upstream checks the reset configuration. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| LIS3DH / LSM303AGR accelerometer / RT3000 | `0x18`, `0x19` | Read one byte from `0x0F` and expect `0x33`. The LIS3DH uses either address. The LSM303AGR accelerometer and RT3000 share the same ID at `0x19`, which displays `ACC33`. The tester tries repeated START and, on no match at `0x19`, the pointer-STOP transaction shown by Richtek. At `0x18` it displays `ST ACC33`. [LIS3DH](https://www.st.com/resource/en/datasheet/lis3dh.pdf) · [LSM303AGR](https://www.st.com/resource/en/datasheet/lsm303agr.pdf) · [Richtek RT3000](https://www.richtek.com/assets/product_file/RT3000A%3DRT3000B%3DRT3000C/DS3000ABC-00.pdf) | Implemented |
| LIS3DSH | `0x1D`, `0x1E` | Read one byte from `0x0F` and expect `0x3F`. [ST datasheet](https://www.st.com/resource/en/datasheet/lis3dsh.pdf) | Implemented |
| LM8330 | Address not filtered upstream | Read two bytes from 0x80 and compare with 00 84. The second byte is a software-revision signature. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| LPS25H | `0x5C`, `0x5D` | Read one byte from `0x0F` and expect `0xBD`. This is also the LPS25HB signature, so the tester shows `LPS25Hx`. [ST datasheet](https://www.st.com/resource/en/datasheet/lps25h.pdf) | Implemented |
| LPS25HB | `0x5C`, `0x5D` | Read one byte from `0x0F` and expect `0xBD`. This is also the LPS25H signature, so the tester shows `LPS25Hx`. [ST datasheet](https://www.st.com/resource/en/datasheet/lps25hb.pdf) [Adafruit STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/lps2x.py) checks the same register. | Implemented |
| LSM6DS3 | Address not filtered upstream | Read one byte from 0x0F and compare with 0x69. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| LSM9DS1 | Address not filtered upstream |Read one byte from 0x0F and compare with 0x68. This is the accelerometer/gyroscope signature. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) Technoblogy checks both dies: 0x0F = 0x3D at 0x1C/0x1E and 0x0F = 0x68 at 0x6A/0x6B; see twin-device check below. | Upstream probe |
| LTR390 | `0x53` | Read one byte from `0x06` with repeated START and require `0xB2`. [Lite-On LTR-390UV-01](https://optoelectronics.liteon.com/upload/download/DS86-2015-0004/LTR-390UV-01_Final_%20DS_V1.4.PDF) · [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Implemented, bench validation pending |
| MAG3110 | `0x0E` (Adafruit) | Read one byte from 0x07 and compare with 0xC4. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| MAX17048 | `0x36` |Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_MAX17048.h) STEMMA Detect MAX1704x family check: read two bytes from 0x08; word masked with 0xFFF0 must equal 0x0010. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/max1704x.py) | Upstream driver |
| MAX44009 | `0x4A`, `0x4B` | Read registers 0x00–0x07 individually. At 0x02 expect 0x02 or 0x03, at 0x06 expect 0x00, and at 0x07 expect 0xFF. Reset-state heuristic. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| MCP9600 | `0x60`, `0x61`, `0x62`, `0x63`, `0x64`, `0x65`, `0x66`, `0x67` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_MCP9600.h) Technoblogy checks first byte at 0x20 = 0x40. | Upstream driver |
| Microchip MCP9808 | `0x18–0x1F` for the standard address code | Read two bytes from `0x06` and require `0x0054`. Read two from `0x07` and require the high byte to equal `0x04`. The low byte is revision. [Microchip datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/MCP9808-0.5C-Maximum-Accuracy-Digital-Temperature-Sensor-Data-Sheet-DS20005095B.pdf) | Implemented |
| MPR0025PA MicroPressure | `0x18` | After the driver initializes, read status and check that masking with 0x5A yields 0x40. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_MICROPRESSURE.h) | Upstream driver |
| MPU-60x0 | Address not filtered upstream |Read one byte from 0x75. Upstream compares the result with the responding address with bit 0 cleared. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) STEMMA Detect checks 0x75 = 0x68 at 0x68/0x69. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/mpu6050.py) | Upstream probe |
| MPU-688x family fallback | Address not filtered in fallback | Read 0x75 and look for 0x19. Upstream uses this family label outside its earlier MPU-6886 path. Shared signature. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| MPU-6886 | `0x68`, `0x69` | Read one byte from 0x75 and compare with 0x19. The same value is used by the upstream MPU-688x fallback. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| MPU-9250 | Address not filtered upstream | Read one byte from 0x75 and compare with 0x71. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| MS5637 | `0x76` | Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_MS5637.h) | Upstream driver |
| MS8607 | `0x40` | Call the combined pressure/humidity driver. SparkFun checks this part before MS5637 because they can overlap. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_MS8607.h) | Upstream driver |
| NAU7802 | `0x2A` |Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_NAU7802.h) OpenLog Artemis checks revision code 0x0F after driver initialization; this initializes/calibrates the device, so not suitable as a passive scan. | Upstream driver |
| SCD4x (SparkFun SCD40) | `0x62` |BitBang returns SCD4x based on address alone. SparkFun checks presence and calls its SCD4x driver with automatic measurement start disabled. These upstream paths identify an SCD4x candidate. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SCD40.h) · [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) STEMMA Detect checks data-ready status and a variant word; see CRC procedures below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/scd4x.py) | Upstream probe |
| SCD30 | `0x61` |Call the SCD30 driver with automatic self-calibration enabled and measurement start disabled. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SCD30.h) STEMMA Detect checks firmware version and CRC (see CRC procedures below). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/scd30.py) | Upstream driver |
| Sensirion SDP3x (including SDP31) | `0x21`, `0x22`, `0x23` | SparkFun stops continuous measurement, then calls the driver to detect the part. This can interrupt sampling. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SDP3X.h) | Upstream driver |
| SGP30 | `0x58` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SGP30.h) STEMMA Detect checks feature-set command response (see CRC procedures below). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sgp30.py) | Upstream driver |
| SGP40 | `0x59` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SGP40.h) STEMMA Detect checks serial and feature-set response (see CRC procedures below). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sgp40.py) | Upstream driver |
| SH1106 | `0x3C`, `0x3D` | Read one byte after selecting 0x00. With bit 6 masked out, upstream accepts 0x08. OLED status heuristic. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| SHT3x | `0x44`, `0x45` |Upstream sends status command F3 2D and reads three bytes. It checks bit 4 of the second byte. This reset flag is a heuristic and upstream does not verify the CRC. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) STEMMA Detect also checks serial number and CRC via command 0x3780 (6-byte result, 1 ms delay, nonblank payload). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sht31d.py) | Upstream probe |
| SHTC3 | `0x70` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_SHTC3.h) STEMMA Detect checks masked chip ID and CRC; see CRC procedures below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/shtc3.py) | Upstream driver |
| SparkFun Qwiic Button | `0x6F`, `0x6E`, `0x6D`, `0x6C`, `0x6B`, `0x6A`, `0x69`, `0x68` | Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_QWIICBUTTON.h) | Upstream driver |
| SparkFun Qwiic Mux | `0x70–0x75` (SparkFun scan range) | SparkFun initializes the mux driver, which disables its channels. At 0x70 it first checks whether an SHTC3 is present. This is a state-changing probe. [SparkFun detection code](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/SFE_QUAD_Sensors.cpp) | Upstream driver |
| SSD1306 | `0x3C`, `0x3D` | Read one byte after selecting 0x00. With bit 6 masked out, upstream accepts 0x03 or 0x06. OLED status heuristic. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| ST25DV | `0x57` (upstream probe) | Select the two-byte register address 0x0017 and read one byte. Upstream accepts 0x24–0x26 as a family match. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| STC31 | `0x29`, `0x2A`, `0x2B`, `0x2C` | Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_STC31.h) | Upstream driver |
| TI INA226 | `0x40–0x4F` | Read two bytes from `0xFE` and require `0x5449`. Read two from `0xFF` and compare against TI’s documented `0x2260` or `0x2261`. [TI datasheet, Tables 6-2 and 7-1](https://www.ti.com/lit/ds/symlink/ina226.pdf) | Implemented and bench-tested |
| TI INA228 | `0x40–0x4F` by address straps. Adafruit defaults to `0x40`. | Read two bytes from `0x3E` and require `0x5449`. Read two from `0x3F` and require bits 15:4 to equal `0x228` (`0x2281` for rev. 1). Then run the checks below. [TI datasheet](https://www.ti.com/lit/ds/symlink/ina228.pdf) · [Adafruit pinout](https://learn.adafruit.com/adafruit-ina228-i2c-power-monitor/pinouts) | Implemented and bench-tested |
| TI INA238 | `0x40–0x4F` | Read two bytes from `0x3E` and require `0x5449`. Read two from `0x3F` and require bits 15:4 to equal `0x238` (`0x2381` for rev. 1). [TI datasheet, Tables 6-2, 6-20 and 6-21](https://www.ti.com/lit/ds/symlink/ina238.pdf) | Implemented |
| TMF882x | `0x41` | Read one byte from 0xE3 and compare its low six bits with 0x08. Family signature. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| TMP117 | `0x48–0x4B` | Read two bytes from `0x0F` and require bits 11:0 to equal `0x117`. The top four bits report revision. [TI datasheet](https://www.ti.com/lit/ds/symlink/tmp117.pdf) | Implemented |
| u-blox GNSS | `0x42` | Call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_UBLOX_GNSS.h) | Upstream driver |
| VCNL3040 / VCNL4040 | `0x60` | Read two bytes from `0x0C`. Expect `86 01` in wire order (least-significant byte first). Both devices match and display as **VCNLx040**. [VCNL3040](https://www.vishay.com/docs/84917/vcnl3040.pdf) · [VCNL4040](https://www.vishay.com/docs/84274/vcnl4040.pdf) Technoblogy also checks the first byte against `0x86`. | Implemented |
| VEML6075 | `0x10` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_VEML6075.h) Technoblogy checks first byte 0x0C = 0x26. | Upstream driver |
| VEML7700 | `0x10` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_VEML7700.h) ls_i2c reads two bytes at 0x00 and requires 00 00, a configuration-state heuristic. [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) | Upstream driver |
| VL53L0X | `0x29` default (Adafruit) | Read three bytes from 0xC0 and compare with EE AA 10. [BitBang source](https://github.com/bitbank2/BitBang_I2C/blob/master/src/BitBang_I2C.cpp) | Upstream probe |
| VL53L1X | `0x29` |Check for an acknowledgement, then call the model driver’s initialization routine and use its return status. [SparkFun wrapper](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect/blob/main/src/src/SFE_QUAD_Sensor_VL53L1X.h) STEMMA Detect reads three bytes with the 16-bit register address 0x010F, expecting EA CC 10. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/vl53l1x.py) | Upstream driver |
| ADT7410 | `0x48–0x4B` | Upstream compares one byte read from `0x0B` with `0xCB`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| ADXL343 | `0x1D`, `0x53` | Upstream compares one byte read from `0x00` with `0xE5`. Shared with ADXL345. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| APDS9960 | `0x39` | Read one byte from 0x92; accept 0xAB or 0x9E in ls_i2c. [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) (Technoblogy has apparent name typo APDS-9660.) | Upstream probe |
| AS7341 | `0x39` | Upstream compares one byte read from `0x92` with `0x24`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| BMA180 | `0x77` | Upstream compares one byte read from `0x00` with `0x03`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| BMI270 | `0x68–0x69` | Upstream compares one byte read from `0x00` with `0x24`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| BMP390 | `0x76–0x77` | Upstream compares one byte read from `0x00` with `0x60`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| CAP1188 | `0x28–0x2D` | Upstream compares one byte read from `0xFD` with `0x50`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| DPS310 | `0x76–0x77` | Upstream compares one byte read from `0x0D` with `0x10`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| DRV2605 | `0x5A` | Upstream compares one byte read from `0x00` with `0x60`. Status byte including device-ID bits; other bits may vary. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| DS1841 | `0x28–0x2B` | Upstream compares one byte read from `0x03` with `0x03`. Configuration/state heuristic, not a dedicated ID. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| DS3502 | `0x28–0x2B` | Upstream compares one byte read from `0x00` with `0x40`. Configuration/state heuristic, not a dedicated ID. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| FXOS8700 | `0x1C–0x1F` | Upstream compares one byte read from `0x0D` with `0xC7`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| H3LIS331DL | `0x18–0x19` | Upstream compares one byte read from `0x0F` with `0x32`. Shared with LIS331. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| HDC1008 | `0x40–0x43` | Upstream compares one byte read from `0x02` with `0x10`. Configuration/state heuristic. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| HMC5883L / HMC5843 / HMC5983 | `0x1E` | The upstream HMC5883 probe checks `0x0A → 0x48`. The tester requires all three ID bytes `48 34 33` (ASCII `H43`) at `0x0A–0x0C`. It reads the first two bytes from `0x0A` using pointer increment, then reads `0x0C` separately. Each pointer selection ends with STOP before its read. The shared signature displays as `HMC H43`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) · [Honeywell HMC5883L](https://robu-prod-media.s3.ap-south-1.amazonaws.com/uploads/2016/03/HMC5883L.pdf) · [Honeywell HMC5843](https://datasheet.octopart.com/HMC5843-Honeywell-datasheet-8816462.pdf) · [Honeywell HMC5983](https://evaal.aaloa.org/images/2020/track4/datasheet_hmc5983.pdf) | Implemented, bench validation pending |
| ICM-20649 | `0x68–0x69` | Upstream compares one byte read from `0x00` with `0xE1`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| ICM-20948 | `0x68–0x69` | Upstream compares one byte read from `0x00` with `0xEA`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| INA260 | `0x40–0x4F` | Read two bytes at 0xFE = 54 49; read two bytes at 0xFF, upper 12 bits = 0x227. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/ina260.py) | Upstream probe |
| ISL29125 | `0x44` | Upstream compares one byte read from `0x00` with `0x7D`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| ISM330DHCX | `0x6A–0x6B` | Upstream compares one byte read from `0x0F` with `0x6B`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| L3GD20H | `0x6A–0x6B` | Upstream compares one byte read from `0x0F` with `0xD7`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LIS2MDL | `0x1E` | Upstream compares one byte read from `0x4F` with `0x40`. Shared with the LSM303AGR magnetic die. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LIS331 | `0x18–0x19` | Upstream compares one byte read from `0x0F` with `0x32`. Shared with H3LIS331DL. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LPS22HB | `0x5C–0x5D` | Upstream compares one byte read from `0x0F` with `0xB1`. Shared with LPS33HW and LPS35HW. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LPS33HW | `0x5C–0x5D` | Upstream compares one byte read from `0x0F` with `0xB1`. Shared with LPS22HB and LPS35HW. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LPS35HW | `0x5C–0x5D` | Upstream compares one byte read from `0x0F` with `0xB1`. Shared with LPS22HB and LPS33HW. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LSM303D | `0x1D–0x1E` | Upstream compares one byte read from `0x0F` with `0x49`. Shared with the LSM9DS0 accelerometer/magnetometer die. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LSM6DS3 / LSM6DS33 | `0x6A–0x6B` | Read one byte from `0x0F` with repeated START and require `0x69`. Both models share this signature and display as `ST IMU69`. [ST LSM6DS3](https://kamami.pl/dl/lsm6ds3.pdf) · [ST LSM6DS33](https://www.pololu.com/file/0J1087/LSM6DS33.pdf) · [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Implemented, bench validation pending |
| LSM6DSOX | `0x6A–0x6B` | Upstream compares one byte read from `0x0F` with `0x6C`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MAX30101 | `0x57` | Upstream compares one byte read from `0xFF` with `0x15`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA7455L | `0x1C–0x1D` | Upstream compares one byte read from `0x0F` with `0x3D`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA8451Q | `0x1C–0x1D` | Upstream compares one byte read from `0x0D` with `0x1A`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA8452Q | `0x1C–0x1D` | Upstream compares one byte read from `0x0D` with `0x2A`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA8453Q | `0x1C–0x1D` | Upstream compares one byte read from `0x0D` with `0x3A`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA8652FC | `0x1D` | Upstream compares one byte read from `0x0D` with `0x4A`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MMA8653FC | `0x1D` | Upstream compares one byte read from `0x0D` with `0x5A`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MPL3115A2 | `0x60` | Upstream compares one byte read from `0x0C` with `0xC4`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MPR121 | `0x5A–0x5D` | Upstream compares one byte read from `0x5C` with `0x10`. Configuration/state heuristic. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| MSA301 | `0x26` | Upstream compares one byte read from `0x01` with `0x13`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| STMPE610 | `0x41`, `0x44` | Upstream compares one byte read from `0x00` with `0x08`. Shared with STMPE811. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| STMPE811 | `0x41`, `0x44` | Upstream compares one byte read from `0x00` with `0x08`. Shared with STMPE610. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| Si1145 | `0x60` | Upstream compares one byte read from `0x00` with `0x45`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| Si1146 | `0x60` | Upstream compares one byte read from `0x00` with `0x46`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| Si1147 | `0x60` | Upstream compares one byte read from `0x00` with `0x47`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| TCS34721 | `0x39` | Upstream compares one byte read from `0x92` with `0x44`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| TCS34723 | `0x39` | Upstream compares one byte read from `0x92` with `0x4D`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| TCS34725 | `0x29` | Upstream compares one byte read from `0x92` with `0x44`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| TCS34727 | `0x29` | Upstream compares one byte read from `0x92` with `0x4D`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| TMP006 | `0x40–0x47` | Read two bytes from 0xFF; expect 00 67. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tmp006.py) | Upstream probe |
| TMP007 | `0x40–0x47` | Read two bytes from 0x1F; expect 00 78. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tmp007.py) | Upstream probe |
| TSL2591 | `0x29` | Read one byte using command/register 0xB2; expect 0x50. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tsl2591.py) | Upstream probe |
| VCNL4000 | `0x13` | Upstream compares one byte read from `0x81` with `0x11`. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| VCNL4010 | `0x13` | Upstream compares one byte read from `0x81` with `0x21`. Shared with VCNL4020. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| VCNL4020 | `0x13` | Upstream compares one byte read from `0x81` with `0x21`. Shared with VCNL4010. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| VL6180X | `0x29` | Select 16-bit register address 0x0000 (MSB first), then read one byte; expect 0xB4. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/vl6180x.py) | Upstream probe |
| LSM303AGR | `0x19` and `0x1E` | At 0x19 read register 0x0F and expect 0x33; at 0x1E read 0x4F and expect 0x40. Both dies must match for the combined candidate. See twin-device check below. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LSM303DLHC | `0x19` and `0x1E` | Upstream checks 0x20 = 0x07 at 0x19 and 0x0C = 0x33 at 0x1E. See twin-device check below; state-dependent. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| LSM9DS0 | `0x1D` or `0x1E`; `0x6A` or `0x6B` | Read 0x0F at each die; expect 0x49 at the accelerometer/magnetometer and 0xD4 at the gyroscope. See twin-device check below. [Technoblogy](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) | Upstream probe |
| ADS1015 | `0x48–0x4B` | Configuration-register writable-bit heuristic; see special procedures below. Not unique to this exact ADC. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| TMP102 | `0x48–0x4B` | Driver presence check after TMP117 and ADS1015 probes fail; not a positive ID. See special procedures below. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| KX134 | `0x1E`, `0x1F` | Driver checks part ID during initialization; exact register sequence not extracted. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| MMC5983MA | `0x30` | Driver checks PROD_ID_REG during initialization; exact register sequence not extracted. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| LPS28DFW | `0x5C`, `0x5D` | Read one byte from 0x0F; expect 0xB4. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/lps28.py) | Upstream probe |
| MS5837 | `0x76` | Driver validates internal calibration CRC and accepts getModel() of 0 or 1. See special procedures below. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| SN-GCJA5 | `0x33` | Driver checks connection only; address candidate, not positive ID. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| SparkFun Bio Sensor Hub | `0x55` | Opt-in driver initialization, requiring reset and MFIO connections; not a simple register read. [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino) | Upstream driver |
| INA237 | `0x40–0x4F` | Read 2 bytes at 0x3E = 54 49; read 2 bytes at 0x3F; upper 12 bits = 0x237. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/ina23x.py) | Upstream probe |
| INA3221 | `0x40–0x43` | Read 2 bytes from 0xFF = 32 20, and 2 bytes from 0xFE = 54 49. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/ina3221.py) | Upstream probe |
| STCC4 | `0x64` | Product-ID command; see CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/stcc4.py) | Upstream probe |
| SEN6x | `0x6B, 0x6C` | Read product name and validate CRC and SEN6 prefix; see CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sen6x.py) | Upstream probe |
| SHT4x | `0x44` | Serial-number command and CRC; see CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sht4x.py) | Upstream probe |
| ENS160/ENS161 | `0x52, 0x53` | Read two bytes from 0x00; accept 60 01 (ENS160) or 61 01 (ENS161) in bus order. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/ens160.py) | Upstream probe |
| AS7331 | `0x74` | Read one byte from 0x02; expect 0x21. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as7331.py) | Upstream probe |
| SGP41 | `0x59` | Serial number with valid CRC and nonblank payload; shared evidence with SGP40. See CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/sgp41.py) | Upstream probe |
| BMP5xx (BMP585) | `0x46, 0x47` | Read one byte from 0x01; accept 0x50 (family) or 0x51 (BMP585). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/bmp5xx.py) | Upstream probe |
| AW9523 | `0x58–0x5B` | Read one byte from 0x10; expect 0x23. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/aw9523.py) | Upstream probe |
| AS726x | `0x49` | Read virtual device type and hardware version; expect 0x40 and 0x3E. See special procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as726x.py) | Upstream probe |
| Si7021 | `0x40` | Electronic-ID command; verify CRC and model byte 0x15. See CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/si7021.py) | Upstream probe |
| AS7343 | `0x39` | Banked-register identity; expected chip ID 0x81. See special procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as7343.py) | Upstream probe |
| HTU21D | `0x40` | Electronic-ID command; verify CRC and model byte 0x32. See CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/htu21d.py) | Upstream probe |
| CST8xx | `0x15` | Read 6 bytes from 0xA6; byte 1 IDs B4/B5/B6/B7 identify CST816S/T/D/CST820; byte 5 types 11/13 identify CST826/836. Zero legacy ID plus nonzero model/project bytes is a family heuristic. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/cst8xx.py) | Upstream probe |
| AM2320 | `0x5C` | Wake then read identity response; framing, nonblank bytes and CRC-16. See special procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/am2320.py) | Upstream probe |
| Adafruit seesaw | `0x2E, 0x30, 0x36, 0x37, 0x3A, 0x3B, 0x49, 0x50, 0x5E` | Read status-module hardware ID and version; see special procedure below (board-family match). [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/seesaw.py) | Upstream probe |
| ADXL375 | `0x1D, 0x53` | Read 0x00, one byte, expect E5. Shared with ADXL343/345; possible only. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/adxl37x.py) | Upstream probe |
| MMC56x3 (MMC5603) | `0x30` | Read one byte from 0x39; expect 0x10. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/mmc56x3.py) | Upstream probe |
| LIS3MDL | `0x1C, 0x1E` | Read one byte from 0x0F; expect 0x3D. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/lis3mdl.py) | Upstream probe |
| TSL2561 | `0x29, 0x39, 0x49` | Read one byte using command/register 0x8A; require upper nibble 5; low nibble revision. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tsl2561.py) | Upstream probe |
| AGS02MA | `0x1A` | Firmware-version command, valid CRC and nonblank 4-byte payload; see CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/ags02ma.py) | Upstream probe |
| PA1010D | `0x10` | Read stream data; identify an NMEA sentence by framing and checksum. Not unique to this GNSS model. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/pa1010d.py) | Upstream probe |
| TCS3430 | `0x39` | Read one byte from 0x92; expect 0xDC. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tcs3430.py) | Upstream probe |
| OPT4048 | `0x44` | Read two bytes from 0x11; expect 08 21 in bus order. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/opt4048.py) | Upstream probe |
| MLX90632 | `0x3A` | 16-bit-addressed product ID, product-code and EEPROM-version checks; see source. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/mlx90632.py) | Upstream probe |
| HDC302x | `0x44–0x47` | Manufacturer-ID command and CRC, word 0x3000. See CRC command procedure below. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/hdc302x.py) | Upstream probe |
| QMC5883P | `0x3C` | Read one byte from 0x00; expect 0x80. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/qmc5883p.py) | Upstream probe |
| VCNL4200 | `0x51` | Read two bytes from 0x0E; expect 58 10 in bus order. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/vcnl4200.py) | Upstream probe |
| APDS9999 | `0x39` | Read one byte from 0x06; expect 0xC2. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/apds9999.py) | Upstream probe |
| VCNL4030 | `0x60` | Read two bytes from 0x0E; first byte 0x80; ignore second byte. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/vcnl4030.py) | Upstream probe |
| TC74 | `0x48–0x4F` | Read signed temperature at 0x00; require -40 to 125; read configuration at 0x01; low 6 bits must be zero. Possible only. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tc74.py) | Upstream probe |
| HTU31D | `0x40, 0x41` | Serial-number response must not be all-zero or all-FF. Possible only; see source. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/htu31d.py) | Upstream probe |
| AS5600 | `0x36` | 0x00 burn-count <=3; 0x0B status masked with C7 must be zero; first byte of 2-byte reads at 0x0C and 0x0E has zero high nibble. Possible only. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as5600.py) | Upstream probe |
| MCP3421 | `0x68–0x6F` | Conversion frame structure and repeated configuration byte or sign extension depending on resolution. Possible only; see source. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/mcp3421.py) | Upstream probe |
| TSC2007 | `0x48–0x4B` | X/Y/temperature conversion response structure; active conversion probe, possible only. See source. [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/tsc2007.py) | Upstream probe |
| RV3032 | `0x51` | Read one byte from 0x3D; compare with 0xC0 (reset-state heuristic). [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) | Upstream probe |
| RV3028 | `0x51` (upstream scope; verify actual address separately) | Read one byte from 0x35; compare with 0xC0 (reset-state heuristic). [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) | Upstream probe |
| APDS9930 | `0x39` | Read one byte from 0x92; compare with 0x39. [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) | Upstream probe |
| LTR553 | `0x23` | Read one byte from 0x86; compare with 0x92. [ls_i2c](https://github.com/bitbank2/ls_i2c/blob/main/main.c) | Upstream probe |

## INA228 behavior checks

The INA228 manufacturer and die IDs establish the identification match. The tester is designed for one module at a time and runs these checks automatically when it identifies an INA228. The OLED shows the address during scanning and a short verification result on the final screen. USB serial at 115200 baud reports the detailed behavioral assessment.

| OLED result | Meaning |
|---|---|
| `GENUINE` below `POWER` | All six timing cases matched and the verifier reported no documented mismatch, communication error, or restoration issue. The label represents functional evidence. Optional observations can still be inconclusive. |
| `UNCLEAR` | The timing fingerprint could not be fully verified. |
| `I2C ERR` | Communication failed during verification. |
| `CFG ERR` | The saved configuration could not be verified after restoration. |
| `FAKE` in place of `POWER` | A documented behavior mismatch was observed with communication and restoration verified. This is a functional warning. Manufacturer authenticity remains undetermined. |

| Check | What the tester observes | How to interpret it |
|---|---|---|
| Accumulator activity | With nonzero existing `SHUNT_CAL`, run all channels continuously at 1052 µs per channel with one sample and compare five raw bytes each from `ENERGY` (`0x09`) and `CHARGE` (`0x0A`) about 60 ms apart. Calibration and shunt range are left at their existing values for this check. | A change supports autonomous accumulation. No change is inconclusive. Zero calibration skips activity sampling. No bus voltage or shunt signal is assumed. The values are raw 40-bit payloads, unsigned for energy and two's complement for charge. |
| Accumulator clear | Verify ADC shutdown, read both counters, write `CONFIG.RSTACC`, then read them again. | A nonzero-to-zero transition verifies reset for that counter. An acknowledged write with an already-zero counter establishes zero readback only. A nonzero result after clear with the ADC stopped contradicts the expected behavior. |
| Conversion timing | Trigger temperature at 4120 µs with 4 and 16 averages, then at 2074 µs with 4 averages. Also trigger bus-only at 2074 µs and shunt-only at 4120 µs with 4 averages. Repeat the 4120 µs, 4-average temperature shot with a programmed 32 ms initial delay. Combined bus and shunt shots are exercised during voltage sampling. | Nominal completion is initial delay plus the sum of enabled channel conversion times times the average count. The nominal times for the six fingerprint cases are 16,480, 65,920, 8,296, 8,296, 16,480 and 48,480 µs. A busy-to-ready transition and a sufficiently narrow timing interval support functional behavior. INA238 shares much of this architecture. |
| ADC format | Compare three fresh bus/shunt shots in each range, ±163.84 mV with one sample and ±40.96 mV with four averages. Read three bytes per result and log raw words and decoded counts. The signed field occupies bits 23:4 and the reserved bits 3:0 must be zero. VBUS uses the same alignment and is documented as positive. | Varying low measurement bits (raw bits 7:4) support the wider format. Stable bits are inconclusive. Register format and bit activity alone do not measure ADC resolution or noise-free resolution. |
| Die temperature and diagnostics | Read the signed 16-bit `DIETEMP` at 0.0078125 °C/count and log the change between readings. Poll `CNVRF`, check `MEMSTAT`, and verify that reading clears `CNVRF` when `ALATCH` is already enabled. | The −40 to +125 °C operating range is a broad plausibility check. Without a temperature reference, an out-of-range reading is inconclusive. `MEMSTAT` reporting a checksum error is a documented fault. |
| Configuration and restoration | Save and read back `CONFIG` settings and `ADC_CONFIG`. Verify changes to ADC shutdown, conversion fields, initial delay and shunt range. Restore saved `CONFIG` settings, then the original ADC mode, and verify both. | The test writes only documented settings and commands. It checks documented reserved-zero bits without writing ones into them. It does not issue a full reset or require `RSTACC` to self-clear. |

The timing bracket accounts for I²C trigger and polling uncertainty using the start and end of the trigger transaction, the start of the last busy read, and the end of the ready read. TI specifies ±1% oscillator tolerance over the operating range. The firmware uses a wider screening allowance of 2% plus 1 ms and treats a bracket wider than half the nominal duration, a missed busy observation, an out-of-window result, or a timeout as inconclusive. These are uncalibrated screening settings pending bench data. The polling loop requests a 1 ms pause between reads, and scheduling delays widen the measured bracket.

`PASS` means the named behavior was observed. `FAIL` means a readable response contradicted a documented requirement. `INCONCLUSIVE` means the evidence was insufficient. `SKIPPED` means a prerequisite was missing. `COMM ERROR` identifies an I²C transaction failure separately. The overall result retains the ID match and reports a mismatch, a communication or restoration problem, an inconclusive timing fingerprint, or extended functional evidence. These checks do not establish manufacturer provenance.

INA238 has die ID `0x238`, 16-bit voltage registers, and no ENERGY or CHARGE registers. INA226 uses manufacturer and die IDs at `0xFE` and `0xFF`, 16-bit voltage registers, and no ENERGY or CHARGE registers. Both are identified by their existing probes. The accumulator behavior is stronger evidence against a simple relabel or register stub than timing alone. [TI INA228 datasheet](https://www.ti.com/lit/ds/symlink/ina228.pdf) · [TI INA238 datasheet](https://www.ti.com/lit/ds/symlink/ina238.pdf) · [TI INA226 datasheet](https://www.ti.com/lit/ds/symlink/ina226.pdf)

Use an isolated breakout with only VCC, GND, SDA and SCL. The accumulator test erases stored counts. Accumulator reads clear their overflow flags, diagnostic reads can clear latched alerts and conversion-ready state, and triggering conversions or clearing accumulators can clear the math-overflow flag. Conversion changes interrupt sampling, update result registers and may restart the saved conversion mode when restored. These runtime states cannot be restored by writing back configuration. If restoration is unverified, disconnect and power-cycle the isolated breakout before reuse.

### Bench validation

The earlier INA228 identification and basic behavioral probe were bench-tested. The extended sequence above is compiled but awaits hardware validation.

1. Connect a traceable INA228 with the four I²C connections only. Capture USB serial at 115200 baud during startup and several BOOT-triggered scans. Record the six timing brackets, raw voltage observations, accumulator outcomes and both restoration readbacks. An already-zero counter is acceptable.
2. Repeat on low-cost INA228 modules. Retest any mismatch with a stable connection and compare logs before drawing a conclusion about functionality.
3. Repeat with INA238, INA226 and representative supported devices such as ADS1115. Confirm their normal address, label and purpose, and verify that the INA228-specific serial checks only run after an INA228 ID match.

## Catalog review batches

The [datasheets.pro export](https://datasheets.pro/i2c-files/i2c-addresses.json) is a source of candidate probes. The executable checks below come from manufacturer register maps and bus transaction diagrams. One-byte checks select the register pointer and read one byte with a repeated START. Two ADXL checks read their individual register bytes separately. These probes are for an isolated module. A pointer byte can have a different meaning on an unrelated device at the same address.

### Motion and pressure probes

| Firmware label | 7-bit addresses | Register and expected byte | Manufacturer datasheets |
|---|---|---|---|
| `LIS2DWx` | `0x18–0x19` | `0x0F → 0x44` | [LIS2DW12](https://www.st.com/resource/en/datasheet/lis2dw12.pdf) · [LIS2DTW12](https://www.st.com/resource/en/datasheet/lis2dtw12.pdf) |
| `LIS2DU12` | `0x18–0x19` | `0x43 → 0x45` | [LIS2DU12](https://www.st.com/resource/en/datasheet/lis2du12.pdf) |
| `LIS2DUXS` | `0x18–0x19` | `0x0F → 0x47` | [LIS2DUXS12](https://www.st.com/resource/en/datasheet/lis2duxs12.pdf) |
| `LSM303C` | `0x1D` | `0x0F → 0x41` | [LSM303C](https://www.st.com/resource/en/datasheet/lsm303c.pdf) |
| `ISM303` | `0x1D` | `0x0F → 0x43` | [ISM303DAC](https://www.st.com/resource/en/datasheet/ism303dac.pdf) |
| `ST MAG` | `0x1C`, `0x1E` | `0x0F → 0x3D` | [LIS3MDL](https://www.st.com/resource/en/datasheet/lis3mdl.pdf) · [LSM9DS1](https://www.st.com/resource/en/datasheet/lsm9ds1.pdf) · [LSM303C](https://www.st.com/resource/en/datasheet/lsm303c.pdf) |
| `LPS22/33` | `0x5C–0x5D` | `0x0F → 0xB1` | [LPS22HB](https://www.st.com/resource/en/datasheet/lps22hb.pdf) · [LPS33K](https://www.st.com/resource/en/datasheet/lps33k.pdf) |
| `LPS22/27` | `0x5C–0x5D` | `0x0F → 0xB3` | [LPS22HH](https://www.st.com/resource/en/datasheet/lps22hh.pdf) · [LPS22CH](https://www.st.com/resource/en/datasheet/lps22ch.pdf) · [LPS27HHW](https://www.st.com/resource/en/datasheet/lps27hhw.pdf) |
| `ILPS22QS` | `0x5C` | `0x0F → 0xB4` | [ILPS22QS](https://www.st.com/resource/en/datasheet/ilps22qs.pdf) |
| `ST IMU6A` | `0x6A–0x6B` | `0x0F → 0x6A` | [ISM330DLC](https://www.st.com/resource/en/datasheet/ism330dlc.pdf) · [LSM6DS3TR-C](https://www.st.com/resource/en/datasheet/lsm6ds3tr-c.pdf) |
| `ST IMU6B` | `0x6A–0x6B` | `0x0F → 0x6B` | [ASM330LHH](https://www.st.com/resource/en/datasheet/asm330lhh.pdf) · [ISM330DHCX](https://www.st.com/resource/en/datasheet/ism330dhcx.pdf) |
| `LSM6DSOx` | `0x6A–0x6B` | `0x0F → 0x6C` | [LSM6DSO](https://www.st.com/resource/en/datasheet/lsm6dso.pdf) · [LSM6DSOX](https://www.st.com/resource/en/datasheet/lsm6dsox.pdf) · [LSM6DSO32X](https://www.st.com/resource/en/datasheet/lsm6dso32x.pdf) |
| `LSM6DSVx` | `0x6A–0x6B` | `0x0F → 0x70` | [LSM6DSV16X](https://www.st.com/resource/en/datasheet/lsm6dsv16x.pdf) · [LSM6DSV32X](https://www.st.com/resource/en/datasheet/lsm6dsv32x.pdf) |
| `ADXL313` | `0x1D`, `0x53` | `0x00 → 0xAD`, then `0x02 → 0xCB` | [ADXL313](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl313.pdf) |
| `ADXL355` | `0x1D`, `0x53` | `0x00 → 0xAD`, then `0x02 → 0xED` | [ADXL355](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl354_adxl355.pdf) |
| `ADXL359` | `0x1D`, `0x53` | `0x00 → 0xAD`, then `0x02 → 0xE9` | [ADXL359](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl359.pdf) |
| `ADXL367` | `0x1D`, `0x53` | `0x00 → 0xAD`, then `0x02 → 0xF7` | [ADXL367](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl367.pdf) |
| `ADXL373` | `0x1D`, `0x53` | `0x00 → 0xAD`, then `0x02 → 0xFA` | [ADXL373](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl373.pdf) |
| `MMA8451` | `0x1C–0x1D` | `0x0D → 0x1A` | [MMA8451Q](https://www.nxp.com/docs/en/data-sheet/MMA8451Q.pdf) |
| `MMA8452` | `0x1C–0x1D` | `0x0D → 0x2A` | [MMA8452Q](https://www.nxp.com/docs/en/data-sheet/MMA8452Q.pdf) |
| `MMA8453` | `0x1C–0x1D` | `0x0D → 0x3A` | [MMA8453Q](https://www.nxp.com/docs/en/data-sheet/MMA8453Q.pdf) |
| `MMA8652` | `0x1D` | `0x0D → 0x4A` | [MMA8652FC](https://www.nxp.com/docs/en/data-sheet/MMA8652FC.pdf) |
| `MMA8653` | `0x1D` | `0x0D → 0x5A` | [MMA8653FC](https://www.nxp.com/docs/en/data-sheet/MMA8653FC.pdf) |

**ST MAG** identifies the magnetometer interface. The probe does not establish that the companion accelerometer or gyroscope is present. The LPS33K is fixed at `0x5D`; the LPS22HB accounts for the `0x5C` address in that shared signature. The firmware retains the existing identification order when independent probes overlap. These new matches are compiled and await simulation and bench validation.

The OPT3001, OPT3004, OPT3005, OPT3006 and OPT3007 catalog entries are deferred. The OPT3002 overlaps their address range and TI instructs against reading registers outside its map, which omits `0x7F`. At `0x68–0x69`, a single register-`0x00` value for a candidate such as BMI270 is also insufficient: an RTC at the same address may return a matching seconds byte. [OPT3002 datasheet](https://www.ti.com/lit/ds/symlink/opt3002.pdf) · [BMI270 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.PDF) · [DS3231 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds3231.pdf)

### Additional sensor and monitor probes

| Firmware label | 7-bit addresses | Register check | Manufacturer datasheets |
|---|---|---|---|
| `MAG3110` | `0x0E` | Read `0x07 → 0xC4`. | [MAG3110](https://www.nxp.com/docs/en/data-sheet/MAG3110.pdf) |
| `MPL3115` | `0x60` | Read `0x0C → 0xC4`. | [MPL3115A2](https://www.nxp.com/docs/en/data-sheet/MPL3115A2.pdf) |
| `ADT742x` | `0x48–0x4B` | Require the full documented byte `0x0B → 0xCB`, including the revision bits, for the ADT7420/ADT7422 group. | [ADT7420](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7420.pdf) · [ADT7422](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7422.pdf) |
| `INA236` | `0x40–0x43` (A), `0x48–0x4B` (B) | Read two bytes MSB first from `0x3E → 0x5449`; read two bytes from `0x3F` and require `(value & 0xFFF8) == 0xA080`, excluding revision bits. | [INA236](https://www.ti.com/lit/ds/symlink/ina236.pdf) |

### Extended sensor and monitor batches

| Firmware label | 7-bit addresses | Register checks | Manufacturer datasheets |
|---|---|---|---|
| `LIS302DL` | `0x1C–0x1D` | `0x0F → 0x3B` | [LIS302DL](https://www.st.com/resource/en/datasheet/lis302dl.pdf) |
| `ST ACC32` | `0x18–0x19` | `0x0F → 0x32`. Shared by LIS302DLH and LIS331DLH. The single-byte read uses an 8-bit register pointer and a repeated START as shown in the transaction tables. | [LIS302DLH](https://www.st.com/resource/en/datasheet/cd00237146.pdf) · [LIS331DLH](https://www.st.com/resource/en/datasheet/lis331dlh.pdf) |
| `BOS ACC13` | `0x18–0x19` | `0x00 → 0x13`. BMA423 and BMA425 share this signature. | [Bosch BMA423](https://media.digikey.com/pdf/Data%20Sheets/Bosch/BMA423_Rev2.0_Aug2019.pdf) · [Bosch BMA425](https://datasheet.lcsc.com/lcsc/1912111437_Bosch-Sensortec-BMA425_C437656.pdf) |
| `BOS ACC1A` | `0x18–0x19` | `0x00 → 0x1A`. Shared by BMA490L and the BMI090L accelerometer interface. The probe identifies the accelerometer interface alone. | [Bosch BMA490L](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/428/bst_bma490l_ds.pdf) · [Bosch BMI090L](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/4807/BST-BMI090L-DS000-00.pdf) |
| `BMI260` | `0x68–0x69` | `0x00 → 0x27` with repeated START and require `STATUS.cmd_rdy` at `0x03` bit 4. At `0x68`, 27 seconds on a DS3231 or DS1307 can also yield `0x27` at `0x00`, but bit 4 at `0x03` is clear on those clocks. A busy BMI260 may need to be scanned again. | [Bosch BMI260](https://atta.szlcsc.com/upload/public/pdf/source/20260616/5A3E6D58FE23DC2520B2200CB1541FD8.pdf) · [DS3231](https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231.pdf) · [DS1307](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1307.pdf) |
| `BOS ACCFA` | `0x18–0x19` | `0x00 → 0xFA` on the BMI055 accelerometer interface. The probe identifies the interface by its signature. | [Bosch BMI055](https://media.digikey.com/pdf/Data%20Sheets/Bosch/BMI055.pdf) |
| `BMI088` | `0x18–0x19` | `0x00 → 0x1E` on the BMI088 accelerometer interface. | [Bosch BMI088](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi088-ds001.pdf) |
| `BOS GYR0F` | `0x68–0x69` | `0x00 → 0x0F`. Shared by BMG160 and the gyroscope interfaces of BMI055, BMI088 and BMI090L. | [Bosch BMG160](https://media.digikey.com/pdf/Data%20Sheets/Bosch/BMG160.pdf) · [BMI055](https://media.digikey.com/pdf/Data%20Sheets/Bosch/BMI055.pdf) · [BMI088](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi088-ds001.pdf) · [BMI090L](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/4807/BST-BMI090L-DS000-00.pdf) |
| `BMG250` | `0x68–0x69` | `0x00 → 0xD5` with repeated START. | [Bosch BMG250](https://www.mouser.com/datasheet/2/783/BST_BMG250_DS000-1509602.pdf) |
| `MMA8450Q` | `0x1C–0x1D` | Read `0x0F` with repeated START and require the documented factory NVM value `0xC6`. | [NXP MMA8450Q](https://www.nxp.com/docs/en/data-sheet/MMA8450Q.pdf) |
| `MC3416x` | `0x4C`, `0x6C` | Read `0x18` with repeated START and require `0xA0`. MC3416 and MC3416-P share the signature. | [MEMSIC MC3416](https://www.memsic.com/Public/Uploads/uploadfile/files/20220522/MC3416Datasheet%28APS-045-0020v2.2%29.pdf) · [MEMSIC MC3416-P](https://www.memsic.com/Public/Uploads/uploadfile3/files/20230418/MC3416-PDatasheet%28APS-045-0020v2.2.1%29.pdf) |
| `MC363x` | `0x4C`, `0x6C` | Read `0x18` with repeated START and require `0x71`. MC3630 and MC3632 share the signature. The probe works at either configured address. | [MEMSIC MC3630](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MC3630Datasheet.pdf) · [MEMSIC MC3632](https://www.memsic.com/Public/Uploads/uploadfile/files/20220119/MC3632Datasheet.pdf) |
| `KX022A` | `0x1E–0x1F` | Read `0x0F` and require default `WHO_AM_I` byte `0xC8` for KX022ACR-Z. A custom factory-programmed ID can differ. | [ROHM KX022ACR-Z](https://fscdn.rohm.com/kionix/en/datasheet/kx022acr-z-e.pdf) |
| `QMA6100P` | `0x12–0x13` | Read `0x00` and require the documented `CHIP_ID` value `0x90`. | [QST QMA6100P](https://qstcorp.com/upload/pdf/202203/13-52-20%20QMA6100P%20Preliminary%20Datasheet%20Rev.%20A1_SPImode03.pdf) |
| `STK8321` | `0x0F`, `0x1F` | Read `0x00` and require `CHIP_ID → 0x21`. The two addresses are selected by the SA0 pin. | [Sensortek STK8321](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/sensortek/STK8321.pdf) |
| `STK8BA58` | `0x18` | Read `0x00` and require `CHIP_ID → 0x87`. | [Sensortek STK8BA58](https://picoboy.de/files/STK8BA58.pdf) |
| `MSA ID13` | `0x62` | Read `0x01` and require `PARTID → 0x13`. MEMSensing MSA311 and MSA321 share this address and ID. | [MSA311](https://cdn-shop.adafruit.com/product-files/5309/MSA311-V1.1-ENG.pdf) · [MSA321](https://datasheet.lcsc.com/datasheet/pdf/159e96b29fd5510b466fe71c5552a830.pdf?productCode=C51928205) |
| `MPU30x0` | `0x68–0x69` | Read `WHO_AM_I` at `0x00` and match the factory address field while ignoring bit 0. The MPU-3000 and MPU-3050 share this register layout. A device with a reprogrammed address field can return a different value. | [TDK InvenSense MPU-3050](https://product.tdk.com/system/files/dam/doc/product/sensor/mortion-inertial/gyro/data_sheet/ps-mpu-3050a-00-v2-7.pdf) · [MPU-30x0 register map](https://www.cdiweb.com/datasheets/invensense/rm-mpu-3000a.pdf) |
| `INV ID68` | `0x68–0x69` | Read `WHO_AM_I` at `0x75` and require `0x68`. This signature is shared by the ISZ-2510 gyroscope and MPU-6000/6050 motion sensors. | [InvenSense ISZ-2510](https://invensense.tdk.com/wp-content/uploads/2016/10/PS-IXZ-2510A-00-v1-1.pdf) · [InvenSense MPU-6000/6050](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map.pdf) |
| `BMA530` | `0x18` | `0x00 → 0xC2` | [BMA530](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bma530-ds000.pdf) |
| `BMA580` | `0x18` | `0x00 → 0xC4` | [BMA580](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bma580-ds000.pdf) |
| `ST IMU22` | `0x6A–0x6B` | `0x0F → 0x22` | [ISM330IS](https://www.st.com/resource/en/datasheet/ism330is.pdf) · [LSM6DSO16IS](https://www.st.com/resource/en/datasheet/lsm6dso16is.pdf) |
| `ST IMU71` | `0x6A–0x6B` | `0x0F → 0x71` | [ISM330BX](https://www.st.com/resource/en/datasheet/ism330bx.pdf) · [LSM6DSV16BX](https://www.st.com/resource/en/datasheet/lsm6dsv16bx.pdf) |
| `ST IMU73` | `0x6A–0x6B` | `0x0F → 0x73`. The LSM6DSV80X, LSM6DSV320X and ISM6HG256X share this signature. | [LSM6DSV80X](https://www.st.com/resource/en/datasheet/lsm6dsv80x.pdf) · [LSM6DSV320X](https://www.st.com/resource/en/datasheet/lsm6dsv320x.pdf) · [ISM6HG256X](https://www.st.com/resource/en/datasheet/ism6hg256x.pdf) |
| `INA/SGM` | `0x40-0x42`, `0x48-0x4A` | Read `0x3E = 0x5449` and `0x3F = 0xA480` high byte first, sending STOP after each selector. INA234 and SGM843 share both words. | [INA234](https://www.ti.com/lit/ds/symlink/ina234.pdf), [SGM843](https://www.sg-micro.com/rect/assets/28d3868a-c895-4e26-8e1c-1d08a7811027/SGM843.pdf) |
| `INA234` | `0x43`, `0x4B` | `0x3E = 0x5449`, then `0x3F = 0xA480`. These two straps are documented for INA234. | [INA234](https://www.ti.com/lit/ds/symlink/ina234.pdf) |
| `INA260` | `0x40–0x4F` | `0xFE → 0x5449`, then `0xFF → 0x2270` (mask `0xFFF0`) | [INA260](https://www.ti.com/lit/ds/symlink/ina260.pdf) |
| `TMP401` | `0x4C` | `0xFE → 0x55`, then `0xFF → 0x11` | [TMP401](https://www.ti.com/lit/ds/symlink/tmp401.pdf) |
| `TMP422` | `0x4C–0x4F` | `0xFE → 0x55`, then `0xFF → 0x22` | [TMP422](https://www.ti.com/lit/ds/symlink/tmp422.pdf) |
| `TMP432` | `0x4C–0x4D` | `0xFE → 0x55`, then `0xFD → 0x32` | [TMP432](https://www.ti.com/lit/ds/symlink/tmp432.pdf) |
| `TMP4718` | `0x4C–0x4D` | `0xFE → 0x60`, then `0xFD → 0x50` | [TMP4718](https://www.ti.com/lit/ds/symlink/tmp4718.pdf) |
| `ADT7316` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x01` | [ADT7316](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7316_7317_7318.pdf) |
| `ADT7317` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x09` | [ADT7317](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7316_7317_7318.pdf) |
| `ADT7318` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x05` | [ADT7318](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7316_7317_7318.pdf) |
| `ADT7411` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x02` | [ADT7411](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7411.pdf) |
| `ADT7516` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x03` | [ADT7516](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7516_7517_7519.pdf) |
| `ADT7517` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x07` | [ADT7517](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7516_7517_7519.pdf) |
| `ADT7519` | `0x48`, `0x4A–0x4B` | `0x4E → 0x41`, then `0x4D → 0x0B` | [ADT7519](https://www.analog.com/media/en/technical-documentation/data-sheets/adt7516_7517_7519.pdf) |
| `HDC100x` | `0x40–0x43` | `0xFE → 0x5449`, then `0xFF → 0x1000` | [HDC1000](https://www.ti.com/lit/ds/symlink/hdc1000.pdf) · [HDC1010](https://www.ti.com/lit/ds/symlink/hdc1010.pdf) |
| `TMP006x` | `0x40–0x47` | `0xFE → 0x5449`, then `0xFF → 0x0067` | [TMP006](https://www.ti.com/lit/ds/symlink/tmp006.pdf) |

**ST IMU6A** also covers the LSM6DSL, and **ST IMU6B** also covers the ASM330LHB and ASM330LHHX. They use the same address range and ID as the existing family probes. [LSM6DSL](https://www.st.com/resource/en/datasheet/lsm6dsl.pdf) · [ASM330LHB](https://www.st.com/resource/en/datasheet/asm330lhb.pdf) · [ASM330LHHX](https://www.st.com/resource/en/datasheet/asm330lhhx.pdf)

The ASM330LHBG1 and ASM330LHHXG1 also match **ST IMU6B** at `0x6A–0x6B` by returning `0x6B` from `WHO_AM_I` at `0x0F`. The ID read cannot distinguish the automotive variants. [ASM330LHBG1](https://www.st.com/resource/en/datasheet/asm330lhbg1.pdf) · [ASM330LHHXG1](https://www.st.com/resource/en/datasheet/asm330lhhxg1.pdf)

The ADT7316/7317/7318 and ADT7516/7517/7519 probes end the pointer write with STOP and then read one byte in a separate transaction, as in the Analog Devices-authored driver. ADT7411 uses the existing repeated-START transaction. The firmware follows the manufacturer values when the catalog differs. ADT7317 is `0x09`, ADT7318 is `0x05`, and the documented part returning `0x0B` in the ADT751x group is ADT7519. [ADT731x/ADT751x driver](https://github.com/torvalds/linux/blob/v6.12/drivers/staging/iio/addac/adt7316-i2c.c) · [ADT7411 driver](https://github.com/torvalds/linux/blob/v6.12/drivers/hwmon/adt7411.c)

These probes match ID responses. They do not measure sensor or output performance.

### Optical probes

| Firmware label | 7-bit address | Register check | Manufacturer datasheet |
|---|---|---|---|
| `TCS34725` | `0x29` | Send command `0xB2` to select ID register `0x12` in auto-increment mode, then read one byte and require `0x44`. | [TCS3472](https://look.ams-osram.com/m/7ec5bcc3e40679be/original/TCS3472-DS000390.pdf) |
| `TSL2591` | `0x29` | Send command `0xB2` to select ID register `0x12` in normal mode, then read one byte and require `0x50`. | [TSL2591](https://look.ams-osram.com/m/c901de8e97608f8/original/TSL2591-DS000338.pdf) |
| `ISL2912x` | `0x44` | Select `0x00` and read one byte with a repeated START. Both parts return `0x7D`. The probe sends only the pointer byte and does not send the reset data byte. | [ISL29124](https://www.renesas.com/en/document/dst/isl29124-datasheet) · [ISL29125](https://www.renesas.com/en/document/dst/isl29125-datasheet) |

TCS34725 and TSL2591 use the same command byte with a repeated START. The TCS34727 has a 1.8 V I²C interface and remains outside this batch for the 3.3 V tester. The TSL2591 secondary read-only address `0x28` is outside this probe.

### Charger ID probes

These TI parts use `0x6B`. Select `0x6F` and read one byte with a repeated START. The probe checks the ID of an already responsive device and sends no charger settings or wake commands.

| Firmware label | Expected byte | Manufacturer datasheet |
|---|---|---|
| `BQ21061` | `0x3A` | [BQ21061](https://www.ti.com/lit/ds/symlink/bq21061.pdf) |
| `BQ21062` | `0x3B` | [BQ21062](https://www.ti.com/lit/ds/symlink/bq21062.pdf) |
| `BQ25150` | `0x20` | [BQ25150](https://www.ti.com/lit/ds/symlink/bq25150.pdf) |
| `BQ25155` | `0x35` | [BQ25155](https://www.ti.com/lit/ds/symlink/bq25155.pdf) |
| `BQ25157` | `0x3C` | [BQ25157](https://www.ti.com/lit/ds/symlink/bq25157.pdf) |

### Magnetometer, accelerometer and thermal monitor batches

| Firmware label | 7-bit addresses | Register checks | Manufacturer datasheets |
|---|---|---|---|
| `BMM350` | `0x14–0x15` | Select `0x00` and read three bytes with a repeated START. Discard the first two dummy bytes and require `0x33` in the third byte. For the 3.3 V tester, use a breakout rated for a 3.3 V supply. The bare chip's VDD range is 1.72–1.98 V. | [BMM350](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmm350-ds001.pdf) · [Example breakout](https://wiki.dfrobot.com/sen0622/) |
| `FXLS8964` | `0x18–0x19` | Read one byte from `0x13` and require `0x84`. | [FXLS8964AF](https://www.nxp.com/docs/en/data-sheet/FXLS8964AF.pdf) |
| `ST MAG40` | `0x1E` | Read one byte from `0x4F` and require `0x40`. This signature is shared by LIS2MDL and the LSM303AGR magnetometer. | [LIS2MDL](https://www.st.com/resource/en/datasheet/lis2mdl.pdf) · [LSM303AGR](https://www.st.com/resource/en/datasheet/lsm303agr.pdf) |
| `HSCD008A` | `0x0C` | Read one byte from `0x0F` and require `0x49`. Read the two auto-incremented information bytes from `0x0D` and require `11 15`. These reads avoid the self-test response register. Hardware validation is pending. | [ALPS HSCDTD008A](https://www.mouser.com/datasheet/2/15/hscdtd008a_data-2885877.pdf) |
| `ST GYRD4` | `0x6A–0x6B` | Read one byte from `0x0F` and require `0xD4`. This signature is shared by L3GD20 and the LSM330DLC gyroscope. | [L3GD20](https://www.st.com/resource/en/datasheet/l3gd20.pdf) · [LSM330DLC](https://www.st.com/resource/en/datasheet/lsm330dlc.pdf) |
| `ST GYRD3` | `0x68–0x69` | Read one byte from `0x0F` and require `0xD3`. This signature is shared by A3G4250D and I3G4250D. Hardware validation is pending. | [A3G4250D](https://www.st.com/resource/en/datasheet/a3g4250d.pdf) · [I3G4250D](https://www.st.com/resource/en/datasheet/i3g4250d.pdf) |
| `MAX21000` | `0x58–0x59` | Read one byte from `0x20` with a repeated START and require `0xB1`. The ID is in the common register bank, so the read works without bank selection. Hardware validation is pending. | [Maxim user guide, §§6.2, 6.7 and 12.1](https://www.analog.com/media/en/technical-documentation/user-guides/max21000-user-guide.pdf) |
| `BM1390` | `0x5D` | Require ROHM manufacturer byte `0x0F → 0xE0` and BM1390GLV-Z part byte `0x10 → 0x34`. Both registers are accessible without enabling measurements. Bare-device electrical limits apply separately from breakout-board limits. Hardware validation is pending. | [ROHM datasheet, pp. 6–8](https://static6.arrow.com/aropdfconversion/36d7ca169dd2e11b1609a0268f3d0ee1121aee3d/bm1390glv-z-e.pdf) |
| `AT30TSE4` | `0x18–0x1F` | Read `0x06 → 0x1114` and the high byte of `0x07 → 0x22`. Read each word MSB first. This is the temperature-sensor interface. | [AT30TSE004A](https://www.microchip.com/content/dam/mchp/documents/OTH/ProductDocuments/DataSheets/Atmel-8868-DTS-AT30TSE004A-Datasheet.pdf) |
| `SE97` | `0x18–0x1F` | Read `0x06 → 0x1131` and the high byte of `0x07 → 0xA2`. Read each word MSB first. This is the temperature-sensor interface. | [SE97](https://www.nxp.com/docs/en/data-sheet/SE97.pdf) |
| `SE98x` | `0x18–0x1F` | Read `0x06 → 0x1131` and the high byte of `0x07 → 0xA1`. Read each word MSB first. SE98 and SE98A share the device field. | [SE98](https://www.nxp.com/docs/en/data-sheet/SE98.pdf) · [SE98A](https://www.nxp.com/docs/en/data-sheet/SE98A.pdf) |
| `EMC1001x` | `0x48–0x4B` | Read manufacturer byte `0xFE → 0x5D`. The product byte at `0xFD` is `0x00` at `0x48–0x49` (EMC1001) or `0x01` at `0x4A–0x4B` (EMC1001-1). | [EMC1001](https://ww1.microchip.com/downloads/en/DeviceDoc/20005411A.pdf) |
| `EMC1046` | `0x4C–0x4D` | Read manufacturer byte `0xFE → 0x5D` and product byte `0xFD → 0x1A`. | [EMC1046/47](https://ww1.microchip.com/downloads/en/DeviceDoc/1046_1047.pdf) |
| `EMC1047` | `0x48`, `0x4C` | Read manufacturer byte `0xFE → 0x5D` and product byte `0xFD → 0x1C`. | [EMC1046/47](https://ww1.microchip.com/downloads/en/DeviceDoc/1046_1047.pdf) |
| `EMC1072` | `0x1C`, `0x4C`, `0x5C`, `0x6C` | Read manufacturer byte `0xFE → 0x5D` and product byte `0xFD → 0x20`. | [EMC1072](https://ww1.microchip.com/downloads/en/DeviceDoc/1072.pdf) |
| `EMC1428` | `0x48–0x4D` | Read manufacturer byte `0xFE → 0x5D` and product byte `0xFD → 0x29`. | [EMC1428](https://ww1.microchip.com/downloads/en/DeviceDoc/20005275A.pdf) |
| `EMC2103x` | `0x2E` | Read manufacturer byte `0xFE → 0x5D` and product byte `0xFD → 0x24` (EMC2103-1) or `0x26` (EMC2103-2/-4). | [EMC2103](https://ww1.microchip.com/downloads/en/DeviceDoc/20005250.pdf) |

The EMC1001/1072 probes omit `0x38–0x3F` address options because that range overlaps PCF8574A, whose single-byte writes can change output pins. The EMC1072 option at `0x7C` is outside the scanner's address range. The memory-module temperature probes omit EEPROM addresses.

### Capacitive touch controllers

These Microchip and SMSC devices share the 7-bit address `0x28`. Read the manufacturer byte at `0xFE` and require `0x5D`, then read the product byte at `0xFD`. Both reads use the documented SMBus Read Byte transaction with a repeated START. The probes only select and read register pointers. Hardware validation is pending.

| Firmware label | I²C address | Product byte at `0xFD` | Manufacturer datasheet |
|---|---|---|---|
| `CAP1203` | `0x28` | `0x6D` | [Microchip CAP1203](https://ww1.microchip.com/downloads/en/DeviceDoc/00001572B.pdf) |
| `CAP1206` | `0x28` | `0x67` | [Microchip CAP1206](https://www.microchip.com/content/dam/mchp/documents/OTH/ProductDocuments/DataSheets/00001567B.pdf) |
| `CAP1214` | `0x28` | `0x5A` | [SMSC CAP1214](https://ww1.microchip.com/downloads/en/DeviceDoc/1214.pdf) |
| `CAP1293` | `0x28` | `0x6F` | [Microchip CAP1293](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/00001566B.pdf) |
| `CAP1296` | `0x28` | `0x69` | [Microchip CAP1296](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/00001569B.pdf) |

### Additional temperature and fan controllers

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `LM73` | `0x48–0x4A`, `0x4C–0x4E` | Read two bytes from `0x07` with a repeated START and require `01 90`. The two address groups correspond to LM73-0 and LM73-1. | [TI LM73](https://www.ti.com/lit/ds/symlink/lm73.pdf) |
| `STTS751` | `0x48–0x4B` | Read ST manufacturer byte `0xFE → 0x53`. At `0x48–0x49`, require product `0xFD → 0x00` (STTS751-0). At `0x4A–0x4B`, require `0xFD → 0x01` (STTS751-1). The alternate `0x38–0x3B` addresses overlap PCF8574A and are excluded from this probe. | [ST STTS751](https://www.st.com/resource/en/datasheet/stts751.pdf) |
| `TMP007` | `0x40–0x47` | Read two bytes, most significant first, from `0x1E` and require `0x5449`; then read the device ID from `0x1F` and require `0x0078`. | [TI TMP007](https://www.ti.com/lit/ds/sbos685c/sbos685c.pdf) |
| `TMP114` | `0x48–0x4F` | Read two bytes, most significant first, from `0x0B` using repeated START. Require ID bits 11:0 to equal `0x114`; the top four bits carry revision. | [TI TMP114](https://www.ti.com/lit/ds/symlink/tmp114.pdf) |
| `TMP4719` | `0x4D` | Read vendor byte `0xFE → 0x60` and chip byte `0xFD → 0x21`. | [TI TMP4719](https://www.ti.com/lit/ds/symlink/tmp4719.pdf) |
| `MAX ID38` | `0x2C–0x2E` | SMBus Read Byte requires manufacturer `0x3E → 0x4D` and device `0x3D → 0x38`. MAX6653, MAX6663 and MAX6664 share the signature. | [Maxim MAX6653/MAX6663/MAX6664](https://www.analog.com/media/en/technical-documentation/data-sheets/max6653-max6664.pdf) |
| `NCT7491` | `0x2C–0x2E` | Read company byte `0x3E → 0x1A` and device byte `0x1D → 0x91`. The probe does not read interrupt status registers. | [onsemi NCT7491](https://www.onsemi.com/download/data-sheet/pdf/nct7491-d.pdf) |
| `F7538x` | `0x4C–0x4D` | Require Fintek vendor bytes `19 34` at `0x5D–0x5E` and chip bytes `03 03` at `0x5A–0x5B`. F75383 and F75384 share the ID bytes. Each register uses a separate pointer write ending in STOP, followed by a single-byte read. | [Fintek F75383/F75384](https://dtsheet.com/doc/637721/fintek-f75384m) |
| `F75125` | `0x2E` | Require Fintek vendor bytes `19 34` at `0x5D–0x5E` and chip bytes `07 03` at `0x5A–0x5B`, with the same separate pointer-write and byte-read transactions. | [Fintek F75125](https://dtsheet.com/doc/1188880/fintek-f75125) |
| `LM86` | `0x4C` | Read manufacturer byte `0xFE → 0x01` and documented die revision `0xFF → 0x11` with repeated START. | [TI LM86](https://www.ti.com/lit/ds/symlink/lm86.pdf) |
| `LM90` | `0x4C` | Read manufacturer byte `0xFE → 0x01` and documented die revision `0xFF → 0x21` with repeated START. | [TI LM90](https://www.ti.com/lit/ds/symlink/lm90.pdf) |
| `LM89/99` | `0x4C–0x4D` | Read manufacturer byte `0xFE → 0x01`. Require `0xFF → 0x31` at `0x4C` or `0x34` at `0x4D` for the shared signatures. The LM89-1D revision `0x35` at `0x4D` also displays under this family. | [TI LM89](https://www.ti.com/lit/ds/symlink/lm89.pdf) · [TI LM99](https://www.ti.com/lit/ds/symlink/lm99.pdf) |
| `AMC6821` | `0x18–0x1A`, `0x2C–0x2E`, `0x4C–0x4E` | Read company byte `0x3E → 0x49` and device byte `0x3D → 0x21`. Each probe uses the documented Send Byte to select the pointer, then Receive Byte to fetch the ID. | [TI AMC6821](https://www.ti.com/lit/ds/symlink/amc6821.pdf) |
| `ADT7421` | `0x4C–0x4D` | Read manufacturer byte `0xFE → 0x41` and device byte `0x3D → 0x21`. End each pointer write with STOP before reading. | [onsemi ADT7421](https://www.onsemi.com/download/data-sheet/pdf/adt7421-d.pdf) |
| `ADT ID27` | `0x2C–0x2E` | Read company byte `0x3E → 0x41` and device byte `0x3D → 0x27` with repeated START. ADT7460, ADT7463 and ADM1027 share the signature. The ADM1027 datasheet gives 7-bit binary addresses and their shifted hexadecimal bus bytes. | [onsemi ADT7460](https://media.digikey.com/pdf/data%20sheets/on%20semiconductor%20pdfs/adt7460.pdf) · [onsemi ADT7463](https://www.onsemi.com/download/data-sheet/pdf/adt7463-d.pdf) · [onsemi ADM1027](https://www.onsemi.com/download/data-sheet/pdf/adm1027-d.pdf) |
| `ADT7466` | `0x4C` | Read company byte `0x3E → 0x41` and device byte `0x3D → 0x66` with repeated START. The register table documents ID reset values, and the tester only reads them. | [onsemi ADT7466](https://www.onsemi.com/download/data-sheet/pdf/adt7466-d.pdf) |
| `ADM1033` | `0x50–0x53` | Read company byte `0x3E → 0x41` and device byte `0x3D → 0x33` with repeated START. | [onsemi ADM1033](https://www.onsemi.com/download/data-sheet/pdf/adm1033-d.pdf) |
| `ADT ID68` | `0x2E` | Read company byte `0x3E → 0x41` and device byte `0x3D → 0x68` with repeated START. ADT7467 and ADT7468 share the signature. | [onsemi ADT7467](https://www.onsemi.com/download/data-sheet/pdf/adt7467-d.pdf) · [onsemi ADT7468](https://www.onsemi.com/download/data-sheet/pdf/adt7468-d.pdf) |
| `ADT7481` | `0x4B–0x4C` | Read manufacturer byte `0x3E → 0x41` and device byte `0x3D → 0x81` per the onsemi register map. End each pointer write with STOP before reading. | [onsemi ADT7481](https://www.farnell.com/datasheets/2337893.pdf) |
| `EMC2106` | `0x2E–0x2F` | SMBus Read Byte requires manufacturer `0xFE → 0x5D` and product `0xFD → 0x1E`. At `0x2F`, the device can temporarily act as a bus controller during EEPROM loading at power-up. | [SMSC EMC2106](https://ww1.microchip.com/downloads/en/DeviceDoc/2106.pdf) |
| `EMC2112` | `0x2E–0x2F` | SMBus Read Byte requires manufacturer `0xFE → 0x5D` and product `0xFD → 0x15`. The documented `0x3D` variant is excluded because a register pointer write can change the outputs of a PCF8574A at that address. | [SMSC EMC2112](https://ww1.microchip.com/downloads/en/DeviceDoc/2112.pdf) |
| `BQ25773` | `0x6B` | Read manufacturer byte `0x2E → 0x40` and device byte `0x2F → 0x09` with repeated START. The probe only reads identity registers. | [TI BQ25773](https://www.ti.com/lit/ds/symlink/bq25773.pdf) |

Hardware validation is pending for these probes.

### Optical part IDs at `0x52`

Select register `0x06`, issue a repeated START, and read one byte. Compare the full value because the upper nibble alone is shared across more models.

| Firmware label | I²C address | ID byte and coverage | Manufacturer documentation |
|---|---|---|---|
| `OPT IDC2` | `0x52` | `0xC2` is shared by APDS-9151 and APDS-9253-001. | [Broadcom APDS-9151](https://cdn.sparkfun.com/assets/b/c/5/2/7/APDS-9151_Datasheet.pdf) · [Broadcom APDS-9253-001](https://docs.broadcom.com/doc/APDS-9253-001-DS) |
| `OPT IDB5` | `0x52` | `0xB5` is shared by APDS-9251-001 and revised APDS-9250. | [Broadcom APDS-9251-001](https://docs.rs-online.com/c3d4/0900766b8170a447.pdf) · [Broadcom APDS-9250](https://docs.broadcom.com/doc/APDS-9250-Digital-RGB-IR-Ambient-Light-Sensor-DS) |
| `APDS9250` | `0x52` | `0xB2` is documented for the earlier APDS-9250. | [Broadcom change notice](https://www.allelcoelec.com/datasheets.cd/apds-9250.pdf#page=2) |
| `APDS9306` | `0x52` | `0xB1` for APDS-9306 or `0xB3` for APDS-9306-065. | [Broadcom APDS-9306/065](https://docs.broadcom.com/doc/AV02-4755EN) |

Hardware validation is pending for these probes.

### Lite-On light sensor signatures

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `LTR IDA0` | `0x29` | Require part byte `0x86 → 0xA0` and manufacturer byte `0x87 → 0x05`. LTR-303ALS-01 and LTR-329ALS-01 share the signature. | [LTR-303ALS-01](https://optoelectronics.liteon.com/upload/download/DS86-2013-0004/LTR-303ALS-01_DS_V1.1.PDF) · [LTR-329ALS-01](https://cdn-shop.adafruit.com/product-files/5591/LTR-329ALS-01-Lite-On-datasheet-140998467.pdf) |
| `LTR IDB1` | `0x53` | Require `0x06 → 0xB1`. LTR-308ALS-01 and LTR-F216A share this signature. | [LTR-308ALS-01](https://optoelectronics.liteon.com/upload/download/DS86-2016-0027/LTR-308ALS_Final_%20DS_V1.8.PDF) · [LTR-F216A](https://www.tme.eu/Document/a9663f32960230d72037bd835f74721b/LTR-F216A.pdf) |
| `LTR381x` | `0x53` | Require `0x06 → 0xC2` for the LTR-381RGB-01, -MT and -WA variants. | [LTR-381RGB-01](https://optoelectronics.liteon.com/upload/download/DS86-2018-0007/LTR-381RGB-01_Final_DS_V1.8.PDF) · [LTR-381RGB-MT](https://datasheet.ersaelectronics.com/static/datasheets/liteon/liteon-ltr-381rgb-mt.pdf) · [LTR-381RGB-WA](https://datasheet.lcsc.com/szlcsc/1907291702_Lite-On-LTR-381RGB-WA_C408177.pdf) |

These are repeated-START reads. The LTR-381RGB variants and Broadcom's `OPT IDC2` group share the ID byte and use different documented addresses. Hardware validation is pending.

### SMBus battery charger identities

At 7-bit address `0x09`, use SMBus Read Word with a repeated START. Read the manufacturer word from command `0xFE` and the device word from command `0xFF`. Both words arrive low byte first. The probes only read identity registers. Hardware validation is pending.

| Firmware label | I²C address | Device word at `0xFF` | Manufacturer datasheet |
|---|---|---|---|
| `BQ ID06` | `0x09` | `0x0006` with manufacturer `0x0040` is shared by BQ24745 and BQ24747. | [TI BQ24745](https://www.ti.com/lit/ds/symlink/bq24745.pdf) · [TI BQ24747](https://e2e.ti.com/cfs-file/__key/telligent-evolution-components-attachments/00-196-01-00-00-90-37-14/bq24747.pdf) |
| `BQ24800` | `0x09` | `0x0038` with manufacturer `0x0040`. | [TI BQ24800](https://www.ti.com/lit/ds/symlink/bq24800.pdf) |
| `BQ/SGM 08` | `0x09` | SMBus Read Word at `0xFE` and `0xFF` matches `0x0040` and `0x0008`, shared by BQ24810 and SGM41535. | [BQ24810](https://www.ti.com/lit/ds/symlink/bq24810.pdf), [SGM41535](https://www.sg-micro.com/rect/assets/99ce5509-8959-478c-ab1f-cfbbe87b9267/SGM41535.pdf) |
| `ISL ID01` | `0x09` | `0x0001` with manufacturer `0x0049` is shared by ISL88731, ISL88731A, ISL88731C and ISL95871C. | [ISL88731](https://www.renesas.com/en/document/dst/isl88731-datasheet) · [ISL88731A](https://www.renesas.com/en/document/dst/isl88731a-datasheet) · [ISL88731C](https://www.renesas.com/en/document/dst/isl88731c-datasheet) · [ISL95871C](https://www.renesas.com/en/document/dst/isl95871c-datasheet) |
| `ISL9518x` | `0x09` | `0x0002` with manufacturer `0x0049` for the ISL9518 family. | [Intersil ISL9518/ISL9518A](https://www.mouser.com/datasheet/2/465/fn6775-64425.pdf) |
| `MAX ID08` | `0x09` | `0x0008` with manufacturer `0x004D` is shared by MAX17035, MAX17435, MAX17535, MAX8731 and MAX8731A. Use the manufacturer and device words in the command table, which corrects the reversed assignment in the serial-interface overview. | [Maxim MAX17035/MAX17435/MAX17535](https://datasheet.octopart.com/MAX17035ETG%2B-Maxim-Integrated-datasheet-180623941.pdf) · [Analog Devices MAX17435/MAX17535](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX17435-MAX17535.pdf) · [MAX8731](https://studylib.net/doc/18833275/max8731-ds) · [MAX8731A](https://www.analog.com/media/en/technical-documentation/data-sheets/max8731a.pdf) |
| `MAX8713` | `0x09` | Read SMBus words `0xFE` and `0xFF` low byte first and require manufacturer `0x004D` and model `0x0007`. | [MAX8713](https://www.analog.com/media/en/technical-documentation/data-sheets/max8713.pdf) |

### PMBus controller identities

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `ADP1053` | `0x60–0x65`, `0x67` | Read one-byte PMBus blocks from `MFR_ID` (`0x99`) and `MFR_MODEL` (`0x9A`). Require count and data pairs `01 41` and `01 53`. | [Analog Devices ADP1053](https://www.analog.com/media/en/technical-documentation/data-sheets/adp1053.pdf) |
| `ISL73849` | `0x11–0x14`, `0x16`, `0x18` | Read Word from `0xAD` and require `0x3849` (wire bytes `49 38`). The ISL73849M and ISL73849SLH share the signature. | [Renesas ISL73849M](https://www.renesas.com/en/document/dst/isl73849m-datasheet) · [Renesas ISL73849SLH](https://www.renesas.com/en/document/dst/isl73849slh-datasheet) |
| `IR38060`, `IR38062`, `IR38063`, `IR38064` | `0x10–0x1F` with factory I²C base address | Read native I²C register `0x16` and require `0x30`, `0x32`, `0x33`, or `0x34`, respectively. The programming guide explicitly identifies the part with this read. The separate PMBus block-read path is pending confirmation of its response length. | [Infineon IR3806x programming guide](https://www.infineon.com/assets/row/public/documents/24/57/infineon-ir3806x-programming-guide-additionaltechnicalinformation-en.pdf) · [Infineon address FAQ](https://community.infineon.com/t5/Knowledge-Base-Articles/IR38060-2-3-4-and-IR38163-4-5-series-FAQ/ta-p/437453) |
| `IR38163`, `IR38165`, `IR38363`, `IR38365` | `0x40–0x4F` with factory PMBus base address | PMBus Block Read command `0xAD` must return byte count `0x01` followed by `0x63`, `0x64`, `0x67`, or `0x68`, respectively. The separate low-level I²C interface at factory-base addresses `0x10–0x1F` uses a different command map. | [Infineon family datasheet](https://www.infineon.com/assets/row/public/documents/24/49/infineon-ir38163m-ir38165m-ir38363m-ir38365m-datasheet-datasheet-en.pdf) · [Infineon PMBus command set](https://www.infineon.com/assets/row/public/documents/24/42/infineon-dcdc-pol-pmbus-command-set-ir3816x-ir3826x-ir3836x-applicationnotes-en.pdf) |

ADP1050 and ADP1052 have documented `IC_DEVICE_ID` words of `0x4151` and `0x4152` at command `0xAD`. Their entire documented address range overlaps I²C multiplexers such as the TCA9548A. A command byte can change the enabled channels on an unrelated multiplexer, so these two PMBus probes are deferred. [ADP1050](https://www.analog.com/media/en/technical-documentation/data-sheets/adp1050.pdf) · [ADP1052](https://www.analog.com/media/en/technical-documentation/data-sheets/adp1052.pdf) · [TCA9548A](https://www.ti.com/lit/ds/symlink/tca9548a.pdf)

Hardware validation is pending for the implemented probes.

### Power-management ICs

The ADP1046, ADP1046A and ADP1046AW share device byte `0x3E → 0x46`. Their straps select `0x50–0x55` or `0x57`, all common EEPROM addresses. The datasheets mark the manufacturer and revision registers as debug-only. The probe is deferred because the remaining single byte can match ordinary EEPROM data at an overlapping address. [ADP1046](https://www.analog.com/media/en/technical-documentation/data-sheets/adp1046.pdf) · [ADP1046A](https://www.analog.com/media/en/technical-documentation/data-sheets/adp1046a.pdf) · [ADP1046AW](https://www.analog.com/media/en/technical-documentation/data-sheets/ADP1046AW.pdf)

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `FAN53880` | `0x35` | Read product byte `0x00 → 0x01` with repeated START at the documented default address. | [onsemi FAN53880](https://www.onsemi.com/download/data-sheet/pdf/fan53880-d.pdf) |
| `MAX14690` | `0x28` | Read `ChipId` at `0x00` and require `0x01`. Read `ChipRev` at `0x01` and accept documented revisions `0x02` and `0x03`. | [Analog Devices MAX14690](https://www.analog.com/media/en/technical-documentation/data-sheets/max14690.pdf) |
| `MAX147xx` | `0x2A` | Read `ChipId` at `0x00` and require `0x01`. Read `ChipRev` at `0x01` and accept documented revisions `0x01` and `0x02`. MAX14720 and MAX14750 have overlapping signatures. The datasheet lists `0x2A` for both. | [Analog Devices MAX14720/MAX14750](https://www.analog.com/media/en/technical-documentation/data-sheets/max14720-max14750.pdf) |

Hardware validation is pending for these probes.

### Sensor hub and QST IMU signatures

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `BHA260AB` | `0x28–0x29` | Read Fuser2 product ID `0x1C → 0x89` and revision `0x1D → 0x02` or `0x03`. Both registers are read-only and available without loading hub firmware. | [Bosch BHA260AB](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bha260ab-ds000.pdf) |
| `QMI8658` | `0x6A–0x6B` | Read `WHO_AM_I` at `0x00` and require `0x05`, then require the shared documented revision `0x7C` at `0x01`. QMI8658A and QMI8658C share this signature. | [QST QMI8658A](https://www.qstcorp.com/upload/pdf/202512/13-52-25%20QMI8658A%20Datasheet%20Rev%20D.pdf) · [QST QMI8658C](https://www.qstcorp.com/upload/pdf/202210/13-52-27%20QMI8658C%20Datasheet%20Rev%20A%20%281%29.pdf) |

Hardware validation is pending for these probes.

### Photometric and proximity sensor signatures

| Firmware label | I²C address | Sequence | Manufacturer datasheet |
|---|---|---|---|
| `ADUX1020` | `0x64` | Read two bytes from `0x08` with repeated START, most significant byte first. Require bits 11:0 to equal `0x3FC`; bits 15:12 report the version. | [Analog Devices ADUX1020](https://www.analog.com/media/en/technical-documentation/data-sheets/ADUX1020.pdf) |
| `BH1726` | `0x29` | Read `0x12` with repeated START and require part byte `0x72`. The alternate `0x39` address is excluded because selecting a register there can change PCF8574A outputs. | [ROHM BH1726NUC](https://docs.rs-online.com/adfe/0900766b815eddd0.pdf) |
| `SX9210` | `0x28`, `0x2C` | Read `WHOAMI` at `0xFA` with a repeated START and require `0x20`. Grounding CS2 during reset sets bit 2 of the default address. | [Semtech SX9210](https://www.mouser.com/pdfDocs/Semtech_SX9210_DS.pdf) |
| `VCNL30/40` | `0x40`, `0x41`, `0x51`, `0x60` | Read command `0x0E` with repeated START, low byte first. Require low byte `0x80`. The VCNL3030X01 and VCNL4035X01 list address bits 5:4 equal to `2`, `3`, `1`, or `0`, respectively, in their register summaries. Their detailed tables put the address in bits 7:6 instead, so both documented encodings are accepted. VCNL3036X01 uses `0x41` with a zero high nibble. Bits 3:0 are the version. The probe reports the family. | [VCNL3030X01](https://www.vishay.com/docs/84960/vcnl3030x01.pdf), [VCNL3036X01](https://www.vishay.com/docs/84937/vcnl3036x01.pdf), [VCNL4035X01 and ordering variants](https://www.vishay.com/docs/84251/vcnl4035x01.pdf) |

The NOA1305 exposes manufacturer-documented ID bytes `19 05` at `0x08–0x09` and uses fixed address `0x39`. The automatic probe is deferred because selecting a register at that address could change the outputs on a PCF8574A. [onsemi NOA1305](https://www.onsemi.com/download/data-sheet/pdf/noa1305-d.pdf)

Hardware validation is pending for the implemented probes.

### AKM compass and infrared sensors

These probes select WIA1 at register `0x00` and use the documented repeated-START read to obtain consecutive company and device bytes. No configuration is written.

| OLED label | 7-bit I2C address | WIA1 and WIA2 in wire order | Manufacturer datasheet |
| --- | --- | --- | --- |
| `AK09918` | `0x0C` | `48 0C` | [AK09918C](https://download.mikroe.com/documents/datasheets/AK09918C%20Datasheet.pdf) |
| `AK09919` | `0x0E` | `48 0E` | [AK09919](https://download.mikroe.com/documents/datasheets/AK09919_datasheet.pdf) |
| `AK9752` | `0x64` | `48 14` | [AK9752](https://download.mikroe.com/documents/datasheets/AK9752AE.pdf) |
| `AK9754` | `0x60–0x62`, `0x64–0x66`, `0x68–0x69` | `48 15` | [AK9754](https://media.digikey.com/pdf/Data%20Sheets/AKM%20Semiconductor%20Inc.%20PDFs/AK9754_6-20-18.pdf) |

### Audio and capacitive touch

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `ADAU7118` | `0x14–0x17` | Read the vendor and two device ID registers `0x00`, `0x01`, and `0x02`. Require `0x41`, `0x71`, and `0x18`, respectively. Standalone hardware mode has no I2C interface. | [Analog Devices ADAU7118](https://www.analog.com/media/en/technical-documentation/data-sheets/ADAU7118.pdf) |
| `AT42QT1070` | `0x1B` | Select `0x00`, issue STOP, then read one byte and require `0x2E`. A register read can release a pending CHANGE indication if the status bytes have already returned to their original state. | [Microchip AT42QT1070](https://www.microchip.com/content/dam/mchp/documents/OTH/ProductDocuments/DataSheets/Atmel-9596-AT42-QTouch-BSW-AT42QT1070_Datasheet.pdf) |

### TI analog monitoring and control

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `AMC/AFE` | `0x2C–0x2F`, `0x61–0x62`, `0x64–0x65` | Select `0x6C` and read two bytes with repeated START, high byte first. Require `0x1220`. The signature is shared by AMC7812 and AFE11612-SEP. | [AMC7812](https://www.mouser.com/datasheet/2/405/1/amc7812-3373465.pdf), [AFE11612-SEP](https://www.ti.com/lit/ds/symlink/afe11612-sep.pdf) |
| `AMC7812B` | `0x2C–0x2F`, `0x61–0x62`, `0x64–0x65` | Use the same ID read and require `0x1221`. | [AMC7812B](https://www.mouser.com/datasheet/2/405/1/amc7812b_pdf_3fts_3d1704225313533_26ref_url_3dhttp-3373857.pdf) |

### Analog Devices crosspoint switches

These probes use a one-byte register pointer and a repeated START to read the chip ID. They run after the earlier register-signature probes in the table.

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `ADN4604` | `0x48–0x4B` | Read one byte from `0xFF` and require `0x04`. | [ADN4604](https://www.analog.com/media/en/technical-documentation/data-sheets/ADN4604.pdf) |
| `ADN4612` | `0x44–0x47` | Read one byte from `0xFF` and require `0x12`. | [ADN4612](https://www.analog.com/media/en/technical-documentation/data-sheets/ADN4612.pdf) |

### Touch probes deferred because of an address collision

The AD7143 and AD7147-1 use the two-byte pointer `00 17` to read the device ID, high byte first. At the same I2C addresses, an AD5241 or AD5242 interprets those bytes as an instruction and a new wiper value. The generic scan therefore skips this transaction. [AD5241/AD5242 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ad5241_ad5242.pdf)

| Catalog model | 7-bit I2C address | Documented ID in bits 15:4 | Manufacturer datasheet |
| --- | --- | --- | --- |
| AD7143 | `0x2E` | `0xE63` | [AD7143](https://www.analog.com/media/en/technical-documentation/data-sheets/ad7143.pdf) |
| AD7147 | `0x2C–0x2F` for the AD7147-1 variant | `0x147` | [AD7147 and AD7147-1](https://www.analog.com/media/en/technical-documentation/data-sheets/ad7147.pdf) |

### Magnetic position and other catalog entries

| Device or family | 7-bit I2C address | Identification or review outcome | Manufacturer datasheet |
| --- | --- | --- | --- |
| `AS5013/N35` | `0x40–0x41` | Read one byte each from `0x0C` and `0x0D`. The AS5013 and N35P112 tables give `0x0C` and `0x0D`, respectively. The tester reports the shared family. | [AS5013](https://download.mikroe.com/documents/datasheets/AS5013_datasheet.pdf), [N35P112](https://cdn.sparkfun.com/datasheets/BreakoutBoards/N35P112_Datasheet_v1_1.pdf) |
| APDS-9500 | `0x73` | Bank 0 ID bytes are `20 76` at `0x00–0x01`. The scan skips the probe because a TCA9548A at `0x73` can interpret the register selector as a channel-control byte. | [APDS-9500](https://www.mouser.com/datasheet/2/678/V02-4584EN_DS_APDS-9500_2016-10-05-1076498.pdf), [TCA9548A](https://www.ti.com/lit/ds/symlink/tca9548a.pdf) |
| AM1815 | — | The AM1815 uses SPI. Its I2C sibling is the AM1805. The catalog's I2C probe cannot identify an AM1815. | [Ambiq AM1815](https://ambiq.com/product/artasie-am1815/) |

### Awinic LED drivers

| Device | 7-bit I2C address | Identification or review outcome | Manufacturer datasheet |
| --- | --- | --- | --- |
| `AW99703` | `0x36` | Read `0x00` and require chip ID `0x03`. The board must hold HWEN high for the device to respond. | [Awinic AW99703](https://doc.awinic.com/doc/202403/4635fa96-003b-4dd8-ad18-b47173a9429f.pdf) |
| `AW2026` | `0x64` | Read `0x00` and require `0x31`. The tester sends only the pointer and reads the ID byte. | [AW2026](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/7E/88/AW2026DNR.pdf) |
| `AW3643`, `AW36413` | `0x63`, `0x6B`, respectively | Read one byte each from `0x00` and `0x0C`. Both require `0x36` and `0x12`. The documented fixed address distinguishes these two models. | [AW3643](https://datasheet.lcsc.com/lcsc/2410121516_AWINIC-Shanghai-Awinic-Tech-AW3643CSR_C506186.pdf), [AW36413](https://manuals.plus/m/dce339a04db5f329335bd07d29b2234bc9c27a63382eb71737f0220720ccc8c9.pdf) |
| `AW36423`, `AW36428` | `0x63` | Read `0x00` and require `0x17`. Read `0x10` and distinguish AW36423 (`0x81`) from AW36428 (`0x98`). | [AW36423](https://atta.szlcsc.com/upload/public/pdf/source/20190701/C401012_AF95752CC8BE1A65CDE7DB7F37475973.pdf), [AW36428](https://cdn.semikey.com/upload/pdfs/ba/97/ba9735bb0f66cd4d2349fef6d7cc78a4.pdf) |
| `AW36514/18` | `0x63` | Read `0x00` and `0x0C`. The AW36514 and AW36518 share read-only IDs `0x30` and `0x0A`. | [AW36514](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/5C/B5/AW36514FCR.pdf), [AW36518](https://uploadcdn.oneyac.com/upload/document/1725611555333_4516.pdf) |
| `AW36515` | `0x63` | Read `0x00` and `0x0C` and require `0x30` and `0x02`. | [AW36515](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/7C/57/Awinic-AW36515FCR.pdf) |
| AW86017 | `0x0C–0x0F` | IC_INFO is `0x03` in the advanced-mode register map. Automatic identification is deferred because the documented normal-mode read is an unaddressed DAC read, and accessing the indexed ID requires changing modes. | [AW86017](https://atta.szlcsc.com/upload/public/pdf/source/20251201/60943D868D84F57BD83F9A1E3AFA3C16.pdf) |
| AW20036, AW20054, AW20072, AW20108 | `0x38–0x3B` | These models share page-zero ID `0x18` at register `0x00`. Automatic identification is deferred because the register selector can change PCF8574A outputs at all four addresses. | [AW20036](https://doc.awinic.com/doc/20230609wm/d0f7b8cc-f93b-4197-a872-2dbbb1075eaa.pdf), [AW20054](https://uploadcdn.oneyac.com/upload/document/1656576950843_9411.pdf), [AW20072](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/DB/01/AW20072QNR.pdf), [AW20108](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/78/9B/Awinic-AW20108QNR.pdf) |

### Logarithmic converter and SMSC touch controller

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `ADL5308` | `0x6C` | Read register `0x01` and require chip ID `0x6D`. | [ADL5308](https://www.analog.com/media/en/technical-documentation/data-sheets/adl5308.pdf) |
| `CAP1014` | `0x28`, `0x2C` | Use SMBus Read Byte to check product ID `0x2D` at `0xFD` and vendor ID `0x5D` at `0x08`. | [SMSC CAP1014 datasheet](https://dtsheet.com/doc/707811/smsc-cap1014), [Microchip ordering data](https://ww1.microchip.com/downloads/en/DeviceDoc/1014db.pdf) |

### Bosch BMI160

At `0x68` or `0x69`, require chip ID `0xD1` from register `0x00`. Confirm that the little-endian 24-bit sensor clock at `0x18–0x1A` advances over a 2 ms sample interval. Bosch specifies a clock tick near 39 µs in all three power modes. The firmware accepts a wider 25–60 µs window to allow for bus timing and takes a third sample if needed. The advancing clock distinguishes a matching ID byte from static RTC RAM at the same address. No mode or configuration changes are required. [Bosch BMI160 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi160-ds000.pdf)

### Clock, optical, and haptic ICs

| Model | 7-bit I2C address | Identification or review outcome | Manufacturer datasheet |
| --- | --- | --- | --- |
| BOS1921, BOS1931 | `0x44` at power-on | Read two bytes directly in legacy I2C mode. The default `COMM.RDADDR` selects `CHIP_ID` at `0x1E`. Bits 11:0 identify BOS1921 (`0x781`) or BOS1931 (`0x78B`). The upper nibble must be a documented revision from 1 to 3. A changed read selector or dynamic I3C address can prevent detection. The scan does not write COMM or issue a wake command. | [Boréas BOS1921/BOS1931](https://www.mouser.com/datasheet/2/1121/Boreas_02_27_2025_BOS19_Datasheet-3570703.pdf) |
| AD9528 | `0x54`, `0x55` | Access uses a two-byte register selector. At both addresses a 24XX02-style EEPROM can treat the second selector byte as data. The generic scan skips this probe. | [AD9528](https://www.analog.com/media/en/technical-documentation/data-sheets/ad9528.pdf), [Microchip 24LC02B](https://www.microchip.com/en-us/product/24LC02B) |
| ADPD4001 | `0x24` at power-on | The low byte of the 16-bit ID at `0x08` is `0xC0`. A PCF8574 at the default address can treat the register selector as new output data. The generic scan skips this probe. | [ADPD4000/ADPD4001](https://www.analog.com/media/en/technical-documentation/data-sheets/adpd4000-4001.pdf), [TI PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### TI SMBus redrivers and mux/buffers

In SMBus target mode, the documented address pin combinations give 7-bit addresses `0x58–0x67`. Read one byte from `0x51` using SMBus Read Byte. The upper three bits encode the version and the lower five encode the ID. The tester checks the entire byte and uses family labels wherever that byte is shared.

| OLED label | Value | Models and TI datasheets |
| --- | --- | --- |
| `TI MB203` | `0x46` | [DS100MB203](https://www.ti.com/lit/ds/symlink/ds100mb203.pdf), [DS125MB203](https://www.ti.com/lit/ds/symlink/ds125mb203.pdf) |
| `TI RD44` | `0x44` | [DS125BR401](https://www.ti.com/lit/ds/symlink/ds125br401.pdf), [DS80PCI402](https://www.ti.com/lit/ds/symlink/ds80pci402.pdf) |
| `DS125BR401A` | `0x84` | [DS125BR401A](https://www.ti.com/lit/ds/symlink/ds125br401a.pdf) |
| `TI RD45` | `0x45` | [DS125BR800](https://www.ti.com/lit/ds/symlink/ds125br800.pdf), [DS80PCI800](https://www.ti.com/lit/ds/symlink/ds80pci800.pdf) |
| `DS125BR800A` | `0x65` | [DS125BR800A](https://www.ti.com/lit/ds/symlink/ds125br800a.pdf) |
| `TI RD85` | `0x85` | [DS125BR820](https://www.ti.com/lit/ds/symlink/ds125br820.pdf), [DS80PCI810](https://www.ti.com/lit/ds/symlink/ds80pci810.pdf) |

### TI DS160PR, DS320PR, and TDP redrivers

The generic scan skips `0x20–0x27` because a PCF8574 at those addresses can treat the register selector as new output data. [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)

| OLED label | 7-bit I2C address | Identification probe | TI datasheets |
| --- | --- | --- | --- |
| `TI PR/TDP` | `0x18–0x1F`, `0x28–0x37` | Require `0xF1 & 0xFE == 0x28` and bits 3:1 of `0xF0` equal to `001b` or `011b`. Several datasheets disagree between the description and bit-reset columns for the least significant bits of these IDs, so the tester accepts both documented patterns under one family label. Some listed models use only the even addresses within these ranges. | [DS160PR410-Q1](https://www.ti.com/lit/ds/symlink/ds160pr410-q1.pdf), [DS320PR1601](https://www.ti.com/lit/ds/symlink/ds320pr1601.pdf), [DS320PR410](https://www.ti.com/lit/ds/symlink/ds320pr410.pdf), [DS320PR810](https://www.ti.com/lit/ds/symlink/ds320pr810.pdf), [DS320PR822](https://www.ti.com/lit/ds/symlink/ds320pr822.pdf), [TDP2004](https://www.ti.com/lit/ds/symlink/tdp2004.pdf), [TDP2044](https://www.ti.com/lit/ds/symlink/tdp2044.pdf) |
| `TDP20MB421` | `0x18–0x1F` | Require `0x29` from `0xF1` and `101b` in bits 3:1 of `0xF0`. | [TDP20MB421](https://www.ti.com/lit/ds/symlink/tdp20mb421.pdf) |

### TI DS250DF810 and DS280DF810 retimers

The probe reads global identity registers in SMBus target mode at `0x18–0x1F`. It skips the alternate addresses `0x20–0x27` because a PCF8574 could treat the register selector as new output data. No channel selection or configuration write is required.

| OLED label | Identification probe | TI datasheet |
| --- | --- | --- |
| `DS250DF810` | Require `0xFE = 0x03`, `0xF0 = 0x32`, and `0xF1 = 0x10`. | [DS250DF810](https://www.ti.com/lit/ds/symlink/ds250df810.pdf) |
| `DS280DF810` | Require `0xFE = 0x03`, low nibble of `0xEF = 0xC`, `0xF0 = 0x31`, and `0xF1 = 0x13`. | [DS280DF810](https://www.ti.com/lit/ds/symlink/ds280df810.pdf) |

### Dallas and Maxim optical controllers

The listed device ID lives in memory table `0x02`. The datasheets specify password-level read access, with limited alternatives on certain models when a lower password level and a table-access bit are enabled. The generic scan leaves these entries deferred because the same register offset can return unrelated data from the currently selected table, and selecting a table on an unidentified responder can write to another device at that address.

| Model | Table 0x02 register | Device ID | Manufacturer datasheet |
| --- | --- | --- | --- |
| DS1863 | `0x86` | `0x63` | [DS1863](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1863.pdf) |
| DS1865 | `0x86` | `0x65` | [DS1865](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1865.pdf) |
| DS1873 | `0xCE` | `0x73` | [DS1873](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1873.pdf) |
| DS1874 | `0xCE` | `0x74` | [DS1874](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1874.pdf) |
| DS1875 | `0x86` | `0x75` | [DS1875](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1875.pdf) |
| DS1876 | `0x86` | `0x76` | [DS1876](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1876.pdf) |
| DS1877 | `0x86` | `0x77` | [DS1877](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1877.pdf) |
| DS1878 | `0xCE` | `0x78` | [DS1878](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1878.pdf) |

### Additional temperature sensors

| Model | 7-bit I2C address | Identification or review outcome | Manufacturer datasheet |
| --- | --- | --- | --- |
| `MAX30208` | `0x50–0x53` | Read `0xFF` with repeated START and require the part identifier `0x30`. Registers `0x31–0x36` hold a factory-set unique ID and are not compared. | [MAX30208](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30208.pdf) |
| STTS22H | `0x38`, `0x3C`, `0x3E`, `0x3F` | WHOAMI at `0x01` reads `0xA0`. The scan skips this probe because all four addresses overlap the PCF8574A output latch. The tester also uses `0x3C` for its internal OLED. | [STTS22H](https://www.st.com/resource/en/datasheet/stts22h.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |

### Vishay low-power proximity sensors

| OLED label | 7-bit I2C address | Identification probe | Manufacturer references |
| --- | --- | --- | --- |
| `VCNL36687S` | `0x60` | Read two bytes from `0xF4`, low byte first, and require `88 05` in wire order. | [VCNL36687S](https://www.vishay.com/docs/84907/vcnl36687s.pdf) |
| `VCNL3682x` | `0x60` | Read two bytes from `0xFA`, low byte first. Require low byte `0x26` and upper nibble of the high byte zero. The low nibble of the high byte is a version code. VCNL36821S, VCNL36825T, and VCNL36826S share this signature. | [VCNL36821S](https://www.vishay.com/docs/80178/designingvcnl36821s.pdf), [VCNL36825T](https://www.vishay.com/docs/80235/vcnl36825t.pdf), [VCNL36826S](https://www.vishay.com/docs/84964/vcnl36826s.pdf) |

### Additional Microchip, Vishay, and ST sensors

| Model or OLED label | 7-bit I2C address | Identification or review outcome | Manufacturer references |
| --- | --- | --- | --- |
| `AT30TS01` | `0x18–0x1F` | Select `0x07`, then read the 16-bit device ID high byte first. Require high byte `0x32`. The low byte is the device revision. | [Microchip AT30TS01](https://www.mouser.com/datasheet/2/268/microchip_technology_mchp_s_a0001400554_1-1738106.pdf) |
| `VCNL401/2` | `0x13` | Read `0x81` and require product ID `2` in bits 7:4. VCNL4010, VCNL4020 and VCNL4020X01 share this ID. Bits 3:0 encode revision. | [VCNL4010](https://www.vishay.com/docs/84138/designingvcnl4010.pdf), [VCNL4020](https://www.vishay.com/docs/83476/vcnl4020.pdf), [VCNL4020X01](https://www.vishay.com/docs/84177/vcnl4020x01.pdf) |
| VD6283 | `0x20` at power-on | DEV_ID at `0x00` is `0x70`. The datasheet's `0x40` is the eight-bit write address. The generic probe is deferred because the register selector can change all outputs on a PCF8574 at `0x20`. | [ST VD6283TX](https://atta.szlcsc.com/upload/public/pdf/source/20221107/6EBD33A00CE513887712A14B92AACE8C.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Semtech and Silicon Labs sensors

| Model or OLED label | 7-bit I2C address | Identification or review outcome | Manufacturer datasheet |
| --- | --- | --- | --- |
| `SX87x` | `0x4C` | Read `0x20` and require `0x33`. The SX8733, SX8743 and SX8744 share this device ID. The probe leaves their writable interface and operating mode settings intact. | [Semtech SX8733/SX8743/SX8744](https://datasheet4u.com/pdf/700021/SX8744.pdf) |
| `SX9310` | `0x28` | Read `0x42` with repeated START and require `0x01`. The detector uses the standard factory address. | [Semtech SX9310](https://cdck-file-uploads-europe1.s3.dualstack.eu-west-1.amazonaws.com/arduino/original/3X/f/9/f934129e2532867b165351e8ec56aeb3bc480c88.pdf) |
| Si7060 | `0x30–0x33` | Register `0xC0` holds chip ID `1` in bits 7:4 and a revision in bits 3:0. Reliable identification from sleep requires a wake sequence. Waking reloads defaults except where the datasheet provides retention, so no additional wake-and-read probe is added. | [Silicon Labs Si7060](https://www.silabs.com/documents/public/data-sheets/si7060-datasheet.pdf) |

### Lite-On light sensor probes deferred at expander addresses

| Models | 7-bit I2C address | Documented identification | Manufacturer datasheets |
| --- | --- | --- | --- |
| LTR-507ALS-01, LTR-507ALS-WA | `0x23`, `0x3A`, `0x3B` | `0x86` defaults to `0x91` and `0x87` is manufacturer ID `0x05`. The two variants share the signature. | [LTR-507ALS-01](https://www.mouser.com/datasheet/2/239/lite-on_lite-s-a0000286413-1-1749818.pdf), [LTR-507ALS-WA](https://pese.oss-cn-shenzhen.aliyuncs.com/pdfs/2008052304_Lite-On-LTR-507ALS-WA_C710246.pdf) |
| LTR-X140A | `0x23` | `0x86` defaults to `0x1C` and `0x87` is manufacturer ID `0x05`. | [LTR-X140A](https://optoelectronics.liteon.com/upload/download/DS86-2020-0009/LTR-X140A%20V1.5%20Final%20datasheet.PDF) |
| LTR-X1503, LTR-X150P | `0x23` | Part and revision register `0xB3` defaults to `0x9C` on both variants. | [LTR-X1503](https://optoelectronics.liteon.com/upload/download/DS86-2021-0015/LTR-X1503%20Final%201.3.PDF), [LTR-X150P](https://optoelectronics.liteon.com/upload/download/DS86-2021-0040/LTR-X150P%20Final-Rev1.2.PDF) |

The generic scan skips these transactions because the pointer byte can instead drive the output latch of a PCF8574 at `0x23` or a PCF8574A at `0x3A` or `0x3B`. [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf)

### Sensortek proximity sensors

Select register `0x3E`, issue STOP, then read one byte and compare the documented read-only product ID.

| OLED label | 7-bit I2C address | Product ID | Manufacturer datasheet |
| --- | --- | --- | --- |
| `STK3331A` | `0x47` | `0x5E` | [STK3331A](https://datasheet.lcsc.com/lcsc/2101081835_SENSORTEK-STK3331-A_C966920.pdf) |
| `STK3337X` | `0x47` | `0x5F` | [STK3337X](https://datasheet.lcsc.com/datasheet/pdf/104450e905cf3e92ab56a8afe934bcc3.pdf?productCode=C966923) |
| `STK33B62` | `0x48` | `0x52` | [STK33B62](https://atta.szlcsc.com/upload/public/pdf/source/20250626/67312CD81138602067C6AB8F05E8F618.pdf) |

### GMT and Silicon Standard thermal monitors

At `0x4C`, use SMBus Read Byte to require `0x47` from `0xFE` and `0x01` from `0xFF`. The two manufacturers document the same pair for G781 and SS8018, so the tester displays `G781/8018`. [GMT G781](https://mobilluk.com.ua/wp-content/uploads/2024/09/G781.pdf), [Silicon Standard SS8018](https://dtsheet.com/doc/709626/ssc-ss8018tr)

### TI charger and NXP PF3000 power management IC

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `BQ25720` | `0x09` | SMBus Read Word at `0xFE` and `0xFF` must yield manufacturer ID `0x0040` and device ID `0x00E1`. The words arrive least significant byte first. TI documents `0x00E1` for this part. | [BQ25720](https://www.ti.com/lit/ds/symlink/bq25720.pdf) |
| `PF3000` | `0x08–0x0F` | Read `0x00` and require family nibble `3` and device nibble `0`. The address may be programmed. The common hard-wired ID identifies the PF3000 family across catalog ordering codes and OTP presets. | [PF3000](https://www.nxp.com/docs/en/data-sheet/PF3000.pdf) |

### Infineon regulator and onsemi power monitor

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `IR38164` | `0x40–0x4F` with the default PMBus base and strap offsets | PMBus Block Read command `0xAD` expects count `1` and device ID `0x6D`. The separate raw I2C interface at default-base addresses `0x10–0x1F` uses a different register interface. | [IR38164](https://www.infineon.com/assets/row/public/documents/24/49/infineon-ir38164m-ds-en.pdf) |
| `NCP45495` | `0x34–0x37` | Read `0x00` and `0x01` with repeated START and require vendor ID `0x4F` and device ID `0x2D`. | [NCP45495](https://www.onsemi.com/pdf/datasheet/ncp45495-d.pdf) |

### onsemi NCP63xx buck regulators

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `NCP6335x` | `0x10`, `0x14`, `0x18`, `0x1C` | Require `0x10` in product ID register `0x03`. NCP6335 and NCP6335G share this ID and address set. | [NCP6335](https://media.digikey.com/pdf/Data%20Sheets/ON%20Semiconductor%20PDFs/NCP6335.pdf), [NCP6335G](https://www.onsemi.com/download/data-sheet/pdf/ncp6335g-d.pdf) |
| `NCP6336BS` | `0x1C` | Require production product ID `0x1F` in `0x03` and feature ID `0x08` or `0x09` in `0x05`, as documented for the two default configurations. | [NCP6336BS](https://datasheet.ersaelectronics.com/static/datasheets/onsemi/onsemi-ncp6336bsnfcct1g.pdf) |
| `NCP6343` | `0x10`, `0x14`, `0x18`, `0x1C` | Require product ID `0x12` from `0x03` and a zero upper nibble in the feature ID at `0x05`. | [NCP6343](https://www.onsemi.com/download/data-sheet/pdf/ncp6343-d.pdf) |
| `NCV6336` | `0x10`, `0x14`, `0x18`, `0x1C` | Read product ID `0x15` at `0x03` and require zero in the low nibble of feature register `0x05` for the documented configuration. | [NCV6336BM](https://www.onsemi.com/download/data-sheet/pdf/ncv6336bm-d.pdf) |
| `NCV6356` | `0x10`, `0x14`, `0x18`, `0x1C`, `0x60`, `0x64`, `0x68`, `0x6C` | Read `0x03-0x04` with repeated START and require product ID `0x20` and final-silicon revision `0x01`. The configuration table and register maps confirm `0x20` despite the conflicting binary text in Table 16. The probe covers the documented C, B and Q configurations and factory address options. | [NCV6356](https://www.onsemi.com/pdf/datasheet/ncv6356-d.pdf) |
| `NCV91300` | `0x10`, `0x14`, `0x18`, `0x1C`, `0x60`, `0x64`, `0x68`, `0x6C` | Read `0x06-0x07` with repeated START for product and revision bytes `93 85`. Require feature ID nibble `1` at `0x08` for the documented configuration. | [NCV91300](https://www.onsemi.com/download/data-sheet/pdf/ncv91300-d.pdf) |

### Analog Devices power sequencer

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `LTC2937` | `0x37`, `0x40-0x51` | SMBus Read Word command `0x31` returns the read-only device ID `0x2937` as wire bytes `37 29`. The scan skips `0x38-0x3F` because selecting the command can change PCF8574A outputs. | [LTC2937](https://www.analog.com/media/en/technical-documentation/data-sheets/LTC2937.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |

### onsemi multiphase controllers

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `ON ID74` | `0x30`, `0x40`, `0x50` | Read `0x27` and `0x28` separately with repeated START. Require `1A 74`, shared by NCP81274, NCV81274, NCV81275 and NCV81275A. | [NCP81274](https://www.onsemi.com/pdf/datasheet/ncp81274-d.pdf), [NCV81274](https://www.onsemi.com/download/data-sheet/pdf/ncv81274-d.pdf), [NCV81275](https://www.onsemi.com/download/data-sheet/pdf/ncv81275-d.pdf), [NCV81275A](https://www.onsemi.com/pdf/datasheet/ncv81275a-d.pdf) |
| `ON ID76` | `0x30`, `0x40`, `0x50` | Read `0x27` and `0x28` separately with repeated START. Require `1A 76`, shared by NCP81276, NCV81277, NCV81277A and NCV81277D. | [NCP81276](https://www.onsemi.com/pdf/datasheet/ncp81276-d.pdf), [NCV81277](https://www.onsemi.com/download/data-sheet/pdf/ncv81277-d.pdf), [NCV81277A](https://www.onsemi.com/pdf/datasheet/ncv81277a-d.pdf), [NCV81277D](https://www.onsemi.com/download/data-sheet/pdf/ncv81277d-d.pdf) |

The scan skips both families at `0x20` because a PCF8574 there can treat a register selector as new output data. [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)

The NCP4206 and NCP4208 share manufacturer byte `0x41` at command `0x99` and model word `0x0208` at `0x9A`. Both are deferred because the command bytes can drive the output latch of a PCF8574 at their address `0x20`. [NCP4206](https://www.onsemi.com/download/data-sheet/pdf/ncp4206-d.pdf), [NCP4208](https://www.onsemi.com/download/data-sheet/pdf/ncp4208-d.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)

### onsemi multichannel PMICs

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `NCP6914` | `0x10` | Read `0x31-0x32` and `0x33` with repeated START. Require documented product, revision and feature bytes `03 00 00`. Other revision or fuse patterns are outside this probe. | [NCP6914](https://www.onsemi.com/download/data-sheet/pdf/ncp6914-d.pdf) |
| `NCP6922C` | `0x14`, `0x18` | Read `0x11-0x12` with repeated START. Match `0C 3B` at `0x14` or `0C 3C` or `0C 2C` at `0x18` for the B, C and D configurations. The probe runs before table entries that might read the PMIC's clear-on-read interrupt registers. | [NCP6922C](https://www.onsemi.com/pdf/datasheet/ncp6922c-d.pdf) |

### Maxim PMIC and USB-C controller

| Device | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `MAX77818` | `0x66`, `0x6E` | Read the top-level PMIC ID register `0x20` with repeated START and require `0x23`. The catalog also lists fuel-gauge and charger addresses, which use separate register maps. | [MAX77818](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX77818.pdf) |
| MAX77958 | `0x25-0x27` | USB-C register `0x00` holds device ID `0x58`. The generic scan defers the probe because the selector can change PCF8574 outputs at all three addresses. | [MAX77958](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX77958.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Video decoder and USB power switches

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `TVP5150x` | `0x5C-0x5D` | Select `0x80`, issue STOP, then read the two device ID bytes `51 50`. The ID is shared by TVP5150, TVP5150A and TVP5150AM1. The AM1 register map lists `50` for `0x81` despite a conflicting caption. | [TVP5150](https://www.ti.com/lit/ds/symlink/tvp5150.pdf), [TVP5150A](https://www.ti.com/lit/ds/symlink/tvp5150a.pdf), [TVP5150AM1](https://www.ti.com/lit/ds/symlink/tvp5150am1.pdf) |
| `SNx5DP149` | `0x5B-0x5E` | Read eight bytes directly. The device starts at `0x00` and returns ASCII `DP149` followed by three spaces. SN65DP149 and SN75DP149 share the ID. | [TI datasheet](https://www.ti.com/lit/ds/symlink/sn65dp149.pdf#page=31) |
| `SNx5DP159` | `0x5B-0x5E` | Read `0x00-0x07` with repeated START and check for ASCII `DP159` followed by three spaces. SN65DP159 and SN75DP159 share the ID. | [TI datasheet](https://www.ti.com/lit/ds/symlink/sn65dp159.pdf#page=35) |
| `SAA710x` | `0x44` | Read `0x1C` and `0x00[7:5]` with repeated START at the encoder address. Chip ID `0x02/0x03` and version `2` cover SAA7102/7103 and SAA7108E/7109E. Chip ID `0x04/0x05` and version `5` cover SAA7104E/7105E and SAA7108AE/7109AE. The decoder addresses `0x20/0x21` use a separate register map. | [SAA7102 SAA7103](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/868/SAA7102_SAA7103_4.pdf), [SAA7104E SAA7105E](https://www.mouser.com/datasheet/2/302/nxp_saa7104e_saa7105e-1189077.pdf), [SAA7108E SAA7109E](https://media.digikey.com/pdf/Data%20Sheets/NXP%20PDFs/SAA7108E%2CSAA7109E.pdf), [SAA7108AE SAA7109AE](https://www.manuallib.com/download/pdf12/PHILIPS-SAA7108AE--SAA7109AE-HD-CODEC-MANUAL.PDF) |
| `TVP5147x` | `0x5C-0x5D` | Read the two device ID bytes from `0x80`. Expected `51 47`. Shared by TVP5147 and TVP5147M1. Read with repeated START. | [TVP5147](https://www.ti.com/lit/ds/symlink/tvp5147.pdf), [TVP5147M1](https://www.ti.com/lit/ds/symlink/tvp5147m1.pdf) |
| `TVP5151` | `0x5C-0x5D` | Read the two device ID bytes from `0x80`. Expected `51 51`. Issue STOP after selecting the register. | [TVP5151](https://www.ti.com/lit/ds/symlink/tvp5151.pdf) |
| `TVP5154x` | `0x5C-0x5F` | Read the two device ID bytes from `0x80`. Expected `51 54`. Shared by TVP5154 and TVP5154A. Issue STOP after selecting the register. Detection requires a decoder core to be read-enabled by the host. The tester leaves the selection unchanged. | [TVP5154](https://www.ti.com/lit/ds/symlink/tvp5154.pdf), [TVP5154A](https://www.ti.com/lit/ds/symlink/tvp5154a.pdf) |
| `TVP5160` | `0x5C-0x5F` | Read `0x80 = 0x51` and `0x81 = 0x60` in separate register reads with repeated START. | [TVP5160](https://www.ti.com/lit/ds/symlink/tvp5160.pdf) |
| `TVP9900` | `0x5C-0x5D` | Read the two device ID bytes from `0x80`. Expected `00 99`. Issue STOP after selecting the register. The low byte comes first. | [TVP9900](https://media.digikey.com/pdf/Data%20Sheets/Texas%20Instruments%20PDFs/TVP9900_Rev_Sep_2016.pdf) |
| `UCS211x` | `0x56-0x57` | Read `0xFE` and `0xFD` using SMBus Read Byte. Manufacturer `0x5D` and product `0xE1` are shared by UCS2112 and UCS2113. | [UCS2112](https://ww1.microchip.com/downloads/aemDocuments/documents/UNG/ProductDocuments/DataSheets/USB-Dual-Port-Power-Switch-and-Current-Monitor-DS20005424D.pdf), [UCS2113](https://ww1.microchip.com/downloads/en/devicedoc/20005680a.pdf) |
| `UCS2114` | `0x57` | SMBus Read Byte requires manufacturer `0xFE = 0x5D` and product `0xFD = 0xE3`. | [UCS2114](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/UCS2114-Data-Sheet-20005743B.pdf) |
| `UCS2113-C` | `0x56-0x57` | SMBus Read Byte requires manufacturer `0xFE = 0x5D` and product `0xFD = 0xE4`. | [UCS2113-C](https://ww1.microchip.com/downloads/aemDocuments/documents/APID/ProductDocuments/DataSheets/UCS2113-C-Data-Sheet-DS20006466A.pdf) |

The TUSB422 reports vendor ID `0x0451` and product ID `0x0422`. The scan skips its fixed address `0x20` because selecting an ID register there can change PCF8574 outputs. [TUSB422](https://www.ti.com/lit/ds/symlink/tusb422.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)

### Renesas and Richtek power devices

| OLED label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `RAA489118` | `0x09` | For each selector, send STOP before the two-byte read. Command `0xFE` returns wire bytes `49 00`; `0xFF` returns `18 00`. | [RAA489118](https://www.renesas.com/en/document/dst/raa489118-datasheet) |
| `RRB86848` | `0x09` | For each selector, send STOP before the two-byte read. Command `0xFE` returns wire bytes `49 00`; `0xFF` returns `1A 00`. | [RRB86848](https://www.renesas.com/en/document/dst/rrb86848-datasheet) |
| `RT9478` | `0x09`, `0x6B` | Read `0xFE` and `0xFF` with repeated START, low byte first. Require manufacturer `0x001E` and device `0x001C`. | [RT9478](https://www.richtek.com/assets/product_file/RT9478/RT9478_DS-00.pdf) |
| `RT605x` | `0x40-0x4F` | Read `0xFE` and `0xFF` with repeated START, high byte first. Require manufacturer `0x1214` and die bits 15:4 equal to `0x226`. RT6053, RT6056, RTQ6053, RTQ6053B and RTQ6056 share the signature. The INA226 reports the same die number with TI manufacturer ID `0x5449`. | [RT6053](https://www.richtek.com/assets/product_file/RT6053/DS6053-00.pdf), [RT6056](https://www.richtek.com/assets/product_file/RT6056/DS6056-01.pdf), [RTQ6053/RTQ6053B](https://www.richtek.com/assets/product_file/RTQ6053%3DRTQ6053B/RTQ6053_RTQ6053B_DS-02.pdf), [RTQ6056](https://www.richtek.com/assets/product_file/RTQ6056/DSQ6056-03.pdf) |

### Wolfson audio and Renesas wireless power

| Device or label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `WM835x` | `0x1A`, `0x1B`, `0x1E`, `0x1F` | Read `0x00` with repeated START and require high-byte-first ID `0x6143`, shared by WM8350, WM8351 and WM8352. The address options include development-mode configurations. | [WM8350](https://datasheet.octopart.com/WM8350GEB-V-Cirrus-Logic-datasheet-180105535.pdf), [WM8351](https://media.digikey.com/pdf/Data%20Sheets/Cirrus%20Logic%20PDFs/WM8351.pdf), [WM8352](https://www1.futureelectronics.com/doc/WOLFSON%20MICROELECTRONICS/WM8352GEB__V.pdf) |
| P9222-R/RN | `0x61` | Chip ID bytes `22 92` at `0x0000-0x0001`. The scan skips the two-byte selector because an MCP4725 variant at the same address can treat it as a Fast Mode write and change its analog output. | [P9222-R/RN](https://www.renesas.com/en/document/dst/p9222-rrn-datasheet), [MCP4725](https://ww1.microchip.com/downloads/aemDocuments/documents/MSLD/ProductDocuments/DataSheets/MCP4725-Data-Sheet-20002039E.pdf) |

### Nuvoton monitor and Richtek controllers

| Device or label | 7-bit I2C address | Identification probe | Manufacturer datasheet |
| --- | --- | --- | --- |
| `NCT7802Y`, `NCT ID C3` | `0x28-0x2F` | Require `0xFD = 0x50`, `0xFE = 0xC3` and the high nibble of `0xFF` equal to `2`. At `0x2E`, both NCT7511Y and NCT7802Y can return this signature. NCT7802Y IDs are documented in bank zero. The scan does not select a bank. | [NCT7511Y](https://www.nuvoton.com/export/resource-files/Nuvoton_NCT7511Y_Datasheet_V1_0.pdf), [NCT7802Y](https://www.nuvoton.com/export/resource-files/Nuvoton_NCT7802Y_Datasheet_V12.pdf) |
| `RT1719A` | `0x40-0x43` | Read device ID bytes `93 46` from `0x80-0x81` and product ID bytes `19 17` from `0x82-0x83` using repeated START. | [RT1719A](https://www.richtek.com/assets/product_file/RT1719A/RT1719A_DS-00.pdf) |
| `RT3645BE` | `0x60-0x63` | Read `0xFE = 0x45` with repeated START. The product ID is global and needs no page selection. The scan skips `0x20-0x23` because the selector can drive the PCF8574 output latch. | [RT3645BE](https://www.richtek.com/assets/product_file/RT3645BE/RT3645BE_DS-02.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| RT3674AJ, RT3674FE | `0x20-0x23` | Read-only model codes at `0xFC` are `0x03` and `0x01`, respectively. The scan skips both because the register selector can drive the PCF8574 output latch at every strap option. | [RT3674AJ](https://www.richtek.com/content/dam/richtek/data/en/resources/product-specifications/rt36/rt3674aj/product-data-sheets/pdf/RT3674AJ_DS-00.pdf), [RT3674FE](https://www.richtek.com/content/dam/richtek/data/en/resources/product-specifications/rt36/rt3674fe/product-data-sheets/pdf/RT3674FE_DS-00.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### SMSC temperature and Fairchild light sensors

| Device | 7-bit address | Probe and disposition | Manufacturer source |
| --- | --- | --- | --- |
| `EMC1033` | `0x4C–0x4D` | SMBus Read Byte requires manufacturer `0xFE → 0x5D` and product `0xFD → 0x0B`. The scan skips strap options `0x3C–0x3D` because selecting a register can change PCF8574A outputs. | [SMSC EMC1033, Table 1.2 and Sections 3.2 and 5.13–5.14](https://media.digikey.com/pdf/Data%20Sheets/SMSC/EMC1033_DS_Rev1.2.pdf#page=3), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |
| FLD00042, FLD00050 | `0x23` | Shared footprint. Model nibble at `0x86` is `0x8` and manufacturer byte `0x87` is `0x05`. The scan defers this family because the register selector can change PCF8574 outputs. | [Fairchild FLD00042](https://www.mouser.com/datasheet/2/149/FLD00042-93652.pdf), [Fairchild FLD00050](https://www.mouser.com/datasheet/2/149/FLD00050-111683.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Richtek chargers and SG Micro SSD PMIC

| Device | 7-bit address | Probe and disposition | Manufacturer source |
| --- | --- | --- | --- |
| `RT9466` | `0x53` | Read `DEVICE_ID` at `0x40` and require `0x84`. | [Richtek RT9466](https://www.richtek.com/content/dam/richtek/data/en/resources/product-specifications/rt94/rt9466/product-data-sheets/pdf/DS9466-04.pdf#page=31) |
| `RT9467` | `0x5B` | Read `DEVICE_ID` at `0x40` and require `0x95`. | [Richtek RT9467](https://www.richtek.com/assets/product_file/RT9467/RT9467_DS-02.pdf#page=46) |
| `RT9468` | `0x5C` | Read `DEVICE_ID` at `0x40` and require `0xA3`. | [Richtek RT9468](https://www.richtek.com/assets/product_file/RT9468/DS9468-02.pdf#page=34) |
| `SGM260320` | `0x67`, `0x6B` | Read manufacturer `0x13 → 0x42` and device `0x14 → 0x46` with repeated START. These IDs are documented for the -001. The scan skips factory address options `0x25` and `0x27` because the register selector can change PCF8574 outputs. | [SG Micro SGM260320](https://www.sg-micro.com/rect/assets/a1e245a9-2b9e-454c-a9aa-9efae6d16166/SGM260320.pdf#page=42), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

The Richtek checks include the published revision nibble to reduce false matches at shared addresses. Other silicon revisions may be missed. I2C traffic to an RT9467 can service its watchdog. [Richtek-authored RT9467 driver](https://github.com/torvalds/linux/blob/master/drivers/power/supply/rt9467-charger.c)

### Wolfson audio devices

| Device | 7-bit address | Probe and disposition | Manufacturer source |
| --- | --- | --- | --- |
| `WM ID8990` | `0x1A`, `0x1B` | WM8953 and WM8990 share the same family ID. In two-wire mode, select register `0x00`, issue a repeated START, and require wire bytes `89 90`. The selector is the only byte sent in the write phase. | [Wolfson WM8953, Figure 52 and Chip Reset and ID](https://www.rxelectronics.si/datasheet/d9/wm8953ecs-rv.pdf#page=76), [Wolfson WM8990, Figure 83 and Table 80](https://www.mouser.com/datasheet/2/76/WM8990-13430.pdf#page=127) |
| WM9093 | `0x6E` (catalog) | Register `0x00` holds chip ID `0x9093`. Deferred for the standard four-wire connection because Wolfson specifies a 1.8–2.7 V control interface and lists 3.3 V as an absolute maximum for SDA and SCL. | [Wolfson WM9093, electrical limits and Table 34](https://www.electronicsdatasheets.com/download/2132.pdf?format=pdf#page=6) |

### AKM three-axis Hall sensors

| Device | 7-bit address | Probe | Manufacturer source |
| --- | --- | --- | --- |
| `AK09970N` | `0x0C`, `0x0D` | Select `0x00`, issue a repeated START, and read the first two bytes of the ID register. Require `48 C0`. | [AKM AK09970N, Sections 11.2.3 and 12.2–12.3](https://download.mikroe.com/documents/datasheets/AK09970N-E-00.pdf#page=30) |
| `AK09973D` | `0x10`, `0x11` | Use the same read and require `48 C1`. | [AKM AK09973D, Sections 11.1.3 and 12.2–12.3](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/4170/AK09973D_Sep2020.pdf#page=31) |

### TI capacitance and inductance converters

At either strap address, read each 16-bit ID with a repeated START and the most significant byte first. Require manufacturer register `0x7E = 0x5449`. The two ID pairs identify groups spanning both capacitance and inductance converters, so the OLED purpose is `SENSE`.

| OLED label | 7-bit address | Shared device ID at `0x7F` | Manufacturer sources |
| --- | --- | --- | --- |
| `TI LC3054` | `0x2A`, `0x2B` | `0x3054` for FDC2112/FDC2114 and LDC1312/LDC1314, including the documented Q1 variants. | [FDC211x](https://www.ti.com/lit/ds/symlink/fdc2214.pdf#page=38), [FDC211x-Q1](https://www.ti.com/lit/ds/symlink/fdc2214-q1.pdf), [LDC131x](https://www.ti.com/lit/ds/symlink/ldc1314.pdf#page=30), [LDC131x-Q1](https://www.ti.com/lit/ds/symlink/ldc1314-q1.pdf#page=38) |
| `TI LC3055` | `0x2A`, `0x2B` | `0x3055` for FDC2212/FDC2214 and LDC1612/LDC1614, including the documented Q1 variants. | [FDC221x](https://www.ti.com/lit/ds/symlink/fdc2214.pdf#page=38), [FDC221x-Q1](https://www.ti.com/lit/ds/symlink/fdc2214-q1.pdf), [LDC161x](https://www.ti.com/lit/ds/symlink/ldc1614.pdf#page=33), [LDC161x-Q1](https://www.ti.com/lit/ds/symlink/ldc1614-q1.pdf#page=39) |

### TDK InvenSense ICM-20948

| Device | 7-bit address | Probe | Manufacturer sources |
| --- | --- | --- | --- |
| `ICM-20948` | `0x68`, `0x69` | Read `REG_BANK_SEL` at `0x7F` and require bits 5:4 to be zero. In user bank 0, read `WHO_AM_I` at `0x00` and require `0xEA`. Both reads use repeated START. The scan leaves the bank unchanged, so a device already in another bank can be missed. | [TDK ICM-20948, Sections 6.3, 8.1 and 8.65](https://invensense.tdk.com/wp-content/uploads/2021/07/DS-000189-ICM-20948-v1.4.pdf#page=36) |

Use a breakout with onboard 3.3 V I2C level shifting. The bare chip's VDDIO operating range is 1.71–1.95 V. [TDK electrical specifications](https://invensense.tdk.com/wp-content/uploads/2021/07/DS-000189-ICM-20948-v1.4.pdf), [Adafruit level-shifted breakout](https://www.adafruit.com/product/4554), [SparkFun level-shifted breakout](https://learn.sparkfun.com/tutorials/sparkfun-9dof-imu-icm-20948-breakout-hookup-guide)

### TI video bridge and programmable PMIC

| Device | 7-bit address | Probe | Manufacturer sources |
| --- | --- | --- | --- |
| `DS90UR910` | `0x36`, `0x37` | Read two bytes from `0x30` and two from `0x32` with repeated START. Require `5F 55 52 39`, the first four read-only ID characters. The scan omits `0x3C` and `0x3D` because selecting a register can change PCF8574A outputs. | [TI DS90UR910-Q1](https://www.ti.com/lit/ds/symlink/ds90ur910-q1.pdf#page=24), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |
| `TPS6521905` | `0x30` | Match the documented factory configuration with three repeated-START reads. Require `0x00[7:6] = 2`, `0x01 = 0x05`, and `0x26[6:0] = 0x30`. A reprogrammed address or CRC-enabled interface can prevent detection. | [TI TPS6521905-Q1, Figure 6-9 and Sections 6.6 and 6.8](https://www.ti.com/lit/ds/symlink/tps6521905-q1.pdf#page=64) |

### onsemi USB switches and port controllers

| Device | 7-bit address | Probe and disposition | Manufacturer sources |
| --- | --- | --- | --- |
| `FUSB303` | `0x31` | With repeated START, read version nibble `0x01[7:4] = 1` and device type `0x02 = 0x01`. The scan skips strap address `0x21` because selecting a register can change PCF8574 outputs. | [onsemi FUSB303, Figure 6 and Tables 4, 13 and 14](https://www.onsemi.com/download/data-sheet/pdf/fusb303-d.pdf#page=13), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `FSA4480` | `0x42`, `0x43` | Read `0x00` with repeated START and require the published vendor, version and revision byte `0x09`. Other revisions may be missed. | [onsemi FSA4480, Tables 8 and 9 and Figure 7](https://www.onsemi.com/pdf/datasheet/fsa4480-d.pdf#page=12) |
| FSA9285 | `0x25` (catalog) | The datasheet documents version bits `0x01[7:3] = 2`. The scan defers the probe because a register selector can change PCF8574 outputs at the catalog address. | [Fairchild FSA9285, Table 7](https://www.onsemi.com/pdf/datasheet/fsa9285-d.pdf#page=19), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Everest audio codecs and ESS DACs

| OLED label | 7-bit address | Probe | Manufacturer sources |
| --- | --- | --- | --- |
| `ES831x` | `0x18`, `0x19` | ES8311 and ES8312 share `0xFD = 0x83` and `0xFE = 0x11`. Read each byte with repeated START. | [Everest ES8311](https://manuals.plus/m/ef8f40d13122edc2fd741aaff41fee7591664729fdc982b06e1b33881ebe0485), [Everest ES8312](https://datasheet.lcsc.com/lcsc/2410121612_Everest-semi-Everest-Semiconductor-ES8312_C5145125.pdf#page=29) |
| `ES8327` | `0x18`, `0x19` | Read `0xFD = 0x83` and `0xFE = 0x26` with repeated START. | [Everest ES8327](https://static.chipdip.ru/lib/574/DOC043574666.pdf#page=45) |
| `ES8389` | `0x10–0x13` | Read `0xFD = 0x83` and `0xFE = 0x89` with repeated START. The ID registers are in the PVDD domain and need no power-control write. | [Everest ES8389](https://atta.szlcsc.com/upload/public/pdf/source/20250902/D83DF6C36B2B03B18C523F480A71BD56.pdf#page=38) |
| `ES9081` | `0x48–0x4B` | Read `0xE1 = 0x73` with repeated START. | [ESS ES9081, Figure 4](https://www.esstech.com/wp-content/uploads/2024/09/ES9081_DS_v0.2.1.pdf#page=11) |
| `ES9082` | `0x48–0x4B` | Read `0xE1 = 0x70` with repeated START when the device is strapped for I2C software mode. | [ESS ES9082, Table 3 and Figure 5](https://www.esstech.com/wp-content/uploads/2025/08/ES9082_DS_v0.3.0.pdf#page=15) |

### Fintek GPIO and VID controllers

At either strap address, send each index as a separate pointer write ending in STOP, then read one byte with a new START. Require vendor registers `0x5D = 0x19`, `0x5E = 0x34`, and chip ID high byte `0x5A = 0x03`.

| OLED label | 7-bit address | Chip ID low byte at `0x5B` | Manufacturer sources |
| --- | --- | --- | --- |
| `F75111` | `0x37`, `0x4E` | `0x00` | [Fintek F75111, Sections 6.2–6.3 and 7.51–7.54](https://www.electronicsdatasheets.com/download/534cf560e34e2406135f4673.pdf?format=pdf#page=39) |
| `F7512x` | `0x37`, `0x4E` | `0x01` for F75121 and F75122 | [Fintek F75121](https://www.recomb-omsk.ru/published/SC/html/scripts/doc/F75121.pdf#page=38), [Fintek F75122](https://dtsheet.com/doc/637716/fintek-f75122rg) |

### Backlight driver and battery monitor

| Device | 7-bit address | Probe and disposition | Manufacturer sources |
| --- | --- | --- | --- |
| `MAX25014` | `0x6F` | Read ID `0x00 = 0x24`, revision nibble `0x01[3:0] = 0`, and reset-state dimming byte `0x04 = 0xFF`. The latter rejects a matching time from an MCP7940N, whose date register at `0x04` has unimplemented upper bits. This is a reset-state heuristic, so a configured driver can be missed. The scan omits `0x69`, where the BMI270 shares the `0x00 = 0x24` ID. | [Maxim MAX25014](https://www.analog.com/media/en/technical-documentation/data-sheets/max25014.pdf#page=28), [Microchip MCP7940N](https://ww1.microchip.com/downloads/en/DeviceDoc/20005010H.pdf), [Bosch BMI270 driver](https://github.com/boschsensortec/BMI270-Sensor-API) |
| STC3100 | `0x70–0x77` | The ID block begins at `0x18` with `0x10`, followed by six unit-specific bytes and a CRC-8. Deferred because the `0x18` selector can change enabled channels on an overlapping TCA9548A multiplexer. STM's reference driver confirms the part byte. | [ST STC3100](https://www.st.com/resource/en/datasheet/stc3100.pdf#page=11), [ST reference driver](https://github.com/st-sw/STC3100_GenericDriver/blob/master/src/stc3100.c), [TI TCA9548A](https://www.ti.com/lit/ds/symlink/tca9548a.pdf#page=16) |

### Maxim optical sensors and Vishay color sensors

| OLED label | 7-bit address | Probe | Manufacturer sources |
| --- | --- | --- | --- |
| `MAX3010x` | `0x57` | MAX30101, MAX30102 and MAX30105 share read-only part ID `0xFF = 0x15`. Read it with repeated START. | [MAX30101](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX30101.pdf), [MAX30102](https://www.analog.com/media/en/technical-documentation/data-sheets/max30102.pdf), [MAX30105](https://www.analog.com/media/en/technical-documentation/data-sheets/max30105.pdf) |
| `MAX30112` | `0x60` | Read `0xFF = 0x20` with repeated START. | [MAX30112](https://www.analog.com/media/en/technical-documentation/data-sheets/max30112.pdf#page=38) |
| `MAX86160` | `0x5E` | Read `0xFF = 0x1E` with repeated START. | [MAX86160](https://www.analog.com/media/en/technical-documentation/data-sheets/max86160.pdf#page=26) |
| `VEML3328x` | `0x10` | Read two bytes from `0x0C` with repeated START. Require the first byte `0x28`. The two packages share this ID and the second byte is reserved. | [VEML3328](https://www.vishay.com/docs/84968/veml3328.pdf), [VEML3328SL](https://www.vishay.com/docs/80012/veml3328sl.pdf) |
| `VEML6046X` | `0x29` | Read two bytes from `0x18` with repeated START and require wire order `01 00`. | [Vishay VEML6046X00, measured transaction in Figure 8](https://www.vishay.com/docs/80410/designingveml6046x00.pdf#page=13) |

The listed Maxim parts require a breakout that provides the chip's supply rails and is compatible with the tester's 3.3 V I2C bus. The bare chip's core supply is 1.8 V. [SparkFun MAX30101 breakout](https://learn.sparkfun.com/tutorials/sparkfun-photodetector-max30101-hookup-guide/hardware-overview)

### ST and TI infrared, ranging, lighting and touch devices

| Device | 7-bit address | Probe | Manufacturer sources |
| --- | --- | --- | --- |
| `STHS34PF80` | `0x5A` | Read `WHO_AM_I` at `0x0F` with repeated START and require `0xD3`. | [ST STHS34PF80, Tables 12 and 16](https://www.st.com/resource/en/datasheet/sths34pf80.pdf) |
| `VL53L0X` | `0x29` | Read `0xC0–0xC2` and require the documented fresh-reset reference bytes `EE AA 10`. End each index write with STOP as shown in the read diagram. Use a breakout with a 3.3 V-compatible bus and supply input. | [ST VL53L0X, Figure 16 and Table 5](https://www.st.com/resource/datasheet/vl53l0x.pdf#page=18) |
| `LED1202` | `0x58–0x5B`, `0x5D–0x60` | Read `0x00 = 0x12` with repeated START. The check includes the documented revision. The global write address `0x5C` cannot return the ID. | [ST LED1202, Table 5, Figure 18 and Section 7.1](https://www.st.com/resource/en/datasheet/led1202.pdf#page=26) |
| `LDC2112` | `0x2A`, `0x2B` | Read manufacturer bytes `49 54` from `0xFC` and device bytes `01 20` from `0xFE`, both with repeated START. | [TI LDC2112/LDC2114](https://www.ti.com/lit/ds/symlink/ldc2112.pdf#page=26) |
| `LDC2114` | `0x2A` | Same manufacturer bytes and device bytes `00 20`. | [TI LDC2112/LDC2114](https://www.ti.com/lit/ds/symlink/ldc2112.pdf#page=26) |
| `LDC3114` | `0x2A` | Same manufacturer bytes and device bytes `00 40`. | [TI LDC3114](https://www.ti.com/lit/ds/symlink/ldc3114.pdf#page=35) |

The LDC2112 and LDC2114 require a 1.8 V rail and a breakout with 3.3 V bus translation. The LDC3114 supports a 3.3 V bus and still requires its specified 1.8 V supply. [TI LDC2114 EVM level shifter](https://www.ti.com/lit/ug/snou144/snou144.pdf#page=45), [TI LDC3114](https://www.ti.com/product/LDC3114)

### Micrel and Microchip Ethernet switches

These probes use the fixed `0x5F` address in I2C target mode. They read register `0x00` and the upper nibble of `0x01` with repeated START, leaving the revision and start-switch bits out of the comparison. The switch must already be strapped for I2C target operation.

| OLED label | Register `0x00` | `0x01[7:4]` | Devices and sources |
| --- | --- | --- | --- |
| `KSZ886/73` | `0x88` | `0x3` | Shared by the KSZ8863 and KSZ8873. [Microchip KSZ8863](https://ww1.microchip.com/downloads/en/DeviceDoc/KSZ8863MLL-FLL-RLL-Data-Sheet-00002335C.pdf#page=41), [Microchip KSZ8873](https://ww1.microchip.com/downloads/aemDocuments/documents/UNG/ProductDocuments/DataSheets/KSZ8873MLL-FLL-RLL-Data-Sheet-00002348B.pdf#page=43) |
| `KSZ8893M` | `0x88` | `0x2` | KSZ8893 M-series, including MQL and MBL. [Microchip KSZ8893MQL/MBL](https://ww1.microchip.com/downloads/en/DeviceDoc/KSZ8893MQL-MBL-Data-Sheet-DS00002897A.pdf#page=52) |
| `KSZ8893F` | `0x88` | `0xA` | KSZ8893FQL/FQLI. [Microchip KSZ8893FQL](https://ww1.microchip.com/downloads/en/DeviceDoc/KSZ8893FQL-Single-Chip-3-Port-Switch-with-Fiber-Support-DS00003038B.pdf#page=51) |
| `KS8993x` | `0x93` | `0x0` | Shared by the KS8993F/FL and KSZ8993M. [Micrel KS8993F/FL](https://ww1.microchip.com/downloads/en/DeviceDoc/KS8993F_FL_DS.pdf#page=51), [Microchip KSZ8993M](https://ww1.microchip.com/downloads/en/DeviceDoc/KSZ8993M-Integrated-3-Port-10-100-Managed-Switch-with-PHYs-DS00003066A.pdf#page=37) |

### USB transceivers and accessory switches

| Device | 7-bit address | Probe and disposition | Manufacturer sources |
| --- | --- | --- | --- |
| `PTN5110` | `0x50–0x53` | TCPCI word reads at `0x00` and `0x02`. Require wire bytes `C9 1F` and `10 51` for vendor `0x1FC9` and product `0x5110`. Use a module with a supply input compatible with the tester. | [NXP PTN5110, Tables 6 and 7](https://www.nxp.com/docs/en/data-sheet/PTN5110.pdf#page=15), [SMBus Read Word](https://smbus.org/specs/SMBus_3_3_1_20241020.pdf) |
| `STOTG04` | `0x2C`, `0x2D` | Read `0x00` and `0x02` as two-byte values, low byte first, for wire bytes `83 04` and `C4 A0`. Send STOP after each index, then issue a separate read as shown in the device protocol. | [ST STOTG04ES, Table 17 and Sections 6.10–6.11](https://www.st.com/resource/en/datasheet/stotg04es.pdf#page=19) |
| TS3A227E | `0x3B` | TI documents device ID `0x00 = 0x11`. Deferred because selecting the register can change PCF8574A outputs. | [TI TS3A227E](https://www.ti.com/lit/ds/symlink/ts3a227e.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |
| TSU6111, TSU6721 | `0x25` | TI documents device ID `0x01 = 0x0A` for TSU6111 and `0x01 = 0x12` for TSU6721. Both are deferred because selecting the register can change PCF8574 outputs. | [TI TSU6111](https://www.ti.com/lit/ds/symlink/tsu6111.pdf#page=14), [TI TSU6721](https://www.ti.com/lit/ds/symlink/tsu6721.pdf#page=23), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### TI audio amplifiers and display power controller

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| SSM3525 | `0x24-0x27` | Read `0x00 = 0x41` for the vendor and `0x01 = 0x35`, `0x02 = 0x25` for the device. The probe is deferred because selecting a register can change PCF8574 outputs at every strap option. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ssm3525.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `SSM6515` | `0x34-0x37` | Read `0x00 = 0x41` for the vendor and `0x01 = 0x65`, `0x02 = 0x15` for the device. Use repeated START. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ssm6515.pdf) |
| `TAS5705` | `0x36` | Read `0x01 = 0x23`. | [TAS5705](https://www.ti.com/lit/ds/symlink/tas5705.pdf) |
| `TAS5706x` | `0x36` | Read `0x01`. The datasheets list `0x28` for TAS5706 and TAS5716. TI also documents `0x2A` for TAS5706A/B and TAS5716 in its programming guide. | [TAS5706](https://www.ti.com/lit/ds/symlink/tas5706.pdf), [TAS5716](https://www.ti.com/lit/ds/symlink/tas5716.pdf), [TI programming guide](https://e2echina.ti.com/cfs-file/__key/CommunityServer-Components-PostAttachments/00-00-03-35-14/TAS57XX-Advanced-Programming.pdf#page=10) |
| `TAS57xx` | `0x34, 0x36` | Read `0x01 = 0x70`. Shared by TAS5707, TAS5709, TAS5710 and TAS5711. The scan omits 0x38, 0x3A and 0x3C because selecting a register can change PCF8574A outputs. | [TAS5707](https://www.ti.com/lit/ds/symlink/tas5707.pdf), [TAS5709](https://www.ti.com/lit/ds/symlink/tas5709.pdf), [TAS5710](https://www.ti.com/lit/ds/symlink/tas5710.pdf), [TAS5711](https://www.ti.com/lit/ds/symlink/tas5711.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |
| `TPS65680` | `0x42-0x43` | Read `0xF0 = 0x65` from PMICID. | [TPS65680](https://www.ti.com/lit/ds/symlink/tps65680.pdf) |

### Maxim configurable mixed-signal I/O

The MAX11301 and MAX11312 return the same read-only ID `0x1424` from register `0x00`, most significant byte first. Their 7-bit addresses span `0x38-0x3F`. The generic scan defers the probe because a PCF8574A at any of those addresses can treat the register selector as new output data. [MAX11301](https://www.analog.com/media/en/technical-documentation/data-sheets/max11301.pdf), [MAX11312](https://www.analog.com/media/en/technical-documentation/data-sheets/max11312.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf)

### Maxim USB and power-management devices

All four probes use repeated START.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `MAX14640` | `0x35` | Read model nibble `0x00[7:4] = 1`. The low nibble is revision. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX14640-MAX14651.pdf) |
| `MAX14651` | `0x15` | Read model nibble `0x00[7:4] = 2`. The low nibble is revision. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX14640-MAX14651.pdf) |
| `MAX20361` | `0x15` | Read `0x00 = 0x11`. The probe uses both model and documented revision to distinguish it on the shared address. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/max20361.pdf) |
| `MAX77932C` | `0x68` | Read `0x16 = 0x60` and OTP version `0x15[7:4] = 8`. The probe covers the documented C suffix and OTP version. | [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX77932C.pdf) |

MAX14663 has two documented one-byte IDs of `0x18` at register `0x00`, at cable detector address `0x28` and charger address `0x25`. The charger address overlaps PCF8574 and the fuel gauge address `0x36` uses a different register map. Automatic probing is deferred until the register-read framing at `0x28` is confirmed by a manufacturer source. [MAX14663](https://www.analog.com/media/en/technical-documentation/data-sheets/max14663.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf)

### Wolfson audio converters

Implemented probes use repeated START and read the high byte first.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `WM852x/3` | `0x1A-0x1B` | Read register `0x00` and require `85 23`. WM8523 and WM8533 share this ID and these addresses. | [WM8523](https://statics.cirrus.com/pubs/proDatasheet/WM8523_v4.3.pdf), [WM8533](https://d3uzseaevmutz1.cloudfront.net/pubs/proDatasheet/WM8533_v4.0.pdf) |
| `WM8523` | `0x1E-0x1F` | Read register `0x00` and require `85 23`. These additional strap addresses are documented for WM8523. | [WM8523](https://statics.cirrus.com/pubs/proDatasheet/WM8523_v4.3.pdf) |
| `WM859x` | `0x1A-0x1B` | Read `0x00` and accept `85 93` or `85 94`. The ID descriptions distinguish WM8593 and WM8594, but the WM8593 register-map summary lists `0x8594`. The tester reports the family. The datasheets list the write-address bytes as `0x34/0x36`. | [WM8593](https://datasheet.octopart.com/WM8593SEFT/V-Wolfson-datasheet-12520482.pdf), [WM8594](https://www.electronics-diodes.com/files/7c/wm8594seft-rv.pdf) |
| `WM8961` | `0x4A` | Read `0x0F` and require `18 01`. The selector is followed by repeated START, with no reset data written. | [WM8961](https://www.mouser.com/datasheet/2/76/wm8961-1160058.pdf#page=112) |
| `WM8805` | `0x3A-0x3B` | The datasheet provides a device ID across `0x00` and `0x01`. The generic probe is deferred because both strap addresses overlap PCF8574A and the register selector can change its outputs. | [WM8805](https://www.cirrus.com/docs/ds/wm8805-datasheet.pdf), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |
| `WM8599` | `0x34 (catalog)` | The manufacturer product flyer identifies the part, but a manufacturer register map and read transaction could not be verified. | [WM8599](https://dtsheet.com/doc/1466114/wm8594-product-flyer) |

### SG Micro load switches, flash drivers and converters

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `SGM31360` | `0x30-0x33` | Read `0x5C = 0x30` with repeated START at a strapped device address. | [SGM31360](https://www.sg-micro.com/rect/assets/d6f2fab7-01c8-4126-b793-c88c01c49503/SGM31360.pdf) |
| `SGM516/524` | `0x48-0x4B` | Read the 16-bit Chip_ID at `0x05` with repeated START and require wire bytes `02 80`. The 16-bit SGM51610C and 24-bit SGM52410C share this signature. | [SGM51610C](https://www.sg-micro.com/rect/assets/2ae6125a-ccce-4c82-b97f-4ff4c6a039b2/SGM51610C.pdf), [SGM52410C](https://www.sg-micro.com/rect/assets/b5185171-f1de-4778-a53a-28a2c8bd3307/SGM52410C.pdf) |
| `SGM66075 / SGM66075A` | `0x75-0x77` | Read-only ID register `0x00` holds `0x21` or `0x32`, respectively. The selector byte can disconnect all active channels of a TCA9548A, so both probes are deferred. | [SGM66075](https://www.sg-micro.com/rect/assets/82bce143-0e8c-4359-b2c3-8ade1d841f66/SGM66075.pdf), [SGM66075A](https://www.sg-micro.com/rect/assets/3b0fc0f0-fdea-455d-ad63-c9789fbaac58/SGM66075A.pdf), [TCA9548A](https://www.ti.com/lit/ds/symlink/tca9548a.pdf#page=16) |
| `SGM38120D` | `0x35 (default)` | The manufacturer product page confirms the configurable default address. The catalog ID `0x00 = 0xD9` and the read transaction could not be verified in a manufacturer register map. | [SGM38120D](https://sg-micro.com/product/SGM38120D) |
| `SGM25062` | `0x18-0x19` | Read CHIPID `0x00 = 0x32` with repeated START. | [SGM25062](https://www.sg-micro.com/rect/assets/65c71d70-f1f9-435d-8b5c-922ed888323c/SGM25062.pdf) |
| `SGM25063` | `0x64` | Read CHIPID `0x00 = 0x42` with repeated START. | [SGM25063](https://www.sg-micro.de/rect/assets/ed63f2e2-0771-422a-81ed-d311ce4d0d44/SGM25063.pdf) |
| `SGM37863x` | `0x64` | Read `0x06 = 0x21` with repeated START. SGM37863 and SGM37863A share the model bits and documented revision. | [SGM37863](https://www.sg-micro.com/rect/assets/c5b5a2f0-137a-4ec6-b317-f9879d9528b0/SGM37863.pdf), [SGM37863A](https://www.sg-micro.com/rect/assets/91f88fb4-3b47-466c-94ca-c2fa5622631b/SGM37863A.pdf) |
| `SGM31180` | `0x20-0x23` | DEVICE_ID at `0x5C` is `0x33`. The probe is deferred because selecting a register can change PCF8574 outputs on every catalog address. | [SGM31180](https://www.sg-micro.com/rect/assets/46a0bc7f-6c66-45ad-90c3-12a8da2ed083/SGM31180.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `SGM41603` | `0x68` | The datasheet marks the `0x11 = 0x03` device ID byte writable. A reset-state byte at a heavily shared address is insufficient for a generic identification. | [SGM41603](https://www.sg-micro.com/rect/assets/00a522f3-865a-412c-aa33-1e59525a1ded/SGM41603.pdf) |
| `SGM41603A/B` | `0x68-0x69 (catalog)` | Both list `0x09` at `0x14`. The A datasheet marks the ID byte writable. The shared reset value alone is insufficient to identify this family at common IMU and RTC addresses. | [SGM41603A](https://www.sg-micro.com/rect/assets/fd2f2fde-6cf3-41b3-8b46-be0672a0a65d/SGM41603A.pdf), [SGM41603B](https://www.sg-micro.com/rect/assets/e6c0d585-4a63-463d-9e98-1c6c69abe4fd/SGM41603B.pdf) |

### Silicon Labs FM tuners

**Si470x.** Read 14 bytes directly at `0x10`. The two-wire read starts at `0x0A` and wraps from `0x0F` to `0x00`. The final two bytes must be `12 42` (part field `1`, manufacturer field `0x242`). Si4700, Si4701, Si4702, Si4703, Si4708 and Si4709 share this footprint in two-wire mode. [SI4700 SI4701](https://media.digikey.com/pdf/Data%20Sheets/Silicon%20Laboratories%20PDFs/SI4700-B15.pdf), [SI4702 SI4703](https://download.mikroe.com/documents/datasheets/Si4703_datasheet.pdf), [SI4708 SI4709](https://datasheet.lcsc.com/datasheet/pdf/5747028f45c85c9ea1e32012d10c6642.pdf)

### Diodes Incorporated MIPI and USB interfaces

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `PI3WVR31x` | `0x40` | On the DP++ source-side DDC interface at `0x40`, read `0x12-0x19` with repeated START. Require OUI tail `60 23` and ASCII `PI3WVR`. PI3WVR31212A and PI3WVR31313A share these bytes. The configurable control port uses a different map. | [PI3WVR31212A](https://media.digikey.com/pdf/Data%20Sheets/Diodes%20PDFs/PI3WVR31212A.pdf#page=22), [PI3WVR31313A](https://media.digikey.com/pdf/Data%20Sheets/Diodes%20PDFs/PI3WVR31313A.pdf#page=24) |
| `PI2MEQX25x` | `0x6C` | Read `0x00 = 0x05` and `0x01 = 0x00` with repeated START. PI2MEQX2503 and PI2MEQX2505 share the model and version footprint. | [PI2MEQX2503](https://www.diodes.com/datasheet/download/PI2MEQX2503.pdf), [PI2MEQX2505](https://www.diodes.com/datasheet/download/PI2MEQX2505.pdf) |
| `PI5USB30216` | `0x1D` | Read just the first byte directly and require `0x20`. Both C and D return their ID first and share this value. Reading one byte avoids the clear-on-read interrupt register. Skip the `0x3D` strap because a direct read can clear a PCF8574A interrupt and its port value could mimic the ID. | [PI5USB30216C](https://www.diodes.com/datasheet/download/PI5USB30216C.pdf), [PI5USB30216D](https://www.diodes.com/datasheet/download/PI5USB30216D.pdf), [Diodes application note](https://www.diodes.com/assets/Part-Support-Files/PI5USB30216D/PI5USB30216D_App_Info_Rev.1.1.pdf#page=3), [PCF8574A](https://www.ti.com/lit/ds/symlink/pcf8574a.pdf) |

### TI and Kinetic flash LED drivers

Implemented ID reads use repeated START.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `KTD2683B` | `0x63` | Read `0x0C = 0x01`. | [KTD2683B](https://www.kinet-ic.com/uploads/KTD2683B-04b.pdf) |
| `KTD2684` | `0x63` | Read `0x0C = 0x08`. | [KTD2684](https://www.kinet-ic.com/uploads/web/KTD2684/KTD2684-04b.pdf) |
| `LM364x/KTD` | `0x63` | Read `0x0C = 0x02`. LM3643, LM3644, LM3648 and KTD2688 share this byte. AW36515 also shares it and is checked first with its additional ID byte. | [LM3643](https://www.ti.com/lit/ds/symlink/lm3643.pdf), [LM3644](https://www.ti.com/lit/ds/symlink/lm3644.pdf), [LM3648](https://www.ti.com/lit/ds/symlink/lm3648.pdf), [KTD2688](https://www.kinet-ic.com/uploads/web/KTD2688/KTD2688-A-04c.pdf) |
| `LM364xTT` | `0x63` | Read `0x0C = 0x04`. LM3644TT and LM3648TT share this result. | [LM3644](https://www.ti.com/lit/ds/symlink/lm3644.pdf), [LM3648](https://www.ti.com/lit/ds/symlink/lm3648.pdf) |
| `LM3643A` | `0x67` | Read `0x0C = 0x02` at the A variant address. | [LM3643](https://www.ti.com/lit/ds/symlink/lm3643.pdf) |
| `KTD2042` | `0x20` | Read-only ID `0x00 = 0xA9` is documented. Deferred because selecting the register can change PCF8574 outputs. | [KTD2042](https://www.kinet-ic.com/uploads/web/KTD2042/KTD2042-04a.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Temperature monitor, motion and image sensors

Implemented register reads use repeated START.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `NCT7904D` | `0x2D-0x2E` | SMBus Read Byte checks `0x7A = 0x50`, `0x7B = 0xC5`, and `0x7C[7:4] = 5`. These mirrors work in every bank without a bank change. | [NCT7904D datasheet](https://www.nuvoton.com/export/resource-files/en-us--Nuvoton_NCT7904D_Datasheet_V17.pdf) |
| `MT9M001` | `0x5D` | Read 16-bit chip version from `0x00` and require high-byte-first `84 31`. | [MT9M001 datasheet](https://www.mouser.com/datasheet/2/308/1/ONSM_S_A0001002619_1-2560175.pdf) |
| `ICM45605` | `0x68-0x69` | Read WHO_AM_I at `0x72` and require `0xE5`. | [ICM45605 datasheet](https://www.farnell.com/datasheets/4420394.pdf) |
| `HM0360` | `0x24, 0x25, 0x34, 0x35` | The 16-bit register selectors `0x0000-0x0001` return `03 60`. At `0x24/0x25` these selector bytes can change PCF8574 outputs. At `0x34/0x35` the second selector byte can be treated as register data by other responders with an 8-bit register map. Automatic probing is deferred. | [HM0360 datasheet](https://core-electronics.com.au/attachments/localcontent/Pre-HM0360_DS_preliminary_v04__Ltd_407390b13d9.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf), [TAS5711](https://www.ti.com/lit/ds/symlink/tas5711.pdf) |

### Richtek and Nuvoton audio devices

Implemented probes use repeated START.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `RT9120` | `0x1A-0x1B` | Read two bytes from `0x00` and check for high byte `0x42`, as used by the Linux driver. The catalog value `0x5143` belongs to RT9120E. | [RT9120](https://uploadcdn.oneyac.com/upload/document/1758008348929_1299.pdf), [Richtek Linux driver](https://github.com/torvalds/linux/blob/master/sound/soc/codecs/rt9120.c) |
| `RT9120E` | `0x18-0x1B` | Read `0x00` and require wire bytes `51 43`. | [RT9120E](https://www.richtek.com/assets/product_file/RT9120E/RT9120E_DS-00.pdf) |
| `RT9120S` | `0x18-0x1B` | Read `0x00` and require wire bytes `43 03`. | [RT9120S](https://www.richtek.com/assets/product_file/RT9120S/DS9120S-00.pdf) |
| `NAU audio` | `0x1A` | Select register `0x3F` using the shifted selector byte `0x7E` and read `00 1A`. This readback is shared across Nuvoton audio chips, including NAU8401 and NAU88C22. | [NAU8401](https://www.nuvoton.com/export/resource-files/DS_NAU8401_DataSheet_EN_Rev2.6.pdf), [NAU88C22](https://www.nuvoton.com/export/resource-files/DS_NAU88C22_DataSheet_EN_Rev1.6.pdf) |
| `RT9120M` | `0x1A-0x1B` | The datasheet lists `0x00 = 0x10`. That value can also represent a clock-format status on other audio parts at these addresses. Deferred pending a corroborating fingerprint. | [RT9120M](https://www.richtek.com/assets/product_file/RT9120M/DS9120M-00.pdf) |
| `RT9114B / RT9114C` | `0x1A-0x1B` | The RT9114C datasheet documents `0x01 = 0x10`. The catalog lists the same byte for RT9114B, whose public datasheet did not provide a matching identification field. The byte also overlaps the DS100DF410 ID field. Deferred pending a corroborating fingerprint. | [RT9114B](https://datasheet.lcsc.com/datasheet/pdf/1cea94a341d4cf3a38c533c37d37a3c7.pdf), [RT9114C](https://www.richtek.com/content/dam/richtek/data/en/resources/product-specifications/rt91/rt9114c/product-data-sheets/pdf/DS9114C-01.pdf) |
| `NAU88L21` | `0x1B, 0x54` | The vendor documents a two-byte register selector and an ID at `0x0058`. At these addresses the second selector byte can become data for a different responder that uses a one-byte selector, including 8-bit-address EEPROMs at `0x54`. Automatic probing is deferred. | [NAU88L21](https://www.nuvoton.com/export/resource-files/en-us--DS_NAU88L21_DataSheet_EN_Rev3.7.pdf), [Microchip 24LC02B](https://www.microchip.com/en-us/product/24lc02b) |

### Optical, capacitive touch and analog sensors

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `W1160` | `0x48` | Select `0x3E`, issue STOP, then read one byte and require `0xE5`. | [W1160](https://atta.szlcsc.com/upload/public/pdf/source/20250626/EC380DDDFFF5640B7DD2B7C1F2DA0E4C.pdf) |
| `STK2236-X` | `0x57` | Select `0x3E`, issue STOP, then read one byte and require `0x5B`. | [STK2236X](https://datasheet.lcsc.com/datasheet/pdf/a527b45402eb57a46ee8f179df1cdaf8.pdf?productCode=C49230202) |
| `STK3235/V2` | `0x57` | Select `0x3E`, issue STOP, then read one byte and require `0x5A`. STK3235 and V2000 share this ID and read framing. | [STK3235](https://datasheet.lcsc.com/datasheet/pdf/0b8dbdc48227bad3f73671e0f188126e.pdf?productCode=C966921), [V2000](https://datasheet.lcsc.com/datasheet/pdf/a65c041736a026990e7a38f2f0716124.pdf?productCode=C966928) |
| `MTCH2120` | `0x20-0x21` | The documentation specifies a two-byte selector and ID `0x0000 = 0x0B`. Deferred because selecting the register can change PCF8574 outputs on both strap addresses. | [MTCH2120](https://ww1.microchip.com/downloads/aemDocuments/documents/MCU08/ProductDocuments/DataSheets/MTCH2120-12CH-CapacitiveTouchControl-DataSheet-DS40002613.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `XR18910` | `0x64-0x67` | The datasheet names command `0x02` and the two-byte BCD ID `0x8910`. It does not specify the ID read turnaround framing and wire byte order explicitly. Deferred pending a manufacturer transaction example. | [XR18910](https://www.maxlinear.com/ds/xr18910.pdf) |
| `F75385` | `0x4C` | The manufacturer brief confirms the address. It omits the register map needed to confirm the catalog byte `0x5B = 0x03` and whether the existing F7538x signature applies to this model. | [F75385](https://datasheet.datasheetarchive.com/originals/library/Datasheets-SX27/DSASW0048268.pdf) |

### Awinic load switch, haptic and audio chips

The ID reads use repeated START.

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `AW35206` | `0x18-0x19` | Read chip ID `0x00 = 0x33`. | [Awinic datasheet](https://doc.awinic.com/doc/20230609wm/7068ed5e-4236-4449-a1ae-fbfd29580663.pdf) |
| `AW8623` | `0x5A` | Read chip ID `0x00 = 0x23`. | [Awinic datasheet](https://datasheet.lcsc.com/datasheet/pdf/44639b59bc14030003c451d337b14e6f.pdf?productCode=C401026) |
| `AW8624` | `0x5A` | Read chip ID `0x00 = 0x24`. | [Awinic datasheet](https://atta.szlcsc.com/upload/public/pdf/source/20190701/C401027_349F178AB8EAD0D773F59D3F7A0B8906.pdf) |
| `AW86907` | `0x5A-0x5B` | Read chip ID `0x00 = 0x04`. | [Awinic datasheet](https://www.unikeyic.com/media/datasheet/f5/cd/f98c/f5cdf98c8063fc91d321a5a6b2062791.pdf) |
| `AW86927x` | `0x5A-0x5B` | Read `0x57-0x58` and require `92 70`. AW86927A and AW86927B share the ID. | [Awinic datasheet](https://doc.awinic.com/doc/20230609wm/1c657e39-6762-48b3-abf8-235dc6ae44ed.pdf) |
| `AW87390` | `0x58-0x5B` | Read chip ID `0x00 = 0x76`. | [Awinic datasheet](https://uploadcdn.oneyac.com/attachments/files/brand_pdf/awinic/17/96/AW87390FCR.pdf) |
| `AW87559` | `0x58-0x5B` | Read chip ID `0x00 = 0x5A`. | [Awinic datasheet](https://doc.awinic.com/doc/202311/987ada14-7f71-4829-9745-95302261f20e.pdf) |

### Motorola, Sony and Intersil imaging and video chips

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `MCM20014` | `0x33` | Read `0x0F = 0x23` with repeated START. | [MCM20014](https://datasheets.pl/elementy_czynne/IC/MCM/MCM20014.pdf) |
| `MCM20027` | `0x33` | Read `0x0F = 0x50` with repeated START. | [MCM20027](https://datasheet4u.com/pdf/439441/MCM20027.pdf) |
| `CXD1915R` | `0x44, 0x46` | Read two bytes directly and require `15 19`. The ID read starts at `0x0C`. | [CXD1915R](https://datasheet4u.com/pdf/199677/CXD1915R.pdf) |
| `CXD1916R` | `0x44, 0x46` | Read two bytes directly and require `16 19`. The ID read starts at `0x0C`. | [CXD1916R](https://datasheet4u.com/pdf/199678/CXD1916R.pdf) |
| `HMP8112A` | `0x44` | Read `0x1B = 0x12` with repeated START. | [HMP8112A](https://www.elektronikjk.com/elementy_czynne/IC/HMP8112A.pdf) |
| `HMP8115` | `0x44` | Read `0x00 = 0x15` with repeated START. | [HMP8115](https://docs.rs-online.com/220e/0900766b80031655.pdf) |
| `HMP8117` | `0x44-0x45` | Read `0x00 = 0x17` with repeated START. | [HMP8117](https://datasheet4u.com/pdf-down/H/M/P/HMP8117_IntersilCorporation.pdf) |
| `HMP8154 / HMP8156A` | `0x20-0x21` | The common read-only ID at `0x00` is `0x54`. Deferred because selecting the register can change PCF8574 outputs on either address. | [HMP8154/HMP8156A](https://www.mouser.com/datasheet/2/698/intersil_hmp8154-56a-1277484.pdf), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |

### Hynix, MagnaChip and ST image sensors

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `HV7131GP` | `0x11` | Read `0x00 = 0x40` with repeated START. The camera must already have its required clock and reset signals. | [Manufacturer datasheet](https://forum.motofan.ru/index.php?act=Attach&id=68042&s=f379196e47c71318069aca7802a17c36&type=post) |
| `HV7131RP` | `0x11` | Read `0x00 = 0x42` with repeated START. The camera must already have its required clock and reset signals. | [Manufacturer datasheet](https://datasheet.datasheetarchive.com/originals/library/Datasheet-028/DSA00494034.pdf) |
| `HV7151SP` | `0x11` | Read `0x00 = 0x50` with repeated START. The camera must already have its required clock and reset signals. | [Manufacturer datasheet](https://datasheet.datasheetarchive.com/originals/library/Datasheet-015/DSA00261329.pdf) |
| `HV7161SPA2` | `0x11` | Read `0x00 = 0x61` with repeated START. The camera must already have its required clock and reset signals. | [Manufacturer datasheet](https://pdf.dzsc.com/HV7/HV7161SPA2.pdf) |
| `VG6640` | `0x10` | Deferred. Read-only model ID is `02 80` at `0x0000-0x0001`. Its two-byte selector can instead become I²C control data on a Si470x tuner at the same address. | [Manufacturer documentation](https://www.st.com/resource/en/datasheet/vg6640.pdf) |
| `VL6524 / VS6524` | `0x10` | Deferred. Both report `02 0C` at `0x0001-0x0002`. Their two-byte selector can instead become I²C control data on a Si470x tuner at the same address. | [Manufacturer documentation](https://media.digikey.com/pdf/Data%20Sheets/ST%20Microelectronics%20PDFS/Vx6524.pdf) |
| `VD6803` | `0x10 (catalog)` | Deferred. The public manufacturer brief does not document the catalog ID `0x0323` or the transaction required to read it. | [Manufacturer documentation](https://lb-pub.se.aws.datasheetarchive.com/?q=st+img) |

### Renesas, ROHM, Will Semiconductor and Tempo Semiconductor chips

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `ISL78229` | `0x4C-0x4F` | PMBus Read Word at `0xAD` returns device ID `0x8229`. Compare wire bytes `29 82`. | [Manufacturer datasheet](https://www.renesas.com/en/document/dst/isl78229-datasheet#page=56), [SMBus Read Word](https://smbus.org/specs/SMBus_3_2_20220112.pdf#page=41) |
| `BD6164GUT` | `0x30` | Read `0x00 = 0x53` with repeated START. High nibble `5` is the manufacturer and low nibble `3` is the model. | [Manufacturer datasheet](https://www.mouser.com/datasheet/2/348/bd6164gut-e-1874113.pdf) |
| `WL2868C` | `0x2F` | At the default address, read the documented WL2868C ID bytes `0x00 = 0x82` and `0x01 = 0x33`. The ID describes the documented family. | [Manufacturer datasheet](https://www.omnivision-group.com/files/product/files/WL2868C-V1.4.pdf) |
| `ACS32201` | `0x6A` | Read the low ID byte `0x7D = 0x32` and high ID byte `0x7E = 0x01` at the default address. | [Manufacturer datasheet](https://temposemi.com/wp-content/uploads/docs/ACS3220Rev1_6.pdf) |

### TI redrivers, Freescale magnetometer and Cypress devices

| Device | I²C address | Verification sequence | Primary sources |
| --- | --- | --- | --- |
| `LVPE5412` | `0x18-0x1F` | Read shared ID `0xF1 = 0x28` and `0xF0[3:1] = 0b111`. Skip `0x20-0x27` because selecting an ID register can change PCF8574 outputs. | [Manufacturer datasheet](https://www.ti.com/lit/ds/symlink/sn75lvpe5412.pdf#page=16), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `LVPE5421` | `0x18-0x1F` | Read shared ID `0xF1 = 0x28` and `0xF0[3:1] = 0b101`. Skip `0x20-0x27` because selecting an ID register can change PCF8574 outputs. | [Manufacturer datasheet](https://www.ti.com/lit/ds/symlink/sn75lvpe5421.pdf#page=16), [PCF8574](https://www.ti.com/lit/ds/symlink/pcf8574.pdf) |
| `MAG3110` | `0x0E` | The FXMS3110 datasheet is titled MAG3110 and documents the same read-only `0x07 = 0xC4` and address as the existing MAG3110 probe. | [Manufacturer datasheet](https://www.mouser.com/datasheet/2/302/FXMS3110-1385969.pdf) |
| `CY29430` | `0x55 (catalog)` | The manufacturer datasheet describes access in Command Wait state, but it does not document the catalog fingerprint `0x00 = 0x51` or enough of the command map to verify the probe. | [Manufacturer datasheet](https://www.infineon.com/assets/row/public/documents/non-assigned/49/infineon-cy29430-high-performance-clock-synthesizer-datasheet-en.pdf) |
| `CYIWOSC3000AA` | `0x72, 0x76` | The manufacturer documents `0x000A = 0x4F` and complement `0x00FF = 0xB0`. Deferred because sending either two-byte selector can change channel selection on a TCA9548A at the same address. | [Manufacturer datasheet](https://www.chipfind.ru/static/pdf/cypress/cyiwosc3000aa_8.pdf), [TCA9548A](https://www.ti.com/lit/ds/symlink/tca9548a.pdf) |
| `PC87413` | `0x30, 0x6C (catalog)` | Index `0x20 = 0xEE` is the family ID in the LPC Super I/O configuration register space. Public documentation does not establish access to this index through the catalog SMBus endpoints. | [Manufacturer datasheet](https://www.elektronikjk.com/elementy_czynne/IC/PC87414.pdf) |
| `PC87417` | `0x30, 0x6C (catalog)` | Same LPC-only evidence as PC87413. | [Manufacturer datasheet](https://www.elektronikjk.com/elementy_czynne/IC/PC87414.pdf) |

## Adding a detector

The [datasheets.pro I²C catalog](https://datasheets.pro/i2c-addresses) supplied candidates for these probes. Register behavior and address ranges were checked against the manufacturer datasheets.

| Firmware label | 7-bit addresses | Register checks |
|---|---|---|
| `HDC20xx` | `0x40–0x41` | Read two bytes from `0xFC` and expect `49 54`, then two from `0xFE` and expect `D0 07`. The output is a family label because HDC2010 and HDC2080 share the IDs. [HDC2010](https://www.ti.com/lit/ds/symlink/hdc2010.pdf) · [HDC2080](https://www.ti.com/lit/ds/symlink/hdc2080.pdf) |
| `AT30TSx` | `0x18–0x1F` | Read two bytes from `0x06` and expect `00 1F`, then two from `0x07` and require high byte `82`. The low byte is the die revision. AT30TS00 and AT30TSE002A share the IDs. Use only the temperature-sensor addresses for this probe. [AT30TS00](https://www.microchip.com/content/dam/mchp/documents/OTH/ProductDocuments/DataSheets/doc8585.pdf) · [AT30TSE002A](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-8852-SEEPROM-AT30TSE002A-Datasheet.pdf) |

These are identification probes. They select a register pointer and read the ID bytes without sending a configuration payload to the matched target. Hardware validation is pending. The OPT3001, OPT3004, OPT3006 and OPT3007 share an ID signature. That probe is deferred because the same-address OPT3002 documents `0x7F` as outside the register map and instructs against reading unmapped registers. [OPT3002 datasheet](https://www.ti.com/lit/ds/symlink/opt3002.pdf)

Use the [BitBang_I2C discovery list](https://github.com/bitbank2/BitBang_I2C#readme), [SparkFun’s Qwiic auto-detection library](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect), or the [Adafruit address catalog](https://github.com/adafruit/I2C_Addresses) to find candidates. Verify register widths, byte order, expected values, and transaction side effects from the chip’s documentation. Add the sequence here and the implemented signature to `deviceIds` after checking it on hardware. If several devices share an ID signature, keep the match ambiguous until a documented discriminator can distinguish them.


## Additional upstream identification procedures

These are source-derived observations, not bench validation. A normal register-pointer selection is not a configuration write; command protocols and driver initialization can nevertheless have side effects on other chips at the same address. Do not equate compatible response structure or a reset-value match with a unique device ID. Source scope is not necessarily the complete legal address range.

### Twin-device check (Technoblogy)

For combination IMUs with two separately addressed dies, Technoblogy tests both expected IDs and lists the combination before individual matches. The LSM303AGR, LSM303DLHC, LSM9DS0 and LSM9DS1 rows reference this procedure. Co-presence is evidence, not proof that the two dies are in the same package. Source: [I2CDetective.ino, twindevice and lookup](https://github.com/technoblogy/i2c-detective/blob/b17c2647e218e1f1efa294403e0800935e3dcd5e/I2CDetective.ino) (David Johnson-Davies, CC BY 4.0; paraphrased).

### CRC-checked command responses (STEMMA Detect)

Use the documented command/read timing and validate each two-byte word's CRC-8 (polynomial 0x31, initialization 0xFF) where the source uses Sensirion-style word framing. These are command-based probes; validate individual transaction requirements before use.

| Device | Command-response signature |
|---|---|
| SHTC3 | ID command EF C8; read 3 bytes after 1 ms; CRC valid and ID word masked with 0x083F equals 0x0807. |
| SHT4x | Serial command 89; read 6 bytes after 10 ms; validate both word CRCs. |
| SGP30 | Feature-set command 20 2F; read 3 bytes after 10 ms; CRC valid and word 0x0020 or 0x0022. |
| SGP40 | Serial command 36 82 (9 bytes, 10 ms) checks CRC and first payload word zero; feature-set command 20 2F (3 bytes, 10 ms) checks CRC and first byte 0x32. |
| SGP41 | Serial command 36 82; read 9 bytes after 1 ms; CRC-valid nonblank payload. This is not sufficient to distinguish every SGP-family part. |
| SCD30 | Firmware-version command D1 00; STOP, delay 10 ms, read 3 bytes; CRC valid, version not 0000 or FFFF. |
| SCD4x | Data-ready command E4 B8; 3 bytes, 1 ms; CRC valid with reserved bits 15:11 zero. Variant command 20 2F distinguishes supported variants when available: upper nibble 0, 1 or 5 with lower 12 bits zero (SCD40, SCD41, SCD43). |
| STCC4 | Product-ID command 36 5B; read 6 bytes; both CRCs valid; combined payload 0901018A. |
| SEN6x | Product-name command D0 14; read 48 bytes after 20 ms; CRC-valid words and ASCII alphanumeric name starting SEN6. |
| Si7021 / HTU21D | Electronic-ID command FC C9; read 6 bytes; upstream validates response CRC and first byte 15 / 32 respectively. |
| HDC302x | Manufacturer ID command 37 81; read 3 bytes; CRC valid, word 3000. |
| AGS02MA | Firmware-version command 11; read 5 bytes after 30 ms; upstream requires CRC-8 over response to be zero, and four-byte payload nonblank. |

Source: [STEMMA Detect chip definitions](https://github.com/adafruit/Adafruit_Stemma_Detect/tree/main/stemma_detect/chips).

### Other state-dependent or special probes

- **ADS1015 / TMP102:** OpenLog Artemis distinguishes writable ADC configuration bits from read-only TMP102 bits, then attempts to restore the prior configuration. This requires a configuration write and can match other converters. TMP102 is only a fallback candidate. Source: [OpenLog Artemis testDevice](https://github.com/sparkfun/OpenLog_Artemis/blob/main/Firmware/OpenLog_Artemis/autoDetect.ino).
- **MS5837 / MS5637 / MS8607:** OpenLog Artemis delegates to driver checks of factory calibration CRC and, for MS5837, sensor model; test MS5837 before MS5637 because their responses overlap. MS8607 uses two addresses (pressure at 0x76, humidity at 0x40). Source: same OpenLog file.
- **AS726x:** A virtual-register protocol polls transmit/receive flags and reads virtual registers 0x00 and 0x01, expecting 40 3E; bounded waiting is needed. [Source](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as726x.py).
- **AS7343:** Bank selection is needed before reading the three identity bytes at 0x58; source restores the previous bank/configuration in a finally block. The third identity byte must be 0x81. This changes configuration temporarily. [Source](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/as7343.py).
- **AM2320:** Wake-up, identity-response framing, nonblank payload and CRC-16 (initial FFFF, reflected polynomial A001). [Source](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/am2320.py).
- **seesaw:** Status-module hardware-ID and version reads; accepts recognized hardware ID values and a nonblank version, and can associate product IDs with specific boards. [Source](https://github.com/adafruit/Adafruit_Stemma_Detect/blob/main/stemma_detect/chips/seesaw.py).
- **Multiplexers PCA9546 / PCA9548 / TCA9548A:** At 0x70–0x77, STEMMA Detect uses plausible control values and verifies channel-mask readback, restoring the original selection. Not an immutable ID; active probe can alter an unrelated device. [Source project documentation](https://github.com/adafruit/Adafruit_Stemma_Detect#readme).

### Source coverage and limitations

- [Technoblogy I2C Detective](https://github.com/technoblogy/i2c-detective): compared the actual device array; entries with no test (register and expected value both zero) are address-only candidates and are not imported as positive identifications.
- [BitBang_I2C](https://github.com/bitbank2/BitBang_I2C), [I2C_Detector](https://github.com/bitbank2/I2C_Detector) and [ls_i2c](https://github.com/bitbank2/ls_i2c): related identification implementations; existing BitBang rows retained and additional ls_i2c devices added.
- [SparkFun Qwiic Universal Auto-Detect](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect) and [OpenLog Artemis](https://github.com/sparkfun/OpenLog_Artemis): driver-based coverage, not necessarily register-level fingerprints.
- [STEMMA Detect](https://github.com/adafruit/Adafruit_Stemma_Detect): additional chip definitions and stronger alternatives; not every available definition has been transcribed.
- [lm-sensors sensors-detect](https://github.com/lm-sensors/lm-sensors/blob/master/prog/detect/sensors-detect): further hardware-monitoring coverage not exhaustively reviewed in this revision.
- Address catalogs and generic bus scanners do not establish device identity and are not counted as positive identification sources.

### Final catalog review dispositions

| Device | Address (catalog) | Reason probe was deferred | Source |
| --- | --- | --- | --- |
| ADP4000 | 0x60–0x67 | SMBus block model ID has count 2 and value 0x4000. The manufacturer document does not establish wire order for the two model bytes. | [Manufacturer document](https://www.onsemi.com/download/data-sheet/pdf/adp4000-d.pdf) |
| WM8948 | 0x1A | The catalog ID uses a two-byte control selector at 0x1A. Sending it can become a register write on a WM8731 at the same address. | [Manufacturer document](https://statics.cirrus.com/pubs/proDatasheet/WM8731_v4.9.pdf) |
| ADX121 | 0x48, 0x49, 0x4A, 0x4B | Figure 25 documents the read framing and Tables 15 and 33 give 0x1000 at 0x07, but Table 32 assigns the set bit to bit 8, implying 0x0100. Awaiting clarification or known-device readback. | [Manufacturer document](https://unirec.ru/upload/datasheets/AnalogySemi/analogysemi%20ADX121.pdf#page=32) |
| ADX125 | 0x48, 0x49, 0x4A, 0x4B | The catalog shares the ADX121 signature. Manufacturer family material confirms the part, but a model-specific ID description was not found and the ADX121 ID tables disagree. | [Manufacturer document](https://www.analogysemi.cn//product/converter/sigma-deltaadc/220) |
| ASP2100 | 0x20–0x2F | onsemi confirms 0xB2 = 0x50 and version 0x48 = 0x01. The first eight addresses overlap PCF8574 outputs, and the datasheet does not establish the register-read turnaround for the other addresses. | [Manufacturer document](https://www.mouser.com/datasheet/2/308/1/ASP2100_D-3313530.pdf) |
| DS100DF410 | 0x18–0x27 | The ID field 0x01[4:0] = 0x10 overlaps an RT9114C response. A secondary address echo requires a diagnostic write and switching banks through the write-only selector prevents saving and restoring its prior setting. | [Manufacturer document](https://www.ti.com/lit/ds/symlink/ds100df410.pdf) |
| M08888 / M0888811 | 0x4C, 0x4D, 0x4E, 0x4F | The catalog shares 0x63 = 0x0C. No manufacturer register map establishing the ID and read framing was found. | — |
| M21245 / M2124515 | 0x20–0x48 | MACOM confirms 0x81 = 0x0B for the M21245-15. The address map overlaps PCF8574 and PCF8574A, and the public two-wire timing diagram does not establish the register-pointer read framing for the other addresses. | [Manufacturer document](https://www.mouser.com/datasheet/2/249/M21245-971090.pdf) |
| M21350 | 0x20–0x48 | The catalog gives 0x81 = 0x09. No manufacturer register map establishing that ID and its transaction was found. | — |
| M21355 | 0x20–0x48 | The catalog gives 0x81 = 0x08. Public product material did not establish the register ID and read contract. | — |
| T108 | 0x20, 0x28 | The catalog gives 0xF5 = 0xC8. No matching manufacturer register map was found. Address 0x20 also overlaps PCF8574. | — |
| TAS2559 | 0x4C, 0x4D, 0x4E, 0x4F | The ID at 0x7D = 0x12 is on page 1 of book 0. No safe way to establish and restore the active book from an arbitrary starting page was verified. | [Manufacturer document](https://www.ti.com/lit/ds/symlink/tas2559.pdf#page=94) |
| TAS3251 | 0x4A, 0x4B | The ID at 0x58 = 0x84 is in the page-zero control map. No safe way to establish and restore the active book from an arbitrary starting page was verified. | [Manufacturer document](https://www.ti.com/lit/ds/symlink/tas3251.pdf) |
| TSU5511 | 0x44 | TI documents Vendor ID 1 and revision 4 at 0x00. The register-read turnaround was not verified from the manufacturer document. | [Manufacturer document](https://www.ti.com/lit/ds/symlink/tsu5511.pdf#page=16) |
| ZSFS1001 | 0x30–0x3F | The manufacturer lists 0x00 = 0x50 and addresses 0x30 through 0x3F. The upper eight addresses overlap PCF8574A and the register-read framing was not verified for the lower eight. | [Manufacturer document](https://datasheet.lcsc.com/datasheet/pdf/370aeefa0aa06ccd9a603e1a79e4a3d8.pdf?productCode=C53452836) |
