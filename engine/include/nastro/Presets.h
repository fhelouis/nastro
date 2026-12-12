// FCP NASTRO - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#pragma once
#include <cstddef>
#include <string>

#include "nastro/Nastro.h"

namespace nastro {

struct PresetValue { const char* id; double value; };
struct Preset {
    const char* name;
    const char* group;
    const char* description;
    bool fc;                 // tra i preset di Feliciano Chiriaco
    PresetValue values[16];  // fino a 15 valori + chiusura; gli altri restano quelli di partenza
};

inline const Preset* presets(size_t& n) {
    static const Preset p[] = {
        {"Init", "", "Starting values", false, {{nullptr, 0}}},
        {"Glue on the mix", "Mix bus", "Swiss 2-track at 15 ips, a touch of drive: the mix sticks together", true, {{"machine", 0}, {"drive", 2}, {nullptr, 0}}},
        {"Warm mix bus", "Mix bus", "American 24-track, more drive, softer top", false, {{"machine", 1}, {"drive", 5}, {"bias", 15}, {nullptr, 0}}},
        {"Mix bus glue + comp", "Mix bus", "Tape after a gentle 2:1 compressor", false, {{"machine", 0}, {"drive", 3}, {"compOn", 1}, {"compThresh", -20}, {"compRatio", 2}, {"compAttack", 30}, {"compRelease", 300}, {nullptr, 0}}},
        {"Mastering tape", "Mastering", "Mastering 2-track at 30 ips, transparent, wide low end", true, {{"machine", 3}, {"drive", 1}, {"wow", 40}, {nullptr, 0}}},
        {"Mastering tape, warmer", "Mastering", "Mastering 2-track at 15 ips: lower bump, softer top", false, {{"machine", 3}, {"speed", 0}, {"drive", 2}, {"wow", 40}, {nullptr, 0}}},
        {"Drum bus tape", "Drums", "Studio 16-track pushed hard: rounder transients, fat low end", true, {{"machine", 4}, {"drive", 8}, {"tapeType", 0}, {nullptr, 0}}},
        {"Kick and snare thump", "Drums", "24-track, low bump, a bit of compression after tape", false, {{"machine", 1}, {"drive", 6}, {"compOn", 1}, {"compPos", 1}, {"compThresh", -16}, {"compRatio", 4}, {"compAttack", 15}, {"compRelease", 120}, {nullptr, 0}}},
        {"Parallel crush", "Drums", "Tape driven hard, half wet", false, {{"machine", 4}, {"drive", 14}, {"mix", 50}, {"tapeType", 0}, {nullptr, 0}}},
        {"Round bass", "Bass", "Vintage 8-track: warm, round, sits in the mix", true, {{"machine", 2}, {"drive", 5}, {"eqOn", 1}, {"eqHpf", 30}, {nullptr, 0}}},
        {"Vocal tape", "Vocals", "Swiss 2-track, gentle drive, air from the console EQ", true, {{"machine", 0}, {"drive", 3}, {"eqOn", 1}, {"eqModel", 1}, {"eqPos", 1}, {"eqHpf", 80}, {"eqHighGain", 2}, {"eqHighFreq", 10000}, {nullptr, 0}}},
        {"Vintage vocal", "Vocals", "8-track at 7.5 ips: dark and thick", false, {{"machine", 2}, {"speed", 0}, {"drive", 4}, {"eqOn", 1}, {"eqHpf", 100}, {nullptr, 0}}},
        {"Electric guitar tape", "Guitars and keys", "Studio 16-track, mids forward", false, {{"machine", 4}, {"drive", 6}, {"eqOn", 1}, {"eqModel", 0}, {"eqMidGain", 2}, {"eqMidFreq", 1800}, {"eqHpf", 90}, {nullptr, 0}}},
        {"Keys in the room", "Guitars and keys", "Semi-pro 4-track: soft, a little wow", false, {{"machine", 5}, {"drive", 3}, {"wow", 120}, {nullptr, 0}}},
        {"Cassette demo", "Lo-fi", "4-track cassette: rolled-off highs, wobble, hiss", true, {{"machine", 6}, {"drive", 4}, {"noise", 80}, {"wow", 130}, {nullptr, 0}}},
        {"Worn cassette", "Lo-fi", "Cassette at half speed, lots of wow and hiss", false, {{"machine", 6}, {"speed", 0}, {"drive", 6}, {"noise", 140}, {"wow", 200}, {"tapeType", 0}, {nullptr, 0}}},
        {"Home 4-track", "Lo-fi", "Semi-pro 4-track with hiss: a bedroom record", false, {{"machine", 5}, {"drive", 5}, {"noise", 100}, {"wow", 150}, {nullptr, 0}}},
    };
    n = sizeof(p) / sizeof(p[0]);
    return p;
}

inline bool applyPreset(const std::string& name, Params& out) {
    size_t n = 0;
    const Preset* ps = presets(n);
    for (size_t i = 0; i < n; ++i)
        if (name == ps[i].name) {
            out = Params();
            for (const PresetValue& v : ps[i].values) {
                if (!v.id) break;
                out.set(v.id, v.value);
            }
            return true;
        }
    return false;
}

}  // namespace nastro
