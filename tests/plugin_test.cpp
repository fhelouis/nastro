// FCP NASTRO - prove del nucleo del plugin: ordine dei canali in ingresso/uscita, stato, audio senza email.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <string>
#include <vector>

#include "../plugin/core/Account.h"
#include "../plugin/core/NastroCore.h"

using namespace nastro;
static int fails = 0;
static void check(bool ok, const char* what, double v = 0) {
    std::printf("%-5s %-62s %g\n", ok ? "ok" : "FAIL", what, v);
    if (!ok) ++fails;
}
static std::vector<std::vector<float>> noise(int ch, int n, unsigned seed) {
    std::vector<std::vector<float>> b(static_cast<size_t>(ch), std::vector<float>(static_cast<size_t>(n)));
    // segnale finto: 200 ms di armoniche di 220 Hz, poi 90 ms di rumore derivato (energia in alto)
    double prev = 0;
    for (auto& c : b) {
        for (int i = 0; i < n; ++i) {
            seed = seed * 1664525u + 1013904223u;
            const double w = (seed >> 8) / double(1 << 24) - 0.5;
            const int ph = i % 13920;  // 290 ms a 48 kHz
            double y = 0;
            if (ph < 9600) for (int h = 1; h <= 10; ++h) y += 0.04 / h * std::sin(2 * 3.141592653589793 * 220 * h * i / 48000.0);
            else y = (w - prev) * 0.6;
            prev = w;
            c[size_t(i)] = float(y);
        }
    }
    return b;
}
static void run(NastroCore& h, std::vector<std::vector<float>>& io, int block = 480) {
    const int ch = int(io.size()), n = int(io[0].size());
    std::vector<const float*> in(static_cast<size_t>(ch)); std::vector<float*> out(static_cast<size_t>(ch));
    for (int p = 0; p < n; p += block) {
        for (int c = 0; c < ch; ++c) { in[size_t(c)] = io[size_t(c)].data() + p; out[size_t(c)] = io[size_t(c)].data() + p; }
        h.process(in.data(), out.data(), ch, std::min(block, n - p));
    }
}
// a e' l'uscita del plugin (in ritardo di L campioni), b il riferimento allineato
static double maxDiff(const std::vector<float>& a, const std::vector<float>& b, size_t L = 0) {
    double m = 0; for (size_t i = 0; i + L < a.size(); ++i) m = std::max(m, double(std::fabs(a[i + L] - b[i]))); return m;
}

int main() {
    std::string t = std::string(getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp") + "/nastro-plugin-test-XXXXXX";
    std::vector<char> tmpl(t.begin(), t.end()); tmpl.push_back(0);
    const char* dir = mkdtemp(tmpl.data());
    setenv("FCP_NASTRO_DIR", dir, 1);
    setenv("FCP_REGISTER_URL", "http://127.0.0.1:9/exec", 1);
    std::printf("FCP NASTRO - prove del nucleo del plugin\n");
    const int N = 48000;
    // 1. senza email: passa identico
    {
        account::refresh();
        NastroCore h("TEST");
        h.prepare(48000, 480, 2);
        h.handle("{\"type\":\"set\",\"id\":\"drive\",\"value\":6}");
        auto b = noise(2, N, 1), ref = b;
        run(h, b);
        const size_t L = size_t(h.latency());
        check(L > 0 && L < 400 && maxDiff(b[0], ref[0], L) == 0 && maxDiff(b[1], ref[1], L) == 0, "senza email l'audio passa identico (con la latenza)", double(L));
    }
    account::Data d; d.email = "prova@example.com"; d.device = "abcd1234"; d.registered = true;
    account::save(d); account::refresh();
    // 2. con email: elabora come il motore
    {
        NastroCore h("TEST");  // come nella DAW: parametri del progetto prima di prepare
        h.handle("{\"type\":\"set\",\"id\":\"drive\",\"value\":6}");
        h.prepare(48000, 480, 2);
        auto b = noise(2, N, 2), e = b, dry = b;
        run(h, b);
        Params p; p.set("drive", 6);
        render(e, 48000, p, layoutFor(2), 480);
        const size_t L = size_t(h.latency());
        check(maxDiff(b[0], e[0], L) < 1e-6 && maxDiff(b[1], e[1], L) < 1e-6, "con email: uscita uguale al motore (stereo)", maxDiff(b[0], e[0], L));
        check(maxDiff(b[0], dry[0], L) > 1e-3, "con email: il nastro cambia il suono", maxDiff(b[0], dry[0], L));
    }
    // 3. 5.1 in ordine Film in ingresso, SMPTE in uscita
    {
        NastroCore h("TEST");
        h.handle("{\"type\":\"set\",\"id\":\"machine\",\"value\":3}");
        h.prepare(48000, 480, 6);
        h.handle("{\"type\":\"order\",\"in\":\"film\",\"out\":\"smpte\"}");
        auto smpte = noise(6, N, 3);
        // stesso segnale riordinato in Film: L C R Ls Rs LFE
        const int perm[6] = {0, 2, 1, 5, 3, 4};
        std::vector<std::vector<float>> film(6);
        for (int k = 0; k < 6; ++k) film[size_t(perm[k])] = smpte[size_t(k)];
        auto e = smpte;
        Params p; p.set("machine", 3);
        render(e, 48000, p, layoutFor(6), 480);
        run(h, film);
        const size_t L = size_t(h.latency());
        double m = 0; for (int k = 0; k < 6; ++k) m = std::max(m, maxDiff(film[size_t(k)], e[size_t(k)], L));
        check(m < 1e-6, "5.1 Film in -> SMPTE out: canali al posto giusto", m);
        // ritorno: SMPTE in, DTS out
        NastroCore g("TEST");
        g.handle("{\"type\":\"set\",\"id\":\"machine\",\"value\":3}");
        g.prepare(48000, 480, 6);
        g.handle("{\"type\":\"order\",\"in\":\"smpte\",\"out\":\"dts\"}");
        auto s2 = noise(6, N, 3);
        run(g, s2);
        const int dts[6] = {0, 1, 4, 5, 2, 3};
        m = 0; for (int k = 0; k < 6; ++k) m = std::max(m, maxDiff(s2[size_t(dts[k])], e[size_t(k)], L));
        check(m < 1e-6, "5.1 SMPTE in -> DTS out: canali al posto giusto", m);
        // 3. stato: salva e ricarica
        h.handle("{\"type\":\"ui\",\"data\":{\"slot\":2,\"preset\":\"Glue on the mix\",\"scope\":false}}");
        const std::string st = h.saveState();
        NastroCore k("TEST");
        check(k.loadState(st) && k.param(pMachine) == 3 && k.inOrder() == kOrderFilm && k.saveState() == st, "stato salvato e ricaricato uguale");
    }
    // 4. 7.1.4 e 16 canali discreti: niente NaN
    for (int ch : {12, 16}) {
        NastroCore h("TEST");
        h.prepare(96000, 256, ch);
        h.handle("{\"type\":\"set\",\"id\":\"drive\",\"value\":18}");
        h.handle("{\"type\":\"set\",\"id\":\"compOn\",\"value\":1}");
        h.handle("{\"type\":\"set\",\"id\":\"eqOn\",\"value\":1}");
        h.handle("{\"type\":\"order\",\"in\":\"aac\",\"out\":\"film\"}");
        auto b = noise(ch, 96000, 9);
        run(h, b, 256);
        bool ok = true; for (auto& c : b) for (float x : c) ok = ok && std::isfinite(x) && std::fabs(x) < 4;
        check(ok, ch == 12 ? "7.1.4 a 96 kHz con conversione d'ordine: uscita valida" : "16 canali discreti: uscita valida");
    }
    std::printf(fails ? "\n%d prove fallite\n" : "\ntutte le prove passate\n", fails);
    return fails ? 1 : 0;
}
