// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include "../firmware/fresh_air/air_logic.h"

using namespace air;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static bool answer(uint16_t co2, uint16_t t, uint16_t h, Reading& r, int damage = -1) {
  uint8_t d[9] = {uint8_t(co2 >> 8), uint8_t(co2), 0, uint8_t(t >> 8), uint8_t(t), 0, uint8_t(h >> 8), uint8_t(h), 0};
  for (int i = 0; i < 9; i += 3) d[i + 2] = crc8(d + i, 2);
  if (damage >= 0) d[damage] ^= 4;
  return decode(d, r);
}

int main() {
  const uint8_t beef[2] = {0xBE, 0xEF};  // example from the chip's data sheet
  CHECK(crc8(beef, 2) == 0x92);

  Reading r;
  CHECK(answer(500, 0x6667, 0x5EB9, r) && r.co2 == 500 && r.temperature == 250 && r.humidity == 370);
  CHECK(answer(40000, 0, 0, r) && r.co2 == 40000 && r.temperature == -450 && r.humidity == 0);
  CHECK(answer(1, 65535, 65535, r) && r.temperature == 1300 && r.humidity == 1000);
  CHECK(!answer(0, 0x6667, 0x5EB9, r));  // no result
  for (int i = 0; i < 9; i++) CHECK(!answer(500, 0x6667, 0x5EB9, r, i));

  // Air at 25 degrees and 50 % is at about 66.5 % when it is really 20.4 degrees
  const Reading warm = {800, 250, 500};
  CHECK(corrected(warm, 0).humidity == 500 && corrected(warm, 0).temperature == 250);
  const Reading cool = corrected(warm, -46);
  CHECK(cool.co2 == 800 && cool.temperature == 204 && cool.humidity > 655 && cool.humidity < 670);
  CHECK(corrected(warm, 40).humidity < 400);
  CHECK(corrected({800, 250, 990}, -50).humidity == 1000);
  CHECK(corrected(warm, 1000000).temperature == 450 && corrected(warm, -1000000).temperature == 50);

  // At the chip's own pace nothing changes. Others are as Sensirion's driver describes
  CHECK(scaledHours(44, 5) == 44 && scaledHours(156, 5) == 156);
  CHECK(scaledHours(156, 10) == 80);  // 78, as a multiple of 4
  CHECK(scaledHours(44, 15) == 16 && scaledHours(156, 15) == 52);

  StuffyRoom room;
  room.read(1000, 1000);
  CHECK(!room.stuffy());
  room.read(1001, 1000);
  CHECK(room.stuffy());
  room.read(800, 1000);
  CHECK(room.stuffy());
  room.read(799, 1000);
  CHECK(!room.stuffy());
  room.read(999, 1000);
  CHECK(!room.stuffy());
  // Fresh air must always end it, whatever the limit
  for (int limit = 450; limit <= 5000; limit += 50) {
    StuffyRoom any;
    any.read(5001, limit);
    CHECK(any.stuffy());
    any.read(420, limit);
    CHECK(!any.stuffy());
  }

  std::printf(failures ? "%d checks failed\n" : "Air logic: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
