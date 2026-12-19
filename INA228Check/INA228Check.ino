#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

constexpr int sdaPin = 8;
constexpr int sclPin = 9;
constexpr int oledSdaPin = 5;
constexpr int oledSclPin = 6;
constexpr int scannerPullupPin = 10;  // Matches this board's working scanner.
constexpr uint32_t i2cClock_Hz = 100000;
constexpr uint16_t i2cTimeout_ms = 50;
constexpr uint32_t buttonDebounce_ms = 30;
constexpr uint32_t scanAddressDisplay_ms = 2000;
constexpr uint8_t firstScanAddress7bit = 0x08;
constexpr uint8_t lastScanAddress7bit = 0x77;
constexpr uint8_t oledAddress7bit = 0x3C;

// TI INA228 datasheet sections 7.5.1.1 and 7.6.1.19–20.
constexpr uint8_t manufacturerRegister = 0x3E;
constexpr uint8_t deviceRegister = 0x3F;
constexpr uint16_t tiManufacturerId = 0x5449;
constexpr uint16_t ina228DieId = 0x228;

// TI INA228 datasheet sections 7.3.4.1 and 7.6.1.
constexpr uint8_t configRegister = 0x00;
constexpr uint8_t adcConfigRegister = 0x01;
constexpr uint8_t dieTempRegister = 0x06;
constexpr uint8_t energyRegister = 0x09;
constexpr uint8_t chargeRegister = 0x0A;
constexpr uint8_t diagAlertRegister = 0x0B;
constexpr size_t accumulatorSize_bytes = 5;
constexpr uint16_t adcModeMask = 0xF000;
constexpr uint16_t resetAccumulatorsMask = 1u << 14;
constexpr uint16_t configSettingsMask = 0x3FF0;  // Excludes reset commands and reserved bits.
constexpr uint16_t conversionReadyMask = 1u << 1;
constexpr uint16_t trimMemoryOkMask = 1u;
constexpr uint16_t temperatureShot = (4u << 12) | (7u << 3) | 2u;
constexpr uint32_t nominalShotTime_us = 16u * 4120u;
constexpr float dieTemperature_C_perCount = 0.0078125f;

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, oledSclPin, oledSdaPin);
bool oledReady = false;
uint32_t testRun = 0;

constexpr uint16_t registerWord(uint8_t msb, uint8_t lsb);
constexpr bool idsMatch(uint16_t manufacturer, uint16_t device);

constexpr uint16_t registerWord(uint8_t msb, uint8_t lsb) {
  return (static_cast<uint16_t>(msb) << 8) | lsb;
}

constexpr bool idsMatch(uint16_t manufacturer, uint16_t device) {
  return manufacturer == tiManufacturerId && (device >> 4) == ina228DieId;
}

static_assert(idsMatch(registerWord(0x54, 0x49), registerWord(0x22, 0x81)), "INA228 ID");
static_assert(idsMatch(0x5449, 0x228F), "Revision is independent of die ID");
static_assert(!idsMatch(0x5449, 0x2291) && !idsMatch(0x4954, 0x2281), "Reject mismatches");

uint8_t probeAddress(uint8_t address7bit) {
  Wire.beginTransmission(address7bit);
  return Wire.endTransmission();
}

bool readRegisterBytes(uint8_t address7bit, uint8_t reg, uint8_t *bytes, size_t count) {
  Wire.beginTransmission(address7bit);
  if (Wire.write(reg) != 1) {
    Wire.endTransmission();
    return false;
  }
  // Only the register pointer is sent. The read uses a repeated START.
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(address7bit, count, true) != count) {
    return false;
  }
  for (size_t index = 0; index < count; ++index) {
    const int byte = Wire.read();
    if (byte < 0) {
      return false;
    }
    bytes[index] = static_cast<uint8_t>(byte);
  }
  return true;
}

bool readRegister16(uint8_t address7bit, uint8_t reg, uint16_t &value) {
  uint8_t bytes[2];
  if (!readRegisterBytes(address7bit, reg, bytes, sizeof(bytes))) {
    return false;
  }
  value = registerWord(bytes[0], bytes[1]);
  return true;
}

bool writeRegister16(uint8_t address7bit, uint8_t reg, uint16_t value) {
  const uint8_t bytes[] = {reg, static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
  Wire.beginTransmission(address7bit);
  const size_t queued = Wire.write(bytes, sizeof(bytes));
  const uint8_t status = Wire.endTransmission();
  return queued == sizeof(bytes) && status == 0;
}

bool readAccumulatorZero(uint8_t address7bit, uint8_t reg, bool &isZero) {
  uint8_t bytes[accumulatorSize_bytes];
  if (!readRegisterBytes(address7bit, reg, bytes, sizeof(bytes))) {
    return false;
  }
  isZero = true;
  for (const uint8_t byte : bytes) {
    isZero = isZero && byte == 0;
  }
  return true;
}

const char *clearAccumulators(uint8_t address7bit, uint16_t config, bool &energyWasZero, bool &chargeWasZero) {
  if (!readAccumulatorZero(address7bit, energyRegister, energyWasZero) ||
      !readAccumulatorZero(address7bit, chargeRegister, chargeWasZero)) {
    return "Could not read five bytes from each accumulator before clear";
  }
  if (!writeRegister16(address7bit, configRegister, config | resetAccumulatorsMask)) {
    return "Accumulator clear command failed";
  }
  bool energyIsZero = false;
  bool chargeIsZero = false;
  if (!readAccumulatorZero(address7bit, energyRegister, energyIsZero) ||
      !readAccumulatorZero(address7bit, chargeRegister, chargeIsZero)) {
    return "Could not read five bytes from each accumulator after clear";
  }
  if (!energyIsZero || !chargeIsZero) {
    return "Accumulator remained nonzero after clear";
  }
  return nullptr;
}

const char *checkAccumulators(uint8_t address7bit, bool &energyWasZero, bool &chargeWasZero) {
  uint16_t config = 0;
  uint16_t originalAdcConfig = 0;
  if (!readRegister16(address7bit, configRegister, config) ||
      !readRegister16(address7bit, adcConfigRegister, originalAdcConfig)) {
    return "Could not read original settings for accumulator test";
  }
  config &= configSettingsMask;
  const uint16_t shutdownConfig = originalAdcConfig & ~adcModeMask;
  uint16_t readback = 0;
  const char *failure = "Could not verify ADC shutdown";
  if (writeRegister16(address7bit, adcConfigRegister, shutdownConfig) &&
      readRegister16(address7bit, adcConfigRegister, readback) && readback == shutdownConfig) {
    failure = clearAccumulators(address7bit, config, energyWasZero, chargeWasZero);
  }

  const bool configRestored = writeRegister16(address7bit, configRegister, config) &&
      readRegister16(address7bit, configRegister, readback) && readback == config;
  const bool adcRestored = writeRegister16(address7bit, adcConfigRegister, originalAdcConfig) &&
      readRegister16(address7bit, adcConfigRegister, readback) && readback == originalAdcConfig;
  if (!configRestored || !adcRestored) {
    return "Settings restore unverified. Stop and power-cycle breakout";
  }
  return failure;
}

const char *runTemperatureShot(uint8_t address7bit, uint16_t config, float &dieTemperature_C) {
  if (!writeRegister16(address7bit, adcConfigRegister, temperatureShot)) {
    return "ADC config write failed";
  }
  const uint32_t started_us = micros();
  uint16_t adcConfig = 0;
  if (!readRegister16(address7bit, adcConfigRegister, adcConfig) || adcConfig != temperatureShot) {
    return "ADC config readback failed";
  }

  const uint32_t conversionDelay_us = ((config >> 6) & 0xFFu) * 2000u;
  const uint32_t timeout_us = conversionDelay_us + nominalShotTime_us + 150000u;
  bool sawBusy = false;
  do {
    uint16_t diagnostics = 0;
    if (!readRegister16(address7bit, diagAlertRegister, diagnostics)) {
      return "DIAG_ALRT read failed";
    }
    if ((diagnostics & trimMemoryOkMask) == 0) {
      return "Trim memory check failed";
    }
    if ((diagnostics & conversionReadyMask) != 0) {
      if (!sawBusy) {
        return "ADC busy state not observed";
      }
      uint16_t rawTemperature = 0;
      if (!readRegister16(address7bit, dieTempRegister, rawTemperature)) {
        return "DIETEMP read failed";
      }
      const int32_t temperatureCounts = rawTemperature < 0x8000
          ? rawTemperature : static_cast<int32_t>(rawTemperature) - 65536;
      dieTemperature_C = temperatureCounts * dieTemperature_C_perCount;
      return nullptr;
    }
    sawBusy = true;
    delay(2);
  } while (static_cast<uint32_t>(micros() - started_us) < timeout_us);
  return "ADC conversion timed out";
}

const char *checkAdc(uint8_t address7bit, float &dieTemperature_C) {
  uint16_t config = 0;
  uint16_t originalAdcConfig = 0;
  if (!readRegister16(address7bit, configRegister, config) ||
      !readRegister16(address7bit, adcConfigRegister, originalAdcConfig)) {
    return "Could not read original ADC settings";
  }

  const char *failure = runTemperatureShot(address7bit, config, dieTemperature_C);
  uint16_t restoredAdcConfig = 0;
  if (!writeRegister16(address7bit, adcConfigRegister, originalAdcConfig) ||
      !readRegister16(address7bit, adcConfigRegister, restoredAdcConfig) ||
      restoredAdcConfig != originalAdcConfig) {
    return "ADC settings restore unverified. Stop and power-cycle breakout";
  }
  return failure;
}

void showDisplay(const char *label, bool deviceName, const char *purpose) {
  // The ESP32-C3 shares its hardware I2C controller between the two buses.
  Wire.end();
  if (!oledReady) {
    // U8g2 takes the address shifted left by one, unlike Wire.
    oled.setI2CAddress(oledAddress7bit << 1);
    oled.setBusClock(i2cClock_Hz);
    oled.begin();
    oled.setContrast(30);
    oledReady = true;
  } else if (!Wire.begin(oledSdaPin, oledSclPin, i2cClock_Hz)) {
    Serial.println("OLED bus initialization failed on GPIO5/GPIO6.");
    oledReady = false;
    return;
  }
  const uint8_t oledProbe = probeAddress(oledAddress7bit);
  Serial.printf("OLED 0x%02X on GPIO5/GPIO6, Wire status %u.\n",
                unsigned(oledAddress7bit), unsigned(oledProbe));
  oled.clearBuffer();
  const uint8_t *const fonts[] = {
    u8g2_font_logisoso32_tf, u8g2_font_logisoso20_tf, u8g2_font_logisoso16_tf,
    u8g2_font_9x15B_tf
  };
  const int width = oled.getDisplayWidth();
  for (size_t index = deviceName ? 1 : 0; index < sizeof(fonts) / sizeof(fonts[0]); ++index) {
    oled.setFont(fonts[index]);
    if (oled.getStrWidth(label) <= width) {
      break;
    }
  }
  oled.setFontPosBaseline();
  const int x = (width - oled.getStrWidth(label)) / 2;
  const int baseline = (oled.getDisplayHeight() + oled.getAscent() + oled.getDescent()) / 2;
  oled.drawStr(x, purpose == nullptr ? baseline : 21, label);
  if (purpose != nullptr) {
    oled.setFont(u8g2_font_logisoso16_tf);
    const int purposeX = (width - oled.getStrWidth(purpose)) / 2;
    oled.drawStr(purposeX, 39, purpose);
  }
  oled.sendBuffer();
  Wire.end();
}

bool beginExternalBus() {
  if (!Wire.begin(sdaPin, sclPin, i2cClock_Hz)) {
    Serial.println("External I2C setup failed on GPIO8/GPIO9.");
    return false;
  }
  Wire.setTimeOut(i2cTimeout_ms);
  return true;
}

bool checkIna228Behavior(uint8_t address7bit) {
  bool energyWasZero = false;
  bool chargeWasZero = false;
  const char *counterFailure = checkAccumulators(address7bit, energyWasZero, chargeWasZero);
  if (counterFailure != nullptr) {
    Serial.printf("Accumulator check failed: %s.\n", counterFailure);
    return false;
  }
  Serial.printf("ENERGY %s, CHARGE %s.\n", energyWasZero ? "already zero" : "cleared",
                chargeWasZero ? "already zero" : "cleared");

  float dieTemperature_C = 0;
  const char *adcFailure = checkAdc(address7bit, dieTemperature_C);
  if (adcFailure != nullptr) {
    Serial.printf("ADC check failed: %s.\n", adcFailure);
    return false;
  }
  Serial.printf("ADC OK %.2f C. Origin unverified.\n", dieTemperature_C);
  return true;
}

struct IdRegisterCheck {
  uint8_t address;
  uint8_t size_bytes;
  uint16_t mask;
  uint16_t expected;
};

struct DeviceId {
  const char *label;
  const char *purpose;
  uint8_t firstAddress7bit;
  uint8_t lastAddress7bit;
  IdRegisterCheck first;
  IdRegisterCheck second;
  bool (*checkBehavior)(uint8_t);
};

bool matchesIdRegister(uint8_t address7bit, const IdRegisterCheck &check);

// Source and model-specific caveats are listed in IDENTIFICATION.MD.
// Multi-byte match values below are written in wire order.
constexpr DeviceId deviceIds[] = {
  {"INA228", "POWER",   0x40, 0x4F, {manufacturerRegister, 2, 0xFFFF, tiManufacturerId},
                           {deviceRegister, 2, 0xFFF0, ina228DieId << 4}, checkIna228Behavior},
  {"INA238", "POWER",   0x40, 0x4F, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFF0, 0x2380}, nullptr},
  {"HDC1080", "HUMID",  0x40, 0x40, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFF, 0x1050}, nullptr},
  {"INA226", "POWER",   0x40, 0x4F, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFE, 0x2260}, nullptr},
  {"MCP9808", "TEMP",  0x18, 0x1F, {0x06, 2, 0xFFFF, 0x0054}, {0x07, 2, 0xFF00, 0x0400}, nullptr},
  {"TMP117", "TEMP",   0x48, 0x4B, {0x0F, 2, 0x0FFF, 0x0117}, {}, nullptr},
  {"BME280", "ENV",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0060}, {}, nullptr},
  {"BMP280", "PRESS",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0058}, {}, nullptr},
  {"BME68x", "ENV",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0061}, {}, nullptr},
  {"BMP388", "PRESS",   0x76, 0x77, {0x00, 1, 0x00FF, 0x0050}, {}, nullptr},
  {"LIS3DH", "ACCEL",   0x18, 0x19, {0x0F, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"LIS3DSH", "ACCEL",  0x1D, 0x1E, {0x0F, 1, 0x00FF, 0x003F}, {}, nullptr},
  {"ADXL34x", "ACCEL",  0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00E5}, {}, nullptr},
  {"ADXL34x", "ACCEL",  0x53, 0x53, {0x00, 1, 0x00FF, 0x00E5}, {}, nullptr},
  {"BNO055", "IMU",   0x28, 0x29, {0x07, 1, 0x00FF, 0x0000}, {0x00, 1, 0x00FF, 0x00A0}, nullptr},
  {"HTS221", "HUMID",   0x5F, 0x5F, {0x0F, 1, 0x00FF, 0x00BC}, {}, nullptr},
  {"LPS25Hx", "PRESS",  0x5C, 0x5D, {0x0F, 1, 0x00FF, 0x00BD}, {}, nullptr},
  {"CCS811", "AIR",   0x5A, 0x5B, {0x20, 1, 0x00FF, 0x0081}, {0x21, 1, 0x00F0, 0x0010}, nullptr},
  {"VCNL4040", "PROX", 0x60, 0x60, {0x0C, 2, 0xFFFF, 0x8601}, {}, nullptr},
};

bool matchesIdRegister(uint8_t address7bit, const IdRegisterCheck &check) {
  if (check.size_bytes == 0) {
    return true;
  }
  uint8_t bytes[2] = {};
  if (!readRegisterBytes(address7bit, check.address, bytes, check.size_bytes)) {
    return false;
  }
  const uint16_t value = check.size_bytes == 1 ? bytes[0] : registerWord(bytes[0], bytes[1]);
  return (value & check.mask) == check.expected;
}

// TI ADS101x and ADS111x datasheets, register maps and single-shot mode.
constexpr uint8_t adsConversionRegister = 0x00;
constexpr uint8_t adsConfigRegister = 0x01;
constexpr uint16_t adsStartOrReadyMask = 0x8000;
constexpr uint16_t adsMuxMask = 0x7000;
constexpr uint16_t adsResetConfig = 0x8583;
constexpr uint16_t adsConversionLowBits = 0x000F;
constexpr uint32_t adsConversionTimeout_ms = 25;  // Default rate: 128 SPS on ADS1115.
constexpr uint8_t adsSamplesPerInput = 4;

bool readAdsSingleShot(uint8_t address7bit, uint8_t input, uint16_t &sample) {
  // MUX codes 4–7 select AIN0–AIN3 relative to ground. Keep reset-state
  // gain, data rate, single-shot mode, and comparator-disabled settings.
  const uint16_t settings = (adsResetConfig & ~(adsMuxMask | adsStartOrReadyMask)) |
      (static_cast<uint16_t>(4 + input) << 12);
  if (!writeRegister16(address7bit, adsConfigRegister, settings | adsStartOrReadyMask)) {
    return false;
  }
  const uint32_t started_ms = millis();
  do {
    uint16_t config = 0;
    if (!readRegister16(address7bit, adsConfigRegister, config) ||
        (config & ~adsStartOrReadyMask) != settings) {
      return false;
    }
    if ((config & adsStartOrReadyMask) != 0) {
      return readRegister16(address7bit, adsConversionRegister, sample);
    }
    delay(1);
  } while (millis() - started_ms < adsConversionTimeout_ms);
  return false;
}

const char *identifyAdsConverter(uint8_t address7bit) {
  if (address7bit < 0x48 || address7bit > 0x4B ||
      !matchesIdRegister(address7bit, {0x02, 2, 0xFFFF, 0x8000}) ||
      !matchesIdRegister(address7bit, {0x03, 2, 0xFFFF, 0x7FFF})) {
    return "UNKNOWN";
  }

  uint16_t originalConfig = 0;
  if (!readRegister16(address7bit, adsConfigRegister, originalConfig) ||
      originalConfig != adsResetConfig) {
    Serial.println("ADS threshold signature matched. Skipping conversions without idle reset config.");
    return "ADS1x15?";
  }

  bool sampleOk = true;
  bool hasLowBits = false;
  for (uint8_t input = 0; input < 4 && sampleOk && !hasLowBits; ++input) {
    for (uint8_t attempt = 0; attempt < adsSamplesPerInput; ++attempt) {
      uint16_t sample = 0;
      sampleOk = readAdsSingleShot(address7bit, input, sample);
      if (!sampleOk) {
        break;
      }
      Serial.printf("ADS AIN%u raw=0x%04X.\n", unsigned(input), unsigned(sample));
      if ((sample & adsConversionLowBits) != 0) {
        hasLowBits = true;
        break;
      }
    }
  }

  uint16_t restored = 0;
  if (!writeRegister16(address7bit, adsConfigRegister, originalConfig & ~adsStartOrReadyMask) ||
      !readRegister16(address7bit, adsConfigRegister, restored) ||
      restored != originalConfig) {
    Serial.println("ADS config restore could not be verified. Power-cycle before reuse.");
    return "UNKNOWN";
  }
  if (sampleOk && hasLowBits) {
    Serial.println("ADS signature and 16-bit conversion data match ADS1115.");
    return "ADS1115";
  }
  Serial.println(sampleOk ? "ADS low four bits stayed zero. Resolution inconclusive."
                          : "ADS conversion or config readback failed.");
  return "ADS1x15?";
}

const char *identifyDevice(uint8_t address7bit, const char *&purpose) {
  purpose = nullptr;
  for (const DeviceId &device : deviceIds) {
    if (address7bit < device.firstAddress7bit || address7bit > device.lastAddress7bit ||
        !matchesIdRegister(address7bit, device.first) ||
        !matchesIdRegister(address7bit, device.second)) {
      continue;
    }

    Serial.printf("0x%02X: %s identification registers match.\n",
                  unsigned(address7bit), device.label);
    if (device.checkBehavior != nullptr && !device.checkBehavior(address7bit)) {
      return "UNKNOWN";
    }
    purpose = device.purpose;
    return device.label;
  }
  const char *ads = identifyAdsConverter(address7bit);
  if (strcmp(ads, "UNKNOWN") != 0) {
    purpose = "ADC";
  }
  return ads;
}

void runTest() {
  ++testRun;
  Serial.printf("Starting scan #%lu.\n", static_cast<unsigned long>(testRun));
  showDisplay("SCAN", false, nullptr);

  uint8_t found[lastScanAddress7bit - firstScanAddress7bit + 1];
  size_t foundCount = 0;
  if (beginExternalBus()) {
    for (uint8_t address = firstScanAddress7bit; address <= lastScanAddress7bit; ++address) {
      if (probeAddress(address) == 0) {
        found[foundCount++] = address;
        Serial.printf("Found: 0x%02X\n", unsigned(address));
      }
    }
  }

  if (foundCount == 0) {
    showDisplay("N/A", false, nullptr);
    delay(scanAddressDisplay_ms);
  }
  for (size_t index = 0; index < foundCount; ++index) {
    char addressLabel[3];
    snprintf(addressLabel, sizeof(addressLabel), "%02X", unsigned(found[index]));
    showDisplay(addressLabel, false, nullptr);
    delay(scanAddressDisplay_ms);
  }

  const char *identification = "UNKNOWN";
  const char *purpose = nullptr;
  if (foundCount != 0 && beginExternalBus()) {
    for (size_t index = 0; index < foundCount; ++index) {
      const uint8_t address = found[index];
      const uint8_t status = probeAddress(address);
      if (status != 0) {
        Serial.printf("0x%02X stopped responding after the scan (Wire status %u).\n",
                      unsigned(address), unsigned(status));
        continue;
      }
      identification = identifyDevice(address, purpose);
      if (strcmp(identification, "UNKNOWN") != 0) {
        break;
      }
    }
  }
  Serial.printf("Identification: %s.\n", identification);
  if (purpose != nullptr) {
    Serial.printf("Purpose: %s.\n", purpose);
  }
  showDisplay(identification, true, purpose);
}

void waitForBootButton(bool pressed) {
  const int expectedLevel = pressed ? LOW : HIGH;
  do {
    while (digitalRead(sclPin) != expectedLevel) {
      delay(5);
    }
    delay(buttonDebounce_ms);
  } while (digitalRead(sclPin) != expectedLevel);
}

void setup() {
  Serial.begin(115200);
  pinMode(scannerPullupPin, OUTPUT);
  digitalWrite(scannerPullupPin, HIGH);
  delay(1500);  // Give native USB serial time to reconnect after reset.
  Serial.println("INA228 tester started.");
  showDisplay("READY", false, nullptr);
  pinMode(sclPin, INPUT_PULLUP);
  Serial.printf("BOOT/GPIO9 before first test: %s.\n", digitalRead(sclPin) == HIGH ? "HIGH" : "LOW");
  waitForBootButton(false);
  runTest();
  pinMode(sclPin, INPUT_PULLUP);
}

void loop() {
  // BOOT shares the sensor clock. Test only once the button has released it.
  waitForBootButton(true);
  waitForBootButton(false);
  runTest();
  pinMode(sclPin, INPUT_PULLUP);
}
