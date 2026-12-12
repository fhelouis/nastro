// FCP NASTRO - le macchine. Valori tarati da tools/refmeasure/fit.py sulle misure di registratori a nastro
// (misure/riferimenti): risposta a -20 dBFS, armoniche e compressione da -24 a +12 dBFS a 100 Hz, 1 kHz e 5 kHz.
// I nomi descrivono il tipo di macchina, non un prodotto.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include "nastro/Nastro.h"

namespace nastro {

// clang-format off
static Machine kMachines[] = {
//   nome                     chiave     ips    hard   alpha   jaK    jaC   hSat   h2     h2Hz   emph   bumpHz bumpDb bumpQ dipDb  lfHz  lfQ   hfHz   hfQ  shelf  hiss   tilt  wow    wowHz flut  flutHz tComp inSat
    {"Swiss 1/2\" 2-track",   "swiss2", 15, 2.362, 0.0, 0.1384, 0.2663, 7.123, -60.619, 324, 86.6, 58.3, +1.586, 1.395, -1.083, 42.2, 1.038, 19739, 1.906, +3.789, -70.0, 0.6, 0.020, 0.6, 0.030, 11.0, 0.0000, 0.20},
    {"American 2\" 24-track", "amer24", 15, 3.076, 0.0, 0.0109, 0.9500, 4.867, -82.010, 30, 13.1, 63.7, +2.593, 0.8670, -0.9404, 27.1, 0.5000, 37736, 1.341, +1.301, -68.0, 0.6, 0.025, 0.7, 0.035, 13.0, 0.0000, 0.15},
    {"Vintage 1\" 8-track",   "vint8", 15, 3.600, 0.0, 0.0523, 0.6116, 5.502, -63.738, 349, 47.6, 30.8, +0.0001, 2.997, -0.4561, 30.8, 0.8362, 13753, 2.000, +6.000, -64.0, 0.5, 0.035, 0.5, 0.045, 9.0, 0.0000, 0.35},
    {"Mastering 1/2\" 2-track","master2", 30, 2.582, 0.0, 0.0111, 0.8158, 4.416, -59.745, 691, 14.6, 37.0, +3.499, 0.8335, -0.0857, 21.8, 0.5002, 19444, 2.000, +2.814, -74.0, 0.6, 0.015, 0.6, 0.020, 14.0, 0.0000, 0.10},
    {"Studio 2\" 16-track",   "studio16", 15, 5.044, 0.0, 0.0238, 0.9491, 0.6382, -63.397, 344, 10.0, 32.5, +5.597, 0.5734, -2.974, 31.9, 0.6726, 20078, 2.000, +6.000, -66.0, 0.6, 0.050, 0.6, 0.050, 12.0, 0.0000, 0.25},
    {"Semi-pro 1/4\" 4-track","semi4", 7.5, 2.048, 0.0, 0.0669, 0.8992, 12.000, -67.726, 155, 96.0, 31.4, +5.990, 1.137, -0.5061, 56.5, 1.278, 20370, 1.685, +3.921, -60.0, 0.5, 0.050, 0.7, 0.060, 10.0, 0.0000, 0.30},
    {"Cassette 4-track",      "cass4", 1.875, 4.886, 0.0, 0.2273, 0.7099, -0.4800, -55.156, 36, 19.1, 30.4, +5.106, 1.092, +1.819, 53.8, 0.5036, 8985, 1.998, +5.999, -52.0, 0.4, 0.080, 0.9, 0.090, 8.0, 0.0000, 0.45},
};
// clang-format on

// per la taratura (tools/refmeasure/fit.py, "nastro suite --m.campo valore"): cambia un valore di una macchina
bool setMachineField(int i, const std::string& f, double v) {
    if (i < 0 || i >= machineCount()) return false;
    Machine& m = kMachines[i];
    struct F { const char* n; double Machine::*p; };
    static const F fs[] = {{"hard", &Machine::hard}, {"jaAlpha", &Machine::jaAlpha}, {"jaK", &Machine::jaK}, {"jaC", &Machine::jaC},
        {"hSat", &Machine::hSat}, {"h2", &Machine::h2}, {"h2Hz", &Machine::h2Hz}, {"emphUs", &Machine::emphUs}, {"bumpHz", &Machine::bumpHz},
        {"bumpDb", &Machine::bumpDb}, {"bumpQ", &Machine::bumpQ}, {"dipDb", &Machine::dipDb}, {"lfCutHz", &Machine::lfCutHz},
        {"lfCutQ", &Machine::lfCutQ}, {"hfHz", &Machine::hfHz}, {"hfQ", &Machine::hfQ}, {"hfShelfDb", &Machine::hfShelfDb},
        {"hissDb", &Machine::hissDb}, {"hissTilt", &Machine::hissTilt}, {"wowPct", &Machine::wowPct}, {"wowHz", &Machine::wowHz},
        {"flutterPct", &Machine::flutterPct}, {"flutterHz", &Machine::flutterHz}, {"tapeComp", &Machine::tapeComp},
        {"inSat", &Machine::inSat}};
    for (const F& x : fs) if (f == x.n) { m.*(x.p) = v; return true; }
    return false;
}

int machineCount() { return int(sizeof(kMachines) / sizeof(kMachines[0])); }
const Machine& machine(int i) { return kMachines[i < 0 ? 0 : i >= machineCount() ? machineCount() - 1 : i]; }

}  // namespace nastro
