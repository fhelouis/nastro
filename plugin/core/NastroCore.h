// FCP NASTRO - nucleo del plugin, comune ad AU e VST3.
// Audio: il motore nastro::Engine su 1-16 canali (stessi ingressi e uscite), con conversione dell'ordine dei canali
// ("protocollo multicanale") scelto nell'interfaccia per l'ingresso e per l'uscita.
// Interfaccia: comandi JSON in ingresso (set, begin, end, ui, order), eventi JSON in uscita
// (params, ui, layout, meters con i VU, audio per NASTRO SCOPE). Senza un'email valida l'audio passa senza elaborazione
// (sempre con la stessa latenza, cosi' la compensazione della DAW non cambia).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#pragma once
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "nastro/Nastro.h"

namespace nastro {

constexpr const char* kNastroVersion = "1.0.0";

class NastroCore {
public:
    static constexpr int kMaxCh = 16;

    explicit NastroCore(const std::string& format);  // "AU" o "VST3"
    ~NastroCore();

    // ---- lato host (thread audio: prepare/reset non durante process)
    void prepare(double fs, int maxBlock, int channels);
    void reset();
    // in e out possono coincidere (sul posto). Mai allocazioni ne' blocchi.
    void process(const float* const* in, float* const* out, int nch, int n);
    int channels() const { return nch_; }
    double sampleRate() const { return fs_; }
    void setHostBypass(bool on) { hostBypass_.store(on); }
    bool hostBypass() const { return hostBypass_.load(); }
    static bool channelsSupported(int n) { return n >= 1 && n <= kMaxCh; }
    int latency() const { return engine_.latency(); }  // campioni (circa 3 ms)

    // Parametri in unita' reali (ordine di nastro::ParamId)
    static int paramCount() { return kNumParams; }
    // Ordine in cui la DAW elenca i parametri (gli id restano quelli del motore): Ableton Live e Push li mostrano
    // in banchi da 8 in quest'ordine. Banco 1 il nastro, 2 generali, 3 EQ, 4 compressore.
    static int hostOrder(int k) {
        static const int o[kNumParams] = {
            pMachine, pSpeed, pTapeType, pDrive, pBias, pMix, pWow, pNoise,
            pInput, pOutput, pAutoGain, pEcono, pActive, pEqOn, pCompOn, pEqModel,
            pEqHpf, pEqLowGain, pEqLowFreq, pEqMidGain, pEqMidFreq, pEqMidQ, pEqHighGain, pEqHighFreq,
            pCompThresh, pCompRatio, pCompAttack, pCompRelease, pCompMakeup, pCompMix, pCompMode, pCompPos,
            pEqPos};
        return k >= 0 && k < kNumParams ? o[k] : k;
    }
    double param(int i) const { return i >= 0 && i < kNumParams ? vals_[i].load(std::memory_order_relaxed) : 0.0; }
    void setParamFromHost(int i, double v);  // sicuro dal thread audio

    // Stato nel progetto della DAW: parametri, ordine dei canali e stato dell'interfaccia (JSON)
    std::string saveState() const;
    bool loadState(const std::string& json);

    // Cambi dall'interfaccia che l'host deve registrare (automazione): valore e gesto (inizio/fine trascinamento)
    std::function<void(int index, double value)> onParamFromUi;
    std::function<void(int index, bool begin)> onGesture;

    // ---- lato interfaccia
    void attachUi(std::function<void(const std::string&)> emit);
    void detachUi();
    void handle(const std::string& json);
    std::string versionTag() const;  // es. "1.0.0 (AU)"
    int inOrder() const { return inOrder_.load(); }
    int outOrder() const { return outOrder_.load(); }

    struct UiLink {
        std::mutex m;
        NastroCore* core = nullptr;
    };
    std::shared_ptr<UiLink> uiLink() const { return link_; }

private:
    void emit(const std::string& json);
    void emitParams();
    void emitLayout();
    void emitUi();
    void timerLoop();
    void setFromUi(int i, double v);

    std::string format_;
    double fs_ = 48000;
    int maxBlock_ = 0, nch_ = 2;
    Engine engine_;
    Layout layout_;

    std::atomic<double> vals_[kNumParams];
    std::atomic<unsigned> gen_{1};
    unsigned appliedGen_ = 0;
    std::atomic<unsigned> hostGen_{0};
    std::atomic<int> inOrder_{kOrderSmpte}, outOrder_{kOrderSmpte};
    std::atomic<bool> hostBypass_{false};
    std::vector<float> work_;   // canali x maxBlock (ordine interno SMPTE)
    std::vector<float*> ptr_;

    // misure (scritte dal thread audio, lette dall'orologio)
    std::atomic<double> inPk_{0}, outPk_{0}, outMs_{0}, compGr_{0}, tapeGr_{0};
    std::atomic<double> tapeVu_[2], outVu_[2];
    std::atomic<bool> over_{false}, locked_{false};
    double outMsAcc_ = 0;

    // audio per lo SCOPE: coppia frontale in ingresso e in uscita
    static constexpr int kRing = 1 << 16;
    std::vector<float> rIL_, rIR_, rOL_, rOR_;
    std::atomic<unsigned long long> ringW_{0};
    unsigned long long ringR_ = 0;

    // interfaccia
    mutable std::mutex mx_;
    std::string uiJson_;  // ultimo stato dell'interfaccia (oggetto JSON)
    std::mutex emitMx_;
    std::function<void(const std::string&)> emit_;
    std::atomic<bool> uiOpen_{false};
    unsigned hostGenSent_ = 0;
    std::atomic<bool> running_{true};
    std::thread timer_;
    std::shared_ptr<UiLink> link_;
};

}  // namespace nastro
