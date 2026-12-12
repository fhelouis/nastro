// FCP NASTRO - registratore a nastro con EQ da console e compressore.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
//
// Catena (per canale): Input -> [console: EQ e compressore, prima o dopo il nastro] -> nastro -> Output.
// Il nastro:
//   1. elettronica di registrazione: Drive (livello sul nastro, 0 dB = 0 VU a -18 dBFS), asimmetria (seconda armonica),
//      compressione dinamica del nastro (spenta in Econo);
//   2. sovracampionamento 4x (2x a 88/96 kHz), pre-enfasi di registrazione, magnetizzazione del nastro (curva
//      anisteretica di Langevin, come la rende il bias, con un ciclo d'isteresi che si apre verso la saturazione),
//      de-enfasi: gli acuti saturano prima, come sul nastro vero;
//   3. riproduzione: head bump e taglio dei bassi, perdite degli acuti (gap e distanza), legati alla velocita';
//   4. trasporto: wow e flutter (ritardo modulato, uguale sui canali), fruscio del nastro (diverso per canale);
//   5. Mix da SOURCE (solo elettronica, allineata in tempo) a TAPE.
// Ogni macchina e' tarata sulle misure di registratori a nastro (vedi README e tools/refmeasure).
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "nastro/Dsp.h"

namespace nastro {

// Parametri: l'ordine e gli id sono fissi (id dei parametri AU/VST3). Nuovi parametri solo in fondo.
enum ParamId {
    pActive, pMachine, pSpeed, pTapeType, pDrive, pBias, pMix, pNoise, pWow, pEcono, pAutoGain, pInput, pOutput,
    pEqOn, pEqModel, pEqPos, pEqHpf, pEqLowGain, pEqLowFreq, pEqMidGain, pEqMidFreq, pEqMidQ, pEqHighGain, pEqHighFreq,
    pCompOn, pCompPos, pCompMode, pCompThresh, pCompRatio, pCompAttack, pCompRelease, pCompMakeup, pCompMix,
    kNumParams
};

struct ParamInfo {
    const char* id;     // id stabile ("drive")
    const char* name;   // nome mostrato ("Drive")
    double min, max, def;
    const char* unit;   // "dB", "Hz", "%", ""...
    int steps;          // 0 continuo, altrimenti numero di valori (interruttori: 2, scelte: N)
    bool log;           // manopola logaritmica (frequenze, tempi)
};
const ParamInfo& paramInfo(int i);
int paramIndex(const std::string& id);  // -1 se non c'e'
const char* switchLabel(int i, int v);  // nome del valore v di un parametro a scelte ("Off"/"On", nomi delle macchine...)

struct Params {
    double v[kNumParams];
    Params();
    double& operator[](int i) { return v[i]; }
    double operator[](int i) const { return v[i]; }
    bool set(const std::string& id, double value);  // false se l'id non c'e'; valore limitato all'intervallo
};

// Formati dei canali (ordine dell'host e dei file WAV)
enum class Format { Mono, Stereo, Quad, S51, S71, S714, Discrete };
struct Layout {
    Format format = Format::Stereo;
    int channels = 2;
    std::vector<std::pair<int, int>> pairs;
    std::vector<int> monos;
    int lfe = -1;                // l'LFE passa dal nastro come gli altri (niente fruscio)
    std::vector<double> weight;
    const char* key = "stereo";
};
enum ChannelOrder { kOrderSmpte, kOrderFilm, kOrderDts, kOrderAac, kNumOrders };
const char* orderKey(int order);
const char* orderName(int order);
int orderFromKey(const std::string& key);
const int* orderPerm(int order, int channels);
Layout layoutFor(int channels);
Layout layoutFromKey(const std::string& key, int channels);

// Macchine: valori tarati (vedi engine/src/Machines.cpp)
struct Machine {
    const char* name;      // nome mostrato
    const char* key;       // id stabile per i preset
    double ips;            // velocita' di riferimento della taratura (pollici al secondo)
    // magnetizzazione (Ms = 1): durezza della curva, accoppiamento, larghezza del ciclo d'isteresi, quota del ciclo
    double hard, jaAlpha, jaK, jaC;
    double hSat;           // ampiezza (dBFS di picco) che porta l'isteresi a saturare: piu' basso = satura prima
    double h2;             // asimmetria (seconda armonica) a 0 VU e 1 kHz, dBc
    double h2Hz;           // la seconda armonica nasce sopra questa frequenza (passa-alto al quadrato; 0 = ovunque)
    double emphUs;         // costante di tempo dell'enfasi di registrazione (us) alla velocita' di riferimento
    // riproduzione alla velocita' di riferimento
    double bumpHz, bumpDb, bumpQ, dipDb, lfCutHz, lfCutQ;
    double hfHz, hfQ, hfShelfDb;  // perdita degli acuti (passa-basso 2 ordine) e mensola a 10 kHz
    // trasporto e rumore
    double hissDb;         // fruscio RMS a banda larga (dBFS) alla velocita' di riferimento
    double hissTilt;       // pendenza del fruscio (0 bianco, 1 rosa)
    double wowPct, wowHz, flutterPct, flutterHz;  // deviazioni di picco (%)
    double tapeComp;       // compressione dinamica del nastro (0..1)
    double inSat;          // saturazione dell'elettronica d'ingresso (0..1, anche nel percorso SOURCE)
};
int machineCount();
const Machine& machine(int i);
bool setMachineField(int i, const std::string& field, double v);  // solo per la taratura
// Velocita' e tipi di nastro
constexpr int kNumSpeeds = 3;      // 7.5, 15, 30 ips
constexpr int kNumTapeTypes = 3;   // Vintage, Classic, High Output
constexpr int kNumEqModels = 3;    // A, B, C

struct Meters {
    double inPeakDb = -240, outPeakDb = -240;
    double tapeVu[2] = {-240, -240};  // livello sul nastro (VU, dB rispetto a 0 VU) dei due canali frontali
    double outVu[2] = {-240, -240};   // uscita (VU, dBFS)
    double compGrDb = 0;              // riduzione del compressore (dB >= 0)
    double tapeGrDb = 0;              // compressione del nastro (dB >= 0, dinamica + saturazione)
    bool overload = false;
};

class Engine {
public:
    Engine();
    ~Engine();
    void prepare(double sampleRate, const Layout& layout, int maxBlock);  // alloca: fuori dal thread audio
    void setParams(const Params& p);                                     // senza allocazioni
    void reset();
    void process(float* const* ch, int n);  // sul posto, ch[0..channels-1]
    int latency() const { return L_; }
    void setBypass(bool on) {  // prima del primo campione niente dissolvenza
        bypass_ = on;
        active_.set(!on && p_[pActive] > 0.5 ? 1.0 : 0.0);
        if (n_ == 0) active_.snap();
    }
    const Layout& layout() const { return lay_; }
    const Params& params() const { return p_; }
    Meters meters() const { return m_; }
    void setSeed(unsigned s) { seed_ = s; }  // rumore riproducibile (prove)

    struct Chan;
    struct Transport;
    struct Tune;

private:
    void configure();  // ricalcola i coefficienti dai parametri (senza allocazioni)
    double tapeSample(Chan& c, double x, bool rk4, bool dyn, double drive, double& tIn, double& tSat);
    void console(double* x, int nch, bool post);  // EQ e compressore della posizione indicata, sul posto

    Layout lay_;
    Params p_;
    double fs_ = 48000;
    int os_ = 4, osStages_ = 2, osLat_ = 48, L_ = 0, d0_ = 96, maxBlock_ = 512;
    std::vector<std::unique_ptr<Chan>> ch_;
    std::unique_ptr<Transport> tr_;
    std::unique_ptr<Tune> tune_;
    double hyGain_ = 1, pinkNorm_ = 1;
    double tcA_ = 0, tcR_ = 0, vuK_ = 0, compA_ = 0, compR_ = 0, compDet_ = 0, wowSlowK_ = 0;
    std::vector<float> dry_;  // anello dell'ingresso per il bypass (allineato alla latenza)
    int dryLen_ = 0;
    long long n_ = 0;
    Smoothed active_, out_, in_, drive_, mix_, noise_, wow_;
    bool bypass_ = false, configured_ = false;
    unsigned seed_ = 0x4E415354;
    Meters m_;
};

// Render offline (latenza compensata: l'uscita e' allineata all'ingresso)
void render(std::vector<std::vector<float>>& ch, double sampleRate, const Params& p, const Layout& lay, int block = 512,
            unsigned seed = 0x4E415354);

}  // namespace nastro
