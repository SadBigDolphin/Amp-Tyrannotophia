#pragma once
#include <array>

namespace tyr
{
enum Param
{
    input, output, gain, bass, mid, treble, mass, grind, presence, master, sag, gate,
    threshold, attack, hold, release, mode, boost, drive, tight, level, amp, cab, source,
    speaker, micA, micB, blend, posA, posB, distA, distB, eq, lowCut, highCut, quality,
    bypass, oversamplingEnabled, count
};
struct Definition
{
    const char* id;
    const char* name;
    float initial, lo, hi, step, skew;
    const char* unit;
    const char* options = nullptr; // empty for a toggle
};
inline constexpr Definition defs[] {
    {"input", "Input", 0, -24, 24, 0.1, 1, "dB"},
    {"output", "Output", 0, -36, 12, 0.1, 1, "dB"},
    {"gain", "Gain", 6.2, 0, 10, 0.01, 1, ""},
    {"bass", "Bass", 5.5, 0, 10, 0.01, 1, ""},
    {"mid", "Mid", 4.8, 0, 10, 0.01, 1, ""},
    {"treble", "Treble", 5.5, 0, 10, 0.01, 1, ""},
    {"mass", "Mass", 7.5, 0, 10, 0.01, 1, ""},
    {"grind", "Grind", 6.5, 0, 10, 0.01, 1, ""},
    {"presence", "Presence", 5, 0, 10, 0.01, 1, ""},
    {"master", "Master", 5, 0, 10, 0.01, 1, ""},
    {"sag", "Sag", 4.5, 0, 10, 0.01, 1, ""},
    {"gate", "Gate Enabled", 1, 0, 1, 1, 1, "", ""},
    {"threshold", "Threshold", -52, -90, -20, 0.1, 1, "dB"},
    {"attack", "Gate Attack", 0.3, 0.1, 10, 0.01, 0.45, "ms"},
    {"hold", "Gate Hold", 25, 0, 200, 0.1, 0.55, "ms"},
    {"release", "Gate Release", 55, 5, 500, 0.1, 0.5, "ms"},
    {"mode", "Gate Mode", 1, 0, 1, 1, 1, "", "Natural|Hard"},
    {"boost", "Boost Enabled", 1, 0, 1, 1, 1, "", ""},
    {"drive", "Boost Drive", 0.5, 0, 10, 0.01, 1, ""},
    {"tight", "Tight", 5.5, 0, 10, 0.01, 1, ""},
    {"level", "Boost Level", 8, 0, 10, 0.01, 1, ""},
    {"amp", "Amp Enabled", 1, 0, 1, 1, 1, "", ""},
    {"cab", "Cab Enabled", 1, 0, 1, 1, 1, "", ""},
    {"source", "Cab Source", 0, 0, 1, 1, 1, "", "Internal|User IR"},
    {"speaker", "Speaker Blend", 4, 0, 10, 0.01, 1, ""},
    {"micA", "Mic A", 0, 0, 2, 1, 1, "", "D57|D421|R121"},
    {"micB", "Mic B", 1, 0, 2, 1, 1, "", "D57|D421|R121"},
    {"blend", "Mic Blend", 3.5, 0, 10, 0.01, 1, ""},
    {"posA", "Position A", 3, 0, 10, 0.01, 1, ""},
    {"posB", "Position B", 5.5, 0, 10, 0.01, 1, ""},
    {"distA", "Distance A", 1, 0, 10, 0.01, 1, ""},
    {"distB", "Distance B", 2, 0, 10, 0.01, 1, ""},
    {"eq", "Post EQ", 1, 0, 1, 1, 1, "", ""},
    {"lowCut", "Low Cut", 55, 20, 220, 1, 0.55, "Hz"},
    {"highCut", "High Cut", 9500, 3000, 20000, 10, 0.7, "Hz"},
    {"quality", "Oversampling", 0, 0, 1, 1, 1, "", "4x|8x"},
    {"bypass", "Bypass", 0, 0, 1, 1, 1, "", ""},
    {"oversamplingEnabled", "Oversampling Enabled", 0, 0, 1, 1, 1, "", ""},
};
static_assert(std::size(defs) == Param::count);
using Values = std::array<float, Param::count>;

struct Preset
{
    const char* name;
    float gain, bass, mid, treble, mass, grind, presence, master, sag, tight, speaker, blend, threshold, release;
    int mode, micB;
};
inline constexpr Preset presets[] {
    {"Buried Alive",       6.2,5.5,4.8,5.5,7.5,6.5,5,5,4.5,5.5,4,3.5,-52,55,1,1},
    {"Abyssal Weight",     6.6,6.4,4.2,4.8,9.5,5.5,4,5.4,6.8,4.2,7.5,5,-54,110,1,1},
    {"Concrete Teeth",     7,4.7,6.2,6.6,6,9,6.4,4.8,2.7,7,2,2,-49,42,1,1},
    {"Six Feet Under",     7.4,6,5.6,4,8,7,3.6,5.5,6.5,3,6,6,-56,125,0,2},
    {"Dead Stop",          5.5,5,5.4,6,6,7.2,6.2,4.5,1.5,8.4,3,3,-45,18,1,1},
    {"Funeral Procession", 7.8,5.8,6,4.6,8.4,4,4.6,6,8.6,3.8,5,6.5,-65,270,0,2}
};
}
