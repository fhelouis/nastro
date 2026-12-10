#!/usr/bin/env python3
# FCP NASTRO - prove nelle DAW: genera il segnale di prova e confronta due WAV (senza numpy).
#   python3 -I tests/daw/wavtool.py genera OUT.wav          stereo 48 kHz float 32, 8 s: cassa, rullante, basso, tono
#   python3 -I tests/daw/wavtool.py confronta A.wav B.wav   differenza massima e RMS in dBFS
# Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only
import math, random, struct, sys

def write(path, chans, sr=48000):
    n, nc = len(chans[0]), len(chans)
    data = bytearray()
    for i in range(n):
        for c in chans: data += struct.pack('<f', c[i])
    fmt = struct.pack('<HHIIHH', 3, nc, sr, sr * nc * 4, nc * 4, 32)
    with open(path, 'wb') as f:
        f.write(b'RIFF' + struct.pack('<I', 4 + 8 + len(fmt) + 8 + len(data)) + b'WAVE')
        f.write(b'fmt ' + struct.pack('<I', len(fmt)) + fmt + b'data' + struct.pack('<I', len(data)) + data)

def read(path):
    b = open(path, 'rb').read()
    pos, fmt, data = 12, None, None
    while pos + 8 <= len(b):
        cid, size = b[pos:pos + 4], struct.unpack('<I', b[pos + 4:pos + 8])[0]
        body = b[pos + 8:pos + 8 + size]
        if cid == b'fmt ': fmt = struct.unpack('<HHIIHH', body[:16])
        if cid == b'data': data = body
        pos += 8 + size + (size & 1)
    tag, nc, sr, _, align, bits = fmt
    if tag == 0xFFFE: tag = 3 if bits == 32 and len(data) else tag
    n = len(data) // align
    out = [[0.0] * n for _ in range(nc)]
    for i in range(n):
        for c in range(nc):
            o = i * align + c * bits // 8
            if bits == 32 and tag == 3: v = struct.unpack_from('<f', data, o)[0]
            elif bits == 32: v = struct.unpack_from('<i', data, o)[0] / 2147483648.0
            elif bits == 24: v = int.from_bytes(data[o:o + 3], 'little', signed=True) / 8388608.0
            else: v = struct.unpack_from('<h', data, o)[0] / 32768.0
            out[c][i] = v
    return out, sr

def genera(path):
    sr, n = 48000, 48000 * 8
    rnd = random.Random(7)
    L, R = [0.0] * n, [0.0] * n
    for i in range(n):
        t = i / sr
        pk, ps = t % 0.5, (t + 0.5) % 1.0
        kick = math.exp(-pk * 18) * math.sin(2 * math.pi * (50 + 90 * math.exp(-pk * 30)) * pk) * 0.6
        snare = math.exp(-ps * 22) * (rnd.random() * 2 - 1) * 0.3 if ps < 0.2 else 0.0
        bass = 0.2 * math.sin(2 * math.pi * 55 * t)
        tone = 0.08 * math.sin(2 * math.pi * 440 * t) + 0.04 * math.sin(2 * math.pi * 3150 * t)
        L[i] = 0.45 * (kick + snare + bass + tone)
        R[i] = 0.45 * (kick + 0.7 * snare + bass - tone)
    write(path, [L, R], sr)

def confronta(a, b):
    A, sa = read(a); B, sb = read(b)
    n = min(len(A[0]), len(B[0]))
    mx, s2, cnt = 0.0, 0.0, 0
    for c in range(min(len(A), len(B))):
        for i in range(n):
            d = A[c][i] - B[c][i]
            mx = max(mx, abs(d)); s2 += d * d; cnt += 1
    db = lambda x: 20 * math.log10(x) if x > 0 else -999
    print(f"  campioni {n} (lunghezze {len(A[0])} / {len(B[0])}, {sa}/{sb} Hz): differenza massima {db(mx):.1f} dBFS, RMS {db(math.sqrt(s2 / max(cnt, 1))):.1f} dBFS")

if __name__ == '__main__':
    if sys.argv[1] == 'genera': genera(sys.argv[2])
    else: confronta(sys.argv[2], sys.argv[3])
