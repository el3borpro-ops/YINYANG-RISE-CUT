#pragma once
#include "../Params.h"
#include "FilterEngine.h"
#include "NoiseGenerator.h"
#include "PitchProcessor.h"
#include <vector>
namespace yy {
float shapeCurve(int shape, float p);

class RiseEngine {
public:
  void prepare(double sampleRate);
  void reset();
  // beats: posicion musical de esta muestra
  void process(float* lr, const Values&, const Transport&, double beats);
  float progress() const { return prog; }
private:
  struct Comb { std::vector<float> b; int w = 0; float lp = 0; };
  float reverbChannel(int ch, float in, float size, float feedback);
  double sr = 44100, freeTime = 0; float prog = 0, env = 0, smooth = 0.005f; int tick = 0;
  float filterBlend = 0, pitchSt = 0, noiseGain = 0, noiseGate = 0, wet = 0, size = 0.6f, fb = 0.8f;
  bool lastHighPass = true;
  FilterEngine filter, noiseHp; PitchProcessor pitch; NoiseGenerator noise;
  Comb comb[2][4], ap[2][2];
};
}
