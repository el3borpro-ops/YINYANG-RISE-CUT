#include "FilterEngine.h"
#include <algorithm>
#include <cmath>
namespace yy {
void FilterEngine::prepare(double r) { sr = r; reset(); set(1000, 0); }
void FilterEngine::reset() { for (int c = 0; c < 2; ++c) s1[c] = s2[c] = 0; }
void FilterEngine::set(float f, float res) {
  f = std::clamp(f, 20.0f, (float)(sr * 0.45));
  const float g = std::tan(3.14159265f * f / (float)sr);
  k = 1.414f - 1.29f * std::clamp(res, 0.0f, 1.0f);
  a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
}
float FilterEngine::process(int c, float x, bool hp) {
  const float v3 = x - s2[c], v1 = a1 * s1[c] + a2 * v3, v2 = s2[c] + a2 * s1[c] + a3 * v3;
  s1[c] = 2 * v1 - s1[c]; s2[c] = 2 * v2 - s2[c];
  return hp ? x - k * v1 - v2 : v2;
}
}
