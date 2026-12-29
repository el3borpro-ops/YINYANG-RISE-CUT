#include "../Source/DSP/Engine.h"
#include "../Source/Presets/FactoryPresets.h"
#include <cstdio>
#include <vector>
#include <chrono>
#include <new>
#include <cstdlib>
using namespace yy;
static long allocs = 0; static bool counting = false;
void* operator new(std::size_t n) { if (counting) ++allocs; if (void* p = std::malloc(n)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
static int fails = 0;
static void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "OK  " : "FAIL", what); if (!ok) ++fails; }

struct Out { std::vector<float> l, r; };
static Out run(const Values& p, double sr = 48000, int block = 256, double secs = 4, double bpm = 128, bool host = true) {
  Engine e; e.prepare(sr);
  const int n = (int)(sr * secs); Out o; o.l.resize(n); o.r.resize(n);
  for (int i = 0; i < n; ++i) { o.l[i] = 0.5f * (float)std::sin(6.2831853 * 220 * i / sr); o.r[i] = 0.5f * (float)std::sin(6.2831853 * 331 * i / sr); }
  Transport t; t.bpm = bpm; t.hasHost = host; t.playing = host;
  for (int i = 0; i < n; i += block) {
    t.ppq = i * bpm / 60.0 / sr;
    counting = true; e.process(o.l.data() + i, o.r.data() + i, std::min(block, n - i), p, t); counting = false;
  }
  return o;
}
static double diff(const Out& a, const Out& b) { double d = 0; for (size_t i = 0; i < a.l.size(); ++i) d += std::abs(a.l[i] - b.l[i]); return d / a.l.size(); }
static bool safe(const Out& o) { for (auto* v : { &o.l, &o.r }) for (float s : *v) if (!std::isfinite(s) || std::abs(s) > 1.0f) return false; return true; }

int main() {
  Values clean; clean[riseOn] = 0; clean[cutOn] = 0;
  const Out dry = run(clean);
  Values v; v[mix] = 0; check(diff(run(v), dry) < 1e-6, "Mix 0% = senal original");
  v = Values(); v[bypass] = 1; check(diff(run(v), dry) < 1e-6, "Bypass = senal original");

  for (double sr : { 44100.0, 48000.0, 88200.0, 96000.0 })
    for (int block : { 1, 64, 480, 2048 }) {
      bool ok = true;
      for (int m = 0; m < 4; ++m) { v = Values(); v[cutMode] = (float)m; v[pitchOn] = 1; v[noiseLevel] = 100; v[revWet] = 100; v[filterReso] = 100; v[outGain] = 12; ok &= safe(run(v, sr, block, 1)); }
      char s[96]; std::snprintf(s, sizeof s, "Estable y sin pasar de 0 dBFS: %.0f Hz, buffer %d", sr, block); check(ok, s);
    }
  Values c = clean; c[cutOn] = 1; c[cutIntensity] = 100; c[glitchProb] = 100;
  Out modes[4];
  for (int m = 0; m < 4; ++m) { c[cutMode] = (float)m; modes[m] = run(c); char s[64]; std::snprintf(s, sizeof s, "%s modifica el audio", m == 0 ? "Stutter" : m == 1 ? "Gate" : m == 2 ? "Glitch" : "Transient Cut"); check(diff(modes[m], dry) > 0.01, s); }
  c[cutMode] = 1; check(diff(run(c, 48000, 256, 4, 90), run(c, 48000, 256, 4, 150)) > 0.01, "El corte sigue el BPM del host");
  check(diff(run(c, 48000, 64), run(c, 48000, 1024)) < 1e-3, "Mismo resultado con buffer 64 y 1024");
  // Gate 1/8 a 120 BPM: 125 ms abierto, 125 ms cerrado
  const Out g = run(c, 48000, 256, 2, 120);
  double open = 0, shut = 0; for (int i = 1000; i < 5000; ++i) { open += std::abs(g.l[i]); shut += std::abs(g.l[i + 6000]); }
  check(open > 500 && shut < 1, "Gate 1/8 alineado al tempo");

  auto rv = [&](int id, float val) { Values p; p[cutOn] = 0; p[noiseLevel] = 0; p[id] = val; return run(p); };
  check(diff(rv(riseOn, 1), dry) > 0.01, "Rise (filtro + reverb) modifica el audio");
  check(diff(rv(pitchOn, 1), rv(pitchOn, 0)) > 0.01, "Pitch Rise actua");
  check(diff(rv(noiseLevel, 80), rv(noiseLevel, 0)) > 0.005, "Noise Rise actua");
  check(diff(rv(noiseType, 0), rv(noiseType, 1)) < 1e-9, "Tipo de ruido no afecta con volumen 0");
  for (int a = 0; a < 4; ++a) for (int b = a + 1; b < 4; ++b) { double d = 0; for (int i = 0; i <= 100; ++i) d += std::abs(shapeCurve(a, i / 100.f) - shapeCurve(b, i / 100.f)); check(d > 1, "Curvas Rise distintas entre si"); }

  bool all = true; for (const auto& pr : factoryPresets) { Values p; all &= applyPreset(pr, p) && safe(run(p, 44100, 512, 2)); }
  check(all && numPresets >= 20, "Todos los presets validos y seguros");
  check(allocs == 0, "Sin reservas de memoria en el hilo de audio");
  const auto t0 = std::chrono::steady_clock::now(); v = Values(); v[pitchOn] = 1; v[noiseLevel] = 50; run(v, 48000, 128, 20);
  std::printf("CPU aprox.: %.2f %% de un nucleo a 48 kHz\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 20 * 100);
  std::printf("\n%d fallos, %d presets\n", fails, numPresets);
  return fails ? 1 : 0;
}
