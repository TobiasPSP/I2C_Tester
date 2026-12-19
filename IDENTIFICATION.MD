# I²C device identification

Addresses are 7-bit. An acknowledgement establishes that an address is occupied. Identify the chip by comparing its documented response. For register reads, select the register pointer and read the indicated number of bytes using the datasheet's transaction. The 16-bit ID words below arrive most-significant byte first.

| Device | I²C address | Verification sequence | Firmware status |
|---|---|---|---|
| TI INA228 | `0x40–0x4F` by address straps. Adafruit defaults to `0x40`. | Read two bytes from `0x3E` and require `0x5449`. Read two from `0x3F` and require bits 15:4 to equal `0x228` (`0x2281` for rev. 1). Then run the checks below. [TI datasheet](https://www.ti.com/lit/ds/symlink/ina228.pdf) · [Adafruit pinout](https://learn.adafruit.com/adafruit-ina228-i2c-power-monitor/pinouts) | Implemented and bench-tested |
| TI INA226 | `0x40–0x4F` | Read two bytes from `0xFE` and require `0x5449`. Read two from `0xFF` and compare against TI’s documented `0x2260` or `0x2261`. [TI datasheet, Tables 6-2 and 7-1](https://www.ti.com/lit/ds/symlink/ina226.pdf) | Reference |
| TI INA238 | `0x40–0x4F` | Read two bytes from `0x3E` and require `0x5449`. Read two from `0x3F` and require bits 15:4 to equal `0x238` (`0x2381` for rev. 1). [TI datasheet, Tables 6-2, 6-20 and 6-21](https://www.ti.com/lit/ds/symlink/ina238.pdf) | Reference |
| Bosch BME280 | `0x76` or `0x77` | Read one byte from `0xD0` after power-on reset. Expect `0x60`. [Bosch datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf) | Reference |
| Bosch BMP280 | `0x76` or `0x77` | Read one byte from `0xD0` after power-on reset. Expect `0x58` for a production part. Bosch lists `0x56` and `0x57` for samples. [Bosch BMP280 datasheet](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf) · [Bosch comparison, Table 17](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bme280-ds002.pdf#page=26) | Reference |
| Microchip MCP9808 | `0x18–0x1F` for the standard address code | Read two bytes from `0x06` and require `0x0054`. Read two from `0x07` and require the high byte to equal `0x04`. The low byte is revision. [Microchip datasheet](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/MCP9808-0.5C-Maximum-Accuracy-Digital-Temperature-Sensor-Data-Sheet-DS20005095B.pdf) | Reference |
| Analog Devices ADXL345 | `0x53` or `0x1D` | Read one byte from `0x00` and expect `0xE5`. This matches the documented ID signature. [Analog Devices datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/adxl345.pdf) | Reference |

## INA228 behavior checks

1. Save the settings and verify ADC shutdown. Read five bytes each from `ENERGY` (`0x09`) and `CHARGE` (`0x0A`), set `CONFIG.RSTACC`, and verify both registers read back as zero. Serial distinguishes an already-zero value from a nonzero-to-zero transition. Restore and verify saved settings.
2. Trigger a single-shot die-temperature conversion. Verify ADC configuration readback and the trim-memory status bit, observe conversion-ready transition from clear to set, and read the signed temperature word. Restore and verify the original ADC configuration.

The accumulator test erases stored counts. An already-zero accumulator establishes zero readback only.

## Adding a detector

Use the [BitBang_I2C discovery list](https://github.com/bitbank2/BitBang_I2C#readme), [SparkFun’s Qwiic auto-detection library](https://github.com/sparkfun/SparkFun_Qwiic_Universal_Auto-Detect), or the [Adafruit address catalog](https://github.com/adafruit/I2C_Addresses) to find candidates. Verify register widths, byte order, expected values, and transaction side effects from the chip’s documentation. Add the sequence here and the implemented probe to `identifyDevice` after checking it on hardware. If several devices share an ID signature, keep the match ambiguous until a documented discriminator can distinguish them.
