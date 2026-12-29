#pragma once
#include <vector>
namespace yy {
// Pitch shifter de linea de retardo con dos cabezales cruzados.
class PitchProcessor {
public:
  void prepare(double sampleRate);
  void reset();
  void process(float* lr, float semitones);   // lr[2], in situ
private:
  std::vector<float> buf[2]; int w = 0; double phase = 0, window = 2000;
};
}
