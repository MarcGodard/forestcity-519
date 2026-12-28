#!/usr/bin/env python3
"""The voices of the street: every line of src/street_talk.inc read by the people of tools/voices.json into cities/voices.sounds.

  uv run --with numpy --with scipy tools/voice_bake.py make FOLDER [most characters]   asks ElevenLabs for what is not in FOLDER yet (the owner's key, ~/.config/forest-city/elevenlabs.key)
  uv run --with numpy --with scipy tools/voice_bake.py pack FOLDER                      cuts, levels and packs what is there

FOLDER keeps every clip that was paid for: not in git, never delete it. The clips are not under the licence of the code, see cities/SOUNDS.md.
"""
import base64, json, os, random, struct, subprocess, sys, urllib.error, urllib.request
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from voices_lines import HERE, lines, moods

RATE = 22050


def ask(path, body, raw=False):
    key = open(os.path.expanduser("~/.config/forest-city/elevenlabs.key")).read().strip()
    q = urllib.request.Request("https://api.elevenlabs.io" + path, json.dumps(body).encode(), {"xi-api-key": key, "Content-Type": "application/json"})
    try:
        with urllib.request.urlopen(q, timeout=90) as f:
            b = f.read()
            return b if raw else json.loads(b)
    except urllib.error.HTTPError as e:
        raise RuntimeError(f"{e.code} " + e.read().decode(errors="replace").replace(key, "***")[:300])


def fnv(s):  # as Voices::hash in src/voices.h
    h = 2166136261
    for c in s.encode():
        h = (h ^ c) * 16777619 & 0xFFFFFFFF
    return h


def plan(cast):
    """[(voice, list, text, how)], what matters most first. The same every time, so nothing is paid for twice."""
    names, all_, out = list(cast["voices"]), lines(), []
    rng = random.Random(519)
    turn = 0

    def deal(name, copies):
        nonlocal turn
        for t in all_[name]:
            for _ in range(copies):  # one after the other through the cast, men and women in turn
                out.append((order[turn % len(order)], name, t, cast["how"].get(name, "")))
                turn += 1

    men, women = [n for n in names if not cast["voices"][n]["fem"]], [n for n in names if cast["voices"][n]["fem"]]
    rng.shuffle(men), rng.shuffle(women)
    order = [n for p in zip(men, women) for n in p]
    for n in names:
        out += [(n, "SHOUT", t, "[shouting]") for t in cast["shout"]] + [(n, "SCREAM", cast["scream"].split("] ")[1], cast["scream"].split("] ")[0] + "]")]
    for name in cast["often"]:
        deal(name, 3)
    for name in all_:
        if name not in cast["often"] and name not in cast["last"]:
            deal(name, 1)
    for name in cast["last"]:
        deal(name, 1)
    turn = 0  # after all that is paid for, so that nothing above changes hands
    for mood, l in moods().items():
        for t in l:
            for _ in range(3):
                out.append((order[turn % len(order)], mood, t, cast["how"].get(mood, "")))
                turn += 1
    return out


def make(folder, most):
    cast = json.load(open(f"{HERE}/tools/voices.json"))
    ids = {}
    for n, v in cast["voices"].items():
        f = f"{folder}/{n}.json"
        if not os.path.exists(f):
            r = ask("/v1/text-to-voice/design?output_format=mp3_44100_128", {"voice_description": v["about"], "text": v["try"], "model_id": "eleven_ttv_v4"})
            for i, p in enumerate(r["previews"]):
                open(f"{folder}/{n}-preview{i}.mp3", "wb").write(base64.b64decode(p["audio_base_64"]))
            c = ask("/v1/text-to-voice", {"voice_name": f"FC {n}", "voice_description": v["about"], "generated_voice_id": r["previews"][0]["generated_voice_id"]})
            json.dump({"voice_id": c["voice_id"], "others": [p["generated_voice_id"] for p in r["previews"][1:]]}, open(f, "w"))
        ids[n] = json.load(open(f))["voice_id"]
    todo, spent = [], 0
    for q in plan(cast):
        f = f"{folder}/{q[0]}-{fnv(q[2]):08x}.mp3"
        text = f"{q[3]} {q[2]}".strip()
        if os.path.exists(f) or spent + len(text) > most:
            continue
        spent += len(text)
        todo.append((f, ids[q[0]], text))
    print(f"{len(todo)} clips, {spent} characters")
    stop = []

    def one(q):
        if stop:
            return
        try:
            b = ask(f"/v1/text-to-speech/{q[1]}?output_format=mp3_44100_128", {"text": q[2], "model_id": cast["model"], "seed": 7, "voice_settings": {"stability": 0.4}}, raw=True)
            open(q[0] + ".part", "wb").write(b)
            os.replace(q[0] + ".part", q[0])
        except Exception as e:
            stop.append(str(e))

    with ThreadPoolExecutor(3) as p:
        list(p.map(one, todo))
    print("stopped: " + stop[0] if stop else "all there")


STEP = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767]
MOVE = [-1, -1, -1, -1, 2, 4, 6, 8]


def adpcm(x):
    """IMA ADPCM, 4 bits a sample, low half first; begins at 0 with step 0."""
    out, last, ix, half = bytearray(), 0, 0, None
    for s in x.tolist():
        st, d, c = STEP[ix], s - last, 0
        if d < 0:
            c, d = 8, -d
        g = st >> 3
        for bit, part in ((4, st), (2, st >> 1), (1, st >> 2)):
            if d >= part:
                c, d, g = c | bit, d - part, g + part
        last = max(-32768, min(32767, last - g if c & 8 else last + g))
        ix = max(0, min(88, ix + MOVE[c & 7]))
        if half is None:
            half = c
        else:
            out.append(half | c << 4)
            half = None
    if half is not None:
        out.append(half)
    return bytes(out)


def pack(folder):
    import numpy as np
    from scipy.signal import butter, sosfilt

    cast = json.load(open(f"{HERE}/tools/voices.json"))
    names = list(cast["voices"])
    todo = []
    some = {t[1:] for v in lines(True).values() for t in v if t[0] in "*+"}  # only for cold or warm days
    for q in plan(cast):
        f = f"{folder}/{q[0]}-{fnv(q[2]):08x}.mp3"
        if os.path.exists(f):
            todo.append((names.index(q[0]), q[1], q[2], f))

    def one(q):
        b = subprocess.run(["ffmpeg", "-v", "error", "-i", q[3], "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"], capture_output=True, check=True).stdout
        x = sosfilt(butter(2, 90, "hp", fs=RATE, output="sos"), np.frombuffer(b, "<i2") / 32768)
        n = RATE // 100
        e = np.sqrt((x[: len(x) // n * n].reshape(-1, n) ** 2).mean(1))
        on = np.where(e > e.max() * 0.02)[0]
        x = x[max(0, on[0] - 2) * n : (on[-1] + 6) * n].copy()
        x[-n * 3 :] *= np.linspace(1, 0, min(len(x), n * 3))
        k = RATE // 8
        loud = np.sqrt((np.pad(x, (0, -len(x) % k)).reshape(-1, k) ** 2).mean(1)).max()
        x = x * min(0.16 / loud, 0.95 / np.abs(x).max())
        s = np.round(x * 32767).astype(int)
        return struct.pack("<BBHII", q[0], {"SHOUT": 1, "SCREAM": 2}.get(q[1], 3 if q[1] in ("L_CHAT", "L_PHONE", "L_BIZ") and q[2] not in some else 0), 0, fnv(q[2]), len(s)) + adpcm(s), len(s)

    with ThreadPoolExecutor(6) as p:
        done = list(p.map(one, todo))
    head = b""
    for n in names:
        v = cast["voices"][n]
        head += struct.pack("<16sBxxxffff", n.encode(), v["fem"], *v["age"], *v["skin"])
    body = head + b"".join(b for b, _ in done)
    open(f"{HERE}/cities/voices.sounds", "wb").write(struct.pack("<4sIII", b"GRDV", 1, len(names), len(done)) + body)
    print(f"{len(done)} clips, {sum(n for _, n in done) / RATE:.0f} s, {len(body) / 1e6:.1f} MB, longest {max(n for _, n in done) / RATE:.1f} s")


if __name__ == "__main__":
    make(sys.argv[2], int((sys.argv[3:] or [10**9])[0])) if sys.argv[1] == "make" else pack(sys.argv[2])
