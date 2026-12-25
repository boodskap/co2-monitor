// Fresh air monitor: Seeed XIAO nRF52840 + Wio-SX1262 + a Sensirion SCD41 board. It measures the
// carbon dioxide (CO2) that people breathe out, and says when to open a window. It does not notice
// carbon monoxide, smoke or gas. Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which
// every sensor product shares.
#include "air_logic.h"
#include "scd41.h"
#include "sensor_node.h"

constexpr uint8_t PIN_CLOCK = D6;  // SCL
constexpr uint8_t PIN_DATA = D7;   // SDA

constexpr uint8_t FAULT_AFTER = 3;            // failed readings in a row, so that one bad moment is no fault
constexpr uint32_t RETRY_AFTER_MS = 60000;    // after a failed reading, until it counts as a fault

Scd41 sensor(PIN_CLOCK, PIN_DATA, SAMPLE_EVERY_MIN, OUTDOOR_CO2_PPM);
air::StuffyRoom room;
air::Reading latest;
bool haveReading = false;  // the last try worked
uint8_t failures = 0;
bool triedOnce = false;
uint32_t triedAt = 0;
bool measuredStuffy = false, measuredFault = false;  // what the report that is on its way says
bool toldStuffy = false, toldFault = false;          // what the last report that arrived said

bool faulty() { return failures >= FAULT_AFTER; }

// Measures if it is time to. The pace stays the same whatever the reports do, because the chip's
// own calibration counts its measurements.
void sampleIfDue() {
  const uint32_t wait = failures > 0 && !faulty() ? RETRY_AFTER_MS : SAMPLE_EVERY_MIN * 60000UL;
  if (triedOnce && millis() - triedAt < wait) return;
  triedOnce = true;
  triedAt = millis();
  if (readBatteryMv() < BATTERY_STOP_MV) {
    sensor.sleep();
    haveReading = false;
    return;
  }
  haveReading = sensor.read(setting(sensorlink::kHeightM), latest);
  if (!haveReading) {
    if (failures < FAULT_AFTER) failures++;
    return;
  }
  failures = 0;
  room.read(latest.co2, setting(sensorlink::kCo2HighPpm));
}

// ---------- What sensor_node.h asks for ----------

void prepareSensor() { sensor.begin(); }

// Asked every two seconds while the sensor sleeps.
bool reportNow() {
  sampleIfDue();
  return (haveReading && room.stuffy() != toldStuffy) || faulty() != toldFault;
}

void measure(sensorlink::Report& report, float) {
  sampleIfDue();
  measuredStuffy = toldStuffy;
  if (haveReading) {
    // A limit that was changed just now counts at once, without a new measurement.
    room.read(latest.co2, setting(sensorlink::kCo2HighPpm));
    measuredStuffy = room.stuffy();
    const air::Reading r = air::corrected(latest, setting(sensorlink::kOffset));
    // The receiver takes the first value as the main one.
    report.values.add(sensorlink::kCo2, r.co2);
    report.values.add(sensorlink::kStuffy, measuredStuffy);
    report.values.add(sensorlink::kTemperature, r.temperature);
    report.values.add(sensorlink::kHumidity, r.humidity);
  }
  measuredFault = faulty();
  report.values.add(sensorlink::kSensorFault, measuredFault);
}

void reported(bool delivered) {
  if (!delivered) return;
  toldStuffy = measuredStuffy;
  toldFault = measuredFault;
}

void setup() { beginNode(); }
void loop() { runNode(); }
