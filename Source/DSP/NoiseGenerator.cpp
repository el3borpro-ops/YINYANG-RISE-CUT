#include "NoiseGenerator.h"
namespace yy {
void NoiseGenerator::reset(uint32_t seed) { s = seed ? seed : 1; b0 = b1 = b2 = 0; }
float NoiseGenerator::next(bool pink) {
  s ^= s << 13; s ^= s >> 17; s ^= s << 5;
  const float w = (float)s * (2.0f / 4294967295.0f) - 1.0f;
  // Filtro rosa economico (P. Kellet)
  b0 = 0.99765f * b0 + w * 0.0990460f;
  b1 = 0.96300f * b1 + w * 0.2965164f;
  b2 = 0.57000f * b2 + w * 1.0526913f;
  return pink ? (b0 + b1 + b2 + w * 0.1848f) * 0.2f : w;
}
}
