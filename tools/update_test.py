#!/usr/bin/env python3
"""Tries the updater of src/update.h with two small test programs (tools/update_test.cpp as 0.1 and 0.2), a feed on this computer and made up packages.

update_test.py linux|mac|windows <program 0.1> <program 0.2> <work folder> [--dlls folder] [--run wine] [--small folder on a tiny disk]
"""
import argparse, io, json, os, shutil, struct, subprocess, sys, tarfile, threading, time, zipfile, zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

p = argparse.ArgumentParser()
for a in ("system", "one", "two", "work"): p.add_argument(a)
p.add_argument("--dlls"); p.add_argument("--run", default=""); p.add_argument("--small")
A = p.parse_args()
A.work = os.path.abspath(A.work); PROG = {"0.1": os.path.abspath(A.one), "0.2": os.path.abspath(A.two)}
RUN = A.run.split()
EXE = "ForestCity.exe" if A.system == "windows" else "forest-city"
PACK = {"linux": "Forest-City-Linux.tar.gz", "mac": "Forest-City-Mac.zip", "windows": "Forest-City-Windows.zip"}[A.system]
MAC = A.system == "mac"; REAL = sys.platform == "darwin"  # else its way is tried on Linux, with a test program built with UPDATE_APP
TOP = PACK.split(".")[0]
shutil.rmtree(A.work, ignore_errors=True); os.makedirs(A.work)

def tree(d, v):  # what a player unpacks; returns the game's folder, on a Mac the app
    r = f"{d}/Forest City.app" if MAC else d
    c = f"{r}/Contents/Resources" if MAC else r
    x = f"{r}/Contents/MacOS" if MAC else r
    for q in (x, f"{c}/cities", f"{c}/ads", f"{c}/linux/fonts"): os.makedirs(q, exist_ok=True)
    shutil.copy(PROG[v], f"{x}/{EXE}"); os.chmod(f"{x}/{EXE}", 0o755)
    for f in ("cities/london-on.city", "ads/ads.json", "linux/fonts/a.ttf", "LICENSE.txt"): open(f"{c}/{f}", "w").write(f"{f} {v}")
    open(f"{c}/cities/only-{v}.city", "w").write(v)
    open(f"{d}/READ ME FIRST.txt", "w").write(v)
    if A.dlls:
        for f in os.listdir(A.dlls):
            if f.endswith(".dll"): shutil.copy(f"{A.dlls}/{f}", d)
    if A.system == "windows": open(f"{d}/certs.pem", "w").write(v); os.chmod(f"{d}/certs.pem", 0o444)
    if MAC:  # codesign takes no app without this list
        open(f"{r}/Contents/Info.plist", "w").write(f'''<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict><key>CFBundleExecutable</key><string>{EXE}</string><key>CFBundleIdentifier</key><string>ca.forestcity519.updatetest</string>
<key>CFBundleName</key><string>Forest City</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>{v}</string>
<key>CFBundleVersion</key><string>1</string><key>LSMinimumSystemVersion</key><string>11.0</string></dict></plist>
''')
    if REAL:
        q = subprocess.run(["codesign", "--force", "--deep", "-s", "-", r], capture_output=True, text=True)
        if q.returncode: sys.exit(f"codesign: {q.stderr}")
    return r
def exe(r): return f"{r}/Contents/MacOS/{EXE}" if MAC else f"{r}/{EXE}"
def inside(r): return f"{r}/Contents/Resources" if MAC else r

def pack(v):
    d = f"{A.work}/make-{v}/{TOP}"; os.makedirs(d); tree(d, v)
    f = f"{A.work}/{v}-{PACK}"
    if A.system == "linux": subprocess.run(["tar", "-C", os.path.dirname(d), "-czf", f, TOP], check=True)
    elif REAL: subprocess.run(["ditto", "-c", "-k", "--keepParent", d, f], check=True)
    else:
        with zipfile.ZipFile(f, "w", zipfile.ZIP_DEFLATED) as z:
            for r, _, n in os.walk(d):
                z.write(r, os.path.relpath(r, os.path.dirname(d)))
                for q in n: z.write(f"{r}/{q}", os.path.relpath(f"{r}/{q}", os.path.dirname(d)))
    return open(f, "rb").read()

def tool(*a):  # the test program as a tool; its answer
    q = subprocess.run([*RUN, PROG["0.1"], *a], capture_output=True, text=True)
    return q.stdout.strip()
def sign(data, name=PACK, v="0.2"):
    f = f"{A.work}/tosign"; open(f, "wb").write(data)
    return tool("sign", f, name, v)

class Web(BaseHTTPRequestHandler):
    feed, data, how, asked = b"{}", b"", "", []
    def log_message(self, *a): pass
    def do_GET(self):
        W = Web; W.asked.append((self.path, dict(self.headers)))
        if self.path == "/stable.json": return self.out(200, W.feed)
        if W.how == "away" : return self.out(302, b"", "https://example.org/" + PACK)
        if W.how == "on" and self.path.startswith("/first/"): return self.out(302, b"", f"http://127.0.0.1:{PORT}/second/{PACK}")
        if W.how == "round": return self.out(302, b"", f"http://127.0.0.1:{PORT}/first/{PACK}")
        if W.how == "huge":
            self.send_response(200); self.send_header("Content-Length", str(500 << 20)); self.end_headers(); return
        self.out(200, W.data, cut=W.how == "cut", slow=W.how == "slow")
    def out(self, s, b, to=None, cut=False, slow=False):
        self.send_response(s); self.send_header("Content-Length", str(len(b)))
        if to: self.send_header("Location", to)
        self.end_headers()
        try:
            if cut: self.wfile.write(b[:len(b) // 2]); return
            for i in range(0, len(b), 1 << 18):
                self.wfile.write(b[i:i + (1 << 18)])
                if slow: time.sleep(.1)
        except OSError: pass
server = ThreadingHTTPServer(("127.0.0.1", 0), Web); PORT = server.server_address[1]
threading.Thread(target=server.serve_forever, daemon=True).start()

LOG = f"{A.work}/log"
def start(r, finder=False, **env):  # as a double click; waits until the last program in the row has said "end" or was killed
    if os.path.exists(LOG): os.remove(LOG)
    e = {**os.environ, "GRIDLOCK_UPDATES": f"http://127.0.0.1:{PORT}/stable.json", "UPDATE_LOG": LOG, **env}
    if not os.path.exists(exe(r)): return ["no program there"]
    how = ["open", "-n", "-W", *(x for k in ("GRIDLOCK_UPDATES", *env, "UPDATE_LOG") for x in ("--env", f"{k}={e[k]}")), r] if finder else [*RUN, exe(r)]
    q = subprocess.Popen(how, env=e, cwd=A.work, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    t = time.time()
    while time.time() - t < 90:
        s = open(LOG).read().splitlines() if os.path.exists(LOG) else []
        if s and (s[-1] == "end" or s[-1].startswith("killed")): break
        if q.poll() not in (None, 0) and not s: time.sleep(1); s = s or [f"did not start: {q.poll()} {q.stderr.read()[-300:]}"]; break
        time.sleep(.02)
    q.wait(30); q.stderr.close()
    return [x for x in s if x != "end"]

BAD = 0
def ok(what, good, more=""):
    global BAD
    BAD += not good
    print(("ok    " if good else "WRONG ") + what + ("" if good else f"   {more}"), flush=True)
def whole(r, v):  # every file of that version, and nothing left of the work
    c = inside(r)
    try: return all(open(f"{c}/{f}").read() == f"{f} {v}" for f in ("cities/london-on.city", "ads/ads.json", "linux/fonts/a.ttf", "LICENSE.txt")) and \
        open(exe(r), "rb").read()[-200000:] == open(exe_made[v], "rb").read()[-200000:] and [f for f in os.listdir(f"{c}/cities") if f.startswith("only")] == [f"only-{v}.city"]
    except OSError: return False
def tidy(r):  # Windows holds a program for a moment after it has ended, and the one for the test is at its title at once: what it left goes at the next start
    global LATE
    if os.name == "nt" and os.path.exists(work(r)): LATE += 1; time.sleep(4); start(r, UPDATE_NO_LOOK="1")
    return not os.path.exists(work(r))
LATE = 0
def work(r): return f"{os.path.dirname(r)}/.forest-city-update" if MAC else f"{r}/.update"
def offer(data=None, v="0.2", sig=None, how="", where="", **more):
    Web.data = PACKS["0.2"] if data is None else data; Web.how = how; Web.asked = []
    f = {"version": v, "pub_date": "2026-12-24T00:00:00Z", "platforms": {A.system: {"url": f"http://127.0.0.1:{PORT}/{where}{PACK}", "signature": SIG if sig is None else sig}}}
    f.update(more); Web.feed = json.dumps(f).encode()
N = 0
def fresh(v="0.1", at=None):
    global N
    N += 1; d = f"{at or A.work}/player {N}/{TOP}"; os.makedirs(d); r = tree(d, v)
    open(f"{d}/my notes.txt", "w").write("mine")
    if not MAC: os.makedirs(f"{d}/my pictures"); open(f"{d}/my pictures/a.png", "w").write("mine")
    return r
def mine(r):
    d = os.path.dirname(r) if MAC else r
    return open(f"{d}/my notes.txt").read() == "mine" and (MAC or open(f"{d}/my pictures/a.png").read() == "mine")

PACKS = {v: pack(v) for v in PROG}
exe_made = {v: exe(f"{A.work}/make-{v}/{TOP}/Forest City.app" if MAC else f"{A.work}/make-{v}/{TOP}") for v in PROG}
SIG = sign(PACKS["0.2"])
print(f"package {len(PACKS['0.2']) / 1e6:.0f} MB", flush=True)

r = fresh(); offer(where="first/", how="on")
s = start(r, UPDATE_YES="1")
ok("good update", s == ["running 0.1", "offer 0.2", "running 0.2", "no offer"] and whole(r, "0.2") and mine(r) and tidy(r), (s, os.listdir(r)))
ok("says nothing about the player", all(set(h) <= {"Host", "Connection", "User-Agent", "Accept"} and h["User-Agent"] == "forest-city" for _, h in Web.asked), Web.asked)
if REAL: ok("signature of the app holds", subprocess.run(["codesign", "--verify", "--deep", "--strict", r]).returncode == 0)
r = fresh(); offer(); ok("asks first", start(r) == ["running 0.1", "offer 0.2"] and whole(r, "0.1") and [q for q, _ in Web.asked] == ["/stable.json"])
f = json.loads(Web.feed); Web.feed = json.dumps({**{k: f[k] for k in ("version", "pub_date")}, **f["platforms"][A.system]}).encode()
ok("an answer for one system, as from updates.sitetra.com", start(r) == ["running 0.1", "offer 0.2"])

def refused(what, words="sorry", **o):
    r = fresh(); offer(**o); s = start(r, UPDATE_YES="1")
    ok(what, len(s) == (3 if words == "sorry" else 2) and s[-1].startswith(words) and whole(r, "0.1") and not os.path.exists(work(r)) and mine(r), s)
refused("feed with an older version", "no offer", v="0.0.9")
refused("feed with the same version", "no offer", v="0.1.0")
refused("feed with nonsense as version", "no offer", v="9.x")
refused("feed that is empty", "no offer", version=None)
refused("address of a stranger", "no offer", platforms={A.system: {"url": "https://example.org/" + PACK, "signature": SIG}})
refused("another file's name", "no offer", platforms={A.system: {"url": f"http://127.0.0.1:{PORT}/x.zip", "signature": SIG}})
refused("one byte changed", data=PACKS["0.2"][:-9] + bytes([PACKS["0.2"][-9] ^ 1]) + PACKS["0.2"][-8:])
refused("signature broken", sig=SIG[:120] + ("A" if SIG[120] != "A" else "B") + SIG[121:])
refused("no signature", sig="")
refused("old package signed as 0.1, feed says 0.2", data=PACKS["0.1"], sig=sign(PACKS["0.1"], v="0.1"))
refused("our signature for another file name", sig=sign(PACKS["0.2"], name="Forest-City-Other.zip"))
refused("cut download", how="cut")
refused("sent on to a stranger", how="away")
refused("sent round in circles", how="round")
refused("too big", how="huge")
server_feed = Web.feed; r = fresh(); offer(); Web.feed = b"<html>"; ok("feed is no feed", start(r)[-1:] == ["no offer"])
r = fresh(); e = {"GRIDLOCK_UPDATES": "http://127.0.0.1:1/x"}; ok("offline", start(r, **e)[-1:] == ["no offer"])
r = fresh(); offer(how="slow"); s = start(r, UPDATE_YES="1", UPDATE_CANCEL="1"); ok("cancelled", s[-1] == "cancelled" and whole(r, "0.1") and not os.path.exists(work(r)), s)

# ---- killed at every step, then a double click ----
for who in ("fetch", "install"):
    n = 0
    while True:
        n += 1
        r = fresh(); offer(); s = start(r, UPDATE_YES="1", UPDATE_DIE=f"{who}:{n}")
        if not s[-1].startswith("killed"): break
        t = start(r, UPDATE_NO_LOOK="1"); v = t[-1].split()[-1]
        u = start(r, UPDATE_NO_LOOK="1")
        ok(f"killed at {who} {n}: starts as {v}", t == [f"running {v}"] and u == t and whole(r, v) and mine(r) and tidy(r) and (who == "fetch" or v == "0.2"), (s, t, u))
    if who == "install" and not MAC: ok("killed at more than ten steps", n > 10, n)
# ---- the new one never reaches the title ----
r = fresh(); offer(); s = start(r, UPDATE_YES="1", UPDATE_BAD="0.2"); t = start(r, UPDATE_BAD="0.2"); u = start(r, UPDATE_BAD="0.2")
ok("a version that does not work goes back by itself", s[-1] == t[-1] == "falls over" and "running 0.1" in u and whole(r, "0.1") and mine(r), (s, t, u))
ok("and is not offered again", start(r) == ["running 0.1", "no offer"], os.listdir(r))
if not MAC:  # on the way back, too
    n = 0
    while True:
        n += 1
        r = fresh(); offer(); start(r, UPDATE_YES="1", UPDATE_BAD="0.2"); start(r, UPDATE_BAD="0.2"); s = start(r, UPDATE_BAD="0.2", UPDATE_DIE=f"install:{n}")
        if not s[-1].startswith("killed"): break
        t = start(r, UPDATE_NO_LOOK="1"); ok(f"killed at {n} on the way back", t == ["running 0.1"] and whole(r, "0.1") and mine(r), (s, t))
if A.system != "windows":  # a new version this system cannot even load
    good, PROG["0.2"] = PROG["0.2"], f"{A.work}/broken"; open(PROG["0.2"], "wb").write(open(good, "rb").read()[:5000])
    if not REAL: shutil.rmtree(f"{A.work}/make-0.2"); z = pack("0.2"); exe_made["0.2"] = good; refused("a new version that does not run here", data=z, sig=sign(z))  # codesign takes no such program
    PROG["0.2"] = good
if not MAC:
    for n in (1, 3, 4, 7):  # cut off, and then the one that puts it in is gone or ruined: back to what was there
        r = fresh(); offer(); start(r, UPDATE_YES="1", UPDATE_DIE=f"install:{n}"); time.sleep(3 if os.name == "nt" else 0); open(f"{r}/.update/new/{EXE}", "wb").write(b"no program")
        s = [start(r, UPDATE_NO_LOOK="1") for _ in range(4)]; c = open(f"{r}/cities/london-on.city").read()
        ok(f"cut off at {n}, and new/ ruined", s[-1] == ["running 0.1"] and whole(r, "0.1") and mine(r) and tidy(r), (s, c))
    r = fresh(); offer(); start(r, UPDATE_YES="1", UPDATE_DIE="install:1"); time.sleep(3 if os.name == "nt" else 0); os.remove(f"{r}/.update/put/{EXE}")
    ok("a virus scanner takes the program out of put/", start(r, UPDATE_NO_LOOK="1") == ["running 0.2"] and whole(r, "0.2"))
r = fresh(); offer(how="slow"); e = {**os.environ, "GRIDLOCK_UPDATES": f"http://127.0.0.1:{PORT}/stable.json"}
a = subprocess.Popen([*RUN, exe(r)], env={**e, "UPDATE_LOG": LOG + "2", "UPDATE_YES": "1"}, cwd=A.work, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
while len(Web.asked) < 2: time.sleep(.01)
s = [start(r, UPDATE_NO_LOOK="1"), start(r, UPDATE_YES="1")]; a.wait(60); time.sleep(3 if RUN else .5); t = open(LOG + "2").read().split("\n")
ok("two copies of the game at once", s[0] == ["running 0.1"] and s[1][-1].startswith("sorry: Another copy") and "running 0.2" in t and whole(r, "0.2"), (s, t))

# ---- places where it cannot be ----
if os.name == "posix" and not RUN and os.getuid():
    r = fresh(); offer(); d = os.path.dirname(r) if MAC else r; os.chmod(d, 0o555); s = start(r, UPDATE_YES="1"); os.chmod(d, 0o755)
    ok("folder that may not be written: only says where", s[-1].startswith("but: ") and whole(r, "0.1"), s)
if REAL:  # as a player has it: from a browser, let through once, in Applications, started by the Finder and not by a terminal with rights of its own
    print("note: macOS", subprocess.run(["sw_vers", "-productVersion"], capture_output=True, text=True).stdout.strip(), subprocess.run(["csrutil", "status"], capture_output=True, text=True).stdout.strip())
    for flag in ("", "01c3"):  # 0100 in it: moved there by hand, which is what a drag with the Finder leaves
        d = "/Applications/Forest City.app"; shutil.rmtree(d, ignore_errors=True); shutil.copytree(fresh(), d)
        if flag: subprocess.run(["xattr", "-r", "-w", "com.apple.quarantine", f"{flag};676b0000;Safari;", d], check=True)
        offer(); s = start(d, finder=True, UPDATE_YES="1"); left = os.path.exists(work(d))
        print(f"note: in Applications{', from a browser' if flag else ''}: {s}, old one {'still there' if left else 'gone'}")
        ok("in Applications" + (", from a browser" if flag else ""), not left and (whole(d, "0.2") if "running 0.2" in s else whole(d, "0.1") and s[-1].startswith(("sorry: The Mac", "but:"))), s)
        shutil.rmtree(d, ignore_errors=True)
    dl = os.path.expanduser("~/Downloads/fc-test"); shutil.rmtree(dl, ignore_errors=True); os.makedirs(dl); d = f"{dl}/Forest City.app"; shutil.copytree(fresh(), d)
    subprocess.run(["xattr", "-r", "-w", "com.apple.quarantine", "00c3;676b0000;Safari;", d], check=True)  # let through, but never moved: the system runs it from its hidden place
    offer(); s = start(d, finder=True, UPDATE_YES="1"); print("note: started in Downloads:", s); ok("started in Downloads: told to move it", s[-1].startswith("but: Close the game and move") and whole(d, "0.1"), s); shutil.rmtree(dl)
    img = f"{A.work}/t.dmg"; subprocess.run(["hdiutil", "create", "-quiet", "-volname", "FC Test", "-srcfolder", os.path.dirname(fresh()), img], check=True); subprocess.run(["hdiutil", "attach", "-quiet", "-nobrowse", img], check=True)
    d = "/Volumes/FC Test/Forest City.app"; offer(); s = start(d, finder=True, UPDATE_YES="1"); print("note: started in the disk image:", s); ok("started in the disk image: told to move it", s[-1].startswith("but: Close the game and move"), s); subprocess.run(["hdiutil", "detach", "-quiet", "-force", "/Volumes/FC Test"])
if MAC:
    d = f"{A.work}/AppTranslocation/x/d"; os.makedirs(d); r = tree(d, "0.1"); offer(); s = start(r, UPDATE_YES="1"); ok("hidden place of a quarantined app", "Applications folder" in s[-1], s)
if A.small:
    shutil.rmtree(f"{A.small}/player", ignore_errors=True)
    for f in os.listdir(A.small): shutil.rmtree(f"{A.small}/{f}")
    r = fresh(at=A.small); free = shutil.disk_usage(A.small).free; offer(); k = 0
    for left in range(int(free * .9), 0, -max(1, int(free // 12))):  # full at a different moment each time
        with open(f"{A.small}/fill", "wb") as f: f.write(b"x" * (free - left))
        s = start(r, UPDATE_YES="1")
        if s[-1].startswith("sorry: There is not enough room"): k += 1
        elif "running 0.2" in s: shutil.rmtree(os.path.dirname(r)); os.remove(f"{A.small}/fill"); r = fresh(at=A.small); continue
        if not whole(r, "0.1") or os.path.exists(work(r)): ok(f"full disk, {left >> 20} MB left", False, s); break
        os.remove(f"{A.small}/fill")
    ok(f"full disk ({k} times, at different moments)", k > 1)

# ---- tricks in the package ----
def tricky(what, build, good=False):
    b = io.BytesIO(); tarred = A.system == "linux"; f = f"{A.work}/trick" + (".tar.gz" if tarred else ".zip"); build(b); open(f, "wb").write(b.getvalue())
    d = f"{A.work}/trick dir/in"; shutil.rmtree(os.path.dirname(d), ignore_errors=True); os.makedirs(d)
    s = tool("unpack", f, d); out = [q for q in os.listdir(os.path.dirname(d)) if q != "in"]
    ok("package: " + what, s == ("unpacked" if good else "refused") and not out and not os.path.exists("/tmp/evil-fc"), (s, out))
def entries(*names):
    def b(o):
        if A.system == "linux":
            with tarfile.open(fileobj=o, mode="w:gz") as t:
                for n in names: i = tarfile.TarInfo(n); i.size = 2; t.addfile(i, io.BytesIO(b"hi"))
        else:
            with zipfile.ZipFile(o, "w") as z:
                for n in names: z.writestr(n, "hi")
    return b
def link(kind):
    def b(o):
        if A.system == "linux":
            with tarfile.open(fileobj=o, mode="w:gz") as t: i = tarfile.TarInfo("T/l"); i.type = kind; i.linkname = "../../x"; t.addfile(i)
        else:
            with zipfile.ZipFile(o, "w") as z: i = zipfile.ZipInfo("T/l"); i.create_system = 3; i.external_attr = 0o120777 << 16; z.writestr(i, "../../x")
    return b
tricky("a plain one", entries("T/a", "T/b/c"), True)
for n in ("T/../../x", "../x", "T/..", "/tmp/evil-fc", "T//x", "T/./x", "T/a:b", "T/a\\..\\..\\x", "T/x.", "T/x ", "C:/x", "T"): tricky(repr(n), entries(n))
tricky("two top folders", entries("T/a", "U/a")); tricky("the same name twice", entries("T/a", "T/a"))
tricky("a link", link(tarfile.SYMTYPE)); 
if A.system == "linux":
    tricky("a hard link", link(tarfile.LNKTYPE)); tricky("a device", link(tarfile.CHRTYPE))
    def short(o): b = io.BytesIO(); entries("T/a", "T/b")(b); o.write(b.getvalue()[:-12])
    tricky("cut short", short)
else:
    def lies(o):
        b = io.BytesIO()
        with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED) as z: z.writestr("T/a", "h" * 5000)
        d = bytearray(b.getvalue()); c = d.rfind(b"PK\1\2"); d[c + 24:c + 28] = struct.pack("<I", 10); o.write(d)
    tricky("longer than it says", lies)
if LATE: print(f"note: {LATE} times the old files went only at the next start")
print("all as it should be" if not BAD else f"{BAD} WRONG"); server.shutdown(); sys.exit(BAD > 0)
