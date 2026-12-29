#include "PitchProcessor.h"
#include <algorithm>
#include <cmath>
namespace yy {
void PitchProcessor::prepare(double sr) {
  window = sr * 0.05;
  for (auto& b : buf) b.assign((size_t)window + 8, 0.0f);
  reset();
}
void PitchProcessor::reset() { for (auto& b : buf) std::fill(b.begin(), b.end(), 0.0f); w = 0; phase = 0; }
void PitchProcessor::process(float* x, float st) {
  const int n = (int)buf[0].size();
  for (int c = 0; c < 2; ++c) buf[c][(size_t)w] = x[c];
  if (st > 0.001f) {
    phase += (1.0 - std::pow(2.0, st / 12.0)) / window;
    phase -= std::floor(phase);
    const float blend = std::min(1.0f, st);   // entrada suave desde 0 semitonos
    for (int c = 0; c < 2; ++c) {
      float out = 0;
      for (int h = 0; h < 2; ++h) {
        double p = phase + 0.5 * h; p -= std::floor(p);
        const float g = (float)std::sin(3.14159265358979 * p);
        double r = w - (p * window + 1.0); if (r < 0) r += n;
        const int i = (int)r; const float f = (float)(r - i);
        out += g * g * (buf[c][(size_t)(i % n)] * (1 - f) + buf[c][(size_t)((i + 1) % n)] * f);
      }
      x[c] += blend * (out - x[c]);
    }
  }
  w = (w + 1) % n;
}
}
