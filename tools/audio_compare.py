#!/usr/bin/env python3
"""Compare two audio recordings of the same input sequence (tools/xemu_record.py).

  audio_compare.py A.wav B.wav [--window NAME:START:END ...] [--step 2]

Prints a loudness timeline (dBFS per channel every --step seconds) and, per
window: RMS per channel, peak, clipped samples, clicks (sample-to-sample jumps
far above the local level), dropouts (runs of exact zero inside sound),
spectral centroid, the strongest spectral peaks, the cosine similarity of the
two log spectra and the frequency scale factor that matches them best (1.000
means same pitch/speed; 0.917 or 1.088 would be a 44.1/48 kHz mix-up).
"""
import argparse
import wave

import numpy as np


def load(path):
    w = wave.open(path)
    n, ch, rate = w.getnframes(), w.getnchannels(), w.getframerate()
    x = np.frombuffer(w.readframes(n), dtype="<i2").astype(np.float64).reshape(-1, ch) / 32768.0
    return x, rate


def db(v):
    return 20 * np.log10(max(v, 1e-9))


def spectrum(x, rate, nfft=8192):
    m = x.mean(axis=1)
    if len(m) < nfft:
        return None, None
    win = np.hanning(nfft)
    frames = [np.abs(np.fft.rfft(m[i:i + nfft] * win)) for i in range(0, len(m) - nfft, nfft // 2)]
    s = np.mean(frames, axis=0)
    return np.fft.rfftfreq(nfft, 1 / rate), s


def stats(x, rate):
    out = {}
    out["rms"] = [db(np.sqrt(np.mean(x[:, c] ** 2))) for c in range(x.shape[1])]
    out["peak"] = db(np.max(np.abs(x)))
    out["clipped"] = int(np.sum(np.abs(x) >= 0.9999))
    d = np.abs(np.diff(x, axis=0))
    level = np.sqrt(np.convolve((x ** 2).mean(axis=1), np.ones(441) / 441, mode="same"))[1:]
    out["clicks"] = int(np.sum((d.max(axis=1) > 0.25) & (d.max(axis=1) > 8 * level)))
    z = (np.abs(x).max(axis=1) == 0).astype(np.int8)
    runs, cur = 0, 0
    loud = np.abs(x).max() > 1e-3
    for v in z:
        if v:
            cur += 1
        else:
            if cur > rate // 100 and loud:
                runs += 1
            cur = 0
    out["dropouts"] = runs
    f, s = spectrum(x, rate)
    if f is not None:
        out["centroid"] = float(np.sum(f * s) / max(np.sum(s), 1e-12))
        peaks = np.argsort(s[5:])[-6:][::-1] + 5
        out["peaks"] = sorted(int(f[p]) for p in peaks)
    return out, f, s


def best_scale(f, sa, sb):
    la, lb = np.log(sa + 1e-9), np.log(sb + 1e-9)
    best = (0.0, 1.0)
    for k in np.arange(0.85, 1.18, 0.001):
        lbk = np.interp(f, f * k, lb)            # B's spectrum stretched by k
        sel = (f > 100) & (f < 10000)
        a, b = la[sel] - la[sel].mean(), lbk[sel] - lbk[sel].mean()
        c = float(np.dot(a, b) / (np.linalg.norm(a) * np.linalg.norm(b) + 1e-12))
        best = max(best, (c, k))
    return best


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("a")
    ap.add_argument("b")
    ap.add_argument("--window", action="append", default=[])
    ap.add_argument("--step", type=float, default=2.0)
    args = ap.parse_args()
    xa, ra = load(args.a)
    xb, rb = load(args.b)
    assert ra == rb, "different sample rates"
    rate = ra
    print(f"A {args.a}: {len(xa) / rate:.1f} s   B {args.b}: {len(xb) / rate:.1f} s   {rate} Hz")
    print("\n  time    A L/R dBFS        B L/R dBFS")
    step = int(args.step * rate)
    for i in range(0, max(len(xa), len(xb)), step):
        def lv(x):
            seg = x[i:i + step]
            if len(seg) == 0:
                return "      -       "
            return " ".join(f"{db(np.sqrt(np.mean(seg[:, c] ** 2))):6.1f}" for c in range(seg.shape[1]))
        print(f"  {i / rate:5.0f}s  {lv(xa)}    {lv(xb)}")
    windows = args.window or [f"all:0:{min(len(xa), len(xb)) / rate}"]
    for w in windows:
        name, s, e = w.split(":")
        s, e = int(float(s) * rate), int(float(e) * rate)
        sa, fa, pa = stats(xa[s:e], rate)
        sb, fb, pb = stats(xb[s:e], rate)
        print(f"\n== {name} ({s / rate:.0f}-{e / rate:.0f} s)")
        for k in ("rms", "peak", "clipped", "clicks", "dropouts", "centroid", "peaks"):
            fmt = (lambda v: " ".join(f"{u:.1f}" for u in v) if isinstance(v, list) and k == "rms"
                   else f"{v:.1f}" if isinstance(v, float) else str(v))
            print(f"  {k:9} A {fmt(sa.get(k, '-')):30} B {fmt(sb.get(k, '-'))}")
        if fa is not None and fb is not None:
            c, k = best_scale(fa, pa, pb)
            la, lb = np.log(pa + 1e-9), np.log(pb + 1e-9)
            sel = (fa > 100) & (fa < 10000)
            a0, b0 = la[sel] - la[sel].mean(), lb[sel] - lb[sel].mean()
            c0 = float(np.dot(a0, b0) / (np.linalg.norm(a0) * np.linalg.norm(b0) + 1e-12))
            print(f"  spectral similarity {c0:.3f}; best frequency scale B->A {k:.3f} (similarity {c:.3f})")


if __name__ == "__main__":
    main()
