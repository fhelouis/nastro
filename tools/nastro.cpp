// FCP NASTRO - riga di comando
//   nastro render IN.wav OUT.wav [--preset NOME] [--<id> valore ...] [--bits 16|24|32]
//   nastro params | presets | machines
//   nastro loudness FILE.wav            loudness integrata BS.1770 (senza porta relativa) e picco
//   nastro suite [--<id> valore ...] [--fast] [--sr 48000]
//                                       le stesse misure di tools/refmeasure (JSON): armoniche e guadagno da -30 a
//                                       +12 dBFS a 100 Hz, 1 kHz e 5 kHz, risposta a -20 e -6 dBFS, rumore, wow, inviluppo
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "nastro/Nastro.h"
#include "nastro/Presets.h"
#include "nastro/Wav.h"

using namespace nastro;

namespace {
double SR = 48000;

// ---------------------------------------------------------------- misure (come tools/refmeasure/refmeasure.c)
struct Meas {
    Params p;
    Engine e;
    std::vector<float> in, outL, outR;
    explicit Meas(const Params& pp) : p(pp) {}
    void run() {  // motore nuovo per ogni misura (come il reset dell'AU), stereo, uscita allineata
        e.setSeed(0x4E415354);
        e.setParams(p);
        e.prepare(SR, layoutFor(2), 512);
        const size_t N = in.size(), L = size_t(e.latency());
        std::vector<float> a(N + L, 0.f), b(N + L, 0.f);
        std::copy(in.begin(), in.end(), a.begin());
        std::copy(in.begin(), in.end(), b.begin());
        float* ptr[2];
        for (size_t pos = 0; pos < N + L; pos += 512) {
            const int n = int(std::min<size_t>(512, N + L - pos));
            ptr[0] = a.data() + pos; ptr[1] = b.data() + pos;
            e.process(ptr, n);
        }
        outL.assign(a.begin() + long(L), a.end());
        outR.assign(b.begin() + long(L), b.end());
    }
};

double goertzel(const float* x, int n, double f) {
    double w = 2 * kPi * f / SR, c = 2 * std::cos(w), s1 = 0, s2 = 0, wsum = 0;
    for (int i = 0; i < n; ++i) {
        const double win = 0.5 - 0.5 * std::cos(2 * kPi * i / (n - 1));
        wsum += win;
        const double s = x[i] * win + c * s1 - s2;
        s2 = s1; s1 = s;
    }
    const double p = s1 * s1 + s2 * s2 - c * s1 * s2;
    return std::sqrt(p > 0 ? p : 0) * 2 / wsum;
}
double db(double a) { return 20 * std::log10(a > 1e-15 ? a : 1e-15); }
void sine(std::vector<float>& v, double f, double lvl, double secs) {
    v.resize(size_t(SR * secs));
    const double a = std::pow(10, lvl / 20);
    for (size_t i = 0; i < v.size(); ++i) v[i] = float(a * std::sin(2 * kPi * f * double(i) / SR));
}
void bandpass(std::vector<float>& x, double f, double q) {
    Biquad b;
    b.setBandpass(SR, f, q);
    for (auto& v : x) v = float(b.process(v));
}

void thd(Meas& m, double f, bool first, double step) {
    std::printf("%s\"thd_%d\":[", first ? "" : ",", int(f));
    int k = 0;
    for (double lv = -30; lv <= 12.01; lv += step, ++k) {
        sine(m.in, f, lv, 1.0);
        m.run();
        const int n = int(SR / 2);
        const float* L = m.outL.data() + m.outL.size() - size_t(n);
        double rms = 0;
        for (int i = 0; i < n; ++i) rms += double(L[i]) * L[i];
        rms = std::sqrt(rms / n);
        const double f1 = goertzel(L, n, f), resid = rms * rms - f1 * f1 / 2;
        std::printf("%s{\"in\":%.1f,\"gain\":%.3f,\"thdn\":%.2f", k ? "," : "", lv, db(f1) - lv,
                    db(std::sqrt(resid > 0 ? resid : 0) * std::sqrt(2.0)) - db(f1));
        for (int h = 2; h <= 7; ++h) {
            const double fh = f * h;
            std::printf(",\"h%d\":%.2f", h, fh < SR / 2 - 100 ? db(goertzel(L, n, fh)) - db(f1) : -200.0);
        }
        std::printf("}");
    }
    std::printf("]");
}

const double kThird[] = {20, 25, 31.5, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000,
                         1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 20000};

void fr(Meas& m, double lv, const char* key) {
    std::printf(",\"%s\":[", key);
    for (int k = 0; k < 31; ++k) {
        const double f = kThird[k];
        sine(m.in, f, lv, f < 100 ? 1.6 : 0.9);
        m.run();
        const int n = int(SR * (f < 100 ? 1.0 : 0.4));
        std::printf("%s[%g,%.3f]", k ? "," : "", f, db(goertzel(m.outL.data() + m.outL.size() - size_t(n), n, f)) - lv);
    }
    std::printf("]");
}

void noise(Meas& m) {
    m.in.assign(size_t(SR * 4), 0.f);
    m.run();
    const size_t n = size_t(SR * 2);
    std::vector<float> L(m.outL.end() - long(n), m.outL.end());
    double rms = 0;
    for (float v : L) rms += double(v) * v;
    std::printf(",\"noise_rms\":%.2f,\"noise_thirds\":[", db(std::sqrt(rms / double(n))));
    for (int k = 0; k < 31; ++k) {
        std::vector<float> t = L;
        bandpass(t, kThird[k], 4.32);
        double e = 0;
        for (size_t i = n / 4; i < n; ++i) e += double(t[i]) * t[i];
        std::printf("%s[%g,%.2f]", k ? "," : "", kThird[k], db(std::sqrt(e / double(n - n / 4))));
    }
    std::printf("]");
}

void wow(Meas& m) {
    const double f0 = 3150;
    sine(m.in, f0, -12, 8);
    m.run();
    std::vector<float> x(m.outL.begin() + long(SR * 2), m.outL.end());
    bandpass(x, f0, 3);
    std::vector<double> tz;
    for (size_t i = size_t(SR * 0.2); i + 1 < x.size(); ++i)
        if (x[i] <= 0 && x[i + 1] > 0) tz.push_back(double(i) + x[i] / (x[i] - x[i + 1]));
    const double mean = (tz.back() - tz.front()) / double(tz.size() - 1);
    double mx = -1, mn = 1, s2 = 0;
    size_t cnt = 0;
    for (size_t i = 4; i < tz.size(); ++i) {
        const double per = (tz[i] - tz[i - 4]) / 4, d = mean / per - 1;
        mx = std::max(mx, d); mn = std::min(mn, d); s2 += d * d; ++cnt;
    }
    std::printf(",\"wow\":{\"freq\":%.3f,\"pp_pct\":%.4f,\"rms_pct\":%.4f}", SR / mean, (mx - mn) * 100, std::sqrt(s2 / double(cnt)) * 100);
}

void env(Meas& m) {
    m.in.resize(size_t(SR * 3));
    for (size_t i = 0; i < m.in.size(); ++i) {
        const double t = double(i) / SR, lv = (t >= 1.0 && t < 2.0) ? 0.0 : -24.0;
        m.in[i] = float(std::pow(10, lv / 20) * std::sin(2 * kPi * 1000 * double(i) / SR));
    }
    m.run();
    std::printf(",\"env\":[");
    const int w = int(SR * 0.002);
    int k = 0;
    for (long i = long(SR * 0.9); i + w < long(SR * 2.3); i += w, ++k) {
        double e = 0;
        for (int j = 0; j < w; ++j) e += double(m.outL[size_t(i + j)]) * m.outL[size_t(i + j)];
        const double t = double(i) / SR, lv = (t >= 1.0 && t < 2.0) ? 0.0 : -24.0;
        std::printf("%s[%.3f,%.2f]", k ? "," : "", t, db(std::sqrt(2 * e / w)) - lv);
    }
    std::printf("]");
}

double loudness(const WavData& w, double* peakDb) {
    const Layout lay = layoutFor(int(w.ch.size()));
    const size_t B = size_t(w.sampleRate * 0.4), nb = B ? w.frames() / B : 0;
    std::vector<double> acc(nb, 0.0);
    double pk = 0;
    for (size_t c = 0; c < w.ch.size(); ++c) {
        Biquad a, b;
        designKWeighting(w.sampleRate, a, b);
        for (size_t i = 0; i < w.frames(); ++i) {
            const double v = b.process(a.process(w.ch[c][i]));
            pk = std::max(pk, double(std::fabs(w.ch[c][i])));
            if (i / B < nb) acc[i / B] += lay.weight[c] * v * v;
        }
    }
    double sum = 0;
    size_t used = 0;
    for (double e : acc) {
        const double ms = e / double(B);
        if (-0.691 + 10 * std::log10(ms + 1e-30) > -70) { sum += ms; ++used; }
    }
    if (peakDb) *peakDb = linToDb(pk);
    return used ? -0.691 + 10 * std::log10(sum / double(used)) : -INFINITY;
}

// --id valore e --preset NOME; restituisce false su un argomento sconosciuto
bool parseParams(int argc, char** argv, int from, Params& p, int* bits, bool* fast) {
    std::vector<std::pair<std::string, double>> mOver;  // --m.campo valore: taratura della macchina scelta
    for (int i = from; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--fast") { if (fast) *fast = true; continue; }
        if (a.rfind("--", 0) != 0 || i + 1 >= argc) { std::fprintf(stderr, "argomento non valido: %s\n", a.c_str()); return false; }
        const std::string id = a.substr(2), v = argv[++i];
        if (id.rfind("m.", 0) == 0) mOver.emplace_back(id.substr(2), std::atof(v.c_str()));
        else if (id == "bits" && bits) *bits = std::atoi(v.c_str());
        else if (id == "sr") SR = std::atof(v.c_str());
        else if (id == "preset") {
            if (!applyPreset(v, p)) { std::fprintf(stderr, "preset sconosciuto: %s (nastro presets)\n", v.c_str()); return false; }
        } else if (id == "machine" && !std::isdigit((unsigned char)v[0])) {
            int found = -1;
            for (int k = 0; k < machineCount(); ++k) if (v == machine(k).key) found = k;
            if (found < 0) { std::fprintf(stderr, "macchina sconosciuta: %s (nastro machines)\n", v.c_str()); return false; }
            p.set("machine", found);
        } else if (!p.set(id, std::atof(v.c_str()))) {
            std::fprintf(stderr, "parametro sconosciuto: %s (nastro params)\n", id.c_str());
            return false;
        }
    }
    for (auto& o : mOver)
        if (!setMachineField(int(p[pMachine]), o.first, o.second)) { std::fprintf(stderr, "campo sconosciuto: m.%s\n", o.first.c_str()); return false; }
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "uso: nastro render IN.wav OUT.wav [--preset NOME] [--id valore ...] [--bits 24]\n"
                             "     nastro params | presets | machines | loudness FILE.wav | suite [--id valore ...] [--fast]\n");
        return 1;
    }
    const std::string cmd = argv[1];
    if (cmd == "params") {
        for (int i = 0; i < kNumParams; ++i) {
            const ParamInfo& pi = paramInfo(i);
            std::printf("%-12s %-14s %g..%g (%g) %s", pi.id, pi.name, pi.min, pi.max, pi.def, pi.unit);
            if (pi.steps > 0) {
                std::printf(" [");
                for (int v = 0; v < pi.steps; ++v) std::printf("%s%d=%s", v ? ", " : "", v, switchLabel(i, v));
                std::printf("]");
            }
            std::printf("\n");
        }
        return 0;
    }
    if (cmd == "machines") {
        for (int k = 0; k < machineCount(); ++k) std::printf("%d %-10s %s (%g ips)\n", k, machine(k).key, machine(k).name, machine(k).ips);
        return 0;
    }
    if (cmd == "presets") {
        size_t n = 0;
        const Preset* ps = presets(n);
        for (size_t i = 0; i < n; ++i) std::printf("%-28s %-16s %s\n", ps[i].name, ps[i].group, ps[i].description);
        return 0;
    }
    if (cmd == "loudness" && argc >= 3) {
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        double pk = 0;
        const double l = loudness(w, &pk);
        std::printf("%.2f LUFS, picco %.2f dBFS\n", l, pk);
        return 0;
    }
    if (cmd == "suite") {
        Params p;
        bool fast = false, thdOnly = false;
        static char fastArg[] = "--fast";
        for (int i = 2; i < argc; ++i)
            if (std::string(argv[i]) == "--thd") { thdOnly = true; argv[i] = fastArg; }  // solo armoniche, passo 6 dB
        if (!parseParams(argc, argv, 2, p, nullptr, &fast)) return 2;
        Meas m(p);
        std::printf("{\"plugin\":\"FCP NASTRO %s\",\"latency_ms\":%.2f,", machine(int(p[pMachine])).key, 0.0);
        const double step = fast ? 6 : 3;
        thd(m, 100, true, step);
        thd(m, 1000, false, step);
        thd(m, 5000, false, step);
        if (thdOnly) { std::printf("}\n"); return 0; }
        fr(m, -20, "fr_m20");
        if (!fast) {
            fr(m, -6, "fr_m6");
            noise(m);
            wow(m);
            env(m);
        }
        std::printf("}\n");
        return 0;
    }
    if (cmd == "render" && argc >= 4) {
        Params p;
        int bits = 24;
        if (!parseParams(argc, argv, 4, p, &bits, nullptr)) return 2;
        WavData w; std::string err;
        if (!readWav(argv[2], w, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        const int nch = int(w.ch.size());
        const Layout lay = layoutFor(nch);
        double pkIn = 0, pkOut = 0;
        const double lin = loudness(w, &pkIn);
        render(w.ch, w.sampleRate, p, lay);
        const double lout = loudness(w, &pkOut);
        if (!writeWav(argv[3], w, bits, err)) { std::fprintf(stderr, "%s\n", err.c_str()); return 1; }
        std::printf("%s (%s, %d canali): %.2f -> %.2f LUFS, picco %.2f -> %.2f dBFS\n", argv[3], lay.key, nch, lin, lout, pkIn, pkOut);
        return 0;
    }
    std::fprintf(stderr, "comando sconosciuto: %s\n", cmd.c_str());
    return 1;
}
