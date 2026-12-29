#include "RiseEngine.h"
#include <algorithm>
#include <cmath>
namespace yy {
float shapeCurve(int shape, float p) {
  p = std::clamp(p, 0.0f, 1.0f);
  switch (shape) {
    case 0: return p * p * (3 - 2 * p);
    case 2: return std::min(1.0f, std::floor(p * 8) / 7.0f);
    case 3: return (std::exp(4 * p) - 1) / (std::exp(4.0f) - 1);
    default: return p;
  }
}
static const float combMs[4] = { 29.7f, 37.1f, 41.1f, 43.7f }, apMs[2] = { 5.0f, 1.7f };

void RiseEngine::prepare(double r) {
  sr = r; smooth = 1.0f - std::exp(-1.0f / (float)(0.006 * sr));
  filter.prepare(sr); noiseHp.prepare(sr); pitch.prepare(sr);
  for (int c = 0; c < 2; ++c) {
    for (int i = 0; i < 4; ++i) comb[c][i].b.assign((size_t)(sr * 0.09) + 8, 0);
    for (int i = 0; i < 2; ++i) ap[c][i].b.assign((size_t)(sr * (apMs[i] + c * 0.5f) * 0.001) + 1, 0);
  }
  reset();
}
void RiseEngine::reset() {
  freeTime = 0; prog = env = 0; tick = 0; filterBlend = pitchSt = noiseGain = noiseGate = wet = 0;
  filter.reset(); noiseHp.reset(); pitch.reset(); noise.reset();
  for (int c = 0; c < 2; ++c) {
    for (auto& k : comb[c]) { std::fill(k.b.begin(), k.b.end(), 0.0f); k.w = 0; k.lp = 0; }
    for (auto& k : ap[c]) { std::fill(k.b.begin(), k.b.end(), 0.0f); k.w = 0; }
  }
}
float RiseEngine::reverbChannel(int c, float in, float sz, float feedback) {
  float sum = 0;
  for (int i = 0; i < 4; ++i) {
    auto& k = comb[c][i]; const int n = (int)k.b.size();
    double r = k.w - (combMs[i] + c * 0.7f) * 0.001 * sr * (0.5 + 1.4 * sz); if (r < 0) r += n;
    const int j = (int)r; const float f = (float)(r - j);
    const float y = k.b[(size_t)(j % n)] * (1 - f) + k.b[(size_t)((j + 1) % n)] * f;
    k.lp += 0.6f * (y - k.lp);
    k.b[(size_t)k.w] = in + k.lp * feedback; k.w = (k.w + 1) % n; sum += y;
  }
  sum *= 0.25f;
  for (auto& k : ap[c]) {
    const float d = k.b[(size_t)k.w], y = d - 0.5f * sum;
    k.b[(size_t)k.w] = sum + 0.5f * y; k.w = (k.w + 1) % (int)k.b.size(); sum = y;
  }
  return sum;
}
void RiseEngine::process(float* x, const Values& p, const Transport& t, double beats) {
  const bool on = p[riseOn] > 0.5f, loop = p[riseLoop] > 0.5f;
  if (!on) { freeTime = 0; prog = 0; }
  else if (p[riseSync] > 0.5f) {
    static const double bars[] = { 0.25, 0.5, 1, 2, 4, 8 };
    const double len = bars[(int)p[riseBars]] * t.beatsPerBar;
    const double q = std::max(0.0, beats) / len;
    prog = (float)(loop ? q - std::floor(q) : std::min(1.0, q));
  } else {
    const double q = freeTime / std::max(0.1f, p[riseTime]);
    prog = (float)(loop ? q - std::floor(q) : std::min(1.0, q));
    freeTime += 1.0 / sr;
  }
  const float amt = on ? p[riseAmount] * 0.01f : 0.0f;
  env += smooth * (shapeCurve((int)p[riseShape], prog) * amt - env);

  // Filtro
  const int type = (int)p[filterType];
  if (type != 0) lastHighPass = type == 1;
  filterBlend += smooth * (((type != 0 && on) ? 1.0f : 0.0f) - filterBlend);
  if ((tick++ & 15) == 0) {
    filter.set(p[filterStart] * std::pow(p[filterEnd] / p[filterStart], env), p[filterReso] * 0.01f);
    noiseHp.set(p[noiseFilter] * (1 + 3 * env), 0.1f);
  }
  for (int c = 0; c < 2; ++c) x[c] += filterBlend * (filter.process(c, x[c], lastHighPass) - x[c]);

  // Pitch
  const float pitchEnv = shapeCurve((int)p[riseShape], std::min(1.0f, prog * p[pitchSpeed])) * amt;
  pitchSt += smooth * ((p[pitchOn] > 0.5f ? p[pitchAmount] * pitchEnv : 0.0f) - pitchSt);
  pitch.process(x, pitchSt);

  // Reverb
  size += smooth * 0.1f * (p[revSize] * 0.01f - size);
  fb += smooth * (0.5f + 0.45f * p[revDecay] * 0.01f - fb);
  wet += smooth * (p[revWet] * 0.01f * env - wet);
  const float mono[2] = { x[0], x[1] };
  for (int c = 0; c < 2; ++c) x[c] = mono[c] * (1 - 0.5f * wet) + reverbChannel(c, mono[c] * 0.5f, size, fb) * wet * 1.4f;

  // Ruido (se silencia si el DAW esta parado)
  noiseGate += smooth * (((t.hasHost && !t.playing) ? 0.0f : 1.0f) - noiseGate);
  noiseGain += smooth * (p[noiseLevel] * 0.01f * env - noiseGain);
  const float n = noiseHp.process(0, noise.next(p[noiseType] > 0.5f), true) * noiseGain * noiseGate * 0.5f;
  const float nm = p[noiseMix] * 0.01f, dry = 1.0f - std::max(0.0f, nm - 0.5f) * noiseGain;
  for (int c = 0; c < 2; ++c) x[c] = x[c] * dry + n * std::min(1.0f, nm * 2);
}
}
