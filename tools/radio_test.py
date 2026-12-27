#!/usr/bin/env python3
"""radio_test.py PROGRAM: four seconds of every station of cities/london-on.radio, asked for as src/live_radio.h does. Fails when more than two of them say nothing: one is off the air now and then.
Some let in Canada only (Corus answers 404, Bell 403): from abroad, as on the computers of GitHub, a refusal counts as an answer as long as five others play."""
import re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ask = re.search(r"radioProgram\(\)\.c_str\(\), (.*?), url\.c_str\(\), (.*?), nullptr\}", open("src/live_radio.h", encoding="utf-8").read())
before, after = (re.findall(r'"([^"]*)"', s) for s in ask.groups())


def play(l):
    name, _, url = [s.strip() for s in l.split("|")]
    try: p = subprocess.run([sys.argv[1], *before, url, "-t", "4", *after], stdin=subprocess.DEVNULL, capture_output=True, timeout=60)
    except subprocess.TimeoutExpired: return name, 0, "no end"
    return name, len(p.stdout) / 8 / 44100, "" if p.stdout else p.stderr.decode("utf-8", "replace")[-200:].replace("\n", " ")


with ThreadPoolExecutor(6) as ex: got = [*ex.map(play, [l for l in open("cities/london-on.radio", encoding="utf-8") if "|" in l and l[0] != "#"])]
no = lambda why: re.search(r"Server returned (403|404|451)", why) is not None
for name, secs, why in got: print(f"{'ok' if secs > 3 else 'REFUSED' if no(why) else 'NOTHING'} {name}: {secs:.1f} s {why}")
sys.exit(sum(s <= 3 and not no(w) for _, s, w in got) > 2 or sum(s > 3 for _, s, _ in got) < 5)
