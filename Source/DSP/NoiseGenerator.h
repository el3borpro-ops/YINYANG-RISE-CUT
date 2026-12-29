#pragma once
#include <cstdint>
namespace yy {
class NoiseGenerator {
public:
  void reset(uint32_t seed = 0x1234567u);
  float next(bool pink);
private:
  uint32_t s = 0x1234567u; float b0 = 0, b1 = 0, b2 = 0;
};
}
