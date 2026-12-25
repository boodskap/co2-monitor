// Runs the sketch itself against a pretend SCD41 on the I2C wires. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <map>
#include <vector>

#include "fresh_air.ino"

static int failures_ = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures_++; } } while (0)

uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 4000;

// ---------- The pretend chip ----------

struct FakeChip {
  bool fitted = true, damaged = false, oldFirmware = false, single = true;
  float celsius = 26, percent = 60;
  int co2 = 600, startUpError = 300;  // the first result after a start is off

  std::map<uint16_t, uint16_t> settings;
  std::vector<uint32_t> shots;  // when each measurement began
  bool asleep = false, fresh = true;

  void powerCycle() {
    settings.clear();
    settings[0x241D] = 1498;  // 4 degrees
    asleep = false;
    fresh = true;
    busyUntil = 0;
    haveResult = false;
    state = kIdle;
    pullData = acknowledging = false;
  }

  bool hostClock = true, hostData = true, pullData = false;
  bool data() const { return hostData && !pullData; }
  void wires(bool clock, bool dataWire) {
    const bool oldClock = hostClock, oldData = hostData;
    hostClock = clock;
    hostData = dataWire;
    if (!fitted) {
      pullData = false;
      state = kIdle;
      return;
    }
    if (oldClock && clock && oldData && !dataWire) {  // start
      state = kAddress;
      bits = 0;
      acknowledging = pullData = false;
      return;
    }
    if (oldClock && clock && !oldData && dataWire) {  // stop
      if (state == kWrite) obey();
      state = kIdle;
      return;
    }
    if (!oldClock && clock) rise();
    if (oldClock && !clock) fall();
  }

 private:
  enum { kIdle, kAddress, kWrite, kRead } state = kIdle;
  int bits = 0;
  size_t sent = 0;
  uint8_t shift = 0;
  std::vector<uint8_t> in, reply;
  bool acknowledging = false, haveResult = false;
  uint32_t busyUntil = 0;

  void word(uint16_t w) {
    const uint8_t b[2] = {uint8_t(w >> 8), uint8_t(w)};
    reply.push_back(b[0]);
    reply.push_back(b[1]);
    reply.push_back(air::crc8(b, 2) ^ (damaged ? 1 : 0));
  }
  bool known(uint16_t c) const {
    if (asleep) return c == 0x36F6;
    if (oldFirmware && (c == 0x243A || c == 0x2445 || c == 0x244E)) return false;
    if (!single && c == 0x219D) return false;
    switch (c) {
      case 0x36E0: case 0x3682: case 0x241D: case 0x2416: case 0x243A: case 0x2445: case 0x244E: case 0x2427: case 0x219D: case 0xE4B8: case 0xEC05: return true;
    }
    return false;
  }
  void obey() {
    if (in.size() < 2) return;
    const uint16_t c = in[0] << 8 | in[1];
    if (c == 0x36F6) {
      if (asleep) fresh = true;
      asleep = false;
      return;
    }
    if (!known(c)) return;
    reply.clear();
    if (in.size() == 5) {
      CHECK(air::crc8(&in[2], 2) == in[4]);
      settings[c] = in[2] << 8 | in[3];
    } else if (c == 0x36E0) {
      asleep = true;
    } else if (c == 0x3682) {
      word(1); word(2); word(3);
    } else if (c == 0x219D) {
      shots.push_back(fakeMs);
      busyUntil = fakeMs + 4950;
      haveResult = true;
    } else if (c == 0xE4B8) {
      word(haveResult ? 0x8006 : 0x8000);
    } else if (c == 0xEC05) {
      if (!haveResult) return;
      word(co2 + (fresh ? startUpError : 0));
      word(uint16_t((celsius - settings[0x241D] * 175.0f / 65535 + 45) / 175 * 65535));
      word(uint16_t(percent / 100 * 65535));
      haveResult = fresh = false;
    }
  }
  void rise() {
    if (state == kIdle || acknowledging) {
      if (state == kRead && acknowledging && hostData) state = kIdle;  // the host has had enough
      return;
    }
    if (state != kRead) shift = shift << 1 | hostData;
    bits++;
  }
  void fall() {
    if (state == kIdle) {
      pullData = false;
      return;
    }
    if (acknowledging) {
      acknowledging = pullData = false;
      bits = 0;
      if (state == kAddress) {
        state = shift & 1 ? kRead : kWrite;
        in.clear();
        sent = 0;
      } else if (state == kRead) {
        sent++;
      }
      if (state == kRead) offer();
      return;
    }
    if (bits < 8) {
      if (state == kRead) offer();
      return;
    }
    acknowledging = true;
    pullData = false;
    if (state == kAddress) {
      if (shift >> 1 != 0x62 || fakeMs < busyUntil || (shift & 1 && reply.empty())) return refuse();
      pullData = true;
    } else if (state == kWrite) {
      in.push_back(shift);
      if (in.size() == 2 && !known(in[0] << 8 | in[1])) {
        if (asleep) in.clear();
        return refuse();
      }
      // It never acknowledges the wake-up, but it does obey it
      if (in.size() == 2 && (in[0] << 8 | in[1]) == 0x36F6) return;
      pullData = true;
    }
  }
  void refuse() {
    state = kIdle;
    acknowledging = pullData = false;
  }
  void offer() { pullData = sent < reply.size() && !(reply[sent] >> (7 - bits) & 1); }
};
static FakeChip chip;

static uint8_t mode[8] = {}, level[8] = {};
static void apply() {
  // Nobody may push a wire up: the board's resistors do that.
  CHECK(!(mode[D6] == OUTPUT && level[D6] == HIGH) && !(mode[D7] == OUTPUT && level[D7] == HIGH));
  chip.wires(mode[D6] != OUTPUT, mode[D7] != OUTPUT);
}
void pinMode(uint8_t pin, uint8_t m) { mode[pin] = m; apply(); }
void digitalWrite(uint8_t pin, uint8_t l) { level[pin] = l; apply(); }
int digitalRead(uint8_t pin) { return pin == D7 && chip.data() ? HIGH : LOW; }

// ---------- The sensor's life ----------

static int earlyReports = 0;
static bool receiverThere = true;
static sensorlink::Report round() {
  sensorlink::Report r;
  measure(r, 25);
  reported(receiverThere);
  return r;
}
// Sleeps as sensor_node.h does. The report of an early wake is sent at once.
static void sleepMinutes(uint32_t minutes) {
  const uint32_t start = millis();
  while (millis() - start < minutes * 60000) {
    if (reportNow()) {
      earlyReports++;
      round();
    }
    delay(2000);
  }
}
static int32_t value(const sensorlink::Report& r, uint8_t code) { return r.values.get(code, -9999); }

int main() {
  chip.powerCycle();
  setup();
  sensorlink::Report r = round();
  CHECK(r.values.list[0].code == sensorlink::kCo2 && r.values.list[0].value == 600);  // not the first, false 900
  CHECK(value(r, sensorlink::kTemperature) == 260 && value(r, sensorlink::kHumidity) == 600);
  CHECK(value(r, sensorlink::kStuffy) == 0 && value(r, sensorlink::kSensorFault) == 0);
  CHECK(chip.settings[0x241D] == 0 && chip.settings[0x2416] == 1 && chip.settings[0x243A] == 430);
  CHECK(chip.settings[0x2445] == 16 && chip.settings[0x244E] == 52 && chip.settings[0x2427] == 0);
  CHECK(chip.shots.size() == 2);

  // One measurement every quarter of an hour, however many reports there are
  chip.shots.clear();
  sleepMinutes(5);
  for (int i = 0; i < 10; i++) round();
  sleepMinutes(24 * 60);
  CHECK(chip.shots.size() >= 95 && chip.shots.size() <= 97);
  for (size_t i = 1; i < chip.shots.size(); i++) CHECK(chip.shots[i] - chip.shots[i - 1] < 15 * 60000 + 4000);
  CHECK(earlyReports == 0);

  // The room gets stuffy: told within a quarter of an hour, again and again until it is heard
  receiverThere = false;
  chip.co2 = 1400;
  sleepMinutes(16);
  CHECK(earlyReports > 1);
  receiverThere = true;
  sleepMinutes(1);
  earlyReports = 0;
  sleepMinutes(60);
  CHECK(earlyReports == 0);
  r = round();
  CHECK(value(r, sensorlink::kStuffy) == 1 && value(r, sensorlink::kCo2) == 1400);
  chip.co2 = 900;  // a little better is not enough
  sleepMinutes(60);
  CHECK(earlyReports == 0 && value(round(), sensorlink::kStuffy) == 1);
  chip.co2 = 500;
  sleepMinutes(16);
  CHECK(earlyReports == 1 && value(round(), sensorlink::kStuffy) == 0);

  // A wire comes off: a fault within a few minutes, and no old numbers
  earlyReports = 0;
  chip.fitted = false;
  sleepMinutes(20);
  CHECK(earlyReports == 1);
  r = round();
  CHECK(value(r, sensorlink::kSensorFault) == 1);
  CHECK(!r.values.find(sensorlink::kCo2) && !r.values.find(sensorlink::kStuffy) && !r.values.find(sensorlink::kTemperature));
  // Back again, after it lost its power: set up afresh, and the first result is dropped
  chip.fitted = true;
  chip.powerCycle();
  sleepMinutes(16);
  CHECK(earlyReports == 2);
  r = round();
  CHECK(value(r, sensorlink::kSensorFault) == 0 && value(r, sensorlink::kCo2) == 500);
  CHECK(chip.settings[0x241D] == 0 && chip.settings[0x244E] == 52);

  // A warning that nobody heard is not lost when the sensor fails for a moment
  receiverThere = false;
  chip.co2 = 2000;
  sleepMinutes(16);
  chip.damaged = true;
  sleepMinutes(15);
  receiverThere = true;
  sleepMinutes(5);
  CHECK(value(round(), sensorlink::kSensorFault) == 1);
  chip.damaged = false;
  sleepMinutes(16);
  r = round();
  CHECK(value(r, sensorlink::kStuffy) == 1 && value(r, sensorlink::kSensorFault) == 0 && toldStuffy);

  // An empty battery: the chip sleeps, and wakes up when the battery is charged
  fakeBatteryMv = 3400;
  sleepMinutes(16);
  CHECK(chip.asleep);
  chip.shots.clear();
  sleepMinutes(180);
  CHECK(chip.shots.empty() && chip.asleep);
  r = round();
  CHECK(!r.values.find(sensorlink::kCo2) && value(r, sensorlink::kSensorFault) == 0);
  fakeBatteryMv = 4000;
  chip.co2 = 700;
  sleepMinutes(16);
  CHECK(!chip.asleep && value(round(), sensorlink::kCo2) == 700);

  // The program restarts while the chip is in the middle of a measurement
  chip.shots.clear();
  while (chip.shots.empty()) sleepMinutes(1);
  fakeMs = chip.shots.back() + 1000;
  Scd41 again(PIN_CLOCK, PIN_DATA, SAMPLE_EVERY_MIN, OUTDOOR_CO2_PPM);
  air::Reading reading;
  again.begin();
  CHECK(again.read(920, reading) && reading.co2 == 700 && chip.settings[0x2427] == 920);
  CHECK(again.read(6000, reading) && chip.settings[0x2427] == 3000);

  // A chip with older firmware, and an SCD40, which cannot do this
  chip.oldFirmware = true;
  chip.powerCycle();
  Scd41 old(PIN_CLOCK, PIN_DATA, SAMPLE_EVERY_MIN, OUTDOOR_CO2_PPM);
  CHECK(old.read(0, reading) && reading.co2 == 700);
  chip.single = false;
  CHECK(!old.read(0, reading));

  std::printf(failures_ ? "%d checks failed\n" : "Sketch: all checks passed\n", failures_);
  return failures_ ? EXIT_FAILURE : EXIT_SUCCESS;
}
