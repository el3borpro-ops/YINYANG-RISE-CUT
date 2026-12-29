#include "CutEngine.h"
#include <algorithm>
#include <cmath>
namespace yy {
void CutEngine::prepare(double r) {
  sr = r; for (auto& b : buf) b.assign((size_t)(sr * 13.0), 0.0f);   // 3 x 1/2 nota a 40 BPM = 9 s
  reset();
}
void CutEngine::reset() {
  for (auto& b : buf) std::fill(b.begin(), b.end(), 0.0f);
  w = filled = 0; lastSlice = -1000000; seed = 99; glitchType = 0; glitchParam = 1; gain = 1; depth = 0;
}
float CutEngine::rnd() { seed = seed * 1664525u + 1013904223u; return (float)(seed >> 8) / 16777216.0f; }

void CutEngine::process(float* x, const Values& p, double beats, double bpm) {
  const int n = (int)buf[0].size();
  for (int c = 0; c < 2; ++c) buf[c][(size_t)w] = x[c];
  filled = std::min(filled + 1, n);

  static const double divs[] = { 2, 1, 0.5, 0.25, 0.125, 0.0625 }, speeds[] = { 0.5, 1, 2 };
  const double div = divs[(int)p[cutRate]] / speeds[(int)p[cutSpeed]];
  const double pos = std::max(0.0, beats) / div;
  const long long slice = (long long)std::floor(pos);
  const double frac = pos - (double)slice;
  const double len = div * 60.0 / bpm * sr;          // muestras por division
  const double t = frac * len;
  if (slice != lastSlice) {
    lastSlice = slice;
    glitchType = rnd() < p[glitchProb] * 0.01f ? 1 + (int)(rnd() * 4) : 0;
    glitchParam = 1 + (int)(rnd() * 3);
  }

  double delay = 0, segPos = t, segLen = len; float target = 1.0f;
  const int mode = (int)p[cutMode];
  if (mode == 0) {                                   // Stutter: 1 en vivo + 3 repeticiones
    delay = (double)(slice % 4) * len;
  } else if (mode == 1) {                            // Gate
    static const int patterns[] = { 0xFF, 0xED, 0x49, 0xB6 };
    const bool open = (patterns[(int)p[gatePattern]] >> (slice % 8)) & 1;
    target = (open && frac < p[cutLength] * 0.01f) ? 1.0f : 0.0f;
  } else if (mode == 2) {                            // Glitch
    if (glitchType == 1) {                           // microrepeticion
      segLen = len / (double)(1 << glitchParam); segPos = std::fmod(t, segLen);
      delay = t - segPos;
    } else if (glitchType == 2) delay = glitchParam * len;   // salto
    else if (glitchType == 3) delay = len + 0.5 * t;         // media velocidad
    else if (glitchType == 4) delay = 2.0 * t;               // reversa
  } else {                                           // Transient cut
    target = frac < p[cutLength] * 0.01f ? 1.0f : 0.0f;
  }

  float y[2] = { x[0], x[1] };
  if (delay >= 1.0 && delay < filled - 2) {
    double r = w - delay; if (r < 0) r += n;
    const int i = (int)r; const float f = (float)(r - i);
    for (int c = 0; c < 2; ++c) y[c] = buf[c][(size_t)(i % n)] * (1 - f) + buf[c][(size_t)((i + 1) % n)] * f;
  }
  // Antichasquido: fundido en los bordes de cada segmento leido del buffer
  if (mode == 0 || mode == 2) {
    const double fade = std::min(0.002 * sr, segLen * 0.2);
    const float edge = (float)std::clamp(std::min(segPos, segLen - segPos) / fade, 0.0, 1.0);
    y[0] *= edge; y[1] *= edge;
  }
  const float ms = mode == 3 ? (target > gain ? p[cutAttack] : p[cutRelease]) : 2.0f;
  gain += (1.0f - std::exp(-1.0f / (float)(ms * 0.001 * sr))) * (target - gain);

  const float want = p[cutOn] > 0.5f ? p[cutIntensity] * p[cutMix] * 0.0001f : 0.0f;
  depth += (1.0f - std::exp(-1.0f / (float)(0.006 * sr))) * (want - depth);
  for (int c = 0; c < 2; ++c) x[c] += depth * (y[c] * gain - x[c]);
  w = (w + 1) % n;
}
}
