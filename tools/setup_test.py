#!/usr/bin/env python3
"""Tries the Windows setup (windows/setup.nsi) on Windows or in wine, with the small ones of tools/setup_test.sh: install, update, install over it, uninstall.

setup_test.py <folder build/setup-test> [--run wine]      It uses the real places of this user: not for a computer where Forest City is installed.
"""
import argparse, json, os, shutil, subprocess, sys, threading, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
p = argparse.ArgumentParser(); p.add_argument("made"); p.add_argument("--run", default=""); A = p.parse_args()
RUN = A.run.split(); M = os.path.abspath(A.made)
def sh(*a, **k): return subprocess.run([*RUN, *a], capture_output=True, text=True, errors="replace", **k)
def go(*a): return subprocess.run([*RUN, *a], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)  # a setup. No pipes: wine keeps them open
def place(name):  # of Windows, as this system reads it
    v = sh("cmd", "/c", f"echo %{name}%").stdout.strip()
    return subprocess.run(["winepath", "-u", v], capture_output=True, text=True).stdout.strip() if RUN else v
LOCAL, ROAM, HOME = (place(n) for n in ("LOCALAPPDATA", "APPDATA", "USERPROFILE"))
AT = f"{LOCAL}/Programs/Forest City"; EXE = f"{AT}/ForestCity.exe"; SAVES = [f"{LOCAL}/Forest City/london-on/{f}" for f in ("game1.txt", "game5.txt", "online.1a2b3c4d.txt", "save.txt", "kept/deleted-1-00.txt")]
MENU = f"{ROAM}/Microsoft/Windows/Start Menu/Programs/Forest City.lnk"
KEY = r"HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\Forest City"
if os.path.exists(AT) or os.path.exists(f"{LOCAL}/Forest City"): sys.exit("Forest City is on this computer: not here")
def desk():
    v = sh("reg", "query", r"HKCU\Software\Microsoft\Windows\CurrentVersion\Explorer\Shell Folders", "/v", "Desktop").stdout.split("REG_SZ")[-1].strip()
    return subprocess.run(["winepath", "-u", v], capture_output=True, text=True).stdout.strip() if RUN else v
ICON = f"{desk()}/Forest City.lnk"
def listed(v="DisplayVersion"):
    s = sh("reg", "query", KEY, "/v", v).stdout
    return s.split("REG_SZ")[1].strip() if "REG_SZ" in s else None
BAD = 0
def ok(what, good, more=""):
    global BAD
    BAD += not good; print(("ok    " if good else "WRONG ") + what + ("" if good else f"   {more}"), flush=True)
def until(f, secs=60):
    t = time.time()
    while time.time() - t < secs:
        if f(): return True
        time.sleep(.2)
    return False
def holds(v):
    try: return all(open(f"{AT}/{f}").read().strip() == f"{f} {v}" for f in ("cities/london-on.city", "ads/ads.json", "linux/fonts/a.ttf", "LICENSE.txt")) and open(EXE, "rb").read() == open(f"{M}/fc{v[-1]}.exe", "rb").read() \
        and [f for f in os.listdir(f"{AT}/cities") if f.startswith("only")] == [f"only-{v}.city"]
    except OSError: return False

pack = open(f"{M}/Forest-City-Windows.zip", "rb").read()
sig = sh(f"{M}/1/Forest-City-Windows/ForestCity.exe", "sign", f"{M}/Forest-City-Windows.zip", "Forest-City-Windows.zip", "0.2").stdout.strip()
class Web(BaseHTTPRequestHandler):
    def log_message(self, *a): pass
    def do_GET(self):
        b = pack if self.path.endswith(".zip") else json.dumps({"version": "0.2", "platforms": {"windows": {"url": f"http://127.0.0.1:{PORT}/Forest-City-Windows.zip", "signature": sig}}}).encode()
        self.send_response(200); self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)
server = ThreadingHTTPServer(("127.0.0.1", 0), Web); PORT = server.server_address[1]; threading.Thread(target=server.serve_forever, daemon=True).start()
LOG = f"{M}/log"
def play(**env):
    if os.path.exists(LOG): os.remove(LOG)
    q = subprocess.Popen([*RUN, EXE], env={**os.environ, "GRIDLOCK_UPDATES": f"http://127.0.0.1:{PORT}/stable.json", "UPDATE_LOG": LOG, **env}, cwd=M, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if "UPDATE_STAY" in env: until(lambda: os.path.exists(LOG)); return q
    until(lambda: os.path.exists(LOG) and open(LOG).read().endswith("end\n"), 90); q.wait(30); time.sleep(1)
    return open(LOG).read().split("\n")[:-2]

os.makedirs(os.path.dirname(SAVES[-1])); [open(f, "w").write("mine") for f in SAVES]
r = go(f"{M}/setup-big.exe", "/S"); ok("without room it says so and leaves nothing", r.returncode == 5 and not os.path.exists(AT) and listed() is None, r.returncode)
r = go(f"{M}/setup1.exe", "/S")
ok("silent install", r.returncode == 0 and holds("0.1") and os.path.exists(MENU) and not os.path.exists(ICON) and listed() == "0.1", (r.returncode, listed(), MENU))
print("note: Apps shows", [listed(n) for n in ("DisplayName", "DisplayVersion", "Publisher", "UninstallString")])
r = go(f"{M}/setup1.exe", "/S", "/DESKTOP"); ok("again, with an icon on the desktop", r.returncode == 0 and os.path.exists(ICON), ICON)
s = play(UPDATE_YES="1")
if os.path.exists(f"{AT}/.update"): time.sleep(4); print("note: the old files went only at the next start"); play()  # Windows still held them
ok("update from its new home", s == ["running 0.1", "offer 0.2", "running 0.2", "no offer"] and holds("0.2") and os.path.exists(f"{AT}/Uninstall.exe") and os.path.exists(f"{AT}/new-in-0.2.txt") and not os.path.exists(f"{AT}/.update"), s)
ok("Apps shows the new version", listed() == "0.2", listed())
r = go(f"{M}/setup1.exe", "/S"); ok("an older setup does not go over it", r.returncode == 3 and holds("0.2"), r.returncode)
q = play(UPDATE_STAY="1")
r = go(f"{M}/setup2.exe", "/S"); u = go(f"{AT}/Uninstall.exe", "/S"); time.sleep(3)
ok("while the game runs neither setup nor uninstall touch it", r.returncode == 2 and holds("0.2") and listed() == "0.2", (r.returncode, listed()))
q.kill(); q.wait(30); time.sleep(1)
os.remove(f"{AT}/zlib1.dll"); open(f"{AT}/cities/london-on.city", "w").write("broken"); os.makedirs(f"{AT}/.update/new"); open(f"{AT}/.update/ready", "w").write("new")
r = go(f"{M}/setup2.exe", "/S"); ok("install over a broken one", r.returncode == 0 and holds("0.2") and os.path.exists(f"{AT}/zlib1.dll") and not os.path.exists(f"{AT}/.update"), r.returncode)
ok("and it starts", play() == ["running 0.2", "no offer"])
other = f"{HOME}/other"; os.makedirs(other); shutil.copy(f"{AT}/Uninstall.exe", other); open(f"{other}/letter.txt", "w").write("mine")
go(f"{other}/Uninstall.exe", "/S"); gone = until(lambda: not os.path.exists(AT))
ok("an uninstaller somebody has moved leaves that folder alone", gone and open(f"{other}/letter.txt").read() == "mine")
go(f"{M}/setup1.exe", "/S", "/DESKTOP"); play(UPDATE_YES="1"); open(f"{AT}/something.txt", "w").write("x")
go(f"{AT}/Uninstall.exe", "/S"); gone = until(lambda: not os.path.exists(AT) and listed() is None)
ok("uninstall after an update: nothing left", gone and not os.path.exists(MENU) and not os.path.exists(ICON), os.listdir(AT) if os.path.exists(AT) else "")
ok("the saved games are still there", all(open(f).read() == "mine" for f in SAVES))
shutil.rmtree(other); shutil.rmtree(f"{LOCAL}/Forest City")
print("all as it should be" if not BAD else f"{BAD} WRONG"); server.shutdown(); sys.exit(BAD > 0)
