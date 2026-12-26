#!/usr/bin/env python3
"""Measures WAV files of the script word listen (linux/listen.inc). Needs numpy: uv run --with numpy tools/sound_check.py FILE ...

One line a file: level of the whole take in dBA (0 dBFS is Mixer::FULL dBA in the city), L10 and L90 (what it is above a tenth and nine tenths of the time), the
loudest eighth of a second, highest sample, samples at the ceiling, clicks, the strongest repeat, then the spectrum in octaves from 63 Hz to 8 kHz against the A-weighted sum.
--bands adds third octaves. --full N sets the level of full scale."""
import argparse, sys, wave
import numpy as np

SR = 44100


def weigh(f):
    f2 = np.maximum(f, 1.0) ** 2
    a = 12194**2 * f2**2 / ((f2 + 20.6**2) * np.sqrt((f2 + 107.7**2) * (f2 + 737.9**2)) * (f2 + 12194**2))
    return a**2 * 10**0.2


def load(p):
    with wave.open(p) as w:
        x = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").reshape(-1, 2).astype(np.float32) / 32767
    return x


def power(x, n=8192):
    """Mean power of both ears by frequency, and by moment: A-weighted power in blocks of 1/8 s."""
    win = np.hanning(n).astype(np.float32)
    hop, f = n // 2, np.fft.rfftfreq(n, 1 / SR)
    k = max(1, (len(x) - n) // hop)
    aw, spec, by = weigh(f), np.zeros(len(f)), np.zeros(k)
    for i in range(k):
        p = sum(np.abs(np.fft.rfft(x[i * hop : i * hop + n, c] * win)) ** 2 for c in (0, 1)) / 2
        p = p * 2 / (n * (win**2).sum())
        spec += p / k
        by[i] = (p * aw).sum()
    return f, spec, by


def db(x):
    return 10 * np.log10(np.maximum(x, 1e-12))


def clicks(x):
    """Lone steps: a sample whose second difference stands far over everything within 3 ms on either side."""
    m = x.mean(1)
    d = np.abs(np.diff(m, 2))
    w = 130
    pad = len(d) // w * w
    top = d[:pad].reshape(-1, w)
    peak, rms = top.max(1), np.sqrt((top**2).mean(1)) + 1e-5
    return int(((peak > 0.004) & (peak > 9.5 * rms)).sum())


def repeat(x):
    """The best match of the take with itself 1.5 to 40 s later, 0 to 1, over spectra of 23 ms: a loop that comes round shows as a peak over its neighbours."""
    m, n = x.mean(1), 1024
    k = len(m) // n
    s = np.abs(np.fft.rfft(m[: k * n].reshape(k, n) * np.hanning(n), axis=1))[:, 4:200]
    s = np.log(s + 1e-5)
    s -= s.mean(0)
    # what all bands do together is a car going by and no loop
    s -= s.mean(1, keepdims=True)
    N = 2 * k
    c = np.fft.irfft((np.abs(np.fft.rfft(s, N, axis=0)) ** 2).sum(1), N)[:k]
    c = c / c[0] * k / np.maximum(k - np.arange(k), 1)
    a, b = int(1.5 * SR / n), min(int(40 * SR / n), k * 2 // 3)
    if b <= a + 8:
        return 0, 0
    q = c[a:b] - np.convolve(np.pad(c[a:b], 8, mode="edge"), np.ones(17) / 17, "valid")
    i = int(q.argmax())
    return float(q[i]), (a + i) * n / SR


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("--full", type=float, default=92)
    ap.add_argument("--bands", action="store_true")
    o = ap.parse_args()
    print(f"{'':34}{'dBA':>6}{'L10':>6}{'L90':>6}{'max':>6}{'peak':>6}{'ceil':>5}{'click':>6}{'repeat':>12}   63  125  250  500   1k   2k   4k   8k")
    for p in o.files:
        x = load(p)
        if np.abs(x).max() < 1e-3:
            print(f"{p.rsplit('/', 1)[-1][:33]:34}  silent")
            continue
        f, spec, by = power(x)
        aw = weigh(f)
        all_ = (spec * aw).sum()
        oct_ = [db((spec * ((f >= c / 2**0.5) & (f < c * 2**0.5))).sum() / all_) for c in (63, 125, 250, 500, 1000, 2000, 4000, 8000)]
        r, at = repeat(x)
        name = p.rsplit("/", 1)[-1][:33]
        print(f"{name:34}{db(all_)+o.full:6.1f}{db(np.quantile(by,.9))+o.full:6.1f}{db(np.quantile(by,.1))+o.full:6.1f}{db(by.max())+o.full:6.1f}{np.abs(x).max():6.2f}{int((np.abs(x)>.885).sum()):5d}{clicks(x):6d}{r:7.3f}@{at:4.1f} " + "".join(f"{v:5.0f}" for v in oct_))
        if o.bands:
            c = 1000 * 2 ** (np.arange(-16, 11) / 3)
            print("   " + " ".join(f"{int(round(q))}:{db((spec*((f>=q/2**(1/6))&(f<q*2**(1/6)))).sum()/all_):.0f}" for q in c))


if __name__ == "__main__":
    main()
