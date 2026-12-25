// Runs a Sensirion SCD41 CO2 sensor in its single shot mode: it measures for five seconds when it
// is asked, and idles in between. It keeps its power all the time, because its calibration by
// itself needs that. The radio uses the XIAO's usual I2C pins, so this speaks I2C on two others,
// slowly and in plain code. The board's own pull-up resistors are needed.
// Commands are from Sensirion's own driver: https://github.com/Sensirion/embedded-i2c-scd4x
#pragma once
#include <Arduino.h>

#include "air_logic.h"

class Scd41 {
 public:
  // everyMinutes: how often read() will be called. outdoorPpm: CO2 in fresh air.
  Scd41(uint8_t clock, uint8_t data, uint32_t everyMinutes, uint16_t outdoorPpm)
      : clock_(clock), data_(data), everyMinutes_(everyMinutes), outdoorPpm_(outdoorPpm) {}

  void begin() {
    pinMode(clock_, INPUT);
    pinMode(data_, INPUT);
  }

  // Takes one measurement. That lasts five seconds, or ten after a start or a sleep, when the
  // first result is not used. heightM: height above the sea.
  bool read(int32_t heightM, air::Reading& out) {
    if (!ready_ && !prepare()) return false;
    const uint16_t height = heightM < 0 ? 0 : heightM > 3000 ? 3000 : heightM;  // its range
    bool good = height == height_ || set(0x2427, height);
    if (good) height_ = height;
    if (good && !settled_) settled_ = good = measure(out);
    good = good && measure(out);
    // Set it up afresh next time: it may have lost its power or be another one.
    if (!good) ready_ = settled_ = false;
    return good;
  }

  // Almost no current, for an empty battery. read() wakes it up.
  void sleep() {
    if (asleep_) return;
    command(0x36E0);
    asleep_ = true;
    ready_ = settled_ = false;
  }

 private:
  static constexpr uint16_t kUnknownHeight = 0xFFFF;

  bool prepare() {
    height_ = kUnknownHeight;
    command(0x36F6);  // wake up. It never acknowledges this one
    delay(30);
    asleep_ = false;
    uint8_t serial[9];
    if (!ask(0x3682, serial, 9)) {
      delay(5000);  // it may still be busy with a measurement from before a restart
      if (!ask(0x3682, serial, 9)) return false;
    }
    // It corrects for 4 degrees of its own heat by default, which it only makes when it runs all
    // the time. Our own correction is the setting "offset".
    if (!set(0x241D, 0) || !set(0x2416, 1)) return false;  // and calibrate by itself
    // Chips with older firmware may refuse these three. They then assume 400 ppm, and take a longer
    // time for a week. They work all the same.
    set(0x243A, outdoorPpm_);
    set(0x2445, air::scaledHours(44, everyMinutes_));
    set(0x244E, air::scaledHours(156, everyMinutes_));
    ready_ = true;
    return true;
  }

  bool measure(air::Reading& out) {
    if (!command(0x219D)) return false;
    delay(5000);
    uint8_t answer[9];
    for (int i = 0; i < 20; i++) {
      if (ask(0xE4B8, answer, 3) && ((answer[0] << 8 | answer[1]) & 0x07FF)) {
        return ask(0xEC05, answer, 9) && air::decode(answer, out);
      }
      delay(50);
    }
    return false;
  }

  // ---------- Messages ----------

  static constexpr uint8_t kAddress = 0x62;

  bool begin(uint16_t code) {
    start();
    return write(kAddress << 1) && write(code >> 8) && write(code & 0xFF);
  }
  bool command(uint16_t code) {
    const bool good = begin(code);
    stop();
    delay(1);
    return good;
  }
  bool set(uint16_t code, uint16_t value) {
    const uint8_t bytes[2] = {static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
    const bool good = begin(code) && write(bytes[0]) && write(bytes[1]) && write(air::crc8(bytes, 2));
    stop();
    delay(2);
    return good;
  }
  bool ask(uint16_t code, uint8_t* answer, int size) {
    if (!command(code)) return false;
    delay(1);
    start();
    if (!write(kAddress << 1 | 1)) {
      stop();
      return false;
    }
    for (int i = 0; i < size; i++) answer[i] = readByte(i < size - 1);
    stop();
    for (int i = 0; i < size; i += 3) {
      if (air::crc8(answer + i, 2) != answer[i + 2]) return false;
    }
    return true;
  }

  // ---------- I2C: a wire is pulled to 0 V, or let go ----------

  void low(uint8_t pin) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
    delayMicroseconds(5);
  }
  void release(uint8_t pin) {
    pinMode(pin, INPUT);
    delayMicroseconds(5);
  }
  void start() {
    release(data_);
    release(clock_);
    low(data_);
    low(clock_);
  }
  void stop() {
    low(data_);
    release(clock_);
    release(data_);
  }
  bool readBit() {
    release(data_);
    release(clock_);
    const bool bit = digitalRead(data_) == HIGH;
    low(clock_);
    return bit;
  }
  void writeBit(bool bit) {
    if (bit) release(data_);
    else low(data_);
    release(clock_);
    low(clock_);
  }
  // Returns whether the chip acknowledged it.
  bool write(uint8_t byte) {
    for (int i = 7; i >= 0; i--) writeBit(byte >> i & 1);
    return !readBit();
  }
  uint8_t readByte(bool more) {
    uint8_t byte = 0;
    for (int i = 0; i < 8; i++) byte = byte << 1 | readBit();
    writeBit(!more);
    return byte;
  }

  uint8_t clock_, data_;
  uint32_t everyMinutes_;
  uint16_t outdoorPpm_;
  uint16_t height_ = kUnknownHeight;
  bool ready_ = false, settled_ = false, asleep_ = false;
};
