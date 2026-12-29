#pragma once
// Tabla unica de parametros: la usan el DSP, el plugin, la interfaz y las pruebas.
// X(id, nombre, min, max, defecto, tipo, opciones)   tipo: F=float C=lista B=on/off
#define YY_PARAMS(X) \
 X(riseOn,     "Rise On",        0,1,1,      B,"") \
 X(riseAmount, "Rise Amount",    0,100,70,   F,"%") \
 X(riseTime,   "Rise Time",      0.1f,16,1.8f,F,"s") \
 X(riseSync,   "Rise Sync",      0,1,0,      B,"") \
 X(riseBars,   "Rise Bars",      0,5,2,      C,"1/4 bar|1/2 bar|1 bar|2 bars|4 bars|8 bars") \
 X(riseLoop,   "Rise Loop",      0,1,1,      B,"") \
 X(riseShape,  "Rise Shape",     0,3,0,      C,"Smooth|Linear|Stepped|Exponential") \
 X(filterType, "Filter Type",    0,2,1,      C,"Off|High Pass|Low Pass") \
 X(filterStart,"Filter Start",   20,20000,20,F,"Hz") \
 X(filterEnd,  "Filter End",     20,20000,2500,F,"Hz") \
 X(filterReso, "Resonance",      0,100,20,   F,"%") \
 X(pitchOn,    "Pitch On",       0,1,0,      B,"") \
 X(pitchAmount,"Pitch Amount",   0,24,12,    F,"st") \
 X(pitchSpeed, "Pitch Speed",    0.25f,4,1,  F,"x") \
 X(noiseType,  "Noise Type",     0,1,0,      C,"White|Pink") \
 X(noiseLevel, "Noise Amount",   0,100,0,    F,"%") \
 X(noiseFilter,"Noise HP",       20,12000,500,F,"Hz") \
 X(noiseMix,   "Noise Mix",      0,100,50,   F,"%") \
 X(revSize,    "Reverb Size",    0,100,60,   F,"%") \
 X(revDecay,   "Reverb Decay",   0,100,60,   F,"%") \
 X(revWet,     "Reverb Wet",     0,100,20,   F,"%") \
 X(cutOn,      "Cut On",         0,1,1,      B,"") \
 X(cutMode,    "Cut Mode",       0,3,0,      C,"Stutter|Gate|Glitch|Transient Cut") \
 X(cutRate,    "Cut Rate",       0,5,2,      C,"1/2|1/4|1/8|1/16|1/32|1/64") \
 X(cutIntensity,"Cut Intensity", 0,100,75,   F,"%") \
 X(cutMix,     "Cut Mix",        0,100,100,  F,"%") \
 X(cutSync,    "Cut Sync",       0,1,1,      B,"") \
 X(freeBpm,    "Free BPM",       40,240,120, F,"BPM") \
 X(cutSpeed,   "Cut Speed",      0,2,1,      C,"x0.5|x1|x2") \
 X(gatePattern,"Gate Pattern",   0,3,0,      C,"Recto|Trance|Tresillo|Sincopa") \
 X(glitchProb, "Glitch Probability",0,100,60,F,"%") \
 X(cutLength,  "Cut Length",     5,95,50,    F,"%") \
 X(cutAttack,  "Cut Attack",     0.5f,50,2,  F,"ms") \
 X(cutRelease, "Cut Release",    0.5f,100,5, F,"ms") \
 X(mix,        "YinYang Mix",    0,100,100,  F,"%") \
 X(outGain,    "Output Gain",    -24,12,0,   F,"dB") \
 X(limiter,    "Peak Protect",   0,1,1,      B,"") \
 X(bypass,     "Bypass",         0,1,0,      B,"")

namespace yy {
enum Id {
#define X(id,...) id,
  YY_PARAMS(X)
#undef X
  numParams };
struct Info { const char* id; const char* name; float min, max, def; char type; const char* extra; };
inline const Info& info(int i) {
  static const Info t[] = {
#define X(id,name,mn,mx,def,type,ex) { #id, name, (float)mn, (float)mx, (float)def, #type[0], ex },
    YY_PARAMS(X)
#undef X
  };
  return t[i];
}
struct Values { float v[numParams];
  Values() { for (int i = 0; i < numParams; ++i) v[i] = info(i).def; }
  float& operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; } };
struct Transport { double bpm = 120, ppq = 0, beatsPerBar = 4; bool hasHost = false, playing = false; };
}
