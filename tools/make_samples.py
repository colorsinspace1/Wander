#!/usr/bin/env python3
"""Turns the ten key sounds into samples.h: each pitched up two octaves (stored at
11,025 Hz, the old sampler trick), mono, normalised and stored as 8-bit mu-law.
make_samples.py <folder of sounds> ; needs ffmpeg. Roots are C3 or C4 (sounding)."""
import pathlib, subprocess, sys
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[1]
RATE = 11025
# Key 1..10, in this order, with each sound's sounding root (Hz).
KEYS = [("autosample c3 2.wav", 261.63), ("autosample c3 3.wav", 261.63), ("amb bell.wav", 698.46),
        ("autosample c3.wav", 261.63), ("pr key 03.aif", 261.63), ("unnamed-c3-115.wav", 261.63),
        ("unnamed-c3-116.wav", 130.81), ("unnamed-c4-115.wav", 130.81), ("unnamed-c4-122.wav", 261.63),
        ("olson lead.wav", 698.46)]

def load(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-af', 'aresample=resampler=soxr',
                          '-f', 'f32le', '-ac', '1', '-ar', str(RATE), '-'], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).astype(np.float64)

def mulaw(x):
    mu = 255.0
    y = np.sign(x) * np.log1p(mu * np.abs(x)) / np.log1p(mu)
    return np.clip(np.round(y * 127), -127, 127).astype(np.int16)

folder = pathlib.Path(sys.argv[1])
out = ["// Written by tools/make_samples.py from the ten key sounds: 11,025 Hz, mono,",
       "// normalised, 8-bit mu-law (decoded through mulaw_table). Do not edit.",
       "#pragma once", "#include <opxy/types.hpp>", "namespace wander { namespace samples {",
       "const opxy::u32 rate = %d;" % RATE, "const opxy::u32 count = %d;" % len(KEYS)]
lengths, roots = [], []
for i, (name, root) in enumerate(KEYS):
    x = load(folder / name)
    x = x / (np.max(np.abs(x)) + 1e-9) * 0.97
    # at most 65,000 frames (a head's position is 16.16), then a fade to silence:
    # 0.1 s when a sound is trimmed, else 5 ms
    trim = len(x) > 65000
    x = x[:65000]
    n = len(x); fade = min(n, int((0.1 if trim else 0.005) * RATE)); x[n - fade:] *= np.linspace(1, 0, fade)
    q = mulaw(x)
    codes = (q & 0xff).astype(np.uint8)            # two's complement byte
    lengths.append(n); roots.append(root)
    body = ",".join(str(int(c)) for c in codes)
    out.append("const opxy::u8 key%d[%d] = {%s};" % (i + 1, n, body))
out.append("const opxy::u8* const data[%d] = {%s};" % (len(KEYS), ",".join("key%d" % (i + 1) for i in range(len(KEYS)))))
out.append("const opxy::u32 frames[%d] = {%s};" % (len(KEYS), ",".join(str(n) for n in lengths)))
# Source samples per output sample per Hz of played note, Q32 over 2^16: step_q16 = (increment * per_increment) >> 32
# step = f_note / f_root * RATE / 44100, f_note = increment * 44100 / 2^32  =>  step = increment * RATE / (2^32 f_root)
out.append("const opxy::u32 per_increment[%d] = {%s};" % (len(KEYS), ",".join(str(int(round(RATE * 65536.0 / r))) for r in roots)))
# mu-law decode table, Q15, indexed by the stored byte
mu = 255.0
tab = []
for b in range(256):
    c = b - 256 if b >= 128 else b
    v = np.sign(c) * (np.expm1(abs(c) / 127.0 * np.log1p(mu)) / mu)
    tab.append(max(-32767, min(32767, int(round(v * 32767)))))   # byte 128 is never stored
out.append("const opxy::i16 mulaw_table[256] = {%s};" % ",".join(str(t) for t in tab))
out.append("}}")
(ROOT / "samples.h").write_text("\n".join(out) + "\n")
print("frames:", lengths, "total bytes:", sum(lengths))
