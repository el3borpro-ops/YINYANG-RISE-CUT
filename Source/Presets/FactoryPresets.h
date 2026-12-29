#pragma once
#include "../Params.h"
#include <cstring>
#include <cstdlib>
#include <string>
#include <sstream>
namespace yy {
struct Preset { const char* category; const char* name; const char* settings; };
inline const Preset factoryPresets[] = {
  { "EDM Risers", "Festival Lift", "riseSync=1 riseAmount=100 riseBars=4 pitchOn=1 noiseLevel=45 filterEnd=4000 revWet=35 cutOn=0" },
  { "EDM Risers", "Big Room Roll", "riseSync=1 riseAmount=90 riseBars=3 cutMode=0 cutRate=3 cutIntensity=80 noiseLevel=30" },
  { "EDM Risers", "White Sweep", "riseSync=1 riseAmount=85 riseBars=4 noiseLevel=80 noiseMix=60 riseShape=3 cutOn=0" },
  { "Trap Transitions", "808 Drop Prep", "riseSync=1 riseBars=2 filterEnd=900 cutMode=3 cutRate=1 cutLength=75" },
  { "Trap Transitions", "Hat Stutter", "riseSync=1 riseBars=1 cutMode=0 cutRate=4 cutIntensity=100 filterType=0" },
  { "Trap Transitions", "Dark Fall In", "riseSync=1 riseBars=3 filterType=2 filterStart=18000 filterEnd=400 cutOn=0 revWet=45" },
  { "Hip-Hop Cuts", "Boom Bap Chop", "riseOn=0 cutMode=0 cutRate=1 cutIntensity=100" },
  { "Hip-Hop Cuts", "DJ Cut", "riseOn=0 cutMode=3 cutRate=2 cutLength=60 cutIntensity=100" },
  { "Hip-Hop Cuts", "Tape Skip", "riseOn=0 cutMode=2 cutRate=2 glitchProb=35" },
  { "Reggaeton FX", "Dembow Gate", "riseOn=0 cutMode=1 cutRate=3 gatePattern=2 cutLength=80" },
  { "Reggaeton FX", "Perreo Build", "riseSync=1 riseBars=2 cutMode=1 cutRate=3 gatePattern=3 noiseLevel=30" },
  { "Reggaeton FX", "Freno Corte", "riseSync=1 riseBars=1 cutMode=3 cutRate=0 cutLength=75 filterEnd=1500" },
  { "Techno Builds", "Warehouse Build", "riseSync=1 riseBars=5 filterEnd=3000 filterReso=60 cutMode=1 cutRate=3 noiseLevel=35 noiseType=1" },
  { "Techno Builds", "Acid Climb", "riseSync=1 riseBars=4 filterType=2 filterStart=120 filterEnd=9000 filterReso=85 cutOn=0" },
  { "Techno Builds", "Pulse Driver", "riseSync=1 riseBars=3 cutMode=1 cutRate=3 gatePattern=1 riseShape=2" },
  { "Glitch Effects", "Data Crash", "riseOn=0 cutMode=2 cutRate=3 glitchProb=90 cutIntensity=100" },
  { "Glitch Effects", "Micro Shards", "riseSync=1 riseBars=2 cutMode=2 cutRate=4 glitchProb=70" },
  { "Glitch Effects", "Broken Grid", "riseSync=1 riseBars=1 riseShape=2 cutMode=2 cutRate=1 glitchProb=100 pitchOn=1" },
  { "Cinematic Risers", "Trailer Tension", "riseSync=1 riseBars=5 riseShape=3 pitchOn=1 pitchAmount=7 noiseType=1 noiseLevel=50 revSize=95 revDecay=90 revWet=70 cutOn=0" },
  { "Cinematic Risers", "Deep Space", "riseSync=1 riseBars=5 revSize=100 revDecay=100 revWet=85 filterEnd=600 cutOn=0" },
  { "Cinematic Risers", "Impact Lead-In", "riseSync=1 riseBars=3 riseShape=3 noiseLevel=60 pitchOn=1 revWet=50 cutOn=0" },
  { "Experimental FX", "Alien Ascent", "riseSync=1 riseBars=2 pitchOn=1 pitchAmount=24 pitchSpeed=2 filterReso=75 cutOn=0" },
  { "Experimental FX", "Step Machine", "riseSync=1 riseBars=2 riseShape=2 pitchOn=1 cutMode=1 cutRate=4 gatePattern=1" },
  { "Experimental FX", "Chaos Theory", "riseSync=1 riseBars=1 riseAmount=100 cutMode=2 cutRate=5 glitchProb=100 pitchOn=1 noiseLevel=25" },
};
inline constexpr int numPresets = (int)(sizeof(factoryPresets) / sizeof(Preset));
// Devuelve false si el preset nombra un parametro inexistente o fuera de rango.
inline bool applyPreset(const Preset& p, Values& out) {
  out = Values(); std::istringstream in(p.settings); std::string tok;
  while (in >> tok) {
    const auto eq = tok.find('='); if (eq == std::string::npos) return false;
    const std::string id = tok.substr(0, eq); const float v = std::strtof(tok.c_str() + eq + 1, nullptr); int i = 0;
    while (i < numParams && id != info(i).id) ++i;
    if (i == numParams || v < info(i).min || v > info(i).max) return false;
    out[i] = v;
  }
  return true;
}
}
