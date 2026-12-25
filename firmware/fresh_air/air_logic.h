// What the fresh air monitor works out: numbers from the chip, the humidity after a temperature
// correction, and when to say "open a window". It uses no Arduino code, so it can also be tested
// on a computer.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace air {

// The checksum that Sensirion's chips put after every two bytes.
inline uint8_t crc8(const uint8_t* data, size_t size) {
  uint8_t crc = 0xFF;
  while (size--) {
    crc ^= *data++;
    for (int i = 0; i < 8; i++) crc = crc & 0x80 ? (crc << 1) ^ 0x31 : crc << 1;
  }
  return crc;
}

struct Reading {
  uint16_t co2;         // ppm
  int16_t temperature;  // tenths of a degree
  int16_t humidity;     // tenths of a percent
};

// Turns the nine bytes of an SCD41's answer into a reading. Returns false if the answer is damaged
// or the chip has no result, which it shows with 0 ppm.
inline bool decode(const uint8_t d[9], Reading& out) {
  for (int i = 0; i < 9; i += 3) {
    if (crc8(d + i, 2) != d[i + 2]) return false;
  }
  const int32_t co2 = d[0] << 8 | d[1], t = d[3] << 8 | d[4], h = d[6] << 8 | d[7];
  if (co2 == 0) return false;
  out.co2 = static_cast<uint16_t>(co2);
  out.temperature = static_cast<int16_t>((t * 1750 + 32767) / 65535 - 450);
  out.humidity = static_cast<int16_t>((h * 1000 + 32767) / 65535);
  return true;
}

// The same air at another temperature has another relative humidity. After a correction of the
// temperature by offset tenths of a degree, this corrects the humidity to match.
inline Reading corrected(Reading r, int32_t offset) {
  if (offset > 200) offset = 200;
  if (offset < -200) offset = -200;
  if (offset == 0) return r;
  const float before = r.temperature / 10.0f, after = (r.temperature + offset) / 10.0f;
  // Magnus formula for the most water that air can hold
  const float change = 17.62f * before / (243.12f + before) - 17.62f * after / (243.12f + after);
  const long humidity = lroundf(r.humidity * expf(change));
  r.temperature = static_cast<int16_t>(r.temperature + offset);
  r.humidity = static_cast<int16_t>(humidity > 1000 ? 1000 : humidity);
  return r;
}

// The chip's calibration periods are in hours, but it really counts measurements, 12 to the hour.
// Gives the number for another pace, as the multiple of 4 that it wants.
constexpr uint16_t scaledHours(uint32_t hours, uint32_t everyMinutes) {
  return static_cast<uint16_t>((hours * 5 + 2 * everyMinutes) / (4 * everyMinutes) * 4);
}

// Yes above the limit, and no again only when the air is clearly better, so that it does not
// flutter around the limit.
class StuffyRoom {
 public:
  void read(uint16_t co2, int32_t limit) {
    int32_t margin = (limit - 400) / 2;  // a low limit needs a smaller margin, or it never ends
    if (margin > 200) margin = 200;
    if (margin < 0) margin = 0;
    if (co2 > limit) stuffy_ = true;
    else if (co2 < limit - margin) stuffy_ = false;
  }
  bool stuffy() const { return stuffy_; }

 private:
  bool stuffy_ = false;
};

}  // namespace air
