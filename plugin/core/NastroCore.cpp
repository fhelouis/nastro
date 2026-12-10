// FCP NASTRO - nucleo del plugin (vedi NastroCore.h).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#include "NastroCore.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

#include "Account.h"
#include "nastro/Json.h"

namespace nastro {

namespace {
std::string b64(const float* a, const float* b, size_t first, size_t n, size_t mask) {
    // n campioni float32 (little endian) dal ring a, poi codificati in base64
    static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    (void)b;
    std::string raw(n * 4, '\0');
    for (size_t i = 0; i < n; ++i) std::memcpy(&raw[i * 4], &a[(first + i) & mask], 4);
    std::string o;
    o.reserve((raw.size() + 2) / 3 * 4);
    size_t i = 0;
    for (; i + 2 < raw.size(); i += 3) {
        const unsigned v = (unsigned char)raw[i] << 16 | (unsigned char)raw[i + 1] << 8 | (unsigned char)raw[i + 2];
        o += T[v >> 18]; o += T[(v >> 12) & 63]; o += T[(v >> 6) & 63]; o += T[v & 63];
    }
    if (i < raw.size()) {
        const unsigned v = (unsigned char)raw[i] << 16 | (i + 1 < raw.size() ? (unsigned char)raw[i + 1] << 8 : 0);
        o += T[v >> 18]; o += T[(v >> 12) & 63];
        o += i + 1 < raw.size() ? T[(v >> 6) & 63] : '=';
        o += '=';
    }
    return o;
}
double toDb(double lin) { return lin > 1e-12 ? 20.0 * std::log10(lin) : -240.0; }
void atomicMax(std::atomic<double>& a, double v) {
    double cur = a.load(std::memory_order_relaxed);
    while (v > cur && !a.compare_exchange_weak(cur, v, std::memory_order_relaxed)) {}
}
}  // namespace

NastroCore::NastroCore(const std::string& format) : format_(format), link_(std::make_shared<UiLink>()) {
    Params def;
    for (int i = 0; i < kNumParams; ++i) vals_[i].store(def[i]);
    for (auto& v : tapeVu_) v.store(-240.0);
    for (auto& v : outVu_) v.store(-240.0);
    rIL_.assign(kRing, 0.f); rIR_.assign(kRing, 0.f); rOL_.assign(kRing, 0.f); rOR_.assign(kRing, 0.f);
    link_->core = this;
    account::startupOnce(versionTag());
    timer_ = std::thread([this] { timerLoop(); });
}

NastroCore::~NastroCore() {
    {
        std::lock_guard<std::mutex> g(link_->m);
        link_->core = nullptr;
    }
    running_.store(false);
    if (timer_.joinable()) timer_.join();
}

std::string NastroCore::versionTag() const { return std::string(kNastroVersion) + " (" + format_ + ")"; }

// ---------------------------------------------------------------- audio
void NastroCore::prepare(double fs, int maxBlock, int channels) {
    fs_ = fs > 0 ? fs : 48000;
    maxBlock_ = std::max(16, maxBlock);
    nch_ = std::clamp(channels, 1, kMaxCh);
    layout_ = layoutFor(nch_);
    Params p0;  // parametri prima di prepare: il motore parte gia' fermo sui valori giusti (nessuna rampa all'avvio)
    for (int i = 0; i < kNumParams; ++i) p0[i] = vals_[i].load();
    engine_.setParams(p0);
    engine_.prepare(fs_, layout_, maxBlock_);
    work_.assign(size_t(nch_) * size_t(maxBlock_), 0.f);
    ptr_.assign(size_t(nch_), nullptr);
    for (int c = 0; c < nch_; ++c) ptr_[size_t(c)] = work_.data() + size_t(c) * size_t(maxBlock_);
    appliedGen_ = gen_.load();
    outMsAcc_ = 0;
    if (uiOpen_.load()) emitLayout();
}

void NastroCore::reset() { engine_.reset(); outMsAcc_ = 0; }

void NastroCore::process(const float* const* in, float* const* out, int nch, int n) {
    if (n <= 0) return;
    if (nch != nch_ || work_.empty()) {  // l'host non ha chiamato prepare con questi canali: passa senza toccare
        for (int c = 0; c < nch; ++c) if (out[c] != in[c]) std::memmove(out[c], in[c], size_t(n) * sizeof(float));
        return;
    }
    for (int done = 0; done < n;) {  // blocchi piu' lunghi di maxBlock: a pezzi
        const int len = std::min(n - done, maxBlock_);
        const unsigned g = gen_.load(std::memory_order_acquire);
        if (g != appliedGen_) {
            Params p;
            for (int i = 0; i < kNumParams; ++i) p[i] = vals_[i].load(std::memory_order_relaxed);
            engine_.setParams(p);
            appliedGen_ = g;
        }
        const bool locked = !account::unlocked();
        locked_.store(locked, std::memory_order_relaxed);
        const int* pi = orderPerm(inOrder_.load(std::memory_order_relaxed), nch_);
        const int* po = orderPerm(outOrder_.load(std::memory_order_relaxed), nch_);
        // ingresso nell'ordine interno (SMPTE)
        double ipk = 0;
        for (int c = 0; c < nch_; ++c) {
            const float* s = in[pi ? pi[c] : c] + done;
            float* d = ptr_[size_t(c)];
            std::memcpy(d, s, size_t(len) * sizeof(float));
            for (int i = 0; i < len; ++i) ipk = std::max(ipk, double(std::fabs(d[i])));
        }
        // SCOPE: ingresso della coppia frontale
        const unsigned long long w0 = ringW_.load(std::memory_order_relaxed);
        const int r = nch_ > 1 ? 1 : 0;
        for (int i = 0; i < len; ++i) {
            const size_t k = size_t((w0 + unsigned(i)) & (kRing - 1));
            rIL_[k] = ptr_[0][i]; rIR_[k] = ptr_[size_t(r)][i];
        }
        const bool bypass = locked || hostBypass_.load(std::memory_order_relaxed);
        // anche in bypass l'audio passa dal motore (Active forzato a 0): stessa latenza, nessun salto nella DAW
        engine_.setBypass(bypass);
        engine_.process(ptr_.data(), len);
        for (int c = 0; c < nch_; ++c) std::memcpy(out[po ? po[c] : c] + done, ptr_[size_t(c)], size_t(len) * sizeof(float));
        // SCOPE e misure: uscita nell'ordine interno
        double ms = 0, opk = 0;
        for (int i = 0; i < len; ++i) {
            const size_t k = size_t((w0 + unsigned(i)) & (kRing - 1));
            const float L = ptr_[0][i], R = ptr_[size_t(r)][i];
            rOL_[k] = L; rOR_[k] = R;
            ms += 0.5 * (double(L) * L + double(R) * R);
            opk = std::max(opk, double(std::max(std::fabs(L), std::fabs(R))));
        }
        ringW_.store(w0 + unsigned(len), std::memory_order_release);
        {
            const Meters m = engine_.meters();
            opk = std::pow(10.0, m.outPeakDb / 20.0);
            if (!bypass) {
                atomicMax(compGr_, m.compGrDb);
                atomicMax(tapeGr_, m.tapeGrDb);
            }
            for (int k = 0; k < 2; ++k) { tapeVu_[k].store(m.tapeVu[k], std::memory_order_relaxed); outVu_[k].store(m.outVu[k], std::memory_order_relaxed); }
            if (m.overload) over_.store(true, std::memory_order_relaxed);
        }
        const double a = std::exp(-double(len) / (0.3 * fs_));  // media di 300 ms (VU)
        outMsAcc_ = ms / len + a * (outMsAcc_ - ms / len);
        outMs_.store(outMsAcc_, std::memory_order_relaxed);
        atomicMax(inPk_, ipk);
        atomicMax(outPk_, opk);
        done += len;
    }
}

// ---------------------------------------------------------------- parametri
void NastroCore::setParamFromHost(int i, double v) {
    if (i < 0 || i >= kNumParams || !std::isfinite(v)) return;
    const ParamInfo& pi = paramInfo(i);
    v = std::clamp(v, pi.min, pi.max);
    if (vals_[i].load(std::memory_order_relaxed) == v) return;
    vals_[i].store(v, std::memory_order_relaxed);
    gen_.fetch_add(1, std::memory_order_release);
    hostGen_.fetch_add(1, std::memory_order_relaxed);
}

void NastroCore::setFromUi(int i, double v) {
    if (i < 0 || i >= kNumParams || !std::isfinite(v)) return;
    const ParamInfo& pi = paramInfo(i);
    v = std::clamp(v, pi.min, pi.max);
    vals_[i].store(v, std::memory_order_relaxed);
    gen_.fetch_add(1, std::memory_order_release);
    if (onParamFromUi) onParamFromUi(i, v);
}

// ---------------------------------------------------------------- stato
std::string NastroCore::saveState() const {
    std::string s = std::string("{\"product\":\"nastro\",\"version\":\"") + kNastroVersion + "\",\"params\":{";
    for (int i = 0; i < kNumParams; ++i) {
        char b[64];
        std::snprintf(b, sizeof b, "%s\"%s\":%.10g", i ? "," : "", paramInfo(i).id, vals_[i].load());
        s += b;
    }
    s += std::string("},\"inOrder\":\"") + orderKey(inOrder_.load()) + "\",\"outOrder\":\"" + orderKey(outOrder_.load()) + "\",\"bypass\":" +
         (hostBypass_.load() ? "true" : "false");
    {
        std::lock_guard<std::mutex> g(mx_);
        if (!uiJson_.empty()) s += ",\"ui\":" + uiJson_;
    }
    return s + "}";
}

bool NastroCore::loadState(const std::string& json) {
    JsonValue v;
    std::string err;
    if (!JsonValue::parse(json, v, err) || v.type != JsonValue::Object) return false;
    const JsonValue* ps = v.get("params");
    Params def;
    for (int i = 0; i < kNumParams; ++i) {
        double x = def[i];
        if (ps && ps->type == JsonValue::Object) x = ps->number(paramInfo(i).id, def[i]);
        const ParamInfo& pi = paramInfo(i);
        vals_[i].store(std::clamp(x, pi.min, pi.max));
    }
    inOrder_.store(orderFromKey(v.string("inOrder", "smpte")));
    outOrder_.store(orderFromKey(v.string("outOrder", "smpte")));
    if (const JsonValue* b = v.get("bypass")) hostBypass_.store(b->type == JsonValue::Bool && b->b);
    {
        std::lock_guard<std::mutex> g(mx_);
        const JsonValue* ui = v.get("ui");
        uiJson_ = ui && ui->type == JsonValue::Object ? jsonDump(*ui) : std::string();
    }
    gen_.fetch_add(1, std::memory_order_release);
    hostGen_.fetch_add(1);
    if (uiOpen_.load()) { emitUi(); emitLayout(); }
    return true;
}

// ---------------------------------------------------------------- interfaccia
void NastroCore::emit(const std::string& json) {
    std::lock_guard<std::mutex> g(emitMx_);
    if (emit_) emit_(json);
}

void NastroCore::emitParams() {
    std::string s = "{\"type\":\"params\",\"values\":{";
    for (int i = 0; i < kNumParams; ++i) {
        char b[64];
        std::snprintf(b, sizeof b, "%s\"%s\":%.10g", i ? "," : "", paramInfo(i).id, vals_[i].load());
        s += b;
    }
    emit(s + "}}");
}

void NastroCore::emitLayout() {
    std::string s = std::string("{\"type\":\"layout\",\"key\":\"") + layout_.key + "\",\"channels\":" + std::to_string(nch_) +
                    ",\"inOrder\":\"" + orderKey(inOrder_.load()) + "\",\"outOrder\":\"" + orderKey(outOrder_.load()) + "\",\"orders\":[";
    for (int o = 0; o < kNumOrders; ++o) s += std::string(o ? "," : "") + "{\"key\":\"" + orderKey(o) + "\",\"name\":\"" + orderName(o) + "\"}";
    emit(s + "]}");
}

void NastroCore::emitUi() {
    std::string ui;
    {
        std::lock_guard<std::mutex> g(mx_);
        ui = uiJson_;
    }
    if (!ui.empty()) emit("{\"type\":\"ui\",\"data\":" + ui + "}");
}

void NastroCore::attachUi(std::function<void(const std::string&)> fn) {
    {
        std::lock_guard<std::mutex> g(emitMx_);
        emit_ = std::move(fn);
    }
    hostGenSent_ = hostGen_.load();
    ringR_ = ringW_.load();
    emitParams();
    emitUi();
    emitLayout();
    uiOpen_.store(true);
}

void NastroCore::detachUi() {
    uiOpen_.store(false);
    std::lock_guard<std::mutex> g(emitMx_);
    emit_ = nullptr;
}

void NastroCore::handle(const std::string& json) {
    JsonValue v;
    std::string err;
    if (!JsonValue::parse(json, v, err) || v.type != JsonValue::Object) return;
    const std::string type = v.string("type");
    if (type == "set") {
        setFromUi(paramIndex(v.string("id")), v.number("value", 0));
    } else if (type == "begin" || type == "end") {
        const int i = paramIndex(v.string("id"));
        if (i >= 0 && onGesture) onGesture(i, type == "begin");
    } else if (type == "ui") {
        const JsonValue* d = v.get("data");
        if (d && d->type == JsonValue::Object) {
            std::lock_guard<std::mutex> g(mx_);
            uiJson_ = jsonDump(*d);
        }
    } else if (type == "order") {
        if (v.get("in")) inOrder_.store(orderFromKey(v.string("in")));
        if (v.get("out")) outOrder_.store(orderFromKey(v.string("out")));
        emitLayout();
    }
}

void NastroCore::timerLoop() {
    using clock = std::chrono::steady_clock;
    auto next = clock::now();
    while (running_.load()) {
        next += std::chrono::milliseconds(33);
        std::this_thread::sleep_until(next);
        if (clock::now() > next + std::chrono::milliseconds(200)) next = clock::now();
        if (!uiOpen_.load()) { ringR_ = ringW_.load(); inPk_.store(0); outPk_.store(0); continue; }
        const unsigned hg = hostGen_.load();
        if (hg != hostGenSent_) { hostGenSent_ = hg; emitParams(); }
        // misure (picchi: massimo dall'ultima lettura)
        char b[700];
        std::snprintf(b, sizeof b,
                      "{\"type\":\"meters\",\"m\":{\"inPeakDb\":%.2f,\"outPeakDb\":%.2f,\"outRmsDb\":%.2f,"
                      "\"tapeVu\":[%.2f,%.2f],\"outVu\":[%.2f,%.2f],\"compGr\":%.2f,\"tapeGr\":%.2f,"
                      "\"latency\":%d,\"sr\":%d,\"overload\":%s,\"locked\":%s}}",
                      toDb(inPk_.exchange(0)), toDb(outPk_.exchange(0)), outMs_.load() > 1e-24 ? 10 * std::log10(outMs_.load()) : -240.0,
                      tapeVu_[0].load(), tapeVu_[1].load(), outVu_[0].load(), outVu_[1].load(), compGr_.exchange(0), tapeGr_.exchange(0),
                      engine_.latency(), int(fs_), over_.exchange(false) ? "true" : "false", locked_.load() ? "true" : "false");
        emit(b);
        // audio per lo SCOPE (al massimo mezzo secondo per volta; se l'interfaccia resta indietro si salta avanti)
        const unsigned long long w = ringW_.load(std::memory_order_acquire);
        if (w - ringR_ > kRing / 2) ringR_ = w - kRing / 4;
        const size_t n = size_t(std::min<unsigned long long>(w - ringR_, (unsigned long long)(fs_ * 0.5)));
        if (n > 0) {
            const size_t first = size_t(ringR_);
            std::string s = "{\"type\":\"audio\",\"sr\":" + std::to_string(int(fs_)) + ",\"il\":\"" + b64(rIL_.data(), nullptr, first, n, kRing - 1) +
                            "\",\"ir\":\"" + b64(rIR_.data(), nullptr, first, n, kRing - 1) + "\",\"ol\":\"" +
                            b64(rOL_.data(), nullptr, first, n, kRing - 1) + "\",\"or\":\"" + b64(rOR_.data(), nullptr, first, n, kRing - 1) + "\"}";
            ringR_ += n;
            emit(s);
        }
    }
}

}  // namespace nastro
