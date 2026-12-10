// FCP NASTRO - host AU v2 offline per confrontare NASTRO con altri processori (solo strumento di sviluppo, non distribuito).
// Carica il bundle e chiama direttamente la sua factory (senza il registro degli AU di macOS, che nella sandbox non risponde).
// uso: aurender BUNDLE.component params                       elenco dei parametri
//      aurender BUNDLE.component scan ID [passi]                valore mostrato dal plugin per ogni valore normalizzato
//      aurender BUNDLE.component render IN.wav OUT.wav [ID=V ...]
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
#import <AudioToolbox/AudioToolbox.h>
#import <Foundation/Foundation.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "nastro/Wav.h"

typedef OSStatus (*GetPropInfoProc)(void*, AudioUnitPropertyID, AudioUnitScope, AudioUnitElement, UInt32*, Boolean*);
typedef OSStatus (*GetPropProc)(void*, AudioUnitPropertyID, AudioUnitScope, AudioUnitElement, void*, UInt32*);
typedef OSStatus (*SetPropProc)(void*, AudioUnitPropertyID, AudioUnitScope, AudioUnitElement, const void*, UInt32);
typedef OSStatus (*InitProc)(void*);
typedef OSStatus (*SetParamProc)(void*, AudioUnitParameterID, AudioUnitScope, AudioUnitElement, AudioUnitParameterValue, UInt32);
typedef OSStatus (*GetParamProc)(void*, AudioUnitParameterID, AudioUnitScope, AudioUnitElement, AudioUnitParameterValue*);
typedef OSStatus (*RenderProc)(void*, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32, AudioBufferList*);

struct Feed { const nastro::WavData* w; size_t pos; };
static OSStatus inputCb(void* ref, AudioUnitRenderActionFlags*, const AudioTimeStamp*, UInt32, UInt32 n, AudioBufferList* io) {
    Feed* f = (Feed*)ref;
    const size_t len = f->w->frames();
    for (UInt32 b = 0; b < io->mNumberBuffers; ++b) {
        float* d = (float*)io->mBuffers[b].mData;
        const auto& src = f->w->ch[std::min<size_t>(b, f->w->ch.size() - 1)];
        for (UInt32 i = 0; i < n; ++i) d[i] = f->pos + i < len ? src[f->pos + i] : 0.f;
    }
    return noErr;
}

int main(int argc, char** argv) {
    if (argc < 3) { fprintf(stderr, "uso: aurender BUNDLE params | scan ID [n] | render IN OUT [ID=V ...]\n"); return 2; }
    NSBundle* b = [NSBundle bundleWithPath:[NSString stringWithUTF8String:argv[1]]];
    NSError* e = nil;
    if (![b loadAndReturnError:&e]) { fprintf(stderr, "bundle: %s\n", e.description.UTF8String); return 1; }
    NSDictionary* d = [b.infoDictionary[@"AudioComponents"] firstObject];
    CFBundleRef cb = CFBundleCreate(nullptr, (__bridge CFURLRef)b.bundleURL);
    auto fn = (AudioComponentFactoryFunction)CFBundleGetFunctionPointerForName(cb, (__bridge CFStringRef)d[@"factoryFunction"]);
    if (!fn) { fprintf(stderr, "factory non trovata\n"); return 1; }
    auto cc = [](NSString* s) { const char* c = s.UTF8String; return (OSType(c[0]) << 24) | (OSType(c[1]) << 16) | (OSType(c[2]) << 8) | OSType(c[3]); };
    AudioComponentDescription desc = {cc(d[@"type"]), cc(d[@"subtype"]), cc(d[@"manufacturer"]), 0, 0};
    AudioComponentPlugInInterface* pi = fn(&desc);
    static char fakeInstance[512];
    if (!pi || pi->Open(pi, (AudioComponentInstance)fakeInstance)) { fprintf(stderr, "apertura fallita\n"); return 1; }
    auto gpi = (GetPropInfoProc)pi->Lookup(kAudioUnitGetPropertyInfoSelect);
    auto gp = (GetPropProc)pi->Lookup(kAudioUnitGetPropertySelect);
    auto sp = (SetPropProc)pi->Lookup(kAudioUnitSetPropertySelect);
    auto init = (InitProc)pi->Lookup(kAudioUnitInitializeSelect);
    auto setP = (SetParamProc)pi->Lookup(kAudioUnitSetParameterSelect);
    auto getP = (GetParamProc)pi->Lookup(kAudioUnitGetParameterSelect);
    auto render = (RenderProc)pi->Lookup(kAudioUnitRenderSelect);
    const std::string mode = argv[2];

    nastro::WavData in;
    double fs = 48000;
    int nch = 2;
    if (mode == "render") {
        if (argc < 5) return 2;
        std::string err;
        if (!nastro::readWav(argv[3], in, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
        fs = in.sampleRate; nch = (int)in.ch.size();
    }
    AudioStreamBasicDescription f = {};
    f.mSampleRate = fs; f.mFormatID = kAudioFormatLinearPCM;
    f.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagIsNonInterleaved;
    f.mBytesPerPacket = 4; f.mFramesPerPacket = 1; f.mBytesPerFrame = 4; f.mChannelsPerFrame = nch; f.mBitsPerChannel = 32;
    OSStatus st = sp(pi, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
    st |= sp(pi, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &f, sizeof f);
    if (st) fprintf(stderr, "formato: %d\n", (int)st);
    UInt32 maxF = 512, offline = 1;
    sp(pi, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &maxF, sizeof maxF);
    sp(pi, kAudioUnitProperty_OfflineRender, kAudioUnitScope_Global, 0, &offline, sizeof offline);
    Feed feed = {&in, 0};
    AURenderCallbackStruct rcb = {inputCb, &feed};
    sp(pi, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rcb, sizeof rcb);
    if ((st = init(pi))) { fprintf(stderr, "initialize fallito %d\n", (int)st); return 1; }

    auto valueString = [&](AudioUnitParameterID id, float v) {
        AudioUnitParameterStringFromValue sv = {id, &v, nullptr};
        UInt32 s = sizeof sv;
        std::string out = "?";
        if (!gp(pi, kAudioUnitProperty_ParameterStringFromValue, kAudioUnitScope_Global, 0, &sv, &s) && sv.outString) {
            char c[128] = ""; CFStringGetCString(sv.outString, c, sizeof c, kCFStringEncodingUTF8); out = c; CFRelease(sv.outString);
        }
        return out;
    };
    if (mode == "params") {
        UInt32 sz = 0;
        gpi(pi, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, nullptr);
        std::vector<AudioUnitParameterID> ids(sz / sizeof(AudioUnitParameterID));
        gp(pi, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids.data(), &sz);
        for (auto pid : ids) {
            AudioUnitParameterInfo p = {};
            UInt32 s = sizeof p;
            gp(pi, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, pid, &p, &s);
            char name[256] = "";
            if (p.cfNameString) CFStringGetCString(p.cfNameString, name, sizeof name, kCFStringEncodingUTF8); else strncpy(name, p.name, 255);
            AudioUnitParameterValue v = 0; getP(pi, pid, kAudioUnitScope_Global, 0, &v);
            printf("%u\t%s\t%g..%g\tdef %g\tnow %g = %s\n", (unsigned)pid, name, p.minValue, p.maxValue, p.defaultValue, v, valueString(pid, v).c_str());
        }
        return 0;
    }
    if (mode == "scan") {
        const unsigned pid = (unsigned)atoi(argv[3]);
        const int n = argc > 4 ? atoi(argv[4]) : 20;
        for (int i = 0; i <= n; ++i) printf("%.4f\t%s\n", (double)i / n, valueString(pid, (float)i / n).c_str());
        return 0;
    }

    for (int a = 5; a < argc; ++a) {
        unsigned pid = 0; float v = 0;
        if (sscanf(argv[a], "%u=%f", &pid, &v) == 2 && (st = setP(pi, pid, kAudioUnitScope_Global, 0, v, 0))) fprintf(stderr, "parametro %u: %d\n", pid, (int)st);
    }
    Float64 lat = 0; UInt32 ls = sizeof lat;
    gp(pi, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &lat, &ls);
    const size_t len = in.frames(), latS = (size_t)llround(lat * fs);
    nastro::WavData out = in;
    for (auto& c : out.ch) c.assign(len, 0.f);
    std::vector<std::vector<float>> buf(nch, std::vector<float>(512));
    std::vector<char> ablMem(sizeof(AudioBufferList) + sizeof(AudioBuffer) * nch);
    AudioBufferList* abl = (AudioBufferList*)ablMem.data();
    AudioTimeStamp ts = {}; ts.mFlags = kAudioTimeStampSampleTimeValid;
    for (size_t pos = 0; pos < len + latS; pos += 512) {
        abl->mNumberBuffers = nch;
        for (int c = 0; c < nch; ++c) { abl->mBuffers[c].mNumberChannels = 1; abl->mBuffers[c].mDataByteSize = 512 * 4; abl->mBuffers[c].mData = buf[c].data(); }
        AudioUnitRenderActionFlags fl = 0;
        feed.pos = pos;
        if ((st = render(pi, &fl, &ts, 0, 512, abl))) { fprintf(stderr, "render %d\n", (int)st); return 1; }
        ts.mSampleTime += 512;
        for (size_t i = 0; i < 512; ++i) {
            const size_t g = pos + i;
            if (g < latS) continue;
            if (g - latS >= len) break;
            for (int c = 0; c < nch; ++c) out.ch[c][g - latS] = ((float*)abl->mBuffers[c].mData)[i];
        }
    }
    std::string err;
    if (!nastro::writeWav(argv[4], out, 32, err)) { fprintf(stderr, "%s\n", err.c_str()); return 1; }
    fprintf(stderr, "ok: %zu campioni, latenza %zu\n", len, latS);
    return 0;
}
