#pragma once
#include "../Params.h"
#include <cstdint>
#include <vector>
namespace yy {
class CutEngine {
public:
  void prepare(double sampleRate);
  void reset();
  void process(float* lr, const Values&, double beats, double bpm);
private:
  float rnd();
  double sr = 44100; std::vector<float> buf[2]; int w = 0, filled = 0;
  long long lastSlice = -1000000; uint32_t seed = 99;
  int glitchType = 0, glitchParam = 1; float gain = 1, depth = 0;
};
}
