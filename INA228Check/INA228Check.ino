#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "AddressCandidates.h"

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
constexpr uint16_t alertLatchMask = 1u << 15;
constexpr uint16_t conversionDelayMask = 0x3FC0;
constexpr uint16_t shuntRangeMask = 0x0010;
constexpr uint16_t shuntCalibrationMask = 0x7FFF;
constexpr uint8_t shuntCalibrationRegister = 0x02;
constexpr uint8_t shuntVoltageRegister = 0x04;
constexpr uint8_t busVoltageRegister = 0x05;
constexpr uint8_t accumulatorRegisters[] = {energyRegister, chargeRegister};
constexpr const char *accumulatorNames[] = {"ENERGY", "CHARGE"};
constexpr uint16_t conversionTimes_us[] = {50, 84, 150, 280, 540, 1052, 2074, 4120};
constexpr uint16_t conversionAverages[] = {1, 4, 16, 64, 128, 256, 512, 1024};
constexpr uint32_t conversionDelayStep_us = 2000;
constexpr uint32_t shotPollPause_ms = 1;
constexpr uint32_t accumulationWindow_ms = 60;
constexpr float dieTemperature_C_perCount = 0.0078125f;

U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, oledSclPin, oledSdaPin);
bool oledReady = false;
uint32_t testRun = 0;

enum class VerificationOutcome { Pass, Fail, Inconclusive, Skipped, CommunicationError };

struct VerificationReport {
  bool failed = false;
  bool incomplete = false;

  void record(VerificationOutcome outcome, const char *test, const char *detail) {
    const char *labels[] = {"PASS", "FAIL", "INCONCLUSIVE", "SKIPPED", "COMM ERROR"};
    Serial.printf("%s %s: %s.\n", labels[static_cast<unsigned>(outcome)], test, detail);
    failed |= outcome == VerificationOutcome::Fail;
    incomplete |= outcome == VerificationOutcome::CommunicationError;
  }
};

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

bool readRegisterBytes(uint8_t address7bit, uint8_t reg, uint8_t *bytes, size_t count,
                       bool stopAfterPointer = false) {
  Wire.beginTransmission(address7bit);
  if (Wire.write(reg) != 1) {
    Wire.endTransmission();
    return false;
  }
  // Use a repeated START unless the target's read sequence splits the transactions.
  if (Wire.endTransmission(stopAfterPointer) != 0 ||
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

VerificationOutcome writeVerifiedRegister(uint8_t address7bit, uint8_t reg, uint16_t value,
                                          uint16_t mask, VerificationReport &report,
                                          const char *test) {
  uint16_t actual = 0;
  if (!writeRegister16(address7bit, reg, value) || !readRegister16(address7bit, reg, actual)) {
    report.record(VerificationOutcome::CommunicationError, test, "I2C write or readback failed");
    return VerificationOutcome::CommunicationError;
  }
  Serial.printf("%s: expected 0x%04X, read 0x%04X (mask 0x%04X).\n",
                test, unsigned(value), unsigned(actual), unsigned(mask));
  const auto outcome = (actual & mask) == (value & mask)
      ? VerificationOutcome::Pass : VerificationOutcome::Fail;
  report.record(outcome, test, "configuration readback");
  return outcome;
}

bool readIna228Raw(uint8_t address7bit, uint8_t reg, size_t count_bytes, uint64_t &raw) {
  uint8_t bytes[accumulatorSize_bytes];
  if (!readRegisterBytes(address7bit, reg, bytes, count_bytes)) {
    return false;
  }
  raw = 0;
  for (size_t index = 0; index < count_bytes; ++index) {
    raw = (raw << 8) | bytes[index];
  }
  return true;
}

bool readAccumulatorPair(uint8_t address7bit, uint64_t (&raw)[2], VerificationReport &report) {
  bool ok = true;
  for (size_t index = 0; index < 2; ++index) {
    const bool received = readIna228Raw(address7bit, accumulatorRegisters[index],
                                      accumulatorSize_bytes, raw[index]);
    report.record(received ? VerificationOutcome::Pass : VerificationOutcome::CommunicationError,
                  accumulatorNames[index], "five-byte register read");
    ok &= received;
  }
  return ok;
}

constexpr uint16_t ina228AdcConfig(uint16_t mode, uint16_t timeIndex, uint16_t averageIndex) {
  return (mode << 12) | (timeIndex << 9) | (timeIndex << 6) | (timeIndex << 3) | averageIndex;
}

void checkIna228Accumulators(uint8_t address7bit, uint16_t config, uint16_t shutdownAdc,
                             VerificationReport &report, bool &adcStopped) {
  uint64_t first[2] = {};
  uint64_t later[2] = {};
  uint64_t before[2] = {};
  uint64_t after[2] = {};
  uint16_t calibration = 0;
  if (!readRegister16(address7bit, shuntCalibrationRegister, calibration)) {
    report.record(VerificationOutcome::CommunicationError, "accumulator activity", "SHUNT_CAL read failed");
  } else if ((calibration & shuntCalibrationMask) == 0) {
    report.record(VerificationOutcome::Skipped, "accumulator activity", "existing SHUNT_CAL is zero");
  } else {
    // All channels continuous, 1052 us each, one sample. Keep the module's calibration and range.
    adcStopped = false;
    if (writeVerifiedRegister(address7bit, adcConfigRegister, ina228AdcConfig(15, 5, 0), 0xFFFF,
                              report, "continuous ADC") == VerificationOutcome::Pass) {
      delay(10);
      const bool firstRead = readAccumulatorPair(address7bit, first, report);
      delay(accumulationWindow_ms);
      const bool laterRead = readAccumulatorPair(address7bit, later, report);
      if (firstRead && laterRead) {
        for (size_t index = 0; index < 2; ++index) {
          const char *name = accumulatorNames[index];
          Serial.printf("%s continuous raw: 0x%010llX -> 0x%010llX in about %lu ms.\n", name,
                        static_cast<unsigned long long>(first[index]), static_cast<unsigned long long>(later[index]),
                        static_cast<unsigned long>(accumulationWindow_ms));
          const bool changed = first[index] != later[index];
          report.record(changed ? VerificationOutcome::Pass : VerificationOutcome::Inconclusive,
                        name, changed ? "autonomous accumulation observed" : "no change without stimulus");
        }
      }
    }
  }

  adcStopped = writeVerifiedRegister(address7bit, adcConfigRegister, shutdownAdc, 0xFFFF,
                                     report, "ADC shutdown") == VerificationOutcome::Pass;
  if (!adcStopped || !readAccumulatorPair(address7bit, before, report)) {
    report.record(VerificationOutcome::Skipped, "accumulator clear", "shutdown or baseline read unavailable");
    return;
  }
  if (!writeRegister16(address7bit, configRegister, config | resetAccumulatorsMask)) {
    report.record(VerificationOutcome::CommunicationError, "accumulator clear", "RSTACC write failed");
    return;
  }
  if (!readAccumulatorPair(address7bit, after, report)) {
    return;
  }
  for (size_t index = 0; index < 2; ++index) {
    const char *name = accumulatorNames[index];
    Serial.printf("%s stopped raw before/after RSTACC: 0x%010llX -> 0x%010llX; expected zero.\n", name,
                  static_cast<unsigned long long>(before[index]), static_cast<unsigned long long>(after[index]));
    if (after[index] != 0) {
      report.record(VerificationOutcome::Fail, name, "nonzero after clear with ADC stopped");
    } else if (before[index] == 0) {
      report.record(VerificationOutcome::Inconclusive, name, "clear write acknowledged, counter already zero");
    } else {
      report.record(VerificationOutcome::Pass, name, "nonzero-to-zero reset observed");
    }
  }
}

bool runIna228Shot(uint8_t address7bit, uint16_t mode, uint16_t timeIndex, uint16_t averageIndex,
                   uint32_t initialDelay_us, const char *name, VerificationReport &report,
                   bool &timingMatched) {
  timingMatched = false;
  const uint16_t adc = ina228AdcConfig(mode, timeIndex, averageIndex);
  const unsigned channels = ((mode & 1u) != 0) + ((mode & 2u) != 0) + ((mode & 4u) != 0);
  const uint32_t expected_us = initialDelay_us +
      uint32_t(conversionTimes_us[timeIndex]) * conversionAverages[averageIndex] * channels;
  const uint32_t started_us = micros();
  if (!writeRegister16(address7bit, adcConfigRegister, adc)) {
    report.record(VerificationOutcome::CommunicationError, name, "trigger write failed");
    return false;
  }
  const uint32_t writeEnd_us = micros() - started_us;
  uint16_t actual = 0;
  if (!readRegister16(address7bit, adcConfigRegister, actual)) {
    report.record(VerificationOutcome::CommunicationError, name, "ADC_CONFIG read failed");
    return false;
  }
  if (actual != adc) {
    Serial.printf("%s ADC_CONFIG expected 0x%04X, read 0x%04X.\n", name, unsigned(adc), unsigned(actual));
    report.record(VerificationOutcome::Fail, name, "ADC_CONFIG readback mismatch");
    return false;
  }

  uint32_t lastBusyStart_us = 0;
  bool sawBusy = false;
  const uint32_t timeout_us = expected_us + 50000;
  while (uint32_t(micros() - started_us) < timeout_us) {
    uint16_t diagnostics = 0;
    const uint32_t pollStart_us = micros() - started_us;
    if (!readRegister16(address7bit, diagAlertRegister, diagnostics)) {
      report.record(VerificationOutcome::CommunicationError, name, "DIAG_ALRT read failed");
      return false;
    }
    const uint32_t pollEnd_us = micros() - started_us;
    if (!(diagnostics & trimMemoryOkMask)) {
      report.record(VerificationOutcome::Fail, name, "MEMSTAT reports a trim checksum error");
      return false;
    }
    if (diagnostics & conversionReadyMask) {
      const uint32_t lower_us = sawBusy && lastBusyStart_us > writeEnd_us ? lastBusyStart_us - writeEnd_us : 0;
      const uint32_t upper_us = pollEnd_us;
      // TI specifies +/-1% oscillator tolerance over temperature. Extra allowance covers wake-up
      // and timing-model uncertainty; the transaction bracket includes I2C and scheduling.
      const uint32_t allowance_us = expected_us / 50 + 1000;
      const bool resolvesTiming = sawBusy && upper_us - lower_us <= expected_us / 2;
      timingMatched = resolvesTiming && lower_us <= expected_us + allowance_us &&
          upper_us + allowance_us >= expected_us;
      Serial.printf("%s: %u channel(s), %u averages, delay %lu us, nominal %lu us, "
                    "completion bracket %lu..%lu us.\n", name, channels,
                    unsigned(conversionAverages[averageIndex]), static_cast<unsigned long>(initialDelay_us),
                    static_cast<unsigned long>(expected_us), static_cast<unsigned long>(lower_us),
                    static_cast<unsigned long>(upper_us));
      report.record(sawBusy ? VerificationOutcome::Pass : VerificationOutcome::Inconclusive,
                    name, sawBusy ? "busy-to-ready observed; MEMSTAT normal" : "ready observed without a busy sample");
      report.record(timingMatched ? VerificationOutcome::Pass : VerificationOutcome::Inconclusive,
                    name, timingMatched ? "timing matches nominal window" :
                    (resolvesTiming ? "timing outside nominal window; bench confirmation needed" :
                                      "polling bracket too wide to verify timing"));
      // Table 7-16 explicitly guarantees read-to-clear with ALATCH enabled.
      if (diagnostics & alertLatchMask) {
        uint16_t afterRead = 0;
        if (!readRegister16(address7bit, diagAlertRegister, afterRead)) {
          report.record(VerificationOutcome::CommunicationError, name, "CNVRF clear readback failed");
        } else {
          report.record(afterRead & conversionReadyMask ? VerificationOutcome::Fail : VerificationOutcome::Pass,
                        name, "CNVRF should clear after a read with ALATCH enabled");
        }
      }
      return true;
    }
    lastBusyStart_us = pollStart_us;
    sawBusy = true;
    delay(shotPollPause_ms);
  }
  Serial.printf("%s: nominal %lu us, timeout %lu us.\n", name,
                static_cast<unsigned long>(expected_us), static_cast<unsigned long>(timeout_us));
  report.record(VerificationOutcome::Inconclusive, name, "conversion-ready not observed within polling deadline");
  return false;
}

constexpr int32_t signedIna228Counts(uint32_t raw, uint32_t signBit) {
  return static_cast<int32_t>(raw) - (raw & signBit ? static_cast<int32_t>(signBit * 2) : 0);
}

static_assert(signedIna228Counts(0xFFFF, 0x8000) == -1, "INA228 temperature sign");
static_assert(signedIna228Counts(0x80000, 0x80000) == -524288, "INA228 shunt sign");

bool readIna228Temperature(uint8_t address7bit, float &temperature_C, VerificationReport &report) {
  uint16_t raw = 0;
  if (!readRegister16(address7bit, dieTempRegister, raw)) {
    report.record(VerificationOutcome::CommunicationError, "die temperature", "DIETEMP read failed");
    return false;
  }
  temperature_C = signedIna228Counts(raw, 0x8000) * dieTemperature_C_perCount;
  Serial.printf("DIETEMP 0x%04X = %.3f C.\n", unsigned(raw), temperature_C);
  const bool inOperatingRange = temperature_C >= -40.0f && temperature_C <= 125.0f;
  report.record(inOperatingRange ? VerificationOutcome::Pass : VerificationOutcome::Inconclusive,
                "die temperature", inOperatingRange ? "within specified operating range" :
                                                       "outside operating range; no reference temperature");
  return true;
}

void checkIna228VoltageFormat(uint8_t address7bit, uint16_t config, VerificationReport &report) {
  for (unsigned range = 0; range < 2; ++range) {
    const uint16_t settings = (config & ~shuntRangeMask) | (range ? shuntRangeMask : 0);
    if (writeVerifiedRegister(address7bit, configRegister, settings, configSettingsMask | 0x000F,
                              report, "ADC range") != VerificationOutcome::Pass) {
      return;
    }
    uint8_t firstLowBits[2] = {};
    uint8_t changedLowBits[2] = {};
    bool reservedZero[2] = {true, true};
    const uint8_t registers[] = {shuntVoltageRegister, busVoltageRegister};
    const char *names[] = {"VSHUNT", "VBUS"};
    const unsigned averageIndex = range ? 1 : 0;
    Serial.printf("Voltage samples: shunt range +/-%s mV, averages %u.\n",
                  range ? "40.96" : "163.84", unsigned(conversionAverages[averageIndex]));
    for (unsigned sample = 0; sample < 3; ++sample) {
      bool timingMatched = false;
      if (!runIna228Shot(address7bit, 3, 7, averageIndex, 0, "bus + shunt shot", report, timingMatched)) {
        report.record(VerificationOutcome::Skipped, "voltage format", "fresh conversion unavailable");
        return;
      }
      for (size_t index = 0; index < 2; ++index) {
        uint64_t raw = 0;
        if (!readIna228Raw(address7bit, registers[index], 3, raw)) {
          report.record(VerificationOutcome::CommunicationError, names[index], "three-byte read failed");
          return;
        }
        const uint32_t counts = raw >> 4;
        const uint8_t lowBits = counts & 0x0F;
        reservedZero[index] &= (raw & 0x0F) == 0;
        if (sample == 0) {
          firstLowBits[index] = lowBits;
        }
        changedLowBits[index] |= firstLowBits[index] ^ lowBits;
        Serial.printf("%s raw 0x%06lX, %ld counts.\n", names[index], static_cast<unsigned long>(raw),
                      static_cast<long>(signedIna228Counts(counts, 0x80000)));
      }
    }
    for (size_t index = 0; index < 2; ++index) {
      report.record(reservedZero[index] ? VerificationOutcome::Pass : VerificationOutcome::Fail,
                    names[index], "reserved raw bits 3:0 must read zero");
      report.record(changedLowBits[index] ? VerificationOutcome::Pass : VerificationOutcome::Inconclusive,
                    names[index], changedLowBits[index] ? "low measurement bits varied; supporting format evidence" :
                                                         "low measurement bits did not vary; resolution unverified");
    }
  }
}

void showDisplay(const char *label, bool deviceName, const char *purpose, const char *verification = nullptr) {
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
  const size_t firstFont = verification != nullptr ? 2 : (deviceName ? 1 : 0);
  for (size_t index = firstFont; index < sizeof(fonts) / sizeof(fonts[0]); ++index) {
    oled.setFont(fonts[index]);
    if (oled.getStrWidth(label) <= width) {
      break;
    }
  }
  oled.setFontPosBaseline();
  const int x = (width - oled.getStrWidth(label)) / 2;
  const int baseline = (oled.getDisplayHeight() + oled.getAscent() + oled.getDescent()) / 2;
  constexpr int purposeBaseline = 27;
  const int resultBaseline = oled.getDisplayHeight() - 1;
  oled.drawStr(x, verification != nullptr ? 16 : (purpose == nullptr ? baseline : 21), label);
  if (purpose != nullptr) {
    oled.setFont(verification != nullptr ? u8g2_font_6x10_tf : u8g2_font_logisoso16_tf);
    if (oled.getStrWidth(purpose) > width) {
      oled.setFont(u8g2_font_6x10_tf);
    }
    const int purposeX = (width - oled.getStrWidth(purpose)) / 2;
    oled.drawStr(purposeX, verification != nullptr ? purposeBaseline : 39, purpose);
  }
  if (verification != nullptr && strcmp(verification, "GENUINE") == 0) {
    // The pinned U8g2 library starts Logisoso at 16 px. This 10 px bitmap
    // uses its Logisoso 16 glyphs scaled down to leave a gap below POWER.
    constexpr int genuineWidth = 40;
    constexpr int genuineHeight = 10;
    static const uint8_t genuineBitmap[] = {
    0xCE, 0x37, 0xCB, 0x26, 0xFB,
    0xDB, 0x70, 0xCB, 0x66, 0x1B,
    0xD1, 0x70, 0xCB, 0x66, 0x0B,
    0xC1, 0x70, 0xCB, 0xE6, 0x0B,
    0xC1, 0xF3, 0xCB, 0xE6, 0x7B,
    0xDD, 0xF3, 0xCB, 0xE6, 0x7B,
    0xD9, 0xB0, 0xCB, 0xA6, 0x0B,
    0xD1, 0xB0, 0xCB, 0xA6, 0x0B,
    0xDB, 0xB0, 0xDB, 0x26, 0x1B,
    0xDE, 0x37, 0x73, 0x26, 0xFB,
    };
    oled.drawXBM((width - genuineWidth) / 2, resultBaseline + 1 - genuineHeight,
                 genuineWidth, genuineHeight, genuineBitmap);
  } else if (verification != nullptr) {
    oled.setFont(u8g2_font_9x15B_tf);
    if (oled.getStrWidth(verification) > width ||
        oled.getAscent() > resultBaseline - purposeBaseline) {
      oled.setFont(u8g2_font_6x10_tf);
    }
    oled.drawStr((width - oled.getStrWidth(verification)) / 2, resultBaseline, verification);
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

const char *checkIna228Behavior(uint8_t address7bit) {
  VerificationReport report;
  uint16_t config = 0;
  uint16_t originalAdc = 0;
  if (!readRegister16(address7bit, configRegister, config) ||
      !readRegister16(address7bit, adcConfigRegister, originalAdc)) {
    report.record(VerificationOutcome::CommunicationError, "INA228 settings snapshot", "no device settings written");
    Serial.println("INA228 assessment: ID match only; I2C communication error.");
    return "I2C ERR";
  }
  config &= configSettingsMask;
  const uint16_t shutdownAdc = originalAdc & ~adcModeMask;
  bool adcStopped = false;
  checkIna228Accumulators(address7bit, config, shutdownAdc, report, adcStopped);

  unsigned timingMatches = 0;
  unsigned timingCases = 0;
  if (adcStopped) {
    const uint16_t noDelay = config & ~conversionDelayMask;
    for (unsigned delaySteps : {0u, 16u}) {
      const uint16_t settings = noDelay | (delaySteps << 6);
      if (writeVerifiedRegister(address7bit, configRegister, settings, configSettingsMask | 0x000F,
                                report, "conversion-delay configuration") != VerificationOutcome::Pass) {
        break;
      }
      // Mode bits 1/2/4 select bus/shunt/temperature. Keep the 16x temperature shot.
      const unsigned modes[] = {4, 4, 4, 1, 2};
      const unsigned timeIndices[] = {7, 7, 6, 6, 7};
      const unsigned averageIndices[] = {1, 2, 1, 1, 1};
      const char *names[] = {"temperature 4x", "temperature 16x", "temperature 4x shorter", "bus only", "shunt only"};
      float previousTemperature_C = 0;
      bool haveTemperature = false;
      for (size_t index = 0; index < (delaySteps ? 1u : 5u); ++index) {
        bool timingMatched = false;
        const bool ready = runIna228Shot(address7bit, modes[index], timeIndices[index], averageIndices[index],
                                        delaySteps * conversionDelayStep_us,
                                        delaySteps ? "temperature 4x + delay" : names[index], report, timingMatched);
        ++timingCases;
        timingMatches += timingMatched;
        if (ready && modes[index] == 4) {
          float temperature_C = 0;
          if (readIna228Temperature(address7bit, temperature_C, report)) {
            if (haveTemperature) {
              Serial.printf("Repeat temperature difference: %.3f C (no reference).\n",
                            temperature_C - previousTemperature_C);
            }
            previousTemperature_C = temperature_C;
            haveTemperature = true;
          }
        }
      }
    }

    if (writeVerifiedRegister(address7bit, adcConfigRegister, shutdownAdc, 0xFFFF,
                              report, "ADC shutdown before voltage samples") == VerificationOutcome::Pass) {
      checkIna228VoltageFormat(address7bit, noDelay, report);
    }
  } else {
    report.record(VerificationOutcome::Skipped, "timing and measurement format", "ADC shutdown unverified");
  }

  // Restore CONFIG before restarting the saved ADC mode. Attempt both even after an error.
  const auto configRestored = writeVerifiedRegister(address7bit, configRegister, config,
      configSettingsMask | 0x000F, report, "restore CONFIG");
  const auto adcRestored = writeVerifiedRegister(address7bit, adcConfigRegister, originalAdc,
      0xFFFF, report, "restore ADC_CONFIG");
  const bool restored = configRestored == VerificationOutcome::Pass && adcRestored == VerificationOutcome::Pass;
  if (!restored) {
    Serial.println("Settings restoration unverified. Disconnect and power-cycle the isolated breakout.");
  }
  Serial.printf("INA228 timing fingerprint: %u/%u attempted cases matched (6 planned).\n",
                timingMatches, timingCases);
  const char *status = "UNCLEAR";
  if (report.failed && !report.incomplete && restored) {
    status = "FAKE";
    Serial.println("INA228 assessment: ID match; documented behavior mismatch. Investigate on the bench.");
  } else if (report.incomplete || !restored) {
    status = restored ? "I2C ERR" : "CFG ERR";
    Serial.println("INA228 assessment: ID match; verification incomplete due to I2C or restoration error.");
  } else if (timingMatches == 6) {
    status = "GENUINE";
    Serial.println("INA228 assessment: extended functional evidence; see individual optional results.");
  } else {
    Serial.println("INA228 assessment: ID match; extended timing fingerprint inconclusive.");
  }
  Serial.println("Manufacturer provenance is unverified.");
  return status;
}

struct IdRegisterCheck {
  uint8_t address;
  uint8_t size_bytes;
  uint16_t mask;
  uint16_t expected;
  bool stopAfterPointer;
  uint8_t prefix_bytes;
};

struct DeviceId {
  const char *label;
  const char *purpose;
  uint8_t firstAddress7bit;
  uint8_t lastAddress7bit;
  IdRegisterCheck first;
  IdRegisterCheck second;
  const char *(*checkBehavior)(uint8_t);
  IdRegisterCheck third;
  IdRegisterCheck fourth;
};

bool matchesIdRegister(uint8_t address7bit, const IdRegisterCheck &check);

// Source and model-specific caveats are listed in IDENTIFICATION.MD.
// Multi-byte match values below are written in wire order.
constexpr DeviceId deviceIds[] = {
  {"MAX14640", "USB", 0x35, 0x35, {0x00, 1, 0x00F0, 0x0010}, {}, nullptr},
  {"MAX14651", "USB", 0x15, 0x15, {0x00, 1, 0x00F0, 0x0020}, {}, nullptr},
  {"MAX20361", "POWER", 0x15, 0x15, {0x00, 1, 0x00FF, 0x0011}, {}, nullptr},
  {"MAX77932C", "POWER", 0x68, 0x68, {0x16, 1, 0x00FF, 0x0060}, {0x15, 1, 0x00F0, 0x0080}, nullptr},
  // Check NCP6922C before other probes can read its clear-on-read interrupt registers.
  {"NCP6922C", "POWER", 0x14, 0x14, {0x11, 2, 0xFFFF, 0x0C3B}, {}, nullptr},
  {"NCP6922C", "POWER", 0x18, 0x18, {0x11, 2, 0xFFFF, 0x0C3C}, {}, nullptr},
  {"NCP6922C", "POWER", 0x18, 0x18, {0x11, 2, 0xFFFF, 0x0C2C}, {}, nullptr},
  // Check these regulators before generic reads of their interrupt-acknowledge registers.
  {"NCV6336", "POWER", 0x10, 0x10, {0x03, 1, 0x00FF, 0x0015}, {0x05, 1, 0x000F, 0x0000}, nullptr},
  {"NCV6336", "POWER", 0x14, 0x14, {0x03, 1, 0x00FF, 0x0015}, {0x05, 1, 0x000F, 0x0000}, nullptr},
  {"NCV6336", "POWER", 0x18, 0x18, {0x03, 1, 0x00FF, 0x0015}, {0x05, 1, 0x000F, 0x0000}, nullptr},
  {"NCV6336", "POWER", 0x1C, 0x1C, {0x03, 1, 0x00FF, 0x0015}, {0x05, 1, 0x000F, 0x0000}, nullptr},
  {"NCV6356", "POWER", 0x10, 0x10, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x14, 0x14, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x18, 0x18, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x1C, 0x1C, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x60, 0x60, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x64, 0x64, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x68, 0x68, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV6356", "POWER", 0x6C, 0x6C, {0x03, 2, 0xFFFF, 0x2001}, {}, nullptr},
  {"NCV91300", "POWER", 0x10, 0x10, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x14, 0x14, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x18, 0x18, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x1C, 0x1C, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x60, 0x60, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x64, 0x64, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x68, 0x68, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCV91300", "POWER", 0x6C, 0x6C, {0x06, 2, 0xFFFF, 0x9385}, {0x08, 1, 0x000F, 0x0001}, nullptr},
  {"NCP6914", "POWER", 0x10, 0x10, {0x31, 2, 0xFFFF, 0x0300}, {0x33, 1, 0x00FF, 0x0000}, nullptr},
  {"INA228", "POWER",   0x40, 0x4F, {manufacturerRegister, 2, 0xFFFF, tiManufacturerId},
                           {deviceRegister, 2, 0xFFF0, ina228DieId << 4}, checkIna228Behavior},
  {"INA238", "POWER",   0x40, 0x4F, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFF0, 0x2380}, nullptr},
  {"HDC10x0", "HUMID",  0x40, 0x40, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFF, 0x1050}, nullptr},
  {"INA226", "POWER",   0x40, 0x4F, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFE, 0x2260}, nullptr},
  {"RT605x", "POWER", 0x40, 0x4F, {0xFE, 2, 0xFFFF, 0x1214}, {0xFF, 2, 0xFFF0, 0x2260}, nullptr},
  // HDC20xx exposes low-byte registers first. Compare the bytes in bus order.
  {"HDC20xx", "HUMID",  0x40, 0x41, {0xFC, 2, 0xFFFF, 0x4954}, {0xFE, 2, 0xFFFF, 0xD007}, nullptr},
  {"MCP9808", "TEMP",  0x18, 0x1F, {0x06, 2, 0xFFFF, 0x0054}, {0x07, 2, 0xFF00, 0x0400}, nullptr},
  {"AT30TSx", "TEMP",   0x18, 0x1F, {0x06, 2, 0xFFFF, 0x001F}, {0x07, 2, 0xFF00, 0x8200}, nullptr},
  {"TMP117", "TEMP",   0x48, 0x4B, {0x0F, 2, 0x0FFF, 0x0117}, {}, nullptr},
  {"BME280", "ENV",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0060}, {}, nullptr},
  {"BMP280", "PRESS",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0058}, {}, nullptr},
  {"BMP ID55", "PRESS", 0x77, 0x77, {0xD0, 1, 0x00FF, 0x0055}, {}, nullptr},
  {"BME68x", "ENV",   0x76, 0x77, {0xD0, 1, 0x00FF, 0x0061}, {}, nullptr},
  {"BMP38x", "PRESS",   0x76, 0x77, {0x00, 1, 0x00FF, 0x0050}, {}, nullptr},
  {"BMP390", "PRESS",   0x76, 0x77, {0x00, 1, 0x00FF, 0x0060}, {}, nullptr},
  {"ST ACC33", "ACCEL", 0x18, 0x18, {0x0F, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"ACC33", "ACCEL", 0x19, 0x19, {0x0F, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"ACC33", "ACCEL", 0x19, 0x19, {0x0F, 1, 0x00FF, 0x0033, true}, {}, nullptr},
  {"LIS3DSH", "ACCEL",  0x1D, 0x1E, {0x0F, 1, 0x00FF, 0x003F}, {}, nullptr},
  {"ADXL-E5", "ACCEL",  0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00E5}, {}, nullptr},
  {"ADXL-E5", "ACCEL",  0x53, 0x53, {0x00, 1, 0x00FF, 0x00E5}, {}, nullptr},
  {"BNO055", "IMU",   0x28, 0x29, {0x07, 1, 0x00FF, 0x0000}, {0x00, 1, 0x00FF, 0x00A0}, nullptr},
  {"BHA260AB", "HUB", 0x28, 0x29, {0x1C, 1, 0x00FF, 0x0089}, {0x1D, 1, 0x00FE, 0x0002}, nullptr},
  {"HTS221", "HUMID",   0x5F, 0x5F, {0x0F, 1, 0x00FF, 0x00BC}, {}, nullptr},
  {"LPS25Hx", "PRESS",  0x5C, 0x5D, {0x0F, 1, 0x00FF, 0x00BD}, {}, nullptr},
  {"CCS811", "AIR",   0x5A, 0x5B, {0x20, 1, 0x00FF, 0x0081}, {0x21, 1, 0x00F0, 0x0010}, nullptr},
  {"VCNLx040", "PROX", 0x60, 0x60, {0x0C, 2, 0xFFFF, 0x8601}, {}, nullptr},
  // Datasheet-verified ambient pressure and motion sensor probes.
  {"LIS2DWx", "ACCEL", 0x18, 0x19, {0x0F, 1, 0x00FF, 0x0044}, {}, nullptr},
  {"LIS2DU12", "ACCEL", 0x18, 0x19, {0x43, 1, 0x00FF, 0x0045}, {}, nullptr},
  {"LIS2DUXS", "ACCEL", 0x18, 0x19, {0x0F, 1, 0x00FF, 0x0047}, {}, nullptr},
  {"LSM303C", "ACCEL", 0x1D, 0x1D, {0x0F, 1, 0x00FF, 0x0041}, {}, nullptr},
  {"ISM303", "ACCEL", 0x1D, 0x1D, {0x0F, 1, 0x00FF, 0x0043}, {}, nullptr},
  {"ST MAG", "MAG", 0x1C, 0x1C, {0x0F, 1, 0x00FF, 0x003D}, {}, nullptr},
  {"ST MAG", "MAG", 0x1E, 0x1E, {0x0F, 1, 0x00FF, 0x003D}, {}, nullptr},
  {"LPS22/33", "PRESS", 0x5C, 0x5D, {0x0F, 1, 0x00FF, 0x00B1}, {}, nullptr},
  {"LPS22/27", "PRESS", 0x5C, 0x5D, {0x0F, 1, 0x00FF, 0x00B3}, {}, nullptr},
  {"ILPS22QS", "PRESS", 0x5C, 0x5C, {0x0F, 1, 0x00FF, 0x00B4}, {}, nullptr},
  {"ST IMU6A", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x006A}, {}, nullptr},
  {"ST IMU6B", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x006B}, {}, nullptr},
  {"ST IMU69", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x0069}, {}, nullptr},
  {"QMI8658", "IMU", 0x6A, 0x6B, {0x00, 1, 0x00FF, 0x0005}, {0x01, 1, 0x00FF, 0x007C}, nullptr},
  {"LSM6DSOx", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x006C}, {}, nullptr},
  {"LSM6DSVx", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x0070}, {}, nullptr},
  {"ADXL313", "ACCEL", 0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00CB}, nullptr},
  {"ADXL313", "ACCEL", 0x53, 0x53, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00CB}, nullptr},
  {"ADXL355", "ACCEL", 0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00ED}, nullptr},
  {"ADXL355", "ACCEL", 0x53, 0x53, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00ED}, nullptr},
  {"ADXL359", "ACCEL", 0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00E9}, nullptr},
  {"ADXL359", "ACCEL", 0x53, 0x53, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00E9}, nullptr},
  {"ADXL367", "ACCEL", 0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00F7}, nullptr},
  {"ADXL367", "ACCEL", 0x53, 0x53, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00F7}, nullptr},
  {"ADXL373", "ACCEL", 0x1D, 0x1D, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00FA}, nullptr},
  {"ADXL373", "ACCEL", 0x53, 0x53, {0x00, 1, 0x00FF, 0x00AD}, {0x02, 1, 0x00FF, 0x00FA}, nullptr},
  {"MMA8451", "ACCEL", 0x1C, 0x1D, {0x0D, 1, 0x00FF, 0x001A}, {}, nullptr},
  {"MMA8450Q", "ACCEL", 0x1C, 0x1D, {0x0F, 1, 0x00FF, 0x00C6}, {}, nullptr},
  {"MC3416x", "ACCEL", 0x4C, 0x4C, {0x18, 1, 0x00FF, 0x00A0}, {}, nullptr},
  {"MC3416x", "ACCEL", 0x6C, 0x6C, {0x18, 1, 0x00FF, 0x00A0}, {}, nullptr},
  {"MC363x", "ACCEL", 0x4C, 0x4C, {0x18, 1, 0x00FF, 0x0071}, {}, nullptr},
  {"MC363x", "ACCEL", 0x6C, 0x6C, {0x18, 1, 0x00FF, 0x0071}, {}, nullptr},
  {"KX022A", "ACCEL", 0x1E, 0x1F, {0x0F, 1, 0x00FF, 0x00C8}, {}, nullptr},
  {"QMA6100P", "ACCEL", 0x12, 0x13, {0x00, 1, 0x00FF, 0x0090}, {}, nullptr},
  {"STK8321", "ACCEL", 0x0F, 0x0F, {0x00, 1, 0x00FF, 0x0021}, {}, nullptr},
  {"STK8321", "ACCEL", 0x1F, 0x1F, {0x00, 1, 0x00FF, 0x0021}, {}, nullptr},
  {"STK8BA58", "ACCEL", 0x18, 0x18, {0x00, 1, 0x00FF, 0x0087}, {}, nullptr},
  {"MSA ID13", "ACCEL", 0x62, 0x62, {0x01, 1, 0x00FF, 0x0013}, {}, nullptr},
  {"MMA8452", "ACCEL", 0x1C, 0x1D, {0x0D, 1, 0x00FF, 0x002A}, {}, nullptr},
  {"MMA8453", "ACCEL", 0x1C, 0x1D, {0x0D, 1, 0x00FF, 0x003A}, {}, nullptr},
  {"MMA8652", "ACCEL", 0x1D, 0x1D, {0x0D, 1, 0x00FF, 0x004A}, {}, nullptr},
  {"MMA8653", "ACCEL", 0x1D, 0x1D, {0x0D, 1, 0x00FF, 0x005A}, {}, nullptr},
  {"MAG3110", "MAG",    0x0E, 0x0E, {0x07, 1, 0x00FF, 0x00C4}, {}, nullptr},
  {"MPL3115", "PRESS",  0x60, 0x60, {0x0C, 1, 0x00FF, 0x00C4}, {}, nullptr},
  {"ADT742x", "TEMP",   0x48, 0x4B, {0x0B, 1, 0x00FF, 0x00CB}, {}, nullptr},
  {"INA236", "POWER",   0x40, 0x43, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFF8, 0xA080}, nullptr},
  {"INA236", "POWER",   0x48, 0x4B, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFF8, 0xA080}, nullptr},
  // Additional motion, temperature, and power-monitor catalog batches.
  {"LIS302DL", "ACCEL", 0x1C, 0x1D, {0x0F, 1, 0x00FF, 0x003B}, {}, nullptr},
  {"ST ACC32", "ACCEL", 0x18, 0x19, {0x0F, 1, 0x00FF, 0x0032}, {}, nullptr},
  {"BOS ACC13", "ACCEL", 0x18, 0x19, {0x00, 1, 0x00FF, 0x0013}, {}, nullptr},
  {"BOS ACC1A", "ACCEL", 0x18, 0x19, {0x00, 1, 0x00FF, 0x001A}, {}, nullptr},
  {"BOS ACCFA", "ACCEL", 0x18, 0x19, {0x00, 1, 0x00FF, 0x00FA}, {}, nullptr},
  {"BMI088", "ACCEL", 0x18, 0x19, {0x00, 1, 0x00FF, 0x001E}, {}, nullptr},
  {"ICM-20948", "IMU", 0x68, 0x69, {0x7F, 1, 0x0030, 0x0000}, {0x00, 1, 0x00FF, 0x00EA}, nullptr},
  {"BOS GYR0F", "GYRO", 0x68, 0x69, {0x00, 1, 0x00FF, 0x000F}, {}, nullptr},
  {"BMG250", "GYRO", 0x68, 0x69, {0x00, 1, 0x00FF, 0x00D5}, {}, nullptr},
  {"BMI260", "IMU", 0x68, 0x69, {0x00, 1, 0x00FF, 0x0027}, {0x03, 1, 0x0010, 0x0010}, nullptr},
  {"MPU30x0", "GYRO", 0x68, 0x69, {0x00, 1, 0x00FE, 0x0068}, {}, nullptr},
  {"INV ID68", "MOTION", 0x68, 0x69, {0x75, 1, 0x00FF, 0x0068}, {}, nullptr},
  {"BMA530", "ACCEL", 0x18, 0x18, {0x00, 1, 0x00FF, 0x00C2}, {}, nullptr},
  {"BMA580", "ACCEL", 0x18, 0x18, {0x00, 1, 0x00FF, 0x00C4}, {}, nullptr},
  {"ST IMU22", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x0022}, {}, nullptr},
  {"ST IMU71", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x0071}, {}, nullptr},
  {"ST IMU73", "IMU", 0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x0073}, {}, nullptr},
  {"INA/SGM", "POWER", 0x40, 0x42, {0x3E, 2, 0xFFFF, 0x5449, true}, {0x3F, 2, 0xFFFF, 0xA480, true}, nullptr},
  {"INA234", "POWER", 0x43, 0x43, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFFF, 0xA480}, nullptr},
  {"INA/SGM", "POWER", 0x48, 0x4A, {0x3E, 2, 0xFFFF, 0x5449, true}, {0x3F, 2, 0xFFFF, 0xA480, true}, nullptr},
  {"INA234", "POWER", 0x4B, 0x4B, {0x3E, 2, 0xFFFF, 0x5449}, {0x3F, 2, 0xFFFF, 0xA480}, nullptr},
  {"INA260", "POWER", 0x40, 0x4F, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFF0, 0x2270}, nullptr},
  {"TMP401", "TEMP", 0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x0055}, {0xFF, 1, 0x00FF, 0x0011}, nullptr},
  {"TMP422", "TEMP", 0x4C, 0x4F, {0xFE, 1, 0x00FF, 0x0055}, {0xFF, 1, 0x00FF, 0x0022}, nullptr},
  {"TMP432", "TEMP", 0x4C, 0x4D, {0xFE, 1, 0x00FF, 0x0055}, {0xFD, 1, 0x00FF, 0x0032}, nullptr},
  {"TMP4718", "TEMP", 0x4C, 0x4D, {0xFE, 1, 0x00FF, 0x0060}, {0xFD, 1, 0x00FF, 0x0050}, nullptr},
  {"ADT7316", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0001, true}, nullptr},
  {"ADT7316", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0001, true}, nullptr},
  {"ADT7317", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0009, true}, nullptr},
  {"ADT7317", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0009, true}, nullptr},
  {"ADT7318", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0005, true}, nullptr},
  {"ADT7318", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0005, true}, nullptr},
  {"ADT7411", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041}, {0x4D, 1, 0x00FF, 0x0002}, nullptr},
  {"ADT7411", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041}, {0x4D, 1, 0x00FF, 0x0002}, nullptr},
  {"ADT7516", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0003, true}, nullptr},
  {"ADT7516", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0003, true}, nullptr},
  {"ADT7517", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0007, true}, nullptr},
  {"ADT7517", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x0007, true}, nullptr},
  {"ADT7519", "TEMP", 0x48, 0x48, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x000B, true}, nullptr},
  {"ADT7519", "TEMP", 0x4A, 0x4B, {0x4E, 1, 0x00FF, 0x0041, true}, {0x4D, 1, 0x00FF, 0x000B, true}, nullptr},
  {"HDC100x", "HUMID", 0x40, 0x43, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFF, 0x1000}, nullptr},
  {"TMP006x", "TEMP", 0x40, 0x47, {0xFE, 2, 0xFFFF, 0x5449}, {0xFF, 2, 0xFFFF, 0x0067}, nullptr},
  // Both optical sensors at 0x29 accept command type 01 for register selection.
  {"TCS34725", "COLOR", 0x29, 0x29, {0xB2, 1, 0x00FF, 0x0044}, {}, nullptr},
  {"TSL2591", "LIGHT", 0x29, 0x29, {0xB2, 1, 0x00FF, 0x0050}, {}, nullptr},
  {"ISL2912x", "COLOR", 0x44, 0x44, {0x00, 1, 0x00FF, 0x007D}, {}, nullptr},
  {"BQ21061", "POWER", 0x6B, 0x6B, {0x6F, 1, 0x00FF, 0x003A}, {}, nullptr},
  {"BQ21062", "POWER", 0x6B, 0x6B, {0x6F, 1, 0x00FF, 0x003B}, {}, nullptr},
  {"BQ25150", "POWER", 0x6B, 0x6B, {0x6F, 1, 0x00FF, 0x0020}, {}, nullptr},
  {"BQ25155", "POWER", 0x6B, 0x6B, {0x6F, 1, 0x00FF, 0x0035}, {}, nullptr},
  {"BQ25157", "POWER", 0x6B, 0x6B, {0x6F, 1, 0x00FF, 0x003C}, {}, nullptr},
  // BMM350 sends two dummy bytes before the CHIP_ID byte.
  {"BMM350", "MAG",    0x14, 0x15, {0x00, 1, 0x00FF, 0x0033, false, 2}, {}, nullptr},
  {"FXLS8964", "ACCEL", 0x18, 0x19, {0x13, 1, 0x00FF, 0x0084}, {}, nullptr},
  {"ST MAG40", "MAG",   0x1E, 0x1E, {0x4F, 1, 0x00FF, 0x0040}, {}, nullptr},
  {"HMC H43", "MAG",    0x1E, 0x1E, {0x0A, 2, 0xFFFF, 0x4834, true}, {0x0C, 1, 0x00FF, 0x0033, true}, nullptr},
  {"HSCD008A", "MAG",   0x0C, 0x0C, {0x0F, 1, 0x00FF, 0x0049}, {0x0D, 2, 0xFFFF, 0x1115}, nullptr},
  {"ST GYRD4", "GYRO",  0x6A, 0x6B, {0x0F, 1, 0x00FF, 0x00D4}, {}, nullptr},
  {"ST GYRD3", "GYRO",  0x68, 0x69, {0x0F, 1, 0x00FF, 0x00D3}, {}, nullptr},
  {"MAX21000", "GYRO",  0x58, 0x59, {0x20, 1, 0x00FF, 0x00B1}, {}, nullptr},
  {"BM1390", "PRESS",   0x5D, 0x5D, {0x0F, 1, 0x00FF, 0x00E0}, {0x10, 1, 0x00FF, 0x0034}, nullptr},
  {"AT30TSE4", "TEMP",  0x18, 0x1F, {0x06, 2, 0xFFFF, 0x1114}, {0x07, 2, 0xFF00, 0x2200}, nullptr},
  {"SE97", "TEMP",     0x18, 0x1F, {0x06, 2, 0xFFFF, 0x1131}, {0x07, 2, 0xFF00, 0xA200}, nullptr},
  {"SE98x", "TEMP",    0x18, 0x1F, {0x06, 2, 0xFFFF, 0x1131}, {0x07, 2, 0xFF00, 0xA100}, nullptr},
  {"EMC1001x", "TEMP", 0x48, 0x49, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0000}, nullptr},
  {"EMC1001x", "TEMP", 0x4A, 0x4B, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0001}, nullptr},
  {"EMC1046", "TEMP",  0x4C, 0x4D, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x001A}, nullptr},
  {"EMC1047", "TEMP",  0x48, 0x48, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x001C}, nullptr},
  {"EMC1047", "TEMP",  0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x001C}, nullptr},
  {"EMC1033", "TEMP",  0x4C, 0x4D, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x000B}, nullptr},
  {"EMC1072", "TEMP",  0x1C, 0x1C, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0020}, nullptr},
  {"EMC1072", "TEMP",  0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0020}, nullptr},
  {"EMC1072", "TEMP",  0x5C, 0x5C, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0020}, nullptr},
  {"EMC1072", "TEMP",  0x6C, 0x6C, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0020}, nullptr},
  {"EMC1428", "TEMP",  0x48, 0x4D, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0029}, nullptr},
  {"EMC2103x", "FAN",  0x2E, 0x2E, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0024}, nullptr},
  {"EMC2103x", "FAN",  0x2E, 0x2E, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0026}, nullptr},
  {"CAP1203", "TOUCH", 0x28, 0x28, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x006D}, nullptr},
  {"CAP1206", "TOUCH", 0x28, 0x28, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0067}, nullptr},
  {"CAP1214", "TOUCH", 0x28, 0x28, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x005A}, nullptr},
  {"CAP1293", "TOUCH", 0x28, 0x28, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x006F}, nullptr},
  {"CAP1296", "TOUCH", 0x28, 0x28, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0069}, nullptr},
  {"OPT IDC2", "OPTICAL", 0x52, 0x52, {0x06, 1, 0x00FF, 0x00C2}, {}, nullptr},
  {"OPT IDB5", "RGB", 0x52, 0x52, {0x06, 1, 0x00FF, 0x00B5}, {}, nullptr},
  {"APDS9250", "RGB", 0x52, 0x52, {0x06, 1, 0x00FF, 0x00B2}, {}, nullptr},
  {"APDS9306", "LIGHT", 0x52, 0x52, {0x06, 1, 0x00FF, 0x00B1}, {}, nullptr},
  {"APDS9306", "LIGHT", 0x52, 0x52, {0x06, 1, 0x00FF, 0x00B3}, {}, nullptr},
  {"LTR IDA0", "LIGHT", 0x29, 0x29, {0x86, 1, 0x00FF, 0x00A0}, {0x87, 1, 0x00FF, 0x0005}, nullptr},
  {"LTR IDB1", "LIGHT", 0x53, 0x53, {0x06, 1, 0x00FF, 0x00B1}, {}, nullptr},
  {"LTR381x", "RGB", 0x53, 0x53, {0x06, 1, 0x00FF, 0x00C2}, {}, nullptr},
  {"LTR390", "UV", 0x53, 0x53, {0x06, 1, 0x00FF, 0x00B2}, {}, nullptr},
  {"DS250DF810", "RETIMER", 0x18, 0x1F, {0xFE, 1, 0x00FF, 0x0003}, {0xF0, 1, 0x00FF, 0x0032}, nullptr, {0xF1, 1, 0x00FF, 0x0010}},
  {"DS280DF810", "RETIMER", 0x18, 0x1F, {0xFE, 1, 0x00FF, 0x0003}, {0xEF, 1, 0x000F, 0x000C}, nullptr, {0xF0, 1, 0x00FF, 0x0031}, {0xF1, 1, 0x00FF, 0x0013}},
  {"LVPE5412", "REDRIVER", 0x18, 0x1F, {0xF1, 1, 0x00FF, 0x0028}, {0xF0, 1, 0x000E, 0x000E}, nullptr},
  {"LVPE5421", "REDRIVER", 0x18, 0x1F, {0xF1, 1, 0x00FF, 0x0028}, {0xF0, 1, 0x000E, 0x000A}, nullptr},
  {"TI PR/TDP", "REDRIVER", 0x18, 0x1F, {0xF1, 1, 0x00FE, 0x0028}, {0xF0, 1, 0x000E, 0x0002}, nullptr},
  {"TI PR/TDP", "REDRIVER", 0x18, 0x1F, {0xF1, 1, 0x00FE, 0x0028}, {0xF0, 1, 0x000E, 0x0006}, nullptr},
  {"TI PR/TDP", "REDRIVER", 0x28, 0x37, {0xF1, 1, 0x00FE, 0x0028}, {0xF0, 1, 0x000E, 0x0002}, nullptr},
  {"TI PR/TDP", "REDRIVER", 0x28, 0x37, {0xF1, 1, 0x00FE, 0x0028}, {0xF0, 1, 0x000E, 0x0006}, nullptr},
  {"TDP20MB421", "REDRIVER", 0x18, 0x1F, {0xF1, 1, 0x00FF, 0x0029}, {0xF0, 1, 0x000E, 0x000A}, nullptr},
  {"TI MB203", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0046}, {}, nullptr},
  {"TI RD44", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0044}, {}, nullptr},
  {"DS125BR401A", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0084}, {}, nullptr},
  {"TI RD45", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0045}, {}, nullptr},
  {"DS125BR800A", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0065}, {}, nullptr},
  {"TI RD85", "REDRIVER", 0x58, 0x67, {0x51, 1, 0x00FF, 0x0085}, {}, nullptr},
  {"VCNL36687S", "PROX", 0x60, 0x60, {0xF4, 2, 0xFFFF, 0x8805}, {}, nullptr},
  {"VCNL3682x", "PROX", 0x60, 0x60, {0xFA, 2, 0xFFF0, 0x2600}, {}, nullptr},
  {"AT30TS01", "TEMP", 0x18, 0x1F, {0x07, 2, 0xFF00, 0x3200, true}, {}, nullptr},
  {"VCNL401/2", "PROX", 0x13, 0x13, {0x81, 1, 0x00F0, 0x0020}, {}, nullptr},
  {"SX87x", "TEMP", 0x4C, 0x4C, {0x20, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"SX9310", "PROX", 0x28, 0x28, {0x42, 1, 0x00FF, 0x0001}, {}, nullptr},
  {"STK3331A", "PROX", 0x47, 0x47, {0x3E, 1, 0x00FF, 0x005E, true}, {}, nullptr},
  {"STK3337X", "PROX", 0x47, 0x47, {0x3E, 1, 0x00FF, 0x005F, true}, {}, nullptr},
  {"STK33B62", "PROX", 0x48, 0x48, {0x3E, 1, 0x00FF, 0x0052, true}, {}, nullptr},
  {"G781/8018", "TEMP", 0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x0047}, {0xFF, 1, 0x00FF, 0x0001}, nullptr},
  {"MAX30208", "TEMP", 0x50, 0x53, {0xFF, 1, 0x00FF, 0x0030}, {}, nullptr},
  {"ADL5308", "LOG AMP", 0x6C, 0x6C, {0x01, 1, 0x00FF, 0x006D}, {}, nullptr},
  {"CAP1014", "TOUCH", 0x28, 0x28, {0xFD, 1, 0x00FF, 0x002D}, {0x08, 1, 0x00FF, 0x005D}, nullptr},
  {"CAP1014", "TOUCH", 0x2C, 0x2C, {0xFD, 1, 0x00FF, 0x002D}, {0x08, 1, 0x00FF, 0x005D}, nullptr},
  {"ADN4604", "XPOINT", 0x48, 0x4B, {0xFF, 1, 0x00FF, 0x0004}, {}, nullptr},
  {"ADN4612", "XPOINT", 0x44, 0x47, {0xFF, 1, 0x00FF, 0x0012}, {}, nullptr},
  {"ADAU7118", "AUDIO", 0x14, 0x17, {0x00, 1, 0x00FF, 0x0041}, {0x01, 1, 0x00FF, 0x0071}, nullptr, {0x02, 1, 0x00FF, 0x0018}},
  {"AMC/AFE", "ADC/DAC", 0x2C, 0x2F, {0x6C, 2, 0xFFFF, 0x1220}, {}, nullptr},
  {"AMC/AFE", "ADC/DAC", 0x61, 0x62, {0x6C, 2, 0xFFFF, 0x1220}, {}, nullptr},
  {"AMC/AFE", "ADC/DAC", 0x64, 0x65, {0x6C, 2, 0xFFFF, 0x1220}, {}, nullptr},
  {"AMC7812B", "ADC/DAC", 0x2C, 0x2F, {0x6C, 2, 0xFFFF, 0x1221}, {}, nullptr},
  {"AMC7812B", "ADC/DAC", 0x61, 0x62, {0x6C, 2, 0xFFFF, 0x1221}, {}, nullptr},
  {"AMC7812B", "ADC/DAC", 0x64, 0x65, {0x6C, 2, 0xFFFF, 0x1221}, {}, nullptr},
  {"AS5013/N35", "POSITION", 0x40, 0x41, {0x0C, 1, 0x00FF, 0x000C}, {0x0D, 1, 0x00FF, 0x000D}, nullptr},
  {"AT42QT1070", "TOUCH", 0x1B, 0x1B, {0x00, 1, 0x00FF, 0x002E, true}, {}, nullptr},
  {"TI LC3054", "SENSE", 0x2A, 0x2B, {0x7E, 2, 0xFFFF, 0x5449}, {0x7F, 2, 0xFFFF, 0x3054}, nullptr},
  {"TI LC3055", "SENSE", 0x2A, 0x2B, {0x7E, 2, 0xFFFF, 0x5449}, {0x7F, 2, 0xFFFF, 0x3055}, nullptr},
  {"LDC2112", "TOUCH", 0x2A, 0x2B, {0xFC, 2, 0xFFFF, 0x4954}, {0xFE, 2, 0xFFFF, 0x0120}, nullptr},
  {"LDC2114", "TOUCH", 0x2A, 0x2A, {0xFC, 2, 0xFFFF, 0x4954}, {0xFE, 2, 0xFFFF, 0x0020}, nullptr},
  {"LDC3114", "TOUCH", 0x2A, 0x2A, {0xFC, 2, 0xFFFF, 0x4954}, {0xFE, 2, 0xFFFF, 0x0040}, nullptr},
  {"STHS34PF80", "IR", 0x5A, 0x5A, {0x0F, 1, 0x00FF, 0x00D3}, {}, nullptr},
  {"VL53L0X", "RANGE", 0x29, 0x29, {0xC0, 2, 0xFFFF, 0xEEAA, true}, {0xC2, 1, 0x00FF, 0x0010, true}, nullptr},
  {"AK09970N", "MAG", 0x0C, 0x0D, {0x00, 2, 0xFFFF, 0x48C0}, {}, nullptr},
  {"AK09973D", "MAG", 0x10, 0x11, {0x00, 2, 0xFFFF, 0x48C1}, {}, nullptr},
  {"AK09918", "MAG", 0x0C, 0x0C, {0x00, 2, 0xFFFF, 0x480C}, {}, nullptr},
  {"AK09919", "MAG", 0x0E, 0x0E, {0x00, 2, 0xFFFF, 0x480E}, {}, nullptr},
  {"AK9752", "IR", 0x64, 0x64, {0x00, 2, 0xFFFF, 0x4814}, {}, nullptr},
  {"AK9754", "IR", 0x60, 0x62, {0x00, 2, 0xFFFF, 0x4815}, {}, nullptr},
  {"AK9754", "IR", 0x64, 0x66, {0x00, 2, 0xFFFF, 0x4815}, {}, nullptr},
  {"AK9754", "IR", 0x68, 0x69, {0x00, 2, 0xFFFF, 0x4815}, {}, nullptr},
  {"AW99703", "LED", 0x36, 0x36, {0x00, 1, 0x00FF, 0x0003}, {}, nullptr},
  {"AW2026", "LED", 0x64, 0x64, {0x00, 1, 0x00FF, 0x0031}, {}, nullptr},
  {"AW3643", "LED", 0x63, 0x63, {0x00, 1, 0x00FF, 0x0036}, {0x0C, 1, 0x00FF, 0x0012}, nullptr},
  {"AW36413", "LED", 0x6B, 0x6B, {0x00, 1, 0x00FF, 0x0036}, {0x0C, 1, 0x00FF, 0x0012}, nullptr},
  {"AW36423", "LED", 0x63, 0x63, {0x00, 1, 0x00FF, 0x0017}, {0x10, 1, 0x00FF, 0x0081}, nullptr},
  {"AW36428", "LED", 0x63, 0x63, {0x00, 1, 0x00FF, 0x0017}, {0x10, 1, 0x00FF, 0x0098}, nullptr},
  {"AW36514/18", "LED", 0x63, 0x63, {0x00, 1, 0x00FF, 0x0030}, {0x0C, 1, 0x00FF, 0x000A}, nullptr},
  {"AW36515", "LED", 0x63, 0x63, {0x00, 1, 0x00FF, 0x0030}, {0x0C, 1, 0x00FF, 0x0002}, nullptr},
  {"BH1726", "LIGHT", 0x29, 0x29, {0x12, 1, 0x00FF, 0x0072}, {}, nullptr},
  {"ADUX1020", "OPTICAL", 0x64, 0x64, {0x08, 2, 0x0FFF, 0x03FC}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x40, 0x40, {0x0E, 2, 0xFFF0, 0x8020}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x40, 0x40, {0x0E, 2, 0xFFF0, 0x8080}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x41, 0x41, {0x0E, 2, 0xFFF0, 0x8000}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x41, 0x41, {0x0E, 2, 0xFFF0, 0x8030}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x41, 0x41, {0x0E, 2, 0xFFF0, 0x80C0}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x51, 0x51, {0x0E, 2, 0xFFF0, 0x8010}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x51, 0x51, {0x0E, 2, 0xFFF0, 0x8040}, {}, nullptr},
  {"VCNL30/40", "PROX", 0x60, 0x60, {0x0E, 2, 0xFFF0, 0x8000}, {}, nullptr},
  {"LM73", "TEMP", 0x48, 0x4A, {0x07, 2, 0xFFFF, 0x0190}, {}, nullptr},
  {"LM73", "TEMP", 0x4C, 0x4E, {0x07, 2, 0xFFFF, 0x0190}, {}, nullptr},
  {"STTS751", "TEMP", 0x48, 0x49, {0xFE, 1, 0x00FF, 0x0053}, {0xFD, 1, 0x00FF, 0x0000}, nullptr},
  {"STTS751", "TEMP", 0x4A, 0x4B, {0xFE, 1, 0x00FF, 0x0053}, {0xFD, 1, 0x00FF, 0x0001}, nullptr},
  {"TMP007", "IR TEMP", 0x40, 0x47, {0x1E, 2, 0xFFFF, 0x5449}, {0x1F, 2, 0xFFFF, 0x0078}, nullptr},
  {"TMP114", "TEMP", 0x48, 0x4F, {0x0B, 2, 0x0FFF, 0x0114}, {}, nullptr},
  {"TMP4719", "TEMP", 0x4D, 0x4D, {0xFE, 1, 0x00FF, 0x0060}, {0xFD, 1, 0x00FF, 0x0021}, nullptr},
  {"MAX ID38", "FAN", 0x2C, 0x2E, {0x3E, 1, 0x00FF, 0x004D}, {0x3D, 1, 0x00FF, 0x0038}, nullptr},
  {"NCT7491", "FAN", 0x2C, 0x2E, {0x3E, 1, 0x00FF, 0x001A}, {0x1D, 1, 0x00FF, 0x0091}, nullptr},
  {"F7538x", "TEMP", 0x4C, 0x4D,
    {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0003, true}, {0x5B, 1, 0x00FF, 0x0003, true}},
  {"F75125", "POWER", 0x2E, 0x2E,
    {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0007, true}, {0x5B, 1, 0x00FF, 0x0003, true}},
  {"SX9210", "TOUCH", 0x28, 0x28, {0xFA, 1, 0x00FF, 0x0020}, {}, nullptr},
  {"SX9210", "TOUCH", 0x2C, 0x2C, {0xFA, 1, 0x00FF, 0x0020}, {}, nullptr},
  {"LM86", "TEMP", 0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x0001}, {0xFF, 1, 0x00FF, 0x0011}, nullptr},
  {"LM90", "TEMP", 0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x0001}, {0xFF, 1, 0x00FF, 0x0021}, nullptr},
  {"LM89/99", "TEMP", 0x4C, 0x4C, {0xFE, 1, 0x00FF, 0x0001}, {0xFF, 1, 0x00FF, 0x0031}, nullptr},
  {"LM89/99", "TEMP", 0x4D, 0x4D, {0xFE, 1, 0x00FF, 0x0001}, {0xFF, 1, 0x00FF, 0x0034}, nullptr},
  {"LM89/99", "TEMP", 0x4D, 0x4D, {0xFE, 1, 0x00FF, 0x0001}, {0xFF, 1, 0x00FF, 0x0035}, nullptr},
  {"ADT7421", "TEMP", 0x4C, 0x4D, {0xFE, 1, 0x00FF, 0x0041, true}, {0x3D, 1, 0x00FF, 0x0021, true}, nullptr},
  {"ADT ID27", "FAN", 0x2C, 0x2E, {0x3E, 1, 0x00FF, 0x0041}, {0x3D, 1, 0x00FF, 0x0027}, nullptr},
  {"ADT7466", "FAN", 0x4C, 0x4C, {0x3E, 1, 0x00FF, 0x0041}, {0x3D, 1, 0x00FF, 0x0066}, nullptr},
  {"ADM1033", "FAN", 0x50, 0x53, {0x3E, 1, 0x00FF, 0x0041}, {0x3D, 1, 0x00FF, 0x0033}, nullptr},
  {"ADT ID68", "FAN", 0x2E, 0x2E, {0x3E, 1, 0x00FF, 0x0041}, {0x3D, 1, 0x00FF, 0x0068}, nullptr},
  {"ADT7481", "TEMP", 0x4B, 0x4C, {0x3E, 1, 0x00FF, 0x0041, true}, {0x3D, 1, 0x00FF, 0x0081, true}, nullptr},
  {"EMC2106", "FAN", 0x2E, 0x2F, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x001E}, nullptr},
  {"EMC2112", "FAN", 0x2E, 0x2F, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x0015}, nullptr},
  {"BQ25773", "CHARGER", 0x6B, 0x6B, {0x2E, 1, 0x00FF, 0x0040}, {0x2F, 1, 0x00FF, 0x0009}, nullptr},
  // SMBus Read Word sends the low byte first. These checks compare bytes in wire order.
  {"BQ ID06", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4000}, {0xFF, 2, 0xFFFF, 0x0600}, nullptr},
  {"BQ25720", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4000}, {0xFF, 2, 0xFFFF, 0xE100}, nullptr},
  {"PF3000", "PMIC", 0x08, 0x0F, {0x00, 1, 0x00FF, 0x0030}, {}, nullptr},
  {"BQ24800", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4000}, {0xFF, 2, 0xFFFF, 0x3800}, nullptr},
  {"BQ/SGM 08", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4000}, {0xFF, 2, 0xFFFF, 0x0800}, nullptr},
  {"ISL ID01", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4900}, {0xFF, 2, 0xFFFF, 0x0100}, nullptr},
  {"ISL9518x", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4900}, {0xFF, 2, 0xFFFF, 0x0200}, nullptr},
  {"RAA489118", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4900, true}, {0xFF, 2, 0xFFFF, 0x1800, true}, nullptr},
  {"RRB86848", "POWER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4900, true}, {0xFF, 2, 0xFFFF, 0x1A00, true}, nullptr},
  {"RT9478", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x1E00}, {0xFF, 2, 0xFFFF, 0x1C00}, nullptr},
  {"RT9478", "CHARGER", 0x6B, 0x6B, {0xFE, 2, 0xFFFF, 0x1E00}, {0xFF, 2, 0xFFFF, 0x1C00}, nullptr},
  {"MAX8713", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4D00}, {0xFF, 2, 0xFFFF, 0x0700}, nullptr},
  {"MAX77818", "POWER", 0x66, 0x66, {0x20, 1, 0x00FF, 0x0023}, {}, nullptr},
  {"MAX77818", "POWER", 0x6E, 0x6E, {0x20, 1, 0x00FF, 0x0023}, {}, nullptr},
  {"MAX ID08", "CHARGER", 0x09, 0x09, {0xFE, 2, 0xFFFF, 0x4D00}, {0xFF, 2, 0xFFFF, 0x0800}, nullptr},
  // ADP1053 returns a one-byte block count followed by the ID byte.
  {"ADP1053", "POWER", 0x60, 0x65, {0x99, 2, 0xFFFF, 0x0141}, {0x9A, 2, 0xFFFF, 0x0153}, nullptr},
  {"ADP1053", "POWER", 0x67, 0x67, {0x99, 2, 0xFFFF, 0x0141}, {0x9A, 2, 0xFFFF, 0x0153}, nullptr},
  {"ISL73849", "POWER", 0x11, 0x14, {0xAD, 2, 0xFFFF, 0x4938}, {}, nullptr},
  {"ISL73849", "POWER", 0x16, 0x16, {0xAD, 2, 0xFFFF, 0x4938}, {}, nullptr},
  {"ISL73849", "POWER", 0x18, 0x18, {0xAD, 2, 0xFFFF, 0x4938}, {}, nullptr},
  {"IR38060", "POWER", 0x10, 0x1F, {0x16, 1, 0x00FF, 0x0030}, {}, nullptr},
  {"IR38062", "POWER", 0x10, 0x1F, {0x16, 1, 0x00FF, 0x0032}, {}, nullptr},
  {"IR38063", "POWER", 0x10, 0x1F, {0x16, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"IR38064", "POWER", 0x10, 0x1F, {0x16, 1, 0x00FF, 0x0034}, {}, nullptr},
  // Infineon PMBus Block Read returns a count of one followed by the part ID.
  {"IR38163", "POWER", 0x40, 0x4F, {0xAD, 2, 0xFFFF, 0x0163}, {}, nullptr},
  // LTC2937 Read Word sends the low byte first. Skip PCF8574A addresses.
  {"LTC2937", "POWER", 0x37, 0x37, {0x31, 2, 0xFFFF, 0x3729}, {}, nullptr},
  {"LTC2937", "POWER", 0x40, 0x51, {0x31, 2, 0xFFFF, 0x3729}, {}, nullptr},
  // Skip the 0x20 strap because a PCF8574 treats the selector as output data.
  {"ON ID74", "POWER", 0x30, 0x30, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0074}, nullptr},
  {"ON ID76", "POWER", 0x30, 0x30, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0076}, nullptr},
  {"ON ID74", "POWER", 0x40, 0x40, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0074}, nullptr},
  {"ON ID76", "POWER", 0x40, 0x40, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0076}, nullptr},
  {"ON ID74", "POWER", 0x50, 0x50, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0074}, nullptr},
  {"ON ID76", "POWER", 0x50, 0x50, {0x27, 1, 0x00FF, 0x001A}, {0x28, 1, 0x00FF, 0x0076}, nullptr},
  {"F75111", "GPIO", 0x37, 0x37, {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0003, true}, {0x5B, 1, 0x00FF, 0x0000, true}},
  {"F75111", "GPIO", 0x4E, 0x4E, {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0003, true}, {0x5B, 1, 0x00FF, 0x0000, true}},
  {"F7512x", "POWER", 0x37, 0x37, {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0003, true}, {0x5B, 1, 0x00FF, 0x0001, true}},
  {"F7512x", "POWER", 0x4E, 0x4E, {0x5D, 1, 0x00FF, 0x0019, true}, {0x5E, 1, 0x00FF, 0x0034, true}, nullptr,
    {0x5A, 1, 0x00FF, 0x0003, true}, {0x5B, 1, 0x00FF, 0x0001, true}},
  // At 0x6F, reset-state TON1H distinguishes this signature from MCP7940N RTCDATE.
  {"MAX3010x", "OPTICAL", 0x57, 0x57, {0xFF, 1, 0x00FF, 0x0015}, {}, nullptr},
  {"MAX30112", "OPTICAL", 0x60, 0x60, {0xFF, 1, 0x00FF, 0x0020}, {}, nullptr},
  {"MAX86160", "OPTICAL", 0x5E, 0x5E, {0xFF, 1, 0x00FF, 0x001E}, {}, nullptr},
  {"VEML3328x", "RGB", 0x10, 0x10, {0x0C, 2, 0xFF00, 0x2800}, {}, nullptr},
  {"VEML6046X", "RGB", 0x29, 0x29, {0x18, 2, 0xFFFF, 0x0100}, {}, nullptr},
  {"MAX25014", "LED", 0x6F, 0x6F, {0x00, 1, 0x00FF, 0x0024}, {0x01, 1, 0x000F, 0x0000}, nullptr,
    {0x04, 1, 0x00FF, 0x00FF}},
  {"LED1202", "LED", 0x58, 0x5B, {0x00, 1, 0x00FF, 0x0012}, {}, nullptr},
  {"LED1202", "LED", 0x5D, 0x60, {0x00, 1, 0x00FF, 0x0012}, {}, nullptr},
  {"KSZ886/73", "ETH", 0x5F, 0x5F, {0x00, 1, 0x00FF, 0x0088}, {0x01, 1, 0x00F0, 0x0030}, nullptr},
  {"KSZ8893M", "ETH", 0x5F, 0x5F, {0x00, 1, 0x00FF, 0x0088}, {0x01, 1, 0x00F0, 0x0020}, nullptr},
  {"KSZ8893F", "ETH", 0x5F, 0x5F, {0x00, 1, 0x00FF, 0x0088}, {0x01, 1, 0x00F0, 0x00A0}, nullptr},
  {"KS8993x", "ETH", 0x5F, 0x5F, {0x00, 1, 0x00FF, 0x0093}, {0x01, 1, 0x00F0, 0x0000}, nullptr},
  {"PTN5110", "USB-C", 0x50, 0x53, {0x00, 2, 0xFFFF, 0xC91F}, {0x02, 2, 0xFFFF, 0x1051}, nullptr},
  {"STOTG04", "USB", 0x2C, 0x2D, {0x00, 2, 0xFFFF, 0x8304, true}, {0x02, 2, 0xFFFF, 0xC4A0, true}, nullptr},
  {"FUSB303", "USB-C", 0x31, 0x31, {0x01, 1, 0x00F0, 0x0010}, {0x02, 1, 0x00FF, 0x0001}, nullptr},
  {"FSA4480", "USB-C", 0x42, 0x43, {0x00, 1, 0x00FF, 0x0009}, {}, nullptr},
  {"ES831x", "AUDIO", 0x18, 0x19, {0xFD, 1, 0x00FF, 0x0083}, {0xFE, 1, 0x00FF, 0x0011}, nullptr},
  {"ES8327", "AUDIO", 0x18, 0x19, {0xFD, 1, 0x00FF, 0x0083}, {0xFE, 1, 0x00FF, 0x0026}, nullptr},
  {"ES8389", "AUDIO", 0x10, 0x13, {0xFD, 1, 0x00FF, 0x0083}, {0xFE, 1, 0x00FF, 0x0089}, nullptr},
  {"ES9081", "DAC", 0x48, 0x4B, {0xE1, 1, 0x00FF, 0x0073}, {}, nullptr},
  {"ES9082", "DAC", 0x48, 0x4B, {0xE1, 1, 0x00FF, 0x0070}, {}, nullptr},
  {"DS90UR910", "VIDEO", 0x36, 0x37, {0x30, 2, 0xFFFF, 0x5F55}, {0x32, 2, 0xFFFF, 0x5239}, nullptr},
  {"TPS6521905", "POWER", 0x30, 0x30, {0x00, 1, 0x00C0, 0x0080}, {0x01, 1, 0x00FF, 0x0005}, nullptr,
    {0x26, 1, 0x007F, 0x0030}},
  {"WM ID8990", "AUDIO", 0x1A, 0x1B, {0x00, 2, 0xFFFF, 0x8990}, {}, nullptr},
  {"WM835x", "AUDIO", 0x1A, 0x1B, {0x00, 2, 0xFFFF, 0x6143}, {}, nullptr},
  {"WM835x", "AUDIO", 0x1E, 0x1F, {0x00, 2, 0xFFFF, 0x6143}, {}, nullptr},
  {"TVP5150x", "VIDEO", 0x5C, 0x5D, {0x80, 2, 0xFFFF, 0x5150, true}, {}, nullptr},
  {"SSM6515", "AUDIO", 0x34, 0x37, {0x00, 1, 0x00FF, 0x0041}, {0x01, 1, 0x00FF, 0x0065}, nullptr, {0x02, 1, 0x00FF, 0x0015}},
  {"WM852x/3", "DAC", 0x1A, 0x1B, {0x00, 2, 0xFFFF, 0x8523}, {}, nullptr},
  {"WM8523", "DAC", 0x1E, 0x1F, {0x00, 2, 0xFFFF, 0x8523}, {}, nullptr},
  {"WM859x", "CODEC", 0x1A, 0x1B, {0x00, 2, 0xFFFF, 0x8593}, {}, nullptr},
  {"WM859x", "CODEC", 0x1A, 0x1B, {0x00, 2, 0xFFFF, 0x8594}, {}, nullptr},
  {"WM8961", "CODEC", 0x4A, 0x4A, {0x0F, 2, 0xFFFF, 0x1801}, {}, nullptr},
  {"RT9120", "AUDIO", 0x1A, 0x1B, {0x00, 2, 0xFF00, 0x4200}, {}, nullptr},
  {"RT9120E", "AUDIO", 0x18, 0x1B, {0x00, 2, 0xFFFF, 0x5143}, {}, nullptr},
  {"RT9120S", "AUDIO", 0x18, 0x1B, {0x00, 2, 0xFFFF, 0x4303}, {}, nullptr},
  {"NAU audio", "CODEC", 0x1A, 0x1A, {0x7E, 2, 0xFFFF, 0x001A}, {}, nullptr},
  {"TAS5705", "AUDIO", 0x36, 0x36, {0x01, 1, 0x00FF, 0x0023}, {}, nullptr},
  {"TAS5706x", "AUDIO", 0x36, 0x36, {0x01, 1, 0x00FF, 0x0028}, {}, nullptr},
  {"TAS5706x", "AUDIO", 0x36, 0x36, {0x01, 1, 0x00FF, 0x002A}, {}, nullptr},
  {"TAS57xx", "AUDIO", 0x34, 0x34, {0x01, 1, 0x00FF, 0x0070}, {}, nullptr},
  {"TAS57xx", "AUDIO", 0x36, 0x36, {0x01, 1, 0x00FF, 0x0070}, {}, nullptr},
  {"TPS65680", "DISPLAY", 0x42, 0x43, {0xF0, 1, 0x00FF, 0x0065}, {}, nullptr},
  {"KTD2683B", "LED", 0x63, 0x63, {0x0C, 1, 0x00FF, 0x0001}, {}, nullptr},
  {"KTD2684", "LED", 0x63, 0x63, {0x0C, 1, 0x00FF, 0x0008}, {}, nullptr},
  {"LM364x/KTD", "LED", 0x63, 0x63, {0x0C, 1, 0x00FF, 0x0002}, {}, nullptr},
  {"LM364xTT", "LED", 0x63, 0x63, {0x0C, 1, 0x00FF, 0x0004}, {}, nullptr},
  {"LM3643A", "LED", 0x67, 0x67, {0x0C, 1, 0x00FF, 0x0002}, {}, nullptr},
  {"NCT7904D", "MONITOR", 0x2D, 0x2E, {0x7A, 1, 0x00FF, 0x0050}, {0x7B, 1, 0x00FF, 0x00C5}, nullptr, {0x7C, 1, 0x00F0, 0x0050}},
  {"HV7131GP", "CAMERA", 0x11, 0x11, {0x00, 1, 0x00FF, 0x0040}, {}, nullptr},
  {"HV7131RP", "CAMERA", 0x11, 0x11, {0x00, 1, 0x00FF, 0x0042}, {}, nullptr},
  {"HV7151SP", "CAMERA", 0x11, 0x11, {0x00, 1, 0x00FF, 0x0050}, {}, nullptr},
  {"HV7161SPA2", "CAMERA", 0x11, 0x11, {0x00, 1, 0x00FF, 0x0061}, {}, nullptr},
  {"MCM20014", "CAMERA", 0x33, 0x33, {0x0F, 1, 0x00FF, 0x0023}, {}, nullptr},
  {"MCM20027", "CAMERA", 0x33, 0x33, {0x0F, 1, 0x00FF, 0x0050}, {}, nullptr},
  {"HMP8112A", "VIDEO", 0x44, 0x44, {0x1B, 1, 0x00FF, 0x0012}, {}, nullptr},
  {"HMP8115", "VIDEO", 0x44, 0x44, {0x00, 1, 0x00FF, 0x0015}, {}, nullptr},
  {"HMP8117", "VIDEO", 0x44, 0x45, {0x00, 1, 0x00FF, 0x0017}, {}, nullptr},
  {"MT9M001", "CAMERA", 0x5D, 0x5D, {0x00, 2, 0xFFFF, 0x8431}, {}, nullptr},
  {"ICM45605", "IMU", 0x68, 0x69, {0x72, 1, 0x00FF, 0x00E5}, {}, nullptr},
  {"AW35206", "SWITCH", 0x18, 0x19, {0x00, 1, 0x00FF, 0x0033}, {}, nullptr},
  {"AW8623", "HAPTIC", 0x5A, 0x5A, {0x00, 1, 0x00FF, 0x0023}, {}, nullptr},
  {"AW8624", "HAPTIC", 0x5A, 0x5A, {0x00, 1, 0x00FF, 0x0024}, {}, nullptr},
  {"AW86907", "HAPTIC", 0x5A, 0x5B, {0x00, 1, 0x00FF, 0x0004}, {}, nullptr},
  {"AW86927x", "HAPTIC", 0x5A, 0x5B, {0x57, 2, 0xFFFF, 0x9270}, {}, nullptr},
  {"AW87390", "AUDIO", 0x58, 0x5B, {0x00, 1, 0x00FF, 0x0076}, {}, nullptr},
  {"AW87559", "AUDIO", 0x58, 0x5B, {0x00, 1, 0x00FF, 0x005A}, {}, nullptr},
  {"ISL78229", "POWER", 0x4C, 0x4F, {0xAD, 2, 0xFFFF, 0x2982}, {}, nullptr},
  {"BD6164GUT", "LED", 0x30, 0x30, {0x00, 1, 0x00FF, 0x0053}, {}, nullptr},
  {"WL2868C", "PMIC", 0x2F, 0x2F, {0x00, 1, 0x00FF, 0x0082}, {0x01, 1, 0x00FF, 0x0033}, nullptr},
  {"ACS32201", "AUDIO", 0x6A, 0x6A, {0x7D, 1, 0x00FF, 0x0032}, {0x7E, 1, 0x00FF, 0x0001}, nullptr},
  {"PI3WVR31x", "VIDEO", 0x40, 0x40, {0x12, 2, 0xFFFF, 0x6023}, {0x14, 2, 0xFFFF, 0x5049}, nullptr, {0x16, 2, 0xFFFF, 0x3357}, {0x18, 2, 0xFFFF, 0x5652}},
  {"PI2MEQX25x", "VIDEO", 0x6C, 0x6C, {0x00, 1, 0x00FF, 0x0005}, {0x01, 1, 0x00FF, 0x0000}, nullptr},
  {"W1160", "LIGHT", 0x48, 0x48, {0x3E, 1, 0x00FF, 0x00E5, true}, {}, nullptr},
  {"STK2236-X", "LIGHT", 0x57, 0x57, {0x3E, 1, 0x00FF, 0x005B, true}, {}, nullptr},
  {"STK3235/V2", "PROX", 0x57, 0x57, {0x3E, 1, 0x00FF, 0x005A, true}, {}, nullptr},
  {"SGM31360", "LED", 0x30, 0x33, {0x5C, 1, 0x00FF, 0x0030}, {}, nullptr},
  {"SGM516/524", "ADC", 0x48, 0x4B, {0x05, 2, 0xFFFF, 0x0280}, {}, nullptr},
  {"SGM25062", "SWITCH", 0x18, 0x19, {0x00, 1, 0x00FF, 0x0032}, {}, nullptr},
  {"SGM25063", "SWITCH", 0x64, 0x64, {0x00, 1, 0x00FF, 0x0042}, {}, nullptr},
  {"SGM37863x", "LED", 0x64, 0x64, {0x06, 1, 0x00FF, 0x0021}, {}, nullptr},
  {"SNx5DP159", "VIDEO", 0x5B, 0x5E, {0x00, 2, 0xFFFF, 0x4450}, {0x02, 2, 0xFFFF, 0x3135}, nullptr, {0x04, 2, 0xFFFF, 0x3920}, {0x06, 2, 0xFFFF, 0x2020}},
  {"SAA710x", "VIDEO", 0x44, 0x44, {0x1C, 1, 0x00FF, 0x0002}, {0x00, 1, 0x00E0, 0x0040}, nullptr},
  {"SAA710x", "VIDEO", 0x44, 0x44, {0x1C, 1, 0x00FF, 0x0003}, {0x00, 1, 0x00E0, 0x0040}, nullptr},
  {"SAA710x", "VIDEO", 0x44, 0x44, {0x1C, 1, 0x00FF, 0x0004}, {0x00, 1, 0x00E0, 0x00A0}, nullptr},
  {"SAA710x", "VIDEO", 0x44, 0x44, {0x1C, 1, 0x00FF, 0x0005}, {0x00, 1, 0x00E0, 0x00A0}, nullptr},
  {"TVP5147x", "VIDEO", 0x5C, 0x5D, {0x80, 2, 0xFFFF, 0x5147, false}, {}, nullptr},
  {"TVP5151", "VIDEO", 0x5C, 0x5D, {0x80, 2, 0xFFFF, 0x5151, true}, {}, nullptr},
  {"TVP5154x", "VIDEO", 0x5C, 0x5F, {0x80, 2, 0xFFFF, 0x5154, true}, {}, nullptr},
  {"TVP5160", "VIDEO", 0x5C, 0x5F, {0x80, 1, 0x00FF, 0x0051}, {0x81, 1, 0x00FF, 0x0060}, nullptr},
  {"TVP9900", "VIDEO", 0x5C, 0x5D, {0x80, 2, 0xFFFF, 0x0099, true}, {}, nullptr},
  {"UCS211x", "USB PWR", 0x56, 0x57, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x00E1}, nullptr},
  {"UCS2114", "USB PWR", 0x57, 0x57, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x00E3}, nullptr},
  {"UCS2113-C", "USB PWR", 0x56, 0x57, {0xFE, 1, 0x00FF, 0x005D}, {0xFD, 1, 0x00FF, 0x00E4}, nullptr},
  {"NCT7802Y", "FAN", 0x28, 0x2D, {0xFD, 1, 0x00FF, 0x0050}, {0xFE, 1, 0x00FF, 0x00C3}, nullptr, {0xFF, 1, 0x00F0, 0x0020}},
  {"NCT ID C3", "FAN", 0x2E, 0x2E, {0xFD, 1, 0x00FF, 0x0050}, {0xFE, 1, 0x00FF, 0x00C3}, nullptr, {0xFF, 1, 0x00F0, 0x0020}},
  {"NCT7802Y", "FAN", 0x2F, 0x2F, {0xFD, 1, 0x00FF, 0x0050}, {0xFE, 1, 0x00FF, 0x00C3}, nullptr, {0xFF, 1, 0x00F0, 0x0020}},
  {"RT1719A", "USB PD", 0x40, 0x43, {0x80, 2, 0xFFFF, 0x9346}, {0x82, 2, 0xFFFF, 0x1917}, nullptr},
  {"SGM260320", "POWER", 0x67, 0x67, {0x13, 1, 0x00FF, 0x0042}, {0x14, 1, 0x00FF, 0x0046}, nullptr},
  {"SGM260320", "POWER", 0x6B, 0x6B, {0x13, 1, 0x00FF, 0x0042}, {0x14, 1, 0x00FF, 0x0046}, nullptr},
  {"RT9466", "CHARGER", 0x53, 0x53, {0x40, 1, 0x00FF, 0x0084}, {}, nullptr},
  {"RT9467", "CHARGER", 0x5B, 0x5B, {0x40, 1, 0x00FF, 0x0095}, {}, nullptr},
  {"RT9468", "CHARGER", 0x5C, 0x5C, {0x40, 1, 0x00FF, 0x00A3}, {}, nullptr},
  {"RT3645BE", "POWER", 0x60, 0x63, {0xFE, 1, 0x00FF, 0x0045}, {}, nullptr},
  {"IR38164", "POWER", 0x40, 0x4F, {0xAD, 2, 0xFFFF, 0x016D}, {}, nullptr},
  {"NCP6335x", "POWER", 0x10, 0x10, {0x03, 1, 0x00FF, 0x0010}, {}, nullptr},
  {"NCP6343", "POWER", 0x10, 0x10, {0x03, 1, 0x00FF, 0x0012}, {0x05, 1, 0x00F0, 0x0000}, nullptr},
  {"NCP6335x", "POWER", 0x14, 0x14, {0x03, 1, 0x00FF, 0x0010}, {}, nullptr},
  {"NCP6343", "POWER", 0x14, 0x14, {0x03, 1, 0x00FF, 0x0012}, {0x05, 1, 0x00F0, 0x0000}, nullptr},
  {"NCP6335x", "POWER", 0x18, 0x18, {0x03, 1, 0x00FF, 0x0010}, {}, nullptr},
  {"NCP6343", "POWER", 0x18, 0x18, {0x03, 1, 0x00FF, 0x0012}, {0x05, 1, 0x00F0, 0x0000}, nullptr},
  {"NCP6335x", "POWER", 0x1C, 0x1C, {0x03, 1, 0x00FF, 0x0010}, {}, nullptr},
  {"NCP6343", "POWER", 0x1C, 0x1C, {0x03, 1, 0x00FF, 0x0012}, {0x05, 1, 0x00F0, 0x0000}, nullptr},
  {"NCP6336BS", "POWER", 0x1C, 0x1C, {0x03, 1, 0x00FF, 0x001F}, {0x05, 1, 0x00FE, 0x0008}, nullptr},
  {"NCP45495", "POWER", 0x34, 0x37, {0x00, 1, 0x00FF, 0x004F}, {0x01, 1, 0x00FF, 0x002D}, nullptr},
  {"IR38165", "POWER", 0x40, 0x4F, {0xAD, 2, 0xFFFF, 0x0164}, {}, nullptr},
  {"IR38363", "POWER", 0x40, 0x4F, {0xAD, 2, 0xFFFF, 0x0167}, {}, nullptr},
  {"IR38365", "POWER", 0x40, 0x4F, {0xAD, 2, 0xFFFF, 0x0168}, {}, nullptr},
  {"FAN53880", "PMIC", 0x35, 0x35, {0x00, 1, 0x00FF, 0x0001}, {}, nullptr},
  {"MAX14690", "PMIC", 0x28, 0x28, {0x00, 1, 0x00FF, 0x0001}, {0x01, 1, 0x00FE, 0x0002}, nullptr},
  {"MAX147xx", "PMIC", 0x2A, 0x2A, {0x00, 1, 0x00FF, 0x0001}, {0x01, 1, 0x00FF, 0x0001}, nullptr},
  {"MAX147xx", "PMIC", 0x2A, 0x2A, {0x00, 1, 0x00FF, 0x0001}, {0x01, 1, 0x00FF, 0x0002}, nullptr},
  {"AMC6821", "FAN", 0x18, 0x1A, {0x3E, 1, 0x00FF, 0x0049, true}, {0x3D, 1, 0x00FF, 0x0021, true}, nullptr},
  {"AMC6821", "FAN", 0x2C, 0x2E, {0x3E, 1, 0x00FF, 0x0049, true}, {0x3D, 1, 0x00FF, 0x0021, true}, nullptr},
  {"AMC6821", "FAN", 0x4C, 0x4E, {0x3E, 1, 0x00FF, 0x0049, true}, {0x3D, 1, 0x00FF, 0x0021, true}, nullptr},
};

bool matchesIdRegister(uint8_t address7bit, const IdRegisterCheck &check) {
  if (check.size_bytes == 0) {
    return true;
  }
  uint8_t bytes[4] = {};
  const size_t count_bytes = check.size_bytes + check.prefix_bytes;
  if (check.size_bytes > 2 || count_bytes > sizeof(bytes) ||
      !readRegisterBytes(address7bit, check.address, bytes, count_bytes, check.stopAfterPointer)) {
    return false;
  }
  const uint8_t *id = bytes + check.prefix_bytes;
  const uint16_t value = check.size_bytes == 1 ? id[0] : registerWord(id[0], id[1]);
  return (value & check.mask) == check.expected;
}

bool matchesBmi160Clock(uint8_t address7bit) {
  constexpr uint8_t sensorTimeRegister = 0x18;
  constexpr uint32_t sensorTimeMask = 0xFFFFFF;
  constexpr uint32_t sampleInterval_us = 2000;
  constexpr uint32_t minTick_us = 25;
  constexpr uint32_t maxTick_us = 60;
  uint8_t sample[3];
  uint32_t previous_ticks = 0;
  uint32_t previous_us = 0;

  // Allow one extra sample in case a low-byte rollover straddles a read.
  for (uint8_t index = 0; index < 3; ++index) {
    const uint32_t started_us = micros();
    if (!readRegisterBytes(address7bit, sensorTimeRegister, sample, sizeof(sample))) {
      return false;
    }
    const uint32_t ticks = uint32_t(sample[0]) | (uint32_t(sample[1]) << 8) |
                           (uint32_t(sample[2]) << 16);
    const uint32_t elapsed_us = started_us - previous_us;
    const uint32_t delta_ticks = (ticks - previous_ticks) & sensorTimeMask;
    if (index != 0 && delta_ticks != 0 &&
        delta_ticks >= elapsed_us / maxTick_us &&
        delta_ticks <= elapsed_us / minTick_us) {
      return true;
    }
    previous_ticks = ticks;
    previous_us = started_us;
    if (index < 2) {
      delayMicroseconds(sampleInterval_us);
    }
  }
  return false;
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

const char *identifyDevice(uint8_t address7bit, const char *&purpose, const char *&verification) {
  purpose = nullptr;
  verification = nullptr;
  // Sony encoders start a direct read at ID register 0x0C, low byte first.
  if ((address7bit == 0x44 || address7bit == 0x46) &&
      Wire.requestFrom(address7bit, size_t(2), true) == 2) {
    const uint8_t low = Wire.read();
    const uint8_t high = Wire.read();
    if (high == 0x19 && (low == 0x15 || low == 0x16)) {
      const char *model = low == 0x15 ? "CXD1915R" : "CXD1916R";
      Serial.printf("0x%02X: %s device ID matches.\n", unsigned(address7bit), model);
      purpose = "VIDEO";
      return model;
    }
  }
  // The PI5USB30216C/D returns DEVICE_ID first without a pointer write.
  if (address7bit == 0x1D && Wire.requestFrom(address7bit, size_t(1), true) == 1 &&
      Wire.read() == 0x20) {
    Serial.println("0x1D: PI5USB30216C/D device ID matches.");
    purpose = "USB";
    return "PI5USB30216";
  }
  // Si470x reads start at 0x0A and wrap to 0x00 after six 16-bit registers.
  // Read before pointer-based probes, whose selector would be write data here.
  constexpr size_t si470xIdOffset_bytes = 12;
  constexpr size_t si470xReadLength_bytes = si470xIdOffset_bytes + 2;
  if (address7bit == 0x10 &&
      Wire.requestFrom(address7bit, si470xReadLength_bytes, true) == si470xReadLength_bytes) {
    for (size_t i = 0; i < si470xIdOffset_bytes; ++i) {
      Wire.read();
    }
    const uint8_t high = Wire.read();
    const uint8_t low = Wire.read();
    if (registerWord(high, low) == 0x1242) {
      Serial.println("0x10: Si470x device ID matches.");
      purpose = "RADIO";
      return "Si470x";
    }
  }
  for (const DeviceId &device : deviceIds) {
    if (address7bit < device.firstAddress7bit || address7bit > device.lastAddress7bit ||
        !matchesIdRegister(address7bit, device.first) ||
        !matchesIdRegister(address7bit, device.second) ||
        !matchesIdRegister(address7bit, device.third) ||
        !matchesIdRegister(address7bit, device.fourth)) {
      continue;
    }

    Serial.printf("0x%02X: %s identification registers match.\n",
                  unsigned(address7bit), device.label);
    if (device.checkBehavior != nullptr) {
      verification = device.checkBehavior(address7bit);
    }
    purpose = device.purpose;
    return device.label;
  }
  if ((address7bit == 0x68 || address7bit == 0x69) &&
      matchesIdRegister(address7bit, {0x00, 1, 0x00FF, 0x00D1}) &&
      matchesBmi160Clock(address7bit)) {
    Serial.printf("0x%02X: BMI160 chip ID and sensor clock match.\n", unsigned(address7bit));
    purpose = "IMU";
    return "BMI160";
  }
  // The SNx5DP149 direct read starts at register zero without a pointer write.
  if (address7bit >= 0x5B && address7bit <= 0x5E &&
      Wire.requestFrom(address7bit, size_t(8), true) == 8) {
    constexpr char expected[] = "DP149   ";
    bool matches = true;
    for (size_t i = 0; i < sizeof(expected) - 1; ++i) {
      const int received = Wire.read();
      matches &= received == expected[i];
    }
    if (matches) {
      Serial.printf("0x%02X: SNx5DP149 device ID matches.\n", unsigned(address7bit));
      purpose = "VIDEO";
      return "SNx5DP149";
    }
  }
  // The BOS19xx power-on read selector already points to CHIP_ID.
  if (address7bit == 0x44 && Wire.requestFrom(address7bit, size_t(2), true) == 2) {
    const uint8_t high = Wire.read();
    const uint8_t low = Wire.read();
    const uint16_t id = registerWord(high, low);
    const uint8_t revision = id >> 12;
    const uint16_t model = id & 0x0FFF;
    if (revision >= 1 && revision <= 3 && (model == 0x781 || model == 0x78B)) {
      Serial.printf("0x%02X: BOS19xx chip ID 0x%04X.\n", unsigned(address7bit), unsigned(id));
      purpose = "HAPTIC";
      return model == 0x781 ? "BOS1921" : "BOS1931";
    }
  }
  const char *ads = identifyAdsConverter(address7bit);
  if (strcmp(ads, "UNKNOWN") != 0) {
    purpose = "ADC";
  }
  return ads;
}

void showAddressCandidates(uint8_t address, bool previewOnOled) {
  const uint32_t first = AddressCatalog::addressOffsets[address];
  const uint32_t end = AddressCatalog::addressOffsets[address + 1];
  const uint32_t count = end - first;
  Serial.printf("0x%02X: %lu address-only candidates (unverified):\n",
                unsigned(address), static_cast<unsigned long>(count));
  for (uint32_t index = first; index < end; ++index) {
    Serial.println(AddressCatalog::names[AddressCatalog::nameIndices[index]]);
  }
  if (!previewOnOled || count == 0) {
    return;
  }

  constexpr uint32_t maxPreview = 3;
  char addressLabel[5];
  snprintf(addressLabel, sizeof(addressLabel), "0x%02X", unsigned(address));
  for (uint32_t index = first; index < end && index - first < maxPreview; ++index) {
    const char *name = AddressCatalog::names[AddressCatalog::nameIndices[index]];
    // At most eight 9 px glyphs fit on the 72 px OLED.
    char preview[9];
    if (strlen(name) >= sizeof(preview) - 1) {
      snprintf(preview, sizeof(preview), "%.6s~?", name);
    } else {
      snprintf(preview, sizeof(preview), "%s?", name);
    }
    showDisplay(preview, true, addressLabel);
    delay(scanAddressDisplay_ms);
  }
  char countLabel[8];
  snprintf(countLabel, sizeof(countLabel), "%lu?", static_cast<unsigned long>(count));
  showDisplay(countLabel, true, addressLabel);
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
  const char *verification = nullptr;
  uint8_t respondingAddresses[sizeof(found)];
  size_t respondingCount = 0;
  if (foundCount != 0 && beginExternalBus()) {
    for (size_t index = 0; index < foundCount; ++index) {
      const uint8_t address = found[index];
      const uint8_t status = probeAddress(address);
      if (status != 0) {
        Serial.printf("0x%02X stopped responding after the scan (Wire status %u).\n",
                      unsigned(address), unsigned(status));
        continue;
      }
      respondingAddresses[respondingCount++] = address;
      identification = identifyDevice(address, purpose, verification);
      if (strcmp(identification, "UNKNOWN") != 0) {
        break;
      }
    }
  }
  Serial.printf("Identification: %s.\n", identification);
  if (strcmp(identification, "UNKNOWN") == 0 && respondingCount != 0) {
    for (size_t index = 0; index < respondingCount; ++index) {
      showAddressCandidates(respondingAddresses[index], index == 0);
    }
    return;
  }
  if (purpose != nullptr) {
    Serial.printf("Purpose: %s.\n", purpose);
  }
  if (verification != nullptr && strcmp(verification, "FAKE") == 0) {
    showDisplay(identification, true, "FAKE");
  } else {
    showDisplay(identification, true, purpose, verification);
  }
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
  Serial.println("I2C Tester started.");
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
