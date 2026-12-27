#!/usr/bin/env python3
"""What the log of slow pictures says (GRIDLOCK_SLOWLOG=FILE, src/slowlog.h): how smooth it was, where it was slow and why.

  python3 tools/slow.py FILE [how many places]
"""
import collections, json, sys


def why(q):
    if q["cpu"] < 0.6 * q["ms"] and q["card"] < 0.6 * q["ms"]:
        return "neither: another program, the driver or the screen"
    if q["card"] >= q["cpu"]:
        return "graphics card"
    return "processor: " + ", ".join(f"{n} {v:.0f} ms" for n, v in q["parts"][:2]) if q["parts"] else "processor"


def main():
    rows = []
    for l in open(sys.argv[1]):
        try:
            rows.append(json.loads(l))
        except ValueError:
            pass  # the last line of a game that was stopped
    most = int((sys.argv[2:] or [12])[0])
    minutes, slow, stumble = ([q for q in rows if q["kind"] == k] for k in ("minute", "slow", "stumble"))
    starts = [q for q in rows if q["kind"] == "start"]
    print(f"{len(starts)} starts, last {starts[-1]['at']} ({starts[-1]['build']})" if starts else "no start")
    if minutes:
        m = sorted(q["median"] for q in minutes)[len(minutes) // 2]
        w = max(minutes, key=lambda q: q["slow5"])
        print(f"{len(minutes)} minutes played, typical picture {m:.1f} ms ({1000 / m:.0f} a second), worst minute {w['at'][11:16]}: one in twenty over {w['slow5']:.0f} ms")
        for k, name in enumerate(("SMOOTH", "SHARP", "FAST, SOFTER")):
            if of := [q for q in minutes if q.get("set") == k]:
                print(f"    Picture {name}: {len(of)} minutes, {sum(q['n'] for q in of) / len(of) / 60:.0f} pictures a second, sharpness {sum(q['sharp'] for q in of) / len(of):.2f}")
    print(f"{len(slow)} slow stretches of 2 s, {len(stumble)} stumbles")
    for name, what in (("SLOW STRETCHES", slow), ("STUMBLES", stumble)):
        by = collections.defaultdict(list)
        for q in what:
            by[q["street"] or q["area"], round(q["x"] / 150), round(q["z"] / 150)].append(q)
        if by:
            print(f"\n{name}, by place")
        for (street, *_), v in sorted(by.items(), key=lambda kv: -sum(q["ms"] for q in kv[1]))[:most]:
            q = max(v, key=lambda q: q["ms"])
            reasons = collections.Counter(why(p) for p in v).most_common(1)[0][0]
            print(f"  {len(v):3} x  {street}, {q['area']} ({q['x']}, {q['z']}, looking {q['yaw']})  worst {q['ms']:.0f} ms  {q['how']} {q['kmh']} km/h, {q['people']} people, {q['cars']} cars, {q['hour']:.0f}:00"
                  + (", rain" if q["rain"] > 0.05 else "") + (", snow" if q["snow"] > 0.3 else "") + f", sharpness {q['sharp']:.2f}, load {q['load']:.0f}")
            print(f"         {reasons}")


if __name__ == "__main__":
    main()
