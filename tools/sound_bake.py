#!/usr/bin/env python3
"""Recordings for the game: fetches the clips of tools/sounds.json, cuts and cleans them, writes cities/world.sounds, and who made them to cities/SOUNDS.md.

  uv run --with numpy --with scipy tools/sound_bake.py --meta FOLDER --raw FOLDER [--wav FOLDER]

meta: FSD50K.metadata.zip of https://zenodo.org/records/4060432, unpacked. Only clips its licence list names CC0 are taken.
"""
import argparse, glob, json, os, struct, urllib.request, wave, zlib

import numpy as np
from scipy.signal import butter, istft, sosfiltfilt, stft

SR = 44100
FROM = "https://huggingface.co/datasets/Fhrozen/FSD50k/resolve/main/clips"
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def clips(meta):
    o = {}
    for part in ("dev", "eval"):
        for k, v in json.load(open(glob.glob(f"{meta}/**/{part}_clips_info_FSD50K.json", recursive=True)[0])).items():
            o[int(k)] = dict(v, part=part)
    return o


def load(i, info, raw):
    if i not in info or "publicdomain/zero" not in info[i]["license"]:
        raise SystemExit(f"{i} is not CC0")
    p = f"{raw}/{i}.wav"
    if not os.path.exists(p):
        urllib.request.urlretrieve(f"{FROM}/{info[i]['part']}/{i}.wav", p)
    with wave.open(p) as w:
        assert (w.getnchannels(), w.getsampwidth(), w.getframerate()) == (1, 2, SR), i
        return np.frombuffer(w.readframes(w.getnframes()), "<i2") / 32768


def clean(x, low):
    """Rumble out; what hisses all the time goes down by up to 14 dB, band by band."""
    x = sosfiltfilt(butter(4, low, "hp", fs=SR, output="sos"), x)
    if len(x) < SR:  # too short to know what is background
        return x
    _, _, z = stft(x, SR, nperseg=1024)
    a = np.abs(z)
    floor = np.quantile(a, 0.1, axis=1, keepdims=True) * 2
    g = np.maximum(1 - (floor / np.maximum(a, 1e-9)) ** 2, 0.2)
    k = np.ones(5) / 5  # over time, or single bins twitter
    g = np.apply_along_axis(lambda q: np.convolve(np.pad(q, 2, mode="edge"), k, "valid"), 1, g)
    return istft(z * g, SR, nperseg=1024)[1][: len(x)]


def cut(x, at, d):
    a = max(0, int(at * SR))
    w = x[a : a + int(d * SR)].copy()
    # it has to sound the moment the game asks, not after the hiss before it
    w = w[max(0, int((np.abs(w) > 0.15 * np.abs(w).max()).argmax()) - SR // 100) :]
    n, m = min(len(w) // 4, 130), min(len(w) // 3, int(0.25 * SR))
    w[:n] *= np.linspace(0, 1, n)
    w[-m:] *= np.cos(np.linspace(0, np.pi / 2, m)) ** 2
    return w


def alike(w, n):
    """The n cuts whose balance of low and high is nearest to what most have, brought the rest of the way: one hollow step among six is heard every time."""
    f = np.fft.rfftfreq(16384, 1 / SR)
    edge = (60, 150, 400, 1000, 3000, 9000)
    mid = np.log([(lo * hi) ** 0.5 for lo, hi in zip(edge, edge[1:])])

    def balance(x):  # dB in each band, all of them together zero
        s = np.abs(np.fft.rfft(x * np.hanning(len(x)), 16384)) ** 2
        q = np.array([s[(f >= lo) & (f < hi)].sum() for lo, hi in zip(edge, edge[1:])])
        return 10 * np.log10(q / q.sum() + 1e-5)

    b = np.array([balance(x) for x in w])
    want = np.median(b, axis=0)
    o = []
    for i in sorted(np.argsort(np.abs(b - want).sum(1))[:n]):
        x = w[i]
        for _ in range(3):  # the bands overlap
            g = np.interp(np.log(np.maximum(np.fft.rfftfreq(len(x), 1 / SR), 1)), mid, np.clip(want - balance(x), -9, 9))
            x = np.fft.irfft(np.fft.rfft(x) * 10 ** (g / 20), len(x))
        m = min(len(x) // 3, 2000)
        x[:60] *= np.linspace(0, 1, 60)
        x[-m:] *= np.cos(np.linspace(0, np.pi / 2, m)) ** 2
        o.append(x)
    return o


def steps(x, n, d, among=0):
    """The n clearest single steps, each from just before its heel; the most alike of so many when among is given."""
    if among:
        return alike(steps(x, among, d), n)
    q = SR // 200
    e = np.sqrt((x[: len(x) // q * q].reshape(-1, q) ** 2).mean(1))
    left, at, gap = e.copy(), [], int(0.3 * 200)
    while len(at) < n and left.max() > e.max() * 0.12:
        i = int(left.argmax())
        s = i
        while s > 0 and i - s < 24 and e[s - 1] > e[i] * 0.12:
            s -= 1
        left[max(0, i - gap) : i + gap] = 0
        if s / 200 + d < len(x) / SR:
            at.append(s / 200 - 0.004)
    if len(at) < n:
        raise SystemExit(f"only {len(at)} steps of {n}")
    return [cut(x, t, d) for t in sorted(at)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--meta", required=True)
    ap.add_argument("--raw", required=True)
    ap.add_argument("--wav", help="also write every cut there, to listen to")
    o = ap.parse_args()
    info, body, used, total = clips(o.meta), b"", {}, 0
    todo = {k: v for k, v in json.load(open(f"{HERE}/tools/sounds.json")).items() if k != "//"}
    for name, r in todo.items():
        done = {}

        def get(i):
            used.setdefault(i, set()).add(name)
            if i not in done:
                done[i] = clean(load(i, info, o.raw), r.get("low", 70))
            return done[i]

        voices = [steps(get(r["steps"][0]), *r["steps"][1:])] if "steps" in r else [[cut(get(i), a, d) for i, a, d in v] for v in r["voices"]]
        takes = len(voices[0])
        assert takes and all(len(v) == takes for v in voices), name
        body += struct.pack("<16sHH", name.encode(), len(voices), takes)
        for n, w in enumerate(w for v in voices for w in v):
            s = np.round(w / np.abs(w).max() * 32000).astype("<i2")
            total += len(s)
            # differences pack better than the samples
            body += struct.pack("<I", len(s)) + np.diff(s, prepend=np.int16(0)).astype("<i2").tobytes()
            if o.wav:
                with wave.open(f"{o.wav}/{name}-{n:02}.wav", "wb") as f:
                    f.setparams((1, 2, SR, 0, "NONE", "")), f.writeframes(s.tobytes())
        print(f"{name:12} {len(voices)} x {takes}")
    z = zlib.compress(body, 9)
    open(f"{HERE}/cities/world.sounds", "wb").write(struct.pack("<4sII", b"GRDS", 1, len(body)) + z)
    with open(f"{HERE}/cities/SOUNDS.md", "w") as f:
        f.write("# Recordings\n\nCut and cleaned by `tools/sound_bake.py` from recordings on freesound.org that their makers gave to everybody (CC0 1.0), fetched from the data set FSD50K. CC0 asks for no credit; here it is, with thanks. Every other sound of the game is calculated, apart from the voices.\n\n## Voices\n\nWhat people say in the street (`voices.sounds`) was written for the game and spoken by ElevenLabs, by ten people who do not exist: `tools/voices.json`. That file is not under the licence of the code: it is part of the game and may be passed on only with it. The game runs without it, then nobody speaks.\n\n## Who made the recordings\n\n| Recording | By | Used for |\n| --- | --- | --- |\n")
        for i in sorted(used):
            t, u = (" ".join(info[i][k].replace("|", "/").split()) for k in ("title", "uploader"))
            f.write(f"| [{t}](https://freesound.org/s/{i}/) | {u} | {', '.join(sorted(used[i])).lower().replace('_', ' ')} |\n")
    print(f"{total / SR:.0f} s, {len(z) / 1e6:.1f} MB, {len(used)} clips")


if __name__ == "__main__":
    main()
