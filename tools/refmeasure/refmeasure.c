// FCP NASTRO - refmeasure: misura un effetto Audio Unit a nastro dall'esterno (segnali di prova, render offline).
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
//
//   refmeasure --list                                   effetti AU installati
//   refmeasure "<nome>" params                          parametri (id, nome, intervallo, valori)
//   refmeasure "<nome>" [--set NOME=VAL ...] suite      tutte le misure, in JSON
//   refmeasure "<nome>" [--set ...] thd FREQ             armoniche e guadagno da -30 a +12 dBFS
//
// Va lanciato fuori dalla sandbox di Claude (pannello Terminale): li' gli AU non si vedono.
// Alcuni plugin (IK) escono muti se si rendono subito: dopo l'Initialize si lascia girare il run loop (AU_WARM, 3 s).
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 48000.0
#define BLK 512

static float *g_in;
static long g_pos, g_len;
static AudioUnit g_au;
static float *g_outL, *g_outR;

static OSStatus inputCb(void *ref, AudioUnitRenderActionFlags *f, const AudioTimeStamp *ts, UInt32 bus, UInt32 n,
                        AudioBufferList *io) {
    for (UInt32 c = 0; c < io->mNumberBuffers && c < 2; c++) {
        float *d = (float *)io->mBuffers[c].mData;
        for (UInt32 i = 0; i < n; i++) d[i] = (g_pos + (long)i < g_len) ? g_in[g_pos + i] : 0.f;
    }
    return noErr;
}

// render g_in (mono, uguale sui due canali) -> g_outL/g_outR, dopo un reset
static int renderAll(void) {
    AudioUnitReset(g_au, kAudioUnitScope_Global, 0);
    g_pos = 0;
    AudioTimeStamp ts = {0};
    ts.mFlags = kAudioTimeStampSampleTimeValid;
    struct { AudioBufferList l; AudioBuffer b2; } bl;
    while (g_pos < g_len) {
        UInt32 n = BLK;
        if (g_pos + n > g_len) n = (UInt32)(g_len - g_pos);
        bl.l.mNumberBuffers = 2;
        bl.l.mBuffers[0] = (AudioBuffer){1, n * 4, g_outL + g_pos};
        bl.l.mBuffers[1] = (AudioBuffer){1, n * 4, g_outR + g_pos};
        AudioUnitRenderActionFlags fl = 0;
        ts.mSampleTime = g_pos;
        OSStatus e = AudioUnitRender(g_au, &fl, &ts, 0, n, &bl.l);
        if (e) { fprintf(stderr, "render error %d\n", (int)e); return -1; }
        if (bl.l.mBuffers[0].mData != g_outL + g_pos) memcpy(g_outL + g_pos, bl.l.mBuffers[0].mData, n * 4);
        if (bl.l.mBuffers[1].mData != g_outR + g_pos) memcpy(g_outR + g_pos, bl.l.mBuffers[1].mData, n * 4);
        g_pos += n;
    }
    return 0;
}

static double goertzel(const float *x, int n, double f) {
    double w = 2 * M_PI * f / SR, c = 2 * cos(w), s1 = 0, s2 = 0, wsum = 0;
    for (int i = 0; i < n; i++) {
        double win = 0.5 - 0.5 * cos(2 * M_PI * i / (n - 1));
        wsum += win;
        double s = x[i] * win + c * s1 - s2;
        s2 = s1; s1 = s;
    }
    double p = s1 * s1 + s2 * s2 - c * s1 * s2;
    return sqrt(p > 0 ? p : 0) * 2 / wsum;  // ampiezza di picco
}
static double db(double a) { return 20 * log10(a > 1e-15 ? a : 1e-15); }

static void sine(double f, double lvlDb, double secs) {
    g_len = (long)(SR * secs);
    double a = pow(10, lvlDb / 20);
    for (long i = 0; i < g_len; i++) g_in[i] = (float)(a * sin(2 * M_PI * f * i / SR));
}

// banda passante di 2 ordine (RBJ) sul posto
static void bandpass(float *x, long n, double f, double q) {
    double w = 2 * M_PI * f / SR, al = sin(w) / (2 * q), c = cos(w), a0 = 1 + al;
    double b0 = al / a0, b2 = -al / a0, a1 = -2 * c / a0, a2 = (1 - al) / a0, z1 = 0, z2 = 0;
    for (long i = 0; i < n; i++) {
        double y = b0 * x[i] + z1;
        z1 = -a1 * y + z2;
        z2 = b2 * x[i] - a2 * y;
        x[i] = (float)y;
    }
}

// ---------------------------------------------------------------- misure
static void measThd(double f, int first) {
    printf("%s\"thd_%d\":[", first ? "" : ",", (int)f);
    int k = 0;
    for (double lv = -30; lv <= 12.01; lv += 3, k++) {
        sine(f, lv, 1.5);
        if (renderAll()) return;
        int n = (int)SR / 2;
        float *L = g_outL + g_len - n;
        double f1 = goertzel(L, n, f), rms = 0;
        for (int i = 0; i < n; i++) rms += (double)L[i] * L[i];
        rms = sqrt(rms / n);
        // THD+N grezzo: tutto cio' che non e' la fondamentale
        double resid = rms * rms - f1 * f1 / 2;
        printf("%s{\"in\":%.1f,\"gain\":%.3f,\"thdn\":%.2f", k ? "," : "", lv, db(f1) - lv, db(sqrt(resid > 0 ? resid : 0) * sqrt(2)) - db(f1));
        for (int h = 2; h <= 7; h++) {
            double fh = f * h;
            printf(",\"h%d\":%.2f", h, fh < SR / 2 - 100 ? db(goertzel(L, n, fh)) - db(f1) : -200.0);
        }
        printf("}");
    }
    printf("]");
}

static const double kThird[] = {20, 25, 31.5, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000,
                                1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 20000};
#define NTHIRD 31

static void measFr(double lv, const char *key) {
    printf(",\"%s\":[", key);
    for (int k = 0; k < NTHIRD; k++) {
        double f = kThird[k];
        double secs = f < 100 ? 1.6 : 0.9;
        sine(f, lv, secs);
        if (renderAll()) return;
        int n = (int)(SR * 0.4);
        if (f < 100) n = (int)(SR * 1.0);
        double f1 = goertzel(g_outL + g_len - n, n, f);
        printf("%s[%g,%.3f]", k ? "," : "", f, db(f1) - lv);
    }
    printf("]");
}

static void measNoise(void) {
    g_len = (long)(SR * 4);
    memset(g_in, 0, g_len * 4);
    if (renderAll()) return;
    long n = (long)(SR * 2);
    float *L = g_outL + g_len - n;
    double rms = 0;
    for (long i = 0; i < n; i++) rms += (double)L[i] * L[i];
    printf(",\"noise_rms\":%.2f,\"noise_thirds\":[", db(sqrt(rms / n)));
    float *tmp = malloc(n * 4);
    for (int k = 0; k < NTHIRD; k++) {
        memcpy(tmp, L, n * 4);
        bandpass(tmp, n, kThird[k], 4.32);  // ~1/3 d'ottava
        double e = 0;
        for (long i = n / 4; i < n; i++) e += (double)tmp[i] * tmp[i];
        printf("%s[%g,%.2f]", k ? "," : "", kThird[k], db(sqrt(e / (n - n / 4))));
    }
    free(tmp);
    printf("]");
}

// wow e flutter: frequenza istantanea di un 3150 Hz dagli attraversamenti dello zero (interpolati)
static void measWow(void) {
    const double f0 = 3150;
    sine(f0, -12, 8);
    if (renderAll()) return;
    long st = (long)(SR * 2), n = g_len - st;
    float *x = malloc(n * 4);
    memcpy(x, g_outL + st, n * 4);
    bandpass(x, n, f0, 3);
    double *tz = malloc(sizeof(double) * (size_t)(n / 4));
    long nz = 0;
    for (long i = (long)(SR * 0.2); i + 1 < n; i++)
        if (x[i] <= 0 && x[i + 1] > 0) tz[nz++] = i + x[i] / (x[i] - x[i + 1]);
    // periodo ciclo per ciclo -> deviazione relativa; media mobile di 4 cicli per togliere il rumore
    double mean = (tz[nz - 1] - tz[0]) / (nz - 1), mx = -1, mn = 1, s2 = 0;
    long cnt = 0;
    for (long i = 4; i < nz; i++) {
        double per = (tz[i] - tz[i - 4]) / 4, d = mean / per - 1;
        if (d > mx) mx = d;
        if (d < mn) mn = d;
        s2 += d * d; cnt++;
    }
    double fmeas = SR / mean;
    printf(",\"wow\":{\"freq\":%.3f,\"pp_pct\":%.4f,\"rms_pct\":%.4f}", fmeas, (mx - mn) * 100, sqrt(s2 / cnt) * 100);
    free(x); free(tz);
}

// risposta a un burst: quanto ci mette a comprimere e a rilasciare (inviluppo a 1 kHz, -24 -> 0 -> -24 dBFS)
static void measEnv(void) {
    g_len = (long)(SR * 3);
    for (long i = 0; i < g_len; i++) {
        double t = i / SR, lv = (t >= 1.0 && t < 2.0) ? 0.0 : -24.0;
        g_in[i] = (float)(pow(10, lv / 20) * sin(2 * M_PI * 1000 * i / SR));
    }
    if (renderAll()) return;
    printf(",\"env\":[");
    int w = (int)(SR * 0.002);  // finestre di 2 ms
    int k = 0;
    for (long i = (long)(SR * 0.9); i + w < (long)(SR * 2.3); i += w, k++) {
        double e = 0;
        for (int j = 0; j < w; j++) e += (double)g_outL[i + j] * g_outL[i + j];
        double t = i / SR, lv = (t >= 1.0 && t < 2.0) ? 0.0 : -24.0;
        printf("%s[%.3f,%.2f]", k ? "," : "", t, db(sqrt(2 * e / w)) - lv);
    }
    printf("]");
}

// ---------------------------------------------------------------- parametri
static void listParams(void) {
    UInt32 sz = 0;
    if (AudioUnitGetPropertyInfo(g_au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, NULL) || !sz) {
        printf("(nessun parametro)\n");
        return;
    }
    AudioUnitParameterID *ids = malloc(sz);
    AudioUnitGetProperty(g_au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids, &sz);
    for (UInt32 i = 0; i < sz / sizeof(AudioUnitParameterID); i++) {
        AudioUnitParameterInfo pi;
        UInt32 s = sizeof pi;
        if (AudioUnitGetProperty(g_au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, ids[i], &pi, &s)) continue;
        char name[256] = "";
        if (pi.flags & kAudioUnitParameterFlag_HasCFNameString && pi.cfNameString)
            CFStringGetCString(pi.cfNameString, name, sizeof name, kCFStringEncodingUTF8);
        else
            strncpy(name, pi.name, sizeof name - 1);
        AudioUnitParameterValue v = 0;
        AudioUnitGetParameter(g_au, ids[i], kAudioUnitScope_Global, 0, &v);
        printf("%u\t%s\t%g..%g\tdef %g\tnow %g\tunit %u", (unsigned)ids[i], name, pi.minValue, pi.maxValue, pi.defaultValue, v,
               (unsigned)pi.unit);
        CFArrayRef vs = NULL;
        UInt32 vsz = sizeof vs;
        if (!AudioUnitGetProperty(g_au, kAudioUnitProperty_ParameterValueStrings, kAudioUnitScope_Global, ids[i], &vs, &vsz) && vs) {
            printf("\t[");
            for (CFIndex k = 0; k < CFArrayGetCount(vs); k++) {
                char b[128];
                CFStringGetCString(CFArrayGetValueAtIndex(vs, k), b, sizeof b, kCFStringEncodingUTF8);
                printf("%s%ld=%s", k ? ", " : "", (long)k + (long)pi.minValue, b);
            }
            printf("]");
            CFRelease(vs);
        }
        printf("\n");
    }
    free(ids);
}

// --set NOME=VAL: NOME e' l'id numerico o una parte del nome (la prima che corrisponde)
static int setParam(const char *spec) {
    char key[256];
    const char *eq = strchr(spec, '=');
    if (!eq) return -1;
    size_t kl = (size_t)(eq - spec);
    if (kl >= sizeof key) kl = sizeof key - 1;
    memcpy(key, spec, kl); key[kl] = 0;
    double val = atof(eq + 1);
    UInt32 sz = 0;
    AudioUnitGetPropertyInfo(g_au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, &sz, NULL);
    AudioUnitParameterID *ids = malloc(sz ? sz : 4);
    AudioUnitGetProperty(g_au, kAudioUnitProperty_ParameterList, kAudioUnitScope_Global, 0, ids, &sz);
    char *end;
    long num = strtol(key, &end, 10);
    int isNum = *end == 0;
    for (UInt32 i = 0; i < sz / sizeof(AudioUnitParameterID); i++) {
        AudioUnitParameterInfo pi;
        UInt32 s = sizeof pi;
        if (AudioUnitGetProperty(g_au, kAudioUnitProperty_ParameterInfo, kAudioUnitScope_Global, ids[i], &pi, &s)) continue;
        char name[256] = "";
        if (pi.flags & kAudioUnitParameterFlag_HasCFNameString && pi.cfNameString)
            CFStringGetCString(pi.cfNameString, name, sizeof name, kCFStringEncodingUTF8);
        else
            strncpy(name, pi.name, sizeof name - 1);
        if ((isNum && (long)ids[i] == num) || (!isNum && !strcasecmp(name, key))) {
            AudioUnitSetParameter(g_au, ids[i], kAudioUnitScope_Global, 0, (AudioUnitParameterValue)val, 0);
            fprintf(stderr, "set %u (%s) = %g\n", (unsigned)ids[i], name, val);
            free(ids);
            return 0;
        }
    }
    fprintf(stderr, "parametro non trovato: %s\n", key);
    free(ids);
    return -1;
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "uso: refmeasure --list | \"<nome>\" [--set N=V ...] params|suite|thd F\n"); return 1; }
    const char *want = argv[1];
    AudioComponentDescription any = {kAudioUnitType_Effect, 0, 0, 0, 0};
    AudioComponent comp = NULL, found = NULL;
    char name[512];
    while ((comp = AudioComponentFindNext(comp, &any))) {
        CFStringRef cn;
        AudioComponentCopyName(comp, &cn);
        CFStringGetCString(cn, name, sizeof name, kCFStringEncodingUTF8);
        CFRelease(cn);
        if (!strcmp(want, "--list")) { puts(name); continue; }
        if (strcasestr(name, want)) { found = comp; break; }
    }
    if (!strcmp(want, "--list")) return 0;
    if (!found) { fprintf(stderr, "NOT FOUND: %s\n", want); return 2; }

    OSStatus e = AudioComponentInstanceNew(found, &g_au);
    if (e) { fprintf(stderr, "instantiate error %d\n", (int)e); return 3; }
    AudioStreamBasicDescription f = {SR, kAudioFormatLinearPCM,
                                     kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked | kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
    AudioUnitSetProperty(g_au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
    AudioUnitSetProperty(g_au, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, 0, &f, sizeof f);
    UInt32 mf = BLK;
    AudioUnitSetProperty(g_au, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &mf, sizeof mf);
    AURenderCallbackStruct cb = {inputCb, NULL};
    AudioUnitSetProperty(g_au, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &cb, sizeof cb);
    UInt32 offline = 1;
    AudioUnitSetProperty(g_au, kAudioUnitProperty_OfflineRender, kAudioUnitScope_Global, 0, &offline, sizeof offline);
    if ((e = AudioUnitInitialize(g_au))) { fprintf(stderr, "init error %d\n", (int)e); return 4; }
    double warm = getenv("AU_WARM") ? atof(getenv("AU_WARM")) : 3.0;
    if (warm > 0) CFRunLoopRunInMode(kCFRunLoopDefaultMode, warm, false);

    int ai = 2;
    for (; ai + 1 < argc && !strcmp(argv[ai], "--set"); ai += 2) setParam(argv[ai + 1]);
    const char *cmd = ai < argc ? argv[ai] : "suite";

    g_in = malloc(SR * 10 * 4);
    g_outL = malloc(SR * 10 * 4);
    g_outR = malloc(SR * 10 * 4);
    Float64 lat = 0;
    UInt32 sz = sizeof lat;
    AudioUnitGetProperty(g_au, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &lat, &sz);

    if (!strcmp(cmd, "params")) {
        printf("AU: %s (latenza %.1f ms)\n", name, lat * 1000);
        listParams();
    } else if (!strcmp(cmd, "thd")) {
        printf("{");
        measThd(ai + 1 < argc ? atof(argv[ai + 1]) : 1000, 1);
        printf("}\n");
    } else {
        printf("{\"plugin\":\"%s\",\"latency_ms\":%.2f,", name, lat * 1000);
        measThd(100, 1);
        measThd(1000, 0);
        measThd(5000, 0);
        measFr(-20, "fr_m20");
        measFr(-6, "fr_m6");
        measNoise();
        measWow();
        measEnv();
        printf("}\n");
    }
    AudioUnitUninitialize(g_au);
    AudioComponentInstanceDispose(g_au);
    return 0;
}
