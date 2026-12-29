#pragma once
namespace yy {
// Filtro de variable de estado TPT (estable al modular la frecuencia).
class FilterEngine {
public:
  void prepare(double sampleRate);
  void reset();
  void set(float cutoffHz, float resonance01);
  float process(int ch, float x, bool highPass);
private:
  double sr = 44100; float a1 = 0, a2 = 0, a3 = 0, k = 1.4f, s1[2] {}, s2[2] {};
};
}
