#pragma once
#include "RiseEngine.h"
#include "CutEngine.h"
#include <algorithm>
#include <cmath>
namespace yy {
class Engine {
public:
  void prepare(double sampleRate) { sr = sampleRate; rise.prepare(sr); cut.prepare(sr); reset(); }
  void reset() { rise.reset(); cut.reset(); freeBeats = cutBeats = 0; first = true; }
  float riseProgress() const { return rise.progress(); }

  // Tiempo real: sin reservas de memoria ni bloqueos.
  void process(float* left, float* right, int numSamples, const Values& p, const Transport& t) {
    const float a = 1.0f - std::exp(-1.0f / (float)(0.01 * sr));
    const float tMix = p[mix] * 0.01f, tGain = std::pow(10.0f, p[outGain] / 20.0f), tByp = p[bypass] > 0.5f ? 1.0f : 0.0f;
    if (first) { sMix = tMix; sGain = tGain; sByp = tByp; first = false; }
    const double hostBpm = std::clamp(t.bpm, 20.0, 999.0);
    const bool follow = t.hasHost && t.playing;
    double host = t.ppq;
    for (int i = 0; i < numSamples; ++i) {
      const bool synced = p[cutSync] > 0.5f;
      const double cutBpm = synced ? hostBpm : (double)p[freeBpm];
      const double musical = follow ? host : freeBeats;
      const double cb = (synced && follow) ? host : cutBeats;
      host += hostBpm / 60.0 / sr; freeBeats += hostBpm / 60.0 / sr; cutBeats += cutBpm / 60.0 / sr;

      const float inL = std::isfinite(left[i]) ? left[i] : 0.0f;
      const float inR = right != nullptr && std::isfinite(right[i]) ? right[i] : inL;
      float x[2] = { inL, inR };
      rise.process(x, p, t, musical);
      cut.process(x, p, cb, cutBpm);
      sMix += a * (tMix - sMix); sGain += a * (tGain - sGain); sByp += a * (tByp - sByp);
      const float dry[2] = { inL, inR };
      for (int c = 0; c < 2; ++c) {
        float y = (dry[c] + sMix * (x[c] - dry[c])) * sGain;
        if (p[limiter] > 0.5f) y = protect(y);
        x[c] = y + sByp * (dry[c] - y);
      }
      left[i] = right != nullptr ? x[0] : 0.5f * (x[0] + x[1]);
      if (right != nullptr) right[i] = x[1];
    }
  }
  // Transparente hasta -1 dBFS; por encima, saturacion suave que nunca pasa de 1.0
  static float protect(float y) {
    const float k = 0.891f, m = std::abs(y);
    if (m <= k) return y;
    return std::copysign(k + (1 - k) * std::tanh((m - k) / (1 - k)), y);
  }
private:
  double sr = 44100, freeBeats = 0, cutBeats = 0; float sMix = 1, sGain = 1, sByp = 0; bool first = true;
  RiseEngine rise; CutEngine cut;
};
}
