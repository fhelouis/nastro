// FCP NASTRO - prove del motore
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

#include "nastro/Presets.h"
#include "nastro/Nastro.h"

using namespace nastro;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; std::printf("FALLITA: "); std::printf(__VA_ARGS__); std::printf("\n"); } \
                           else { std::printf("ok: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<std::vector<float>> sine(int ch, double fs, double f, double dbfs, double sec) {
    std::vector<std::vector<float>> b(size_t(ch), std::vector<float>(size_t(fs * sec)));
    const double a = std::pow(10.0, dbfs / 20.0);
    for (auto& c : b)
        for (size_t i = 0; i < c.size(); ++i) c[i] = float(a * std::sin(2 * kPi * f * double(i) / fs));
    return b;
}
// ampiezza di f e delle armoniche 2 e 3 (Goertzel sull'ultimo mezzo secondo)
static void harm(const std::vector<float>& x, double fs, double f, double& g1, double& h2, double& h3) {
    const size_t n = size_t(fs * 0.5), a = x.size() - n;
    auto amp = [&](double fr) {
        double re = 0, im = 0;
        for (size_t i = 0; i < n; ++i) {
            const double w = 0.5 - 0.5 * std::cos(2 * kPi * double(i) / double(n - 1));
            re += w * x[a + i] * std::cos(2 * kPi * fr * double(i) / fs);
            im += w * x[a + i] * std::sin(2 * kPi * fr * double(i) / fs);
        }
        return 2 * std::sqrt(re * re + im * im) / (0.5 * double(n));
    };
    const double a1 = amp(f);
    g1 = 20 * std::log10(a1 + 1e-30);
    h2 = 20 * std::log10(amp(2 * f) / a1 + 1e-30);
    h3 = 20 * std::log10(amp(3 * f) / a1 + 1e-30);
}
static bool finite(const std::vector<std::vector<float>>& b, double lim = 8) {
    for (auto& c : b) for (float x : c) if (!std::isfinite(x) || std::fabs(x) > lim) return false;
    return true;
}

int main() {
    std::printf("FCP NASTRO - prove del motore\n");
    // 1. latenza: con Active spento l'uscita e' l'ingresso ritardato esattamente della latenza dichiarata
    //    (render() toglie la latenza dichiarata: se e' giusta l'uscita coincide con l'ingresso)
    for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) {
        Params p; p.set("active", 0);
        auto b = sine(2, fs, 997, -12, 0.5), ref = b;
        render(b, fs, p, layoutFor(2), 512);
        Engine e; e.prepare(fs, layoutFor(2), 512);
        const size_t L = size_t(e.latency());
        double m = 0;
        for (size_t i = 0; i < b[0].size(); ++i) m = std::max(m, double(std::fabs(b[0][i] - ref[0][i])));
        CHECK(m == 0 && L < 0.01 * fs, "%.0f Hz: Active spento = ingresso ritardato di %zu campioni (%.2f ms)", fs, L, 1000.0 * L / fs);
    }
    // 2. ogni macchina: a 0 VU (-18 dBFS) il guadagno resta vicino a 0 dB e la distorsione e' bassa;
    //    a +12 dBFS di picco il nastro comprime e distorce di piu'
    for (int mi = 0; mi < machineCount(); ++mi) {
        Params p; p[pMachine] = mi;
        auto b = sine(1, 48000, 1000, -18, 1.0);
        render(b, 48000, p, layoutFor(1));
        double g, h2, h3;
        harm(b[0], 48000, 1000, g, h2, h3);
        auto c = sine(1, 48000, 1000, 6, 1.0);
        render(c, 48000, p, layoutFor(1));
        double gh, h2h, h3h;
        harm(c[0], 48000, 1000, gh, h2h, h3h);
        CHECK(std::fabs(g + 18) < 2.0 && h3 < -40 && (gh - 6) < (g + 18) - 0.5 && h3h > h3 + 10,
              "%-22s 1 kHz -18 dBFS: guadagno %+.2f dB, H2 %.0f H3 %.0f dBc | +6 dBFS: guadagno %+.2f, H3 %.0f",
              machine(mi).name, g + 18, h2, h3, gh - 6, h3h);
    }
    // 3. Drive: piu' drive = piu' distorsione; con Auto Gain il volume resta simile
    {
        double prevH3 = -300, g0 = 0;
        bool up = true, level = true;
        for (double d : {-6.0, 0.0, 6.0, 12.0}) {
            Params p; p.set("drive", d);
            auto b = sine(1, 48000, 1000, -18, 1.0);
            render(b, 48000, p, layoutFor(1));
            double g, h2, h3;
            harm(b[0], 48000, 1000, g, h2, h3);
            if (d == -6.0) g0 = g;
            up = up && h3 > prevH3;
            level = level && std::fabs(g - g0) < 3.0;
            prevH3 = h3;
        }
        CHECK(up && level, "Drive da -6 a +12 dB: la terza armonica sale, il volume resta entro 3 dB (Auto Gain)");
    }
    // 4. Noise 0: silenzio in ingresso, silenzio in uscita; Noise 100: fruscio vicino a quello della macchina
    {
        Params p;
        std::vector<std::vector<float>> b(2, std::vector<float>(48000, 0.0f));
        render(b, 48000, p, layoutFor(2));
        double pk = 0; for (auto& c : b) for (float x : c) pk = std::max(pk, double(std::fabs(x)));
        CHECK(pk < 1e-6, "Noise 0: dal silenzio esce silenzio (picco %.1e)", pk);
        p.set("noise", 100);
        std::vector<std::vector<float>> n(2, std::vector<float>(96000, 0.0f));
        render(n, 48000, p, layoutFor(2));
        double e = 0; for (size_t i = 48000; i < 96000; ++i) e += double(n[0][i]) * n[0][i];
        const double rms = 10 * std::log10(e / 48000 + 1e-30);
        CHECK(std::fabs(rms - machine(0).hissDb) < 6, "Noise 100: fruscio %.1f dBFS (macchina %.0f)", rms, machine(0).hissDb);
    }
    // 5. stessi risultati con blocchi diversi
    {
        Params p; p.set("drive", 6); p.set("eqOn", 1); p.set("eqLowGain", 4); p.set("compOn", 1);
        auto a = sine(2, 48000, 220, -6, 1.0), b = a;
        render(a, 48000, p, layoutFor(2), 512);
        render(b, 48000, p, layoutFor(2), 37);
        double m = 0; for (size_t i = 0; i < a[0].size(); ++i) m = std::max(m, double(std::fabs(a[0][i] - b[0][i])));
        CHECK(m < 1e-5, "blocchi da 512 e da 37 campioni: stessa uscita (scarto %.1e)", m);
    }
    // 6. parametri estremi, tutte le macchine, velocita', nastri, EQ e compressore: niente NaN ne' esplosioni
    {
        bool ok = true;
        for (int mi = 0; mi < machineCount(); ++mi)
            for (int sp = 0; sp < kNumSpeeds; ++sp)
                for (int eq = 0; eq < kNumEqModels; ++eq) {
                    Params p;
                    p[pMachine] = mi; p[pSpeed] = sp; p[pTapeType] = (mi + sp) % kNumTapeTypes; p[pDrive] = 18; p[pBias] = sp == 1 ? -100 : 100;
                    p[pNoise] = 200; p[pWow] = 200; p[pEqOn] = 1; p[pEqModel] = eq; p[pEqPos] = sp & 1; p[pEqHpf] = 400;
                    p[pEqLowGain] = 15; p[pEqMidGain] = -15; p[pEqHighGain] = 15; p[pEqMidQ] = 4;
                    p[pCompOn] = 1; p[pCompMode] = eq & 1; p[pCompThresh] = -40; p[pCompRatio] = 20; p[pCompAttack] = 0.1;
                    p[pCompMakeup] = 24; p[pEcono] = mi & 1; p[pInput] = 24;
                    auto b = sine(2, mi & 1 ? 96000 : 44100, 60, 0, 0.3);
                    render(b, mi & 1 ? 96000 : 44100, p, layoutFor(2));
                    ok = ok && finite(b, 64);
                }
        CHECK(ok, "parametri estremi su 7 macchine x 3 velocita' x 3 EQ: uscita valida");
    }
    // 7. formati: mono, 5.1, 7.1.4, 16 canali
    for (int ch : {1, 6, 12, 16}) {
        Params p; p.set("drive", 9); p.set("noise", 100);
        auto b = sine(ch, 48000, 440, -10, 0.5);
        render(b, 48000, p, layoutFor(ch));
        CHECK(finite(b), "%d canali: uscita valida", ch);
    }
    // 8. preset di fabbrica
    {
        size_t n = 0;
        const Preset* ps = presets(n);
        bool ok = n >= 2;
        for (size_t i = 0; i < n; ++i) {
            Params p;
            ok = ok && applyPreset(ps[i].name, p);
            for (const PresetValue& v : ps[i].values) if (v.id) ok = ok && paramIndex(v.id) >= 0;
        }
        CHECK(ok, "%zu preset: si caricano e usano parametri esistenti", n);
    }
    // 9. velocita': stereo 10 s a 48 kHz, impostazione piena
    {
        Params p; p.set("eqOn", 1); p.set("compOn", 1); p.set("noise", 50);
        auto b = sine(2, 48000, 440, -12, 10.0);
        const auto t0 = std::chrono::steady_clock::now();
        render(b, 48000, p, layoutFor(2));
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        CHECK(s < 2.0, "stereo 10 s a 48 kHz in %.2f s (%.0f volte il tempo reale)", s, 10.0 / s);
    }
    std::printf(fails ? "\n%d prove fallite\n" : "\ntutte le prove passate\n", fails);
    return fails ? 1 : 0;
}
