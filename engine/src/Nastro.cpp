// FCP NASTRO - motore (vedi Nastro.h)
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#include "nastro/Nastro.h"

#include <array>
#include <cstdio>
#include <cstring>

namespace nastro {

// ---------------------------------------------------------------- parametri
static const ParamInfo kInfo[kNumParams] = {
    {"active", "Active", 0, 1, 1, "", 2, false},
    {"machine", "Machine", 0, 6, 0, "", 7, false},
    {"speed", "Speed", 0, 2, 1, "", 3, false},              // meta', velocita' della macchina, doppia
    {"tapeType", "Tape", 0, 2, 1, "", 3, false},            // Vintage, Classic, High Output
    {"drive", "Drive", -12, 18, 0, "dB", 0, false},         // livello sul nastro (0 dB = 0 VU a -18 dBFS)
    {"bias", "Bias", -100, 100, 0, "%", 0, false},          // sotto: piu' distorsione e acuti; sopra: pulito e scuro
    {"mix", "Mix", 0, 100, 100, "%", 0, false},             // 0 SOURCE (solo elettronica), 100 TAPE
    {"noise", "Noise", 0, 200, 0, "%", 0, false},           // fruscio del nastro (100 = quello della macchina)
    {"wow", "Wow & Flutter", 0, 200, 100, "%", 0, false},   // instabilita' del trasporto (100 = quella della macchina)
    {"econo", "Econo", 0, 1, 0, "", 2, false},              // senza compressione dinamica del nastro ne' ciclo d'isteresi
    {"autoGain", "Auto Gain", 0, 1, 1, "", 2, false},       // il Drive non cambia il volume d'uscita
    {"input", "Input", -24, 24, 0, "dB", 0, false},
    {"output", "Output", -24, 24, 0, "dB", 0, false},
    {"eqOn", "EQ", 0, 1, 0, "", 2, false},
    {"eqModel", "EQ Model", 0, 2, 0, "", 3, false},
    {"eqPos", "EQ Position", 0, 1, 0, "", 2, false},        // prima o dopo il nastro
    {"eqHpf", "HPF", 10, 400, 10, "Hz", 0, true},           // 10 Hz = spento
    {"eqLowGain", "Low Gain", -15, 15, 0, "dB", 0, false},
    {"eqLowFreq", "Low Freq", 30, 450, 100, "Hz", 0, true},
    {"eqMidGain", "Mid Gain", -15, 15, 0, "dB", 0, false},
    {"eqMidFreq", "Mid Freq", 200, 8000, 1500, "Hz", 0, true},
    {"eqMidQ", "Mid Q", 0.3, 4, 0.8, "", 0, true},
    {"eqHighGain", "High Gain", -15, 15, 0, "dB", 0, false},
    {"eqHighFreq", "High Freq", 1500, 16000, 8000, "Hz", 0, true},
    {"compOn", "Comp", 0, 1, 0, "", 2, false},
    {"compPos", "Comp Position", 0, 1, 0, "", 2, false},    // prima o dopo il nastro
    {"compMode", "Comp Mode", 0, 1, 0, "", 2, false},       // Compressor / Limiter
    {"compThresh", "Threshold", -40, 0, -18, "dB", 0, false},
    {"compRatio", "Ratio", 1, 20, 3, ":1", 0, true},
    {"compAttack", "Attack", 0.1, 100, 10, "ms", 0, true},
    {"compRelease", "Release", 20, 2000, 200, "ms", 0, true},
    {"compMakeup", "Makeup", 0, 24, 0, "dB", 0, false},
    {"compMix", "Comp Mix", 0, 100, 100, "%", 0, false},
};

const ParamInfo& paramInfo(int i) { return kInfo[std::max(0, std::min(kNumParams - 1, i))]; }
int paramIndex(const std::string& id) {
    for (int i = 0; i < kNumParams; ++i)
        if (id == kInfo[i].id) return i;
    return -1;
}
const char* switchLabel(int i, int v) {
    static const char* speeds[kNumSpeeds] = {"Half", "Normal", "Double"};
    static const char* tapes[kNumTapeTypes] = {"Vintage", "Classic", "High Output"};
    static const char* eqs[kNumEqModels] = {"A '76", "B '79", "C '82"};
    switch (i) {
        case pMachine: return machine(v).name;
        case pSpeed: return speeds[std::clamp(v, 0, kNumSpeeds - 1)];
        case pTapeType: return tapes[std::clamp(v, 0, kNumTapeTypes - 1)];
        case pEqModel: return eqs[std::clamp(v, 0, kNumEqModels - 1)];
        case pEqPos: case pCompPos: return v ? "Post Tape" : "Pre Tape";
        case pCompMode: return v ? "Limiter" : "Compressor";
        default: return v ? "On" : "Off";
    }
}
Params::Params() { for (int i = 0; i < kNumParams; ++i) v[i] = kInfo[i].def; }
bool Params::set(const std::string& id, double value) {
    int i = paramIndex(id);
    if (i < 0) return false;
    v[i] = clampd(value, kInfo[i].min, kInfo[i].max);
    if (kInfo[i].steps > 0) v[i] = std::round(v[i]);
    return true;
}

// ---------------------------------------------------------------- formati
Layout layoutFor(int n) {
    Layout l;
    l.channels = n;
    l.weight.assign(size_t(std::max(n, 1)), 1.0);
    auto sur = [&](int i) { l.weight[size_t(i)] = 1.41; };
    switch (n) {
        case 1: l.format = Format::Mono; l.key = "mono"; l.monos = {0}; break;
        case 2: l.format = Format::Stereo; l.key = "stereo"; l.pairs = {{0, 1}}; break;
        case 4: l.format = Format::Quad; l.key = "quad"; l.pairs = {{0, 1}, {2, 3}}; sur(2); sur(3); break;
        case 6:  // L R C LFE Ls Rs
            l.format = Format::S51; l.key = "5.1"; l.pairs = {{0, 1}, {4, 5}}; l.monos = {2}; l.lfe = 3;
            sur(4); sur(5); break;
        case 8:  // L R C LFE + due coppie surround
            l.format = Format::S71; l.key = "7.1"; l.pairs = {{0, 1}, {4, 5}, {6, 7}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        case 12:  // 7.1 + Ltf Rtf Ltr Rtr
            l.format = Format::S714; l.key = "7.1.4";
            l.pairs = {{0, 1}, {4, 5}, {6, 7}, {8, 9}, {10, 11}}; l.monos = {2}; l.lfe = 3;
            for (int i = 4; i < 8; ++i) sur(i);
            break;
        default:
            l.format = Format::Discrete; l.key = "discrete";
            for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    if (l.lfe >= 0) l.weight[size_t(l.lfe)] = 0.0;
    return l;
}
const char* orderKey(int o) {
    static const char* k[kNumOrders] = {"smpte", "film", "dts", "aac"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
const char* orderName(int o) {
    static const char* k[kNumOrders] = {"SMPTE / ITU", "Film / Pro Tools", "DTS", "AAC / MPEG"};
    return k[o >= 0 && o < kNumOrders ? o : 0];
}
int orderFromKey(const std::string& key) {
    for (int o = 0; o < kNumOrders; ++o) if (key == orderKey(o)) return o;
    return kOrderSmpte;
}
const int* orderPerm(int o, int n) {
    static const int film51[6] = {0, 2, 1, 5, 3, 4};                       // L C R Ls Rs LFE
    static const int dts51[6] = {0, 1, 4, 5, 2, 3};                        // L R Ls Rs C LFE
    static const int aac51[6] = {1, 2, 0, 5, 3, 4};                        // C L R Ls Rs LFE
    static const int film71[12] = {0, 2, 1, 7, 3, 4, 5, 6, 8, 9, 10, 11};  // L C R Ls Rs Lrs Rrs LFE (+ alti)
    static const int dts71[12] = {0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 10, 11};   // L R Ls Rs C LFE Lrs Rrs (+ alti)
    static const int aac71[12] = {1, 2, 0, 7, 3, 4, 5, 6, 8, 9, 10, 11};   // C L R Ls Rs Lrs Rrs LFE (+ alti)
    if (o <= kOrderSmpte || o >= kNumOrders) return nullptr;
    if (n == 6) return o == kOrderFilm ? film51 : o == kOrderDts ? dts51 : aac51;
    if (n == 8 || n == 12) return o == kOrderFilm ? film71 : o == kOrderDts ? dts71 : aac71;
    return nullptr;
}
Layout layoutFromKey(const std::string& key, int n) {
    Layout l = layoutFor(n);
    if (key == "discrete") {
        l.format = Format::Discrete; l.key = "discrete"; l.pairs.clear(); l.monos.clear(); l.lfe = -1;
        l.weight.assign(size_t(n), 1.0);
        for (int i = 0; i < n; ++i) l.monos.push_back(i);
    }
    return l;
}

// ---------------------------------------------------------------- sovracampionamento (semibanda, fase lineare)
// 65 coefficienti, finestra di Kaiser (beta 10): oltre 90 dB di reiezione. Ogni stadio 2x costa 16 campioni della
// frequenza piu' bassa in salita e 16 in discesa (latenza intera).
namespace {
constexpr int kHbC = 32;  // centro del filtro
struct HalfbandTaps {
    double h[2 * kHbC + 1];
    HalfbandTaps() {
        auto i0 = [](double x) {
            double s = 1, t = 1;
            for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; }
            return s;
        };
        const double beta = 10.0, den = i0(beta);
        double odd = 0;
        for (int i = 0; i <= 2 * kHbC; ++i) {
            const int n = i - kHbC;
            if (n == 0) { h[i] = 0.5; continue; }
            if (n % 2 == 0) { h[i] = 0; continue; }
            const double r = double(n) / kHbC, w = i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / den;
            h[i] = std::sin(kPi * n / 2) / (kPi * n) * w;
            odd += h[i];
        }
        for (int i = 1; i <= 2 * kHbC; i += 2) h[i] *= 0.5 / odd;  // guadagno 1 in continua
    }
};
const HalfbandTaps& taps() { static const HalfbandTaps t; return t; }

struct Upsampler2 {
    double hist[2 * kHbC] = {};
    int p = 0;
    void reset() { std::memset(hist, 0, sizeof hist); p = 0; }
    inline void process(double x, double& e, double& o) {
        const double* h = taps().h;
        p = (p + 1) & (kHbC - 1);
        hist[p] = hist[p + kHbC] = x;
        e = hist[p + kHbC / 2];  // centro: 2 * 0.5
        double s = 0;
        for (int j = 0; j < kHbC; ++j) s += h[2 * j + 1] * hist[p + kHbC - j];
        o = 2 * s;
    }
};
struct Downsampler2 {
    double hist[4 * kHbC] = {};
    int q = 0;
    void reset() { std::memset(hist, 0, sizeof hist); q = 0; }
    inline void push(double v) {
        q = (q + 1) & (2 * kHbC - 1);
        hist[q] = hist[q + 2 * kHbC] = v;
    }
    inline double out() const {
        const double* h = taps().h;
        const double* b = hist + q + 2 * kHbC;
        double s = 0.5 * b[-kHbC];
        for (int j = 0; j < kHbC; ++j) s += h[2 * j + 1] * b[-(2 * j + 1)];
        return s;
    }
};

// ---------------------------------------------------------------- magnetizzazione del nastro (Ms = 1)
// Con il bias il nastro registra seguendo la curva anisteretica, che dalle misure e' una sigmoide: cubica a basso
// livello (H3 sale di 2 dB per dB) e un limite piu' o meno netto secondo la macchina:
//   M = f(Q) = Q / (1 + |Q|^n)^(1/n),  Q = H + alpha M   (n = durezza; alpha: accoppiamento, ginocchio piu' netto)
// Il ciclo d'isteresi (operatore "play" di larghezza k, mescolato per c) si apre solo verso la saturazione:
// larghezza k * (1 - f'(Q)), zero a basso livello. Econo: senza ciclo d'isteresi.
struct Hysteresis {
    double a = 2.5, alpha = 0.0, k = 0.05, c = 0.5;  // a = durezza n
    double M = 0, play = 0;
    void reset() { M = 0; play = 0; }
    inline void curve(double q, double& L, double& Lp) const {
        const double t = std::pow(std::fabs(q), a), d = 1 + t, r = std::pow(d, -1.0 / a);
        L = q * r;
        Lp = r / d;
    }
    inline double step(double H, double /*dt*/, bool full) {
        double L, Lp;
        curve(H + alpha * M, L, Lp);
        if (full) {
            const double w = k * clampd(1 - Lp, 0.0, 1.0);
            play = clampd(play, L - w, L + w);
            M = (1 - c) * L + c * play;
        } else {
            M = L;
            play = L;
        }
        if (!std::isfinite(M)) { M = 0; play = 0; }
        return M;
    }
};
}  // namespace}  // namespace

// ---------------------------------------------------------------- stato per canale e trasporto
struct Engine::Chan {
    // console
    Biquad eqHp1, eqHp2, eqLow, eqMid, eqHigh;
    double compEnv = 0;  // (detector collegato: nel trasporto)
    // elettronica e nastro
    Upsampler2 up1, up2;
    Downsampler2 dn1, dn2;
    FirstOrder pre, de, dc, dcIn, h2hp;
    Hysteresis hy;
    double tcEnv = 0, tcGain = 1;          // compressione dinamica del nastro
    Biquad bump, dip, lfCut, hfLp, hfShelf;
    // trasporto (ritardo modulato) e allineamento del percorso SOURCE
    std::vector<float> wowBuf, srcBuf;
    int wowW = 0, srcW = 0;
    Noise hiss;
    double pinkB[3] = {};
    // misure
    double vuIn = 0, vuOut = 0, tIn = 0, tOut = 0;
    std::vector<double> os;  // blocco sovracampionato
};

struct Engine::Transport {
    double phW = 0, phF = 0, phF2 = 0, phS = 0, phS2 = 0;
    Noise rnd;
    double compGr = 0;  // dB (<= 0), collegato tra i canali
};

// valori effettivi della macchina con velocita', nastro e bias
struct Engine::Tune {
    double sMul = 1;             // fattore di velocita'
    double hScale, a2, h2Hz, emphTau;  // ingresso dell'isteresi, asimmetria e sua frequenza, enfasi (s)
    double hard, jaK, jaC, jaAlpha;
    double bumpHz, bumpDb, bumpQ, dipDb, lfHz, lfQ, hfHz, hfQ, hfShelfDb;
    double hissRms, hissTilt, wowPk, wowHz, flutPk, flutHz, tapeComp, inSat;
};

Engine::Engine() : tr_(std::make_unique<Transport>()), tune_(std::make_unique<Tune>()) {}
Engine::~Engine() = default;
namespace {
using Eff = Engine::Tune;
Eff effective(const Params& p) {
    const Machine& m = machine(int(p[pMachine]));
    const int sp = std::clamp(int(p[pSpeed]), 0, kNumSpeeds - 1), tt = std::clamp(int(p[pTapeType]), 0, kNumTapeTypes - 1);
    const double s = sp == 0 ? 0.5 : sp == 2 ? 2.0 : 1.0;
    const double bias = p[pBias] / 100.0;  // -1..1
    Eff e;
    e.sMul = s;
    double hSat = m.hSat, hiss = m.hissDb, hf = m.hfHz, k = m.jaK;
    if (tt == 0) { hSat -= 2.5; hiss += 2.0; hf *= 0.88; k *= 1.15; }  // Vintage: meno spazio, piu' fruscio
    if (tt == 2) { hSat += 3.0; hiss -= 1.5; k *= 0.85; }               // High Output: piu' spazio
    // velocita': il nastro lento satura prima sugli acuti (piu' enfasi), ha piu' fruscio e meno acuti
    hiss += -3.0 * std::log2(s);
    hSat += 0.75 * std::log2(s);
    // bias: sotto (bias < 0) piu' distorsione e acuti, sopra piu' pulito e scuro
    k *= 1 - 0.35 * bias;
    hSat += 2.0 * bias;
    hf *= std::pow(2.0, -0.35 * bias);
    e.hard = m.hard; e.jaAlpha = m.jaAlpha; e.jaK = std::max(0.01, k); e.jaC = clampd(m.jaC + 0.08 * bias, 0.02, 0.9);
    e.hScale = 1.0 / dbToLin(hSat);  // a hSat dBFS di picco Q = 1: il ginocchio
    e.h2Hz = m.h2Hz;
    {   // a2 tale che a 1 kHz e 0 VU la seconda armonica sia h2 dBc (il passa-alto toglie guadagno al quadrato)
        const double r = m.h2Hz > 0 ? 1000.0 / m.h2Hz : 1e9, g = r / std::sqrt(1 + r * r);
        e.a2 = 2.0 * dbToLin(m.h2) / (dbToLin(-18.0) * g * g) * (1 - 0.3 * bias);
    }
    e.emphTau = m.emphUs * 1e-6 / s;
    e.bumpHz = m.bumpHz * s; e.bumpDb = m.bumpDb; e.bumpQ = m.bumpQ; e.dipDb = m.dipDb;
    e.lfHz = m.lfCutHz * s; e.lfQ = m.lfCutQ;
    e.hfHz = hf * std::pow(s, 0.8); e.hfQ = m.hfQ; e.hfShelfDb = m.hfShelfDb * (s < 1 ? 1.6 : s > 1 ? 0.6 : 1.0);
    e.hissRms = dbToLin(hiss); e.hissTilt = m.hissTilt;
    e.wowPk = m.wowPct / 100 * (s < 1 ? 1.5 : s > 1 ? 0.7 : 1.0); e.wowHz = m.wowHz * s;
    e.flutPk = m.flutterPct / 100 * (s < 1 ? 1.4 : s > 1 ? 0.8 : 1.0); e.flutHz = m.flutterHz * s;
    e.tapeComp = m.tapeComp; e.inSat = m.inSat;
    return e;
}

// guadagno di piccolo segnale dell'isteresi (per normalizzare a 0 dB): seno a -30 dBFS, frequenza fs/48
double hysteresisGain(const Hysteresis& proto, double hScale, double fsOs, bool rk4) {
    Hysteresis h = proto;
    h.reset();
    const double amp = dbToLin(-30.0) * hScale, dt = 1 / fsOs;
    const int per = 48, cycles = 6;
    double si = 0, so = 0;
    for (int i = 0; i < per * cycles; ++i) {
        const double x = amp * std::sin(2 * kPi * i / per), y = h.step(x, dt, rk4);
        if (i >= per * (cycles - 2)) { si += x * x; so += y * y; }
    }
    return si > 0 && so > 0 ? std::sqrt(so / si) : 1.0;
}
}  // namespace

// ---------------------------------------------------------------- preparazione
void Engine::prepare(double sampleRate, const Layout& layout, int maxBlock) {
    fs_ = sampleRate > 0 ? sampleRate : 48000;
    lay_ = layout;
    maxBlock_ = std::max(16, maxBlock);
    osStages_ = fs_ <= 50500 ? 2 : fs_ <= 101000 ? 1 : 0;
    os_ = 1 << osStages_;
    osLat_ = osStages_ == 2 ? 48 : osStages_ == 1 ? 32 : 0;
    d0_ = int(std::ceil(0.002 * fs_));  // ritardo centrale del trasporto (2 ms)
    L_ = osLat_ + d0_;
    ch_.clear();
    for (int c = 0; c < lay_.channels; ++c) {
        auto x = std::make_unique<Chan>();
        x->wowBuf.assign(size_t(4 * d0_ + 8), 0.f);
        x->srcBuf.assign(size_t(L_ + 1), 0.f);
        x->os.assign(size_t(maxBlock_) * size_t(os_), 0.0);
        x->hiss.s = seed_ * 2654435761u + unsigned(c) * 40503u + 1u;
        ch_.push_back(std::move(x));
    }
    dryLen_ = L_ + 1;
    dry_.assign(size_t(dryLen_) * size_t(lay_.channels), 0.f);
    for (Smoothed* s : {&active_, &out_, &in_, &drive_, &mix_, &noise_, &wow_}) s->setTime(20, fs_);
    configured_ = false;
    configure();
    reset();
}

void Engine::setParams(const Params& p) {
    p_ = p;
    for (int i = 0; i < kNumParams; ++i) {
        const ParamInfo& pi = paramInfo(i);
        p_[i] = clampd(p_[i], pi.min, pi.max);
        if (pi.steps > 0) p_[i] = std::round(p_[i]);
    }
    if (!ch_.empty()) configure();
}

void Engine::configure() {
    const Eff e = effective(p_);
    const double fo = fs_ * os_;
    const bool rk4 = p_[pEcono] < 0.5;
    for (auto& cp : ch_) {
        Chan& c = *cp;
        // console EQ
        const int model = int(p_[pEqModel]);
        const double hpf = p_[pEqHpf];
        if (hpf > 10.5) {
            c.eqHp1.setHighpass(fs_, hpf, model == 1 ? 0.9 : 0.707);
            c.eqHp2.setIdentity();
            if (model == 1) c.eqHp2.setHighpass(fs_, hpf, 0.54);  // B: 18 dB/ottava circa (due stadi)
        } else {
            c.eqHp1.setIdentity(); c.eqHp2.setIdentity();
        }
        const double lg = p_[pEqLowGain], mg = p_[pEqMidGain], hg = p_[pEqHighGain];
        double lq = 0.7, hq = 0.7, mq = p_[pEqMidQ];
        if (model == 0) { lq = 0.6; hq = 0.6; mq = p_[pEqMidQ] * (0.55 + 0.07 * std::fabs(mg)); }  // A: Q proporzionale
        if (model == 1) { lq = 1.0; hq = 1.0; }                                               // B: mensole con ginocchio
        if (model == 2) { lq = 0.5; hq = 0.5; mq = p_[pEqMidQ] * 0.7; }                     // C: morbido
        c.eqLow.setLowShelf(fs_, p_[pEqLowFreq], lq, lg);
        c.eqMid.setPeaking(fs_, std::min(p_[pEqMidFreq], 0.45 * fs_), std::max(0.1, mq), mg);
        c.eqHigh.setHighShelf(fs_, std::min(p_[pEqHighFreq], 0.45 * fs_), hq, hg);
        // nastro
        c.hy.a = e.hard; c.hy.alpha = e.jaAlpha; c.hy.k = e.jaK; c.hy.c = e.jaC;
        const double tau = e.emphTau, G = dbToLin(18.0);
        c.pre.setAnalog(fo, tau, 1, tau / G, 1);
        c.de.setAnalog(fo, tau / G, 1, tau, 1);
        c.dc.setHighpass(fo, 4.0);
        if (e.h2Hz > 0) c.h2hp.setHighpass(fo, e.h2Hz); else c.h2hp.setAnalog(fo, 0, 1, 0, 1);
        c.dcIn.setHighpass(fs_, 5.0);
        c.bump.setPeaking(fs_, std::min(e.bumpHz, 0.4 * fs_), e.bumpQ, e.bumpDb);
        c.dip.setPeaking(fs_, std::min(e.bumpHz * 2.3, 0.4 * fs_), 1.3, e.dipDb);
        c.lfCut.setHighpass(fs_, std::max(5.0, e.lfHz), e.lfQ);
        if (e.hfHz < 0.45 * fs_) c.hfLp.setLowpass(fs_, e.hfHz, e.hfQ); else c.hfLp.setIdentity();
        c.hfShelf.setHighShelf(fs_, std::min(10000.0, 0.4 * fs_), 0.7, e.hfShelfDb);
    }
    // normalizzazione dell'isteresi (stessa per tutti i canali)
    if (!ch_.empty()) {
        Hysteresis proto = ch_[0]->hy;
        hyGain_ = hysteresisGain(proto, e.hScale, fs_ * os_, rk4);
    }
    *tune_ = e;
    configured_ = true;
}

void Engine::reset() {
    for (auto& cp : ch_) {
        Chan& c = *cp;
        for (Biquad* b : {&c.eqHp1, &c.eqHp2, &c.eqLow, &c.eqMid, &c.eqHigh, &c.bump, &c.dip, &c.lfCut, &c.hfLp, &c.hfShelf})
            b->reset();
        c.up1.reset(); c.up2.reset(); c.dn1.reset(); c.dn2.reset();
        c.pre.reset(); c.de.reset(); c.dc.reset(); c.dcIn.reset(); c.h2hp.reset();
        c.hy.reset();
        c.tcEnv = 0; c.tcGain = 1; c.compEnv = 0;
        std::fill(c.wowBuf.begin(), c.wowBuf.end(), 0.f);
        std::fill(c.srcBuf.begin(), c.srcBuf.end(), 0.f);
        c.wowW = c.srcW = 0;
        c.pinkB[0] = c.pinkB[1] = c.pinkB[2] = 0;
        c.vuIn = c.vuOut = c.tIn = c.tOut = 0;
    }
    std::fill(dry_.begin(), dry_.end(), 0.f);
    n_ = 0;
    Transport& t = *tr_;
    t.phW = 0; t.phF = 0.37; t.phF2 = 1.1; t.phS = 0.5; t.phS2 = 0.6; t.compGr = 0;
    t.rnd.s = seed_ ^ 0x9E3779B9u;
    // tempi (dipendono solo da fs e dai parametri)
    tcA_ = timeCoef(3, fs_); tcR_ = timeCoef(150, fs_); vuK_ = timeCoef(300, fs_);
    compDet_ = timeCoef(8, fs_); wowSlowK_ = timeCoef(2500, fs_);
    // normalizzazione del fruscio rosa (filtro di Kellet): RMS misurato su 1 s
    {
        Noise nz; nz.s = 0xC0FFEEu;
        double b0 = 0, b1 = 0, b2 = 0, s2 = 0;
        const int N = 48000;
        for (int i = 0; i < N; ++i) {
            const double w = nz.gauss();
            b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
            const double pk = b0 + b1 + b2 + w * 0.1848;
            if (i > N / 4) s2 += pk * pk;
        }
        pinkNorm_ = 1.0 / std::sqrt(s2 / (N - N / 4 - 1));
    }
    in_.set(dbToLin(p_[pInput])); in_.snap();
    out_.set(dbToLin(p_[pOutput])); out_.snap();
    drive_.set(dbToLin(p_[pDrive])); drive_.snap();
    mix_.set(p_[pMix] / 100); mix_.snap();
    noise_.set(p_[pNoise] / 100); noise_.snap();
    wow_.set(p_[pWow] / 100); wow_.snap();
    active_.set(!bypass_ && p_[pActive] > 0.5 ? 1.0 : 0.0); active_.snap();
    m_ = Meters{};
}

// Un campione dal nastro (frequenza base): elettronica -> sovracampionamento -> enfasi, isteresi, de-enfasi -> indietro.
double Engine::tapeSample(Chan& c, double t, bool rk4, bool dyn, double drive, double& tIn, double& tSat) {
    const Tune& e = *tune_;
    // compressione dinamica del nastro (livello in VU: 0 VU = picco di un seno a -18 dBFS)
    if (dyn && e.tapeComp > 0) {
        const double p2 = t * t;
        c.tcEnv = p2 + (p2 > c.tcEnv ? tcA_ : tcR_) * (c.tcEnv - p2);
        const double vu = powToDb(2 * c.tcEnv + 1e-30) + 18.0;
        const double over = vu - 10.0;  // sopra +10 VU (-8 dBFS di picco)
        const double soft = over > 6 ? over : over < -6 ? 0.0 : (over + 6) * (over + 6) / 24.0;
        c.tcGain = dbToLin(-std::min(6.0, e.tapeComp * 0.45 * soft));
        t *= c.tcGain;
    } else {
        c.tcGain = 1;
    }
    tIn = t;
    const double dt = 1.0 / (fs_ * os_);
    const double hs = e.hScale, a2 = e.a2, norm = 1.0 / (hyGain_ * hs);
    auto core = [&](double v) {
        v = c.pre.process(v);                  // enfasi di registrazione
        const double va = c.h2hp.process(v);
        v = c.dc.process(v + a2 * va * va);    // asimmetria: la seconda armonica nasce sugli acuti
        const double M = c.hy.step(v * hs, dt, rk4);
        return c.de.process(M * norm);
    };
    double y;
    if (osStages_ == 2) {
        double e1, o1, r[2];
        c.up1.process(t, e1, o1);
        const double u[2] = {e1, o1};
        for (int k = 0; k < 2; ++k) {
            double e2, o2;
            c.up2.process(u[k], e2, o2);
            c.dn2.push(core(e2));
            r[k] = c.dn2.out();
            c.dn2.push(core(o2));
        }
        c.dn1.push(r[0]);
        y = c.dn1.out();
        c.dn1.push(r[1]);
    } else if (osStages_ == 1) {
        double e1, o1;
        c.up1.process(t, e1, o1);
        c.dn1.push(core(e1));
        y = c.dn1.out();
        c.dn1.push(core(o1));
    } else {
        y = core(t);
    }
    tSat = y;
    (void)drive;
    return y;
}

// EQ e compressore della console (sul posto, tutti i canali di un campione): post = dopo il nastro
void Engine::console(double* x, int nch, bool post) {
    if (p_[pEqOn] > 0.5 && (p_[pEqPos] > 0.5) == post) {
        for (int k = 0; k < nch; ++k) {
            Chan& c = *ch_[size_t(k)];
            double v = c.eqHp2.process(c.eqHp1.process(x[k]));
            v = c.eqHigh.process(c.eqMid.process(c.eqLow.process(v)));
            if (int(p_[pEqModel]) == 0) v = v - 0.012 * v * v * v / (1 + 0.012 * v * v);  // A: trasformatore, appena
            x[k] = v;
        }
    }
    if (p_[pCompOn] > 0.5 && (p_[pCompPos] > 0.5) == post) {
        const bool lim = p_[pCompMode] > 0.5;
        double det = 0;
        for (int k = 0; k < nch; ++k) {
            if (lay_.lfe == k) continue;
            Chan& c = *ch_[size_t(k)];
            const double p2 = x[k] * x[k];
            if (lim) c.compEnv = p2;
            else c.compEnv = p2 + compDet_ * (c.compEnv - p2);  // media quadratica di 8 ms
            det = std::max(det, lim ? p2 : 2 * c.compEnv);
        }
        const double lvl = powToDb(det + 1e-30);
        const double thr = p_[pCompThresh], R = lim ? 20.0 : p_[pCompRatio], K = lim ? 1.0 : 6.0, over = lvl - thr;
        double tgt = 0;
        if (over >= K / 2) tgt = (1 / R - 1) * over;
        else if (over > -K / 2) tgt = (1 / R - 1) * (over + K / 2) * (over + K / 2) / (2 * K);
        Transport& t = *tr_;
        t.compGr = tgt + (tgt < t.compGr ? compA_ : compR_) * (t.compGr - tgt);
        const double g = dbToLin(t.compGr + p_[pCompMakeup]), wet = p_[pCompMix] / 100;
        for (int k = 0; k < nch; ++k) x[k] = x[k] * (1 - wet) + x[k] * g * wet;
        m_.compGrDb = std::max(m_.compGrDb, -t.compGr);
    }
}

void Engine::process(float* const* ch, int n) {
    const int nch = lay_.channels;
    if (n <= 0 || nch <= 0 || int(ch_.size()) != nch) return;
    const Tune& e = *tune_;
    in_.set(dbToLin(p_[pInput]));
    out_.set(dbToLin(p_[pOutput]));
    drive_.set(dbToLin(p_[pDrive]));
    mix_.set(p_[pMix] / 100);
    noise_.set(p_[pNoise] / 100);
    wow_.set(p_[pWow] / 100);
    active_.set(!bypass_ && p_[pActive] > 0.5 ? 1.0 : 0.0);
    const bool rk4 = p_[pEcono] < 0.5, dyn = rk4, autoGain = p_[pAutoGain] > 0.5;
    Transport& tr = *tr_;
    const double wW = 2 * kPi * e.wowHz / fs_, wF = 2 * kPi * e.flutHz / fs_, wS = 2 * kPi * 0.13 / fs_;
    compA_ = timeCoef(p_[pCompMode] > 0.5 ? std::min(p_[pCompAttack], 0.3) : p_[pCompAttack], fs_);
    compR_ = timeCoef(p_[pCompRelease], fs_);
    const double ampW = e.wowPk * fs_ / (2 * kPi * std::max(0.05, e.wowHz));
    const double ampF = e.flutPk * fs_ / (2 * kPi * std::max(0.5, e.flutHz));
    const int wl = int(ch_[0]->wowBuf.size()), sl = int(ch_[0]->srcBuf.size());
    double x[64], src[64];
    m_.compGrDb = 0;
    double ipk = 0, opk = 0, tgr = 0;
    bool over = false;
    for (int i = 0; i < n; ++i) {
        const double gin = in_.next(), gout = out_.next(), drv = drive_.next(), mx = mix_.next(), nz = noise_.next(),
                     ww = wow_.next(), act = active_.next();
        // trasporto (uguale per tutti i canali): ritardo modulato attorno a d0
        tr.phW += wW; if (tr.phW > 2 * kPi) tr.phW -= 2 * kPi;
        tr.phF += wF; if (tr.phF > 2 * kPi) tr.phF -= 2 * kPi;
        tr.phF2 += wF * 1.83; if (tr.phF2 > 2 * kPi) tr.phF2 -= 2 * kPi;
        tr.phS += wS; if (tr.phS > 2 * kPi) tr.phS -= 2 * kPi;
        tr.phS2 += 2.71 * wS; if (tr.phS2 > 2 * kPi) tr.phS2 -= 2 * kPi;  // fase sua: niente salti al giro
        const double aw = 1.0 + 0.3 * std::sin(tr.phS) + 0.15 * std::sin(tr.phS2);  // il wow non e' regolare
        double mod = ww * (ampW * aw * std::cos(tr.phW) + ampF * (0.8 * std::cos(tr.phF) + 0.35 / 1.83 * std::cos(tr.phF2)));
        const double delay = clampd(double(d0_) + mod, 2.0, double(wl - 4));
        const int di = int(delay);
        const double frac = delay - di;
        const int nc = std::min(nch, 64);
        for (int k = 0; k < nc; ++k) {
            const double v = double(ch[k][i]);
            ipk = std::max(ipk, std::fabs(v));
            x[k] = v * gin;
        }
        console(x, nc, false);
        for (int k = 0; k < nc; ++k) {
            Chan& c = *ch_[size_t(k)];
            // elettronica (anche nel percorso SOURCE)
            double s = x[k];
            const double g = 0.12 + 1.1 * e.inSat;
            s = std::tanh(g * s) / g;
            s = c.dcIn.process(s);
            c.srcBuf[size_t(c.srcW)] = float(s);
            int rs = c.srcW - (sl - 1);
            if (rs < 0) rs += sl;
            src[k] = c.srcBuf[size_t(rs)];  // ritardato di L_ (sl = L_ + 1)
            c.srcW = c.srcW + 1 == sl ? 0 : c.srcW + 1;
            // nastro
            const double t = s * drv;
            c.vuIn = t * t + vuK_ * (c.vuIn - t * t);
            double tIn, tSat;
            double y = tapeSample(c, t, rk4, dyn, drv, tIn, tSat);
            c.tIn = tIn * tIn + vuK_ * (c.tIn - tIn * tIn);
            c.tOut = tSat * tSat + vuK_ * (c.tOut - tSat * tSat);
            // fruscio del nastro (sul nastro: scende con l'Auto Gain quando il Drive sale)
            if (nz > 0 && k != lay_.lfe) {
                const double w = c.hiss.gauss();
                c.pinkB[0] = 0.99765 * c.pinkB[0] + w * 0.0990460;
                c.pinkB[1] = 0.96300 * c.pinkB[1] + w * 0.2965164;
                c.pinkB[2] = 0.57000 * c.pinkB[2] + w * 1.0526913;
                const double pk = (c.pinkB[0] + c.pinkB[1] + c.pinkB[2] + w * 0.1848) * pinkNorm_;
                y += nz * e.hissRms * ((1 - e.hissTilt) * w + e.hissTilt * pk);
            }
            if (autoGain) y /= drv;
            // riproduzione
            y = c.lfCut.process(c.bump.process(c.dip.process(c.hfLp.process(c.hfShelf.process(y)))));
            // trasporto
            c.wowBuf[size_t(c.wowW)] = float(y);
            auto at = [&](int d) { int r = c.wowW - d; if (r < 0) r += wl; return double(c.wowBuf[size_t(r)]); };
            const double yw = hermite(at(di - 1), at(di), at(di + 1), at(di + 2), frac);
            c.wowW = c.wowW + 1 == wl ? 0 : c.wowW + 1;
            x[k] = mx * yw + (1 - mx) * src[k];
        }
        console(x, nc, true);
        for (int k = 0; k < nc; ++k) {
            Chan& c = *ch_[size_t(k)];
            // bypass allineato alla latenza
            float* d = dry_.data() + size_t(k) * size_t(dryLen_);
            const int w = int(n_ % dryLen_);
            const double dv = d[(w + 1) % dryLen_];
            d[w] = ch[k][i];
            double o = x[k] * gout;
            if (!std::isfinite(o)) o = 0;
            o = act * o + (1 - act) * dv;
            c.vuOut = o * o + vuK_ * (c.vuOut - o * o);
            opk = std::max(opk, std::fabs(o));
            if (std::fabs(o) > 1.0) over = true;
            ch[k][i] = float(o);
        }
        ++n_;
    }
    // misure
    m_.inPeakDb = linToDb(ipk);
    m_.outPeakDb = linToDb(opk);
    m_.overload = over;
    for (int s = 0; s < 2; ++s) {
        const int k = std::min(s, nch - 1);
        const Chan& c = *ch_[size_t(k)];
        m_.tapeVu[s] = powToDb(2 * c.vuIn + 1e-30) + 18.0;
        m_.outVu[s] = powToDb(c.vuOut + 1e-30);
        if (c.tIn > 1e-12 && c.tOut > 1e-14) tgr = std::max(tgr, powToDb(c.tIn / c.tOut));
    }
    m_.tapeGrDb = std::max(0.0, tgr);
}

void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay, int block, unsigned seed) {
    Engine e;
    e.setSeed(seed);
    e.setParams(p);
    e.prepare(sampleRate, lay, block);
    const size_t frames = ch.empty() ? 0 : ch[0].size();
    const size_t L = size_t(e.latency());
    for (auto& c : ch) c.resize(frames + L, 0.f);
    std::vector<float*> ptr(ch.size());
    for (size_t pos = 0; pos < frames + L; pos += size_t(block)) {
        const int n = int(std::min(frames + L - pos, size_t(block)));
        for (size_t c = 0; c < ch.size(); ++c) ptr[c] = ch[c].data() + pos;
        e.process(ptr.data(), n);
    }
    for (auto& c : ch) c.erase(c.begin(), c.begin() + long(L));
}

}  // namespace nastro
