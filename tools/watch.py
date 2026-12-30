"""What somebody who plays sees and where, from the log of GRIDLOCK_WATCH=DIR (src/devwatch.h).

  python3 tools/watch.py DIR            the newest second: place, picture, who is near
  python3 tools/watch.py DIR 20         the last 20 seconds, a line each
  python3 tools/watch.py DIR jumps      sudden jumps of colour: place, colour before and after, pictures
  python3 tools/watch.py DIR stuck      people who run on the spot
"""
import json, os, sys

MODE = "walk go act sit stand flee cower gawk fight dive down chase".split()


def rows(d):
    for l in open(os.path.join(d, "log.jsonl"), errors="replace"):
        try: yield json.loads(l)
        except ValueError: pass  # the line that is being written


def brief(r):
    return f"{r['at']}  {r['street'] or '-'}  x {r['x']:.1f} y {r['y']:.1f} z {r['z']:.1f} yaw {r['yaw']}  {r['kmh']} km/h  mode {r['mode']}  hour {r['hour']:.2f}  mean {r['mean']}  {r['pic']}"


def main():
    if len(sys.argv) < 2: sys.exit(__doc__)
    d, what = sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else ""
    all_ = [r for r in rows(d) if r["kind"] != "start"]
    if not all_: sys.exit("nothing yet")
    if what == "jumps":
        last = None
        for r in all_:
            if r["kind"] == "jump":
                print(brief(r), "before", last and last["mean"], "lights", r["lights"], "beacons", r["beacons"])
            last = r
    elif what == "stuck":
        slow = {}
        for r in all_:
            for q in r["people"]:
                n = slow[q[0]] = slow.get(q[0], 0) + 1 if q[8] > .5 and q[6] < .1 else 0  # wants to go and does not
                if n == 3: print(brief(r), "who", q[0], MODE[q[5]] if q[5] < len(MODE) else q[5], "at", q[1:4])
    elif what.isdigit():
        for r in [r for r in all_ if r["kind"] == "second"][-int(what):]: print(brief(r))
    else:
        r = all_[-1]
        print(brief(r))
        for k in ("eye", "look", "people", "birds", "lights", "beacons"): print(k, r[k])


main()
