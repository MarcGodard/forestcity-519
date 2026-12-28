#!/usr/bin/env python3
"""Split function and global-data definitions out of src/*.h (and their .inc bodies).

Why clang-move alone cannot do this job: clang-move moves whole classes or whole free
declarations. Inline member-function bodies, static free functions, and C++17 `static
inline` data stay inside the header, and its class mover also rewrites old_cc. This tool
therefore runs clang-move (--dump_decls) over every src/*.h to inventory what clang-move
itself sees, and uses libclang's C++ AST to move what clang-move leaves behind:

  - non-template, non-constexpr member function bodies become out-of-line definitions;
  - non-static and static free function definitions become declarations + definitions;
  - namespace-scope and non-constexpr static member data become extern/static declarations
    in headers with one definition in a .cpp (preserving initializer and array bounds);
  - class/struct/enum layouts, typedefs, templates, constexpr functions, default arguments,
    macros, and constant scalar initializers stay in headers where C++ requires them.

Original file positions (and line numbers below edits) are preserved. `math.h`, `cost.h`
and `plat_pad.h` keep their tiny hot-path / platform inline functions. macOS's Window and
pad implementation headers are handled separately by the caller (inlined into a .cpp).

Memory and resume rules:
  - clang-move and libclang AST collection each run in separate child processes with RSS and
    wall-time caps (default: <=2 clang-move jobs of 2 GB each; libclang child capped at 16 GB).
    Exiting a child returns its whole heap to the OS; the parent never holds a libclang AST.
  - On an already-split tree (gridlock.cpp absent) it resumes using src/game_headers.h, leaves
    unchanged headers/.cpp mtimes alone, never overwrites an existing .cpp (only appends unseen
    blocks), and skips unnameable/inline-type definitions.

Usage:
  python3 tools/split_headers.py            # dry run: prints what would change
  python3 tools/split_headers.py --apply    # write slimmed headers and matching .cpp files

Requires clang-move, clang++ and Python's clang.cindex (libclang). Build only needs C++17.
Environment overrides: CLANG_MOVE, LIBCLANG, CLANGXX.
"""

from __future__ import annotations

import argparse
import collections
import concurrent.futures
import gc
import resource
import signal
import time
import ctypes
import ctypes.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import clang.cindex as cindex

ROOT = Path(__file__).resolve().parents[1]
PKG = "zlib cairo cairo-ft freetype2 fontconfig alsa x11 xi xfixes xrandr egl gl"

NAMESPACE_KINDS = {cindex.CursorKind.NAMESPACE}
METHOD_KINDS = {
    cindex.CursorKind.CXX_METHOD,
    cindex.CursorKind.CONSTRUCTOR,
    cindex.CursorKind.DESTRUCTOR,
    cindex.CursorKind.CONVERSION_FUNCTION,
}
FUNC_KINDS = METHOD_KINDS | {cindex.CursorKind.FUNCTION_DECL, cindex.CursorKind.FUNCTION_TEMPLATE}
CLASS_KINDS = {
    cindex.CursorKind.STRUCT_DECL,
    cindex.CursorKind.CLASS_DECL,
    cindex.CursorKind.UNION_DECL,
    cindex.CursorKind.CLASS_TEMPLATE,
    cindex.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION,
}
SCALAR_KINDS = {
    cindex.TypeKind.BOOL,
    cindex.TypeKind.CHAR_S,
    cindex.TypeKind.CHAR_U,
    cindex.TypeKind.CHAR16,
    cindex.TypeKind.CHAR32,
    cindex.TypeKind.SCHAR,
    cindex.TypeKind.UCHAR,
    cindex.TypeKind.SHORT,
    cindex.TypeKind.USHORT,
    cindex.TypeKind.INT,
    cindex.TypeKind.UINT,
    cindex.TypeKind.LONG,
    cindex.TypeKind.ULONG,
    cindex.TypeKind.LONGLONG,
    cindex.TypeKind.ULONGLONG,
    cindex.TypeKind.FLOAT,
    cindex.TypeKind.DOUBLE,
    cindex.TypeKind.LONGDOUBLE,
    cindex.TypeKind.ENUM,
}
# Headers intentionally left inline: core math primitives, picture-cost probes, controller ABI.
# math.h functions stay inline, but its mutable globals (gTime, gKeys, gRng, gSignals,
# gSignalJump) are extern declarations defined once in src/math.cpp — never `static` there.
KEEP_INLINE_HEADERS = {"src/math.h", "src/cost.h", "src/plat_pad.h"}
# Platform-specific Mac window/controller headers are turned into one window_mac.cpp by build setup.
MAC_WINDOW_HEADERS = {"src/window_mac.h", "src/pad_mac.h"}


def find_libclang() -> str:
    for candidate in (
        os.environ.get("LIBCLANG"),
        "/usr/lib/libclang.so",
        "/usr/lib/x86_64-linux-gnu/libclang.so",
        ctypes.util.find_library("clang"),
        "libclang.so",
    ):
        if candidate:
            try:
                ctypes.CDLL(candidate)
                return candidate
            except OSError:
                continue
    raise RuntimeError("libclang not found; set LIBCLANG to its shared library")


class LibClangAPI:
    def __init__(self, path: str):
        self.lib = ctypes.CDLL(path)
        L = self.lib
        L.clang_getExpansionLocation.argtypes = [
            cindex.SourceLocation,
            ctypes.POINTER(ctypes.c_void_p),
            ctypes.POINTER(ctypes.c_uint),
            ctypes.POINTER(ctypes.c_uint),
            ctypes.POINTER(ctypes.c_uint),
        ]
        L.clang_getCursorLocation.argtypes = [cindex.Cursor]
        L.clang_getCursorLocation.restype = cindex.SourceLocation
        L.clang_getRangeStart.argtypes = [cindex.SourceRange]
        L.clang_getRangeStart.restype = cindex.SourceLocation
        L.clang_getRangeEnd.argtypes = [cindex.SourceRange]
        L.clang_getRangeEnd.restype = cindex.SourceLocation
        L.clang_getFileName.argtypes = [ctypes.c_void_p]
        L.clang_getFileName.restype = ctypes.c_char_p

    def loc(self, sl) -> tuple[str | None, int]:
        f = ctypes.c_void_p()
        line = ctypes.c_uint()
        col = ctypes.c_uint()
        off = ctypes.c_uint()
        self.lib.clang_getExpansionLocation(
            sl, ctypes.byref(f), ctypes.byref(line), ctypes.byref(col), ctypes.byref(off)
        )
        name = self.lib.clang_getFileName(f.value).decode() if f.value else None
        return name, off.value

    def start(self, cur) -> tuple[str | None, int]:
        return self.loc(self.lib.clang_getRangeStart(cur.extent))

    def end(self, cur) -> tuple[str | None, int]:
        return self.loc(self.lib.clang_getRangeEnd(cur.extent))

    def cursor_loc(self, cur) -> tuple[str | None, int]:
        return self.loc(self.lib.clang_getCursorLocation(cur))


def compiler_args() -> list[str]:
    cxx = os.environ.get("CLANGXX", "clang++")
    args = ["-std=c++17", "-w", f"-I{ROOT}"]
    if sys.platform == "darwin":
        args.append("-x")
        args.append("objective-c++")  # only needed for Mac frameworks if parsed there; overridden below
        args.pop()
        args.pop()
    else:
        pkg = subprocess.check_output(["pkg-config", "--cflags", PKG], text=True).split()
        args += pkg
        version_h = ROOT / "build" / "version.h"
        if version_h.exists():
            args += ["-include", str(version_h)]
    # libclang loaded through Python does not always find the GCC C++ and clang builtin dirs.
    vout = subprocess.run(
        [cxx, "-std=c++17", "-E", "-x", "c++", "-", "-v"],
        input="",
        text=True,
        capture_output=True,
        check=True,
    ).stderr
    incs: list[str] = []
    inside = False
    for line in vout.splitlines():
        if "#include <...>" in line:
            inside = True
            continue
        if "End of search list" in line:
            break
        if inside and line.startswith(" "):
            p = line.strip().split(" (")[0]
            if os.path.isdir(p):
                incs.append(os.path.realpath(p))
    resource = subprocess.check_output([cxx, "-print-resource-dir"], text=True).strip()
    args += ["-resource-dir", resource]
    for p in incs:
        args += ["-isystem", p]
    return args


RAW_STRING_RE = re.compile(r'(?:u8|u|U|L)?R"([^ ()\\\t]{0,16})\(')


def mask_cpp(s: str) -> str:
    """Blank comments and string/char literals without changing offsets or newlines."""
    out = list(s)
    i, n = 0, len(s)
    while i < n:
        if s.startswith("//", i):
            j = s.find("\n", i)
            j = n if j < 0 else j
            for k in range(i, j):
                out[k] = " "
            i = j
        elif s.startswith("/*", i):
            j = s.find("*/", i + 2)
            j = n - 2 if j < 0 else j
            for k in range(i, j + 2):
                if out[k] != "\n":
                    out[k] = " "
            i = j + 2
        elif s[i] == "R" or (s[i] in "uUL" and RAW_STRING_RE.match(s, i)):
            m = RAW_STRING_RE.match(s, i)
            if m:
                delim = m.group(1)
                close = s.find(")" + delim + '"', m.end())
                end = n if close < 0 else close + len(delim) + 2
                for k in range(i, end):
                    if out[k] != "\n":
                        out[k] = " "
                i = end
            else:
                i += 1
        elif s[i] in ('"', "'") or (
            s[i] in "uUL" and i + 1 < n and s[i + 1] in ('"', "'")
        ) or (s.startswith("u8", i) and i + 2 < n and s[i + 2] in ('"', "'")):
            qpos = i
            while qpos < n and s[qpos] not in ('"', "'"):
                qpos += 1
            quote = s[qpos]
            j = qpos + 1
            while j < n and s[j] != quote:
                if s[j] == "\\":
                    j += 1
                j += 1
            end = min(n, j + 1)
            for k in range(i, end):
                if out[k] != "\n":
                    out[k] = " "
            i = end
        else:
            i += 1
    return "".join(out)


def remove_words(text: str, words: set[str]) -> str:
    masked = mask_cpp(text)
    spans = [(m.start(), m.end()) for m in re.finditer(r"[A-Za-z_]\w*", masked) if m.group(0) in words]
    out = list(text)
    for a, b in spans:
        for k in range(a, b):
            out[k] = " "
    return "".join(out).strip()


def match_close(masked: str, pos: int) -> int:
    pairs = {"{": "}", "(": ")", "[": "]"}
    op = masked[pos]
    cl = pairs[op]
    depth = 0
    for i in range(pos, len(masked)):
        ch = masked[i]
        if ch == op:
            depth += 1
        elif ch == cl:
            depth -= 1
            if depth == 0:
                return i
    raise ValueError(f"unmatched {op} at {pos}")


def find_statement_end(masked: str, st: int) -> int:
    p = b = c = 0
    for i in range(st, len(masked)):
        ch = masked[i]
        if ch == "(":
            p += 1
        elif ch == ")":
            p -= 1
        elif ch == "[":
            b += 1
        elif ch == "]":
            b -= 1
        elif ch == "{":
            c += 1
        elif ch == "}":
            c -= 1
        elif ch == ";" and p == 0 and b == 0 and c == 0:
            return i
    raise ValueError(f"no semicolon after {st}")


def var_initializer(s: str, m: str, lo: int, decl_end: int) -> tuple[tuple[int, int], str]:
    """Return ([init_start, init_end], init_text_for_cpp) for one VAR_DECL, or empty range."""
    p = b = c = 0
    first_nonspace = True
    i = lo
    while i < decl_end:
        ch = m[i]
        if ch == "(":
            prev = ""
            for k in range(i - 1, lo - 1, -1):
                if not m[k].isspace():
                    prev = m[k]
                    break
            if p == 0 and b == 0 and c == 0 and (first_nonspace or prev.isalnum() or prev in "_>]"):
                # Direct-list/paren constructor initializer (not the ')' of (*fp) above lo).
                close = match_close(m, i)
                end = min(decl_end, close + 1)
                return (i, end), s[i:end]
            p += 1
            first_nonspace = False
        elif ch == ")":
            p = max(0, p - 1)
            first_nonspace = False
        elif ch == "[":
            b += 1
            first_nonspace = False
        elif ch == "]":
            b = max(0, b - 1)
            first_nonspace = False
        elif ch == "{":
            if p == 0 and b == 0 and c == 0:
                close = match_close(m, i)
                end = min(decl_end, close + 1)
                return (i, end), s[i:end]
            c += 1
            first_nonspace = False
        elif ch == "}":
            c = max(0, c - 1)
            first_nonspace = False
        elif ch == "=" and p == 0 and b == 0 and c == 0:
            nxt = m[i + 1] if i + 1 < len(m) else ""
            prv = m[i - 1] if i > lo else ""
            if nxt not in "=>" and prv not in "=!<>":
                return (i, decl_end), "= " + s[i + 1 : decl_end].strip()
            first_nonspace = False
        elif not ch.isspace():
            first_nonspace = False
        i += 1
    return (lo, lo), ""


def param_default_spans(cur, api: LibClangAPI) -> list[tuple[int, int]]:
    spans = []
    for ch in cur.get_children():
        if ch.kind == cindex.CursorKind.PARM_DECL:
            pf, ps = api.start(ch)
            ef, pe = api.end(ch)
            if ps != pe:
                # Find '=' inside this parameter's own extent using masked text later (offset guard here).
                spans.append((ps, pe))
    return spans


def strip_default_args(text: str, base_offset: int, param_ranges: list[tuple[int, int]]) -> str:
    """Remove '= default' from each parameter range intersecting text[base_offset:...]."""
    cuts: list[tuple[int, int]] = []
    masked = mask_cpp(text)
    for a, b in param_ranges:
        lo = max(0, a - base_offset)
        hi = min(len(text), b - base_offset)
        if lo >= hi:
            continue
        p = br = c = 0
        for i in range(lo, hi):
            ch = masked[i]
            if ch == "(":
                p += 1
            elif ch == ")":
                p -= 1
            elif ch == "[":
                br += 1
            elif ch == "]":
                br -= 1
            elif ch == "{":
                c += 1
            elif ch == "}":
                c -= 1
            elif ch == "=" and p == 0 and br == 0 and c == 0:
                nxt = masked[i + 1] if i + 1 < len(masked) else ""
                prv = masked[i - 1] if i > 0 else ""
                if nxt not in "=>" and prv not in "=!<>":
                    cuts.append((i, hi))
                    break
    if not cuts:
        return text
    out = []
    pos = 0
    for a, b in sorted(cuts):
        if a < pos:
            continue
        out.append(text[pos:a])
        pos = b
    out.append(text[pos:])
    return "".join(out)


def clean_cpp_tail(tail: str) -> str:
    """Strip override/final declarator keywords before any constructor initializer list."""
    masked = mask_cpp(tail)
    remove: list[tuple[int, int]] = []
    p = b = c = 0
    for m in re.finditer(r"->|[A-Za-z_]\w*|[()\[\]{}:]", masked):
        tok = m.group(0)
        if tok == "(":
            p += 1
        elif tok == ")":
            p = max(0, p - 1)
        elif tok == "[":
            b += 1
        elif tok == "]":
            b = max(0, b - 1)
        elif tok == "{":
            c += 1
        elif tok == "}":
            c = max(0, c - 1)
        elif tok == ":" and p == 0 and b == 0 and c == 0:
            break  # member initializer list follows; contextual words there are expressions
        elif tok in ("override", "final") and p == 0 and b == 0 and c == 0:
            remove.append((m.start(), m.end()))
    chars = list(tail)
    for a, b in remove:
        for k in range(a, b):
            chars[k] = " "
    return "".join(chars)


def qualify_tale_s(body: str) -> str:
    """In tale namespaces a later Story global named S shadows ::S (material) in moved bodies."""
    m = mask_cpp(body)
    spans = [(mm.start(1), mm.end(1)) for mm in re.finditer(r"(?<![:\w>.])(S)([ \t]*)\(", m)]
    if not spans:
        return body
    out = list(body)
    for a, b in reversed(spans):
        out[a:b] = list("::S")
    return "".join(out)


def namespace_wrap(code: str, ns_chain: list[str], c_link: bool = False) -> str:
    body = code
    for ns in reversed(ns_chain):
        body = f"namespace {ns} {{\n{body}\n}}  // namespace {ns}\n"
    if c_link:
        body = f'extern "C" {{\n{body}\n}}\n'
    return body + "\n"


def canonical_include_order(gridlock_text: str) -> list[str]:
    order: list[str] = []
    for m in re.finditer(r'^\s*#\s*include\s+"src/([^"]+\.h)"', gridlock_text, re.M):
        rel = "src/" + m.group(1)
        if rel in order or rel in MAC_WINDOW_HEADERS or not (ROOT / rel).is_file():
            continue
        order.append(rel)
    return order


def canonical_order_current() -> list[str]:
    """Header order from gridlock.cpp on a fresh tree, or src/game_headers.h on resume."""
    if (ROOT / "gridlock.cpp").is_file():
        return canonical_include_order((ROOT / "gridlock.cpp").read_text(encoding="utf-8"))
    gh = (ROOT / "src" / "game_headers.h").read_text(encoding="utf-8")
    out: list[str] = []
    for m in re.finditer(r'^\s*#\s*include\s+"([^"]+\.h)"', gh, re.M):
        name = Path(m.group(1)).name
        rel = "src/" + name
        if name in ("prelude.h", "game_headers.h") or rel in MAC_WINDOW_HEADERS or not (ROOT / rel).is_file():
            continue
        if rel not in out:
            out.append(rel)
    return out


def include_graph() -> dict[str, list[str]]:
    """target rel path -> list of project files that #include it directly."""
    incoming: dict[str, list[str]] = collections.defaultdict(list)
    for folder in ("src", "linux"):
        for p in (ROOT / folder).iterdir():
            if not p.is_file() or p.suffix not in {".h", ".inc", ".cpp"}:
                continue
            if p.name in ("sign",):
                continue
            text = p.read_text(encoding="utf-8", errors="ignore")
            for m in re.finditer(r'^\s*#\s*include\s+"([^"]+)"', text, re.M):
                target = (p.parent / m.group(1)).resolve()
                try:
                    rel = target.relative_to(ROOT).as_posix()
                except ValueError:
                    continue
                src_rel = p.relative_to(ROOT).as_posix()
                if src_rel not in incoming[rel]:
                    incoming[rel].append(src_rel)
    return incoming


def owner_header_for_file(rel: str, canonical: list[str], incoming: dict[str, list[str]]) -> str | None:
    """Map a header or .inc fragment to the header owning its definitions."""
    if rel.endswith(".h") and rel not in ("src/tales.inc",):
        # For .h files themselves, their own matching .cpp is used.
        return rel
    cur = rel
    seen = set()
    while cur and cur not in seen:
        seen.add(cur)
        parents = [p for p in incoming.get(cur, []) if p.startswith("src/") and p.endswith(".h")]
        if not parents:
            # included from an .inc aggregator: follow first project includer
            more = [p for p in incoming.get(cur, []) if p.startswith("src/")]
            if more:
                cur = more[0]
                continue
            return None
        return parents[0]
    return None


def canonical_ancestor(h: str, canonical: list[str], incoming: dict[str, list[str]]) -> str | None:
    cur = h
    seen = set()
    while cur and cur not in seen:
        if cur in canonical:
            return cur
        seen.add(cur)
        parents = [p for p in incoming.get(cur, []) if p.startswith("src/") and p.endswith((".h", ".inc"))]
        if not parents:
            return None
        cur = parents[0]
    return None


def run_bounded(cmd: list[str], cwd: Path, timeout_s: float, max_rss_mb: int, label: str) -> tuple[int, str, str, float]:
    """Run a command in its own process group; enforce wall time and RSS caps.

    Output goes to temporary files (no pipe-buffer deadlocks). On breach the whole
    process group is killed so no compiler child outlives its budget. Every child process's memory is returned to the OS when it exits.
    """
    with tempfile.TemporaryFile() as out_f, tempfile.TemporaryFile() as err_f:
        proc = subprocess.Popen(
            cmd, cwd=str(cwd), stdout=out_f, stderr=err_f, start_new_session=True
        )
        deadline = time.monotonic() + timeout_s
        peak_rss = 0.0
        try:
            while proc.poll() is None:
                rss_mb = 0.0
                try:
                    status = Path(f"/proc/{proc.pid}/status").read_text()
                    m = re.search(r"^VmRSS:\s+(\d+) kB", status, re.M)
                    if m:
                        rss_mb = int(m.group(1)) / 1024.0
                except OSError:
                    pass
                peak_rss = max(peak_rss, rss_mb)
                if rss_mb > max_rss_mb:
                    raise RuntimeError(f"{label} exceeded {max_rss_mb} MB RSS (peak {peak_rss:.0f} MB); killed process group")
                if time.monotonic() > deadline:
                    raise RuntimeError(f"{label} exceeded {timeout_s:.0f}s timeout; killed process group")
                # Back off starting anything if machine memory is critically low.
                time.sleep(0.05)
        except BaseException:
            try:
                os.killpg(proc.pid, signal.SIGKILL)
            except OSError:
                pass
            try:
                proc.wait(timeout=10)
            except Exception:
                pass
            raise
        out_f.seek(0)
        err_f.seek(0)
        return (
            proc.returncode,
            out_f.read().decode("utf-8", errors="replace"),
            err_f.read().decode("utf-8", errors="replace"),
            peak_rss,
        )


def mem_available_mb() -> float:
    try:
        m = re.search(r"^MemAvailable:\s+(\d+) kB", Path("/proc/meminfo").read_text(), re.M)
        if m:
            return int(m.group(1)) / 1024.0
    except OSError:
        pass
    return 8192.0


def clang_move_inventory(
    clang_move: str, headers: list[str], args: list[str], jobs: int = 2
) -> dict[str, list[str]]:
    """Run clang-move --dump_decls per header in bounded child processes.

    Wrappers stay small (shared prelude + one header), and default concurrency is low.
    Each clang-move child runs in its own process group with a 2 GB RSS cap; completed
    processes return 100% of their memory to the OS before the next slot is reused.
    Non-zero/missing JSON is tolerated: clang-move inventories what it can parse, while
    libclang's AST (collected in a separate child) performs exact source movement.
    """
    cm_dir = tempfile.mkdtemp(prefix="forest-city-clang-move-")
    try:
        wrappers: dict[str, str] = {}
        compile_commands = []
        prelude_h = ROOT / "src" / "prelude.h"
        preincs = [
            "-include", "cmath", "-include", "cstring", "-include", "cstdarg",
            "-include", "cstdint", "-include", "vector", "-include", "string",
            "-include", "memory", "-include", "algorithm",
        ]
        for i, rel in enumerate(headers):
            w = os.path.join(cm_dir, f"cm_{i}.cpp")
            incs = []
            if prelude_h.exists():
                incs.append('#include "src/prelude.h"')
            else:
                incs.append('#ifndef __APPLE__\n#include "linux/port.h"\n#endif')
            incs.append(f'#include "src/{Path(rel).name}"')
            Path(w).write_text("\n".join(incs) + "\n", encoding="utf-8")
            wrappers[rel] = w
            compile_commands.append(
                {
                    "directory": str(ROOT),
                    "file": w,
                    "arguments": [os.environ.get("CLANGXX", "clang++")] + preincs + args + ["-c", w],
                }
            )
        Path(cm_dir, "compile_commands.json").write_text(json.dumps(compile_commands))

        # Fixed worker pool: at most `jobs` clang-move processes alive at once, each RSS-capped.
        def one(rel: str) -> tuple[str, list[str]]:
            w = wrappers[rel]
            try:
                # Keep at least 3 GB MemAvailable before launching another parser.
                for _ in range(200):
                    if mem_available_mb() >= 3072:
                        break
                    time.sleep(0.1)
                _, text, _, _ = run_bounded(
                    [clang_move, "-p", cm_dir, "--dump_decls", f"--old_header={rel}", w],
                    ROOT,
                    timeout_s=90,
                    max_rss_mb=2048,
                    label=f"clang-move {rel}",
                )
                data = json.loads(text) if text.strip().startswith("[") else []
                names = sorted(
                    d["DeclarationName"]
                    for d in data
                    if isinstance(d, dict) and d.get("DeclarationName") and not d.get("Templated")
                )
                return rel, names
            except Exception:
                return rel, []

        out: dict[str, list[str]] = {}
        with concurrent.futures.ThreadPoolExecutor(max_workers=max(1, jobs)) as ex:
            for rel, names in ex.map(one, headers):
                out[rel] = names
        gc.collect()
        return out
    finally:
        shutil.rmtree(cm_dir, ignore_errors=True)


def collect_ast_isolated(cargs: list[str], max_rss_mb: int = 16384) -> list[dict]:
    """Run libclang AST collection in a child process so all AST memory is freed on exit."""
    work = Path(tempfile.mkdtemp(prefix="forest-city-ast-"))
    try:
        if (ROOT / "gridlock.cpp").is_file():
            parse_src = str(ROOT / "gridlock.cpp")
        else:
            # Resume TU: all slim headers (tiny) plus any remaining unsplit headers.
            lines = ['#include "src/game_headers.h"']
            for p in sorted((ROOT / "src").glob("*.h")):
                if p.name not in ("prelude.h", "game_headers.h"):
                    lines.append(f'#include "src/{p.name}"')
            wrapper = work / "resume_tu.cpp"
            wrapper.write_text("\n".join(lines) + "\n", encoding="utf-8")
            parse_src = str(wrapper)
        out_json = work / "records.json"
        worker = [
            sys.executable, str(ROOT / "tools" / "split_headers.py"),
            "--_collect-worker", parse_src, str(out_json), "--", *cargs,
        ]
        rc, _, err, peak = run_bounded(worker, ROOT, timeout_s=900, max_rss_mb=max_rss_mb, label="libclang AST collector")
        if rc != 0 or not out_json.is_file():
            raise RuntimeError(f"libclang AST collector failed (rc={rc}, peak RSS {peak:.0f} MB):\n{err[-4000:]}")
        print(f"AST child peak RSS: {peak:.0f} MB", flush=True)
        return json.loads(out_json.read_text(encoding="utf-8"))
    finally:
        shutil.rmtree(work, ignore_errors=True)
        gc.collect()


def collect_ast(api: LibClangAPI, args: list[str], parse_source: str | None = None) -> list[dict]:
    root_s = str(ROOT)
    src_prefix = root_s + "/src/"
    src_file = parse_source or str(ROOT / "gridlock.cpp")
    index = cindex.Index.create(excludeDecls=False)
    tu = index.parse(src_file, args=args, options=cindex.TranslationUnit.PARSE_NONE)
    diags = [d for d in tu.diagnostics if d.severity >= 3]
    if diags:
        for d in diags[:20]:
            print("clang diagnostic:", d, file=sys.stderr)
        raise RuntimeError(f"{len(diags)} fatal clang diagnostics while parsing game TU")

    texts: dict[str, tuple[str, str]] = {}

    def text_mask(path: str) -> tuple[str, str]:
        if path not in texts:
            raw = Path(path).read_bytes().decode("utf-8", errors="surrogateescape")
            texts[path] = (raw, mask_cpp(raw))
        return texts[path]

    records: list[dict] = []

    def lexical_context(cur):
        ns_chain: list[str] = []
        cls_chain: list[str] = []
        tmpl = False
        anon_ns = False
        c_link = False
        lp_is_class = False
        p = cur.lexical_parent
        first = True
        while p and p.kind != cindex.CursorKind.TRANSLATION_UNIT:
            if p.kind == cindex.CursorKind.NAMESPACE:
                if p.spelling:
                    ns_chain.append(p.spelling)
                else:
                    anon_ns = True
            elif p.kind in CLASS_KINDS:
                cls_chain.append(p.spelling)
                if p.kind in (cindex.CursorKind.CLASS_TEMPLATE, cindex.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION):
                    tmpl = True
            elif p.kind == cindex.CursorKind.LINKAGE_SPEC:
                c_link = True
            if first:
                lp_is_class = p.kind in CLASS_KINDS
                first = False
            p = p.lexical_parent
        return list(reversed(ns_chain)), list(reversed(cls_chain)), tmpl, anon_ns, c_link, lp_is_class

    def semantic_is_class(cur) -> bool:
        p = cur.semantic_parent
        return bool(p and p.kind in CLASS_KINDS)

    def visit_container(container):
        for ch in container.get_children():
            ck = ch.kind
            if ck not in (NAMESPACE_KINDS | CLASS_KINDS | {cindex.CursorKind.LINKAGE_SPEC} | FUNC_KINDS | {cindex.CursorKind.VAR_DECL}):
                continue
            # Never descend into template definitions/instantiations or function bodies.
            if ck in (cindex.CursorKind.CLASS_TEMPLATE, cindex.CursorKind.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION, cindex.CursorKind.FUNCTION_TEMPLATE):
                continue
            cf, cstart = api.start(ch)
            if not cf or not os.path.abspath(cf).startswith(src_prefix):
                continue
            if ck == cindex.CursorKind.NAMESPACE:
                visit_container(ch)
                continue
            if ck in CLASS_KINDS or ck == cindex.CursorKind.LINKAGE_SPEC:
                visit_container(ch)
                if ck in CLASS_KINDS:
                    pass
                continue

            # Functions and methods.
            if ck in METHOD_KINDS or ck == cindex.CursorKind.FUNCTION_DECL:
                rel = os.path.relpath(os.path.abspath(cf), root_s)
                if rel in KEEP_INLINE_HEADERS or "/sign/" in rel or not rel.endswith((".h", ".inc")):
                    continue
                f, st = cf, cstart
                lf, lo = api.cursor_loc(ch)
                if lf != f or st >= lo:
                    continue
                body_child = None
                for sub in ch.get_children():
                    if sub.kind == cindex.CursorKind.COMPOUND_STMT:
                        body_child = sub
                        break
                if body_child is None:
                    continue
                bf, bs = api.start(body_child)
                if bf != f or bs <= lo:
                    continue
                s, m = text_mask(f)
                try:
                    be = match_close(m, bs) + 1
                except ValueError:
                    continue
                ns_chain, cls_chain, tmpl, anon_ns, c_link, lp_is_class = lexical_context(ch)
                is_friend = ck == cindex.CursorKind.FUNCTION_DECL and lp_is_class
                keep_body = (
                    tmpl or anon_ns
                    or bool(re.search(r"\bconstexpr\b|\bconsteval\b", m[st:lo]))
                    or bool(re.search(r"\btemplate\s*<", m[st:lo]))
                )
                if keep_body:
                    continue
                pms = []
                for sub in ch.get_children():
                    if sub.kind == cindex.CursorKind.PARM_DECL:
                        pf, ps = api.start(sub)
                        qf, pe = api.end(sub)
                        if pf == f and qf == f and ps < pe:
                            pms.append((ps, pe))
                k = ch.kind
                is_method = k in METHOD_KINDS and not is_friend
                records.append(
                    dict(
                        cat="func",
                        kind=k.name,
                        name=ch.spelling,
                        file=rel,
                        st=st,
                        end=be,
                        lo=lo,
                        bs=bs,
                        ns=ns_chain,
                        cls=cls_chain,
                        outside=(is_method and not lp_is_class),
                        friend=is_friend,
                        c_link=c_link,
                        body=s[bs:be],
                        param_ranges=pms,
                        res=ch.type.get_result().get_canonical().spelling,
                    )
                )
                continue

            # Namespace/global or static member variable definitions.
            if ck == cindex.CursorKind.VAR_DECL and ch.is_definition():
                rel = os.path.relpath(os.path.abspath(cf), root_s)
                if rel in KEEP_INLINE_HEADERS or "/sign/" in rel or not rel.endswith((".h", ".inc")):
                    continue
                f, st = cf, cstart
                lf, lo = api.cursor_loc(ch)
                if lf != f or st > lo:
                    continue
                s, m = text_mask(f)
                if s[lo : lo + len(ch.spelling)] != ch.spelling:
                    continue
                ns_chain, cls_chain, tmpl, anon_ns, c_link, lp_is_class = lexical_context(ch)
                if tmpl or anon_ns:
                    continue
                lp = ch.lexical_parent
                is_member = bool(lp and lp.kind in CLASS_KINDS)
                sem_member = semantic_is_class(ch)
                if lp and (lp.kind in (cindex.CursorKind.TRANSLATION_UNIT, cindex.CursorKind.NAMESPACE, cindex.CursorKind.LINKAGE_SPEC)):
                    cat = "var_static_out" if sem_member else "var_ns"
                elif is_member:
                    cat = "var_member"
                else:
                    continue
                try:
                    semi = find_statement_end(m, st)
                except ValueError:
                    continue
                _, decl_end = api.end(ch)
                if not (lo < decl_end <= semi):
                    decl_end = semi
                try:
                    canon_kind = ch.type.get_canonical().kind
                except Exception:
                    canon_kind = ch.type.kind
                records.append(
                    dict(
                        cat=cat,
                        name=ch.spelling,
                        typ=ch.type.get_canonical().spelling,
                        arr_size=int(ch.type.get_array_size()) if ch.type.kind in (cindex.TypeKind.CONSTANTARRAY, cindex.TypeKind.INCOMPLETEARRAY) else None,
                        file=rel,
                        st=st,
                        semi=semi,
                        lo=lo,
                        decl_end=decl_end,
                        ns=ns_chain,
                        cls=cls_chain,
                        c_link=c_link,
                        is_const=ch.type.is_const_qualified(),
                        is_scalar=canon_kind in SCALAR_KINDS,
                        is_constexpr=bool(getattr(ch, "is_constexpr", lambda: False)()) or bool(re.search(r"\bconstexpr\b", m[st:lo])),
                    )
                )

    visit_container(tu.cursor)
    # Drop AST roots and file/mask caches before returning; caller gets plain JSON data only.
    texts.clear()
    del tu, index
    gc.collect()
    return records


def is_keep_var(r: dict) -> bool:
    if r["cat"] == "var_static_out":
        return False
    if r["cat"] == "var_member":
        return r["is_constexpr"] or (r["is_const"] and r["is_scalar"])
    return r["is_constexpr"] or (r["is_const"] and r["is_scalar"])


def plan_transform(records: list[dict], canonical: list[str], incoming: dict[str, list[str]]):
    by_file: dict[str, list[tuple[int, int, str]]] = collections.defaultdict(list)
    # cpp_texts keyed by owning header path ('src/x.h' or special None for window_ported not here).
    cpp_defs: dict[str, list[tuple[tuple[int, str, int], str]]] = collections.defaultdict(list)
    file_rank = {h: i for i, h in enumerate(canonical)}
    owner_cache: dict[str, str | None] = {}

    def owner_for_source(rel: str) -> str:
        if rel.endswith(".h"):
            return rel
        if rel not in owner_cache:
            h = owner_header_for_file(rel, canonical, incoming)
            if not h:
                raise RuntimeError(f"cannot find header owner for {rel}")
            owner_cache[rel] = h
        return owner_cache[rel]

    def order_key(r) -> tuple[int, str, int]:
        own = owner_for_source(r["file"])
        ca = canonical_ancestor(own, canonical, incoming) or own
        rank = file_rank.get(ca, len(canonical))
        return (rank, r["file"], r["st"])

    # Function/method edits are independent and non-overlapping.
    src_texts: dict[str, str] = {}

    def src_text(rel: str) -> str:
        if rel not in src_texts:
            src_texts[rel] = Path(ROOT, rel).read_bytes().decode("utf-8", errors="surrogateescape")
        return src_texts[rel]

    for r in records:
        if r["cat"] != "func":
            continue
        s = src_text(r["file"])
        st, bs, be, lo = r["st"], r["bs"], r["end"], r["lo"]
        raw_prefix = s[st:bs]
        raw_tail = s[lo:bs]
        nl_count = s[st:be].count("\n")
        nl_tail = "\n" * nl_count

        if r["outside"]:
            # Already an out-of-line definition in the header: class declaration stays.
            hdr_rep = nl_tail
            prefix_clean = remove_words(raw_prefix, {"inline", "static"})
            prefix_clean = strip_default_args(prefix_clean, st, r["param_ranges"])
            cpp_sig = clean_cpp_tail(prefix_clean)
        elif r["cls"] and not r["friend"] and r["kind"] in ("CXX_METHOD", "CONSTRUCTOR", "DESTRUCTOR", "CONVERSION_FUNCTION"):
            hdr_src = raw_prefix
            if r["kind"] == "CONSTRUCTOR":
                hm = mask_cpp(raw_prefix)
                hp = hb = hc = 0
                for i, chc in enumerate(hm):
                    if chc == "(":
                        hp += 1
                    elif chc == ")":
                        hp -= 1
                    elif chc == "[":
                        hb += 1
                    elif chc == "]":
                        hb -= 1
                    elif chc == "{":
                        hc += 1
                    elif chc == "}":
                        hc -= 1
                    elif chc == ":" and hp == 0 and hb == 0 and hc == 0 and hm[i - 1] != ":" and (i + 1 >= len(hm) or hm[i + 1] != ":"):
                        hdr_src = raw_prefix[:i]
                        break
            hdr_prefix = remove_words(hdr_src, {"inline"})
            hdr_rep = hdr_prefix.strip() + ";" + nl_tail
            tail_clean = clean_cpp_tail(strip_default_args(raw_tail, lo, r["param_ranges"]))
            qual = "::".join(r["cls"]) + "::"
            if r["kind"] in ("CONSTRUCTOR", "DESTRUCTOR", "CONVERSION_FUNCTION"):
                cpp_sig = qual + tail_clean
            elif "(*" in r["res"] or "*)" in r["res"]:
                pre_clean = remove_words(s[st:lo], {"inline", "static", "virtual"})
                cpp_sig = pre_clean + qual + tail_clean
            elif re.search(r"\)\s*(?:const\s*)?(?:noexcept(?:\s*\([^)]*\)\s*)?)?->", mask_cpp(tail_clean)):
                ret_pre = remove_words(s[st:lo], {"inline", "static", "virtual"})
                cpp_sig = ret_pre + qual + tail_clean
            else:
                cpp_sig = r["res"] + " " + qual + tail_clean
        else:
            # Free function (or friend function defined in class body).
            hdr_prefix = remove_words(raw_prefix, {"inline", "static"})
            hdr_rep = hdr_prefix.strip() + ";" + nl_tail
            tail_clean = clean_cpp_tail(strip_default_args(raw_tail, lo, r["param_ranges"]))
            ret_pre = r["res"] + " "
            if "(*" in r["res"] or "*)" in r["res"]:
                ret_pre = remove_words(s[st:lo], {"inline", "static", "virtual"}) + " "
            if re.search(r"\)\s*(?:const\s*)?(?:noexcept(?:\s*\([^)]*\)\s*)?)?->", mask_cpp(tail_clean)):
                ret_pre = remove_words(s[st:lo], {"inline", "static"}) + " "
            cpp_sig = ret_pre + tail_clean

        # Replace the body opening from bs to be only: raw_tail already includes signature up to bs.
        # For header we replace [st, be]; for outside-class definitions hdr_rep is newlines only.
        by_file[r["file"]].append((st, be, hdr_rep))
        owner_h = owner_for_source(r["file"])
        body_txt = qualify_tale_s(r["body"]) if r["ns"] and r["ns"][0] == "tale" else r["body"]
        cpp_defs[owner_h].append(
            (order_key(r), namespace_wrap(cpp_sig.rstrip() + "\n" + body_txt, r["ns"], r["c_link"]))
        )

    # Variables: group by whole declaration statement so multi-declarator lines stay consistent.
    groups: dict[tuple[str, int, int], list[dict]] = collections.defaultdict(list)
    for r in records:
        if r["cat"].startswith("var_"):
            groups[(r["file"], r["st"], r["semi"])].append(r)

    texts_cache: dict[str, tuple[str, str]] = {}

    def text_mask(rel: str):
        if rel not in texts_cache:
            raw = Path(ROOT, rel).read_bytes().decode("utf-8", errors="surrogateescape")
            texts_cache[rel] = (raw, mask_cpp(raw))
        return texts_cache[rel]

    for (rel, st, semi), group in sorted(groups.items()):
        s, m = text_mask(rel)
        group_sorted = sorted(group, key=lambda x: x["lo"])
        if all(is_keep_var(r) for r in group_sorted):
            continue
        # If macro-expanded or odd bounds left a variable unlocated, keep whole statement in header.
        if any(r["lo"] >= semi or not (st <= r["lo"] <= r["decl_end"] <= semi + 1) for r in group_sorted):
            continue
        cat0 = group_sorted[0]["cat"]
        if any(r["cat"] != cat0 for r in group_sorted):
            continue
        # Keep variables whose statement defines an anonymous struct type (external linkage of
        # an unnamed type is ill-formed/ambiguous across TUs).
        pre_m = m[st : group_sorted[0]["lo"]]
        if re.search(r"\b(?:struct|class|union)\s*\{", pre_m):
            continue
        # Keep variables initialized with a file-local function-like macro (macro scope lives here).
        macro_defs = set(re.findall(r"^\s*#\s*define\s+([A-Za-z_]\w*)\s*\(", s, re.M))
        if macro_defs:
            init_region = m[group_sorted[0]["lo"] : semi]
            if any(re.search(r"\b" + re.escape(mn) + r"\s*\(", init_region) for mn in macro_defs):
                continue

        if cat0 == "var_static_out":
            hdr_rep = "\n" * s[st : semi + 1].count("\n")
            by_file[rel].append((st, semi + 1, hdr_rep))
            raw_stmt = s[st : semi + 1]
            clean_stmt = remove_words(raw_stmt, {"inline"})
            r0 = group_sorted[0]
            owner_h = owner_for_source(rel)
            cpp_defs[owner_h].append(
                (order_key(r0), namespace_wrap(clean_stmt, r0["ns"], r0["c_link"]))
            )
            continue

        # Point edits inside the statement (never around inline struct definitions, whose
        # member-function edits live inside the same statement span).
        point_edits: list[tuple[int, int, str]] = []
        auto_replaced = False
        mauto = re.search(r"\bauto\b", m[st:group_sorted[0]["lo"]])
        if mauto:
            aa = st + mauto.start()
            ab = st + mauto.end()
            r0typ = group_sorted[0]["typ"]
            if "lambda" in r0typ or "unnamed" in r0typ:
                continue  # unnameable closure type: keep original declaration in header
            typ_txt = r0typ
            kw = "static " if cat0 == "var_member" else "extern "
            lead_prefix = ("static " if cat0 == "var_member" else "extern ") + r0typ + " "
            point_edits.append((st, group_sorted[0]["lo"], lead_prefix))
            auto_replaced = True
        if cat0 != "var_member" and not auto_replaced:
            point_edits.append((st, st, "extern "))
        # Strip leading declaration-specifier static/inline only (anchored at st).
        mhead = m[st : min(semi, st + 80)]
        pos = 0
        while pos < len(mhead) and not auto_replaced:
            mm = re.match(r"\s*(static|inline)\b", mhead[pos:])
            if not mm:
                break
            wa = st + pos + mm.start(1)
            wb = st + pos + mm.end(1)
            word = mm.group(1)
            if not (cat0 == "var_member" and word == "static"):
                point_edits.append((wa, wb, ""))
            pos += mm.end(0)
        inits: list[str] = []
        for r in group_sorted:
            (ia, ib), init_text = var_initializer(s, m, r["lo"], r["decl_end"])
            if r.get("arr_size") is not None and r["arr_size"] >= 0:
                lim = ia if ia != r["lo"] else r["decl_end"]
                sub = m[r["lo"] : lim]
                lb = sub.find("[")
                if lb >= 0:
                    ab_pos = r["lo"] + lb
                    close = match_close(m, ab_pos)
                    if close < lim and not m[ab_pos + 1 : close].strip():
                        point_edits.append((close, close, str(r["arr_size"])))
            if ia != ib:
                point_edits.append((ia, ib, ""))
            inits.append(init_text)
        for e in point_edits:
            by_file[rel].append(e)

        for r, init_text in zip(group_sorted, inits):
            qname = "::".join(r["cls"] + [r["name"]]) if cat0 == "var_member" else r["name"]
            if cat0 == "var_member":
                defn = f"decltype({qname}) {qname}"
            else:
                defn = f"decltype({qname}) {qname}"
            if init_text:
                defn += (" " if init_text[0] in "{(" else " ") + init_text
            if "thread_local" in re.findall(r"[A-Za-z_]\w*", m[st : r["lo"]]):
                defn = "thread_local " + defn
            defn += ";"
            owner_h = owner_for_source(rel)
            cpp_defs[owner_h].append(
                (order_key(r), namespace_wrap(defn, r["ns"], r["c_link"]))
            )

    # Sanity: edits per file do not overlap.
    for rel, edits in by_file.items():
        edits.sort(key=lambda e: (e[0], e[1]))
        prev_end = -1
        for a, b, _ in edits:
            if a < prev_end:
                raise RuntimeError(f"overlapping edits in {rel}: {a} < {prev_end}")
            prev_end = b

    return by_file, cpp_defs


def strip_static_forward_decls(text: str, names: set[str]) -> str:
    """Drop `static` from namespace-scope prototypes of functions now defined externally in .cpp files."""
    if not names:
        return text
    m = mask_cpp(text)
    stack: list[str] = []
    p = b = 0
    seg_start = 0
    dels: list[tuple[int, int]] = []
    for i, ch in enumerate(m):
        if ch == "(":
            p += 1
        elif ch == ")":
            p -= 1
        elif ch == "[":
            b += 1
        elif ch == "]":
            b -= 1
        elif ch == "{":
            pre = m[max(0, i - 300) : i]
            cut = max(pre.rfind(";"), pre.rfind("}"), pre.rfind("{"))
            if cut >= 0:
                pre = pre[cut + 1 :]
            if re.search(r"\bnamespace\b[^{};]*$", pre):
                kind = "ns"
            elif re.search(r"\b(?:struct|class|union)\b[^{};]*$", pre) and not re.search(r"\benum\s+(?:class|struct)\b", pre):
                kind = "cls"
            else:
                kind = "blk"
            stack.append(kind)
            seg_start = i + 1
        elif ch == "}":
            kind = stack.pop() if stack else None
            if not stack or kind == "ns":
                seg_start = i + 1
        elif ch == ";" and p == 0 and b == 0:
            if not any(k in ("cls", "blk") for k in stack):
                seg = m[seg_start : i + 1]
                if re.search(r"\bstatic\b", seg) and "{" not in seg and "}" not in seg and ")" in seg:
                    if any(re.search(r"\b" + re.escape(nm) + r"\s*\(", seg) for nm in names):
                        sm = re.search(r"\bstatic\b", seg)
                        dels.append((seg_start + sm.start(), seg_start + sm.end()))
            seg_start = i + 1
    chars = list(text)
    for a, b in sorted(dels, reverse=True):
        chars[a:b] = [" "] * (b - a)
    return "".join(chars)


def apply_edits(text: str, edits: list[tuple[int, int, str]]) -> str:
    out = []
    pos = 0
    for a, b, rep in sorted(edits, key=lambda e: e[0]):
        out.append(text[pos:a])
        out.append(rep)
        pos = b
    out.append(text[pos:])
    return "".join(out)


def write_prelude_and_game_headers(canonical: list[str], apply: bool) -> None:
    """Create prelude/game_headers once; never clobber an existing prelude on resume."""
    prelude_path = ROOT / "src" / "prelude.h"
    gh_path = ROOT / "src" / "game_headers.h"
    if not prelude_path.exists() and (ROOT / "gridlock.cpp").is_file():
        lines = (ROOT / "gridlock.cpp").read_text(encoding="utf-8").splitlines()
        start = next(i for i, l in enumerate(lines) if l.startswith("#if !defined(__APPLE__)"))
        end = next(i for i, l in enumerate(lines) if l.strip() == '#include "src/math.h"')
        prelude_body = "\n".join(lines[start:end]).replace('#include "linux/port.h"', '#include "../linux/port.h"')
        prelude = (
            "// Platform and standard C++ headers shared by the game translation units.\n"
            "// Split from the former single-file preamble in gridlock.cpp by tools/split_headers.py.\n"
            "#pragma once\n" + prelude_body + "\n"
        )
        if apply:
            prelude_path.write_text(prelude, encoding="utf-8")
    game_headers = (
        "// All game section headers, in their original declaration order. Slim declarations live in src/*.h.\n"
        "// Individual .cpp files include the prefix of this list they need; use game_headers.h for whole-game clients.\n"
        "#pragma once\n"
        '#include "prelude.h"\n' + "\n".join(f'#include "{Path(h).name}"' for h in canonical) + "\n"
    )
    if apply:
        old = gh_path.read_text(encoding="utf-8") if gh_path.exists() else None
        if old != game_headers:
            gh_path.write_text(game_headers, encoding="utf-8")


def cpp_prefix_for_header(h: str, canonical: list[str], incoming: dict[str, list[str]]) -> str:
    lines = ['#include "prelude.h"']
    anc = canonical_ancestor(h, canonical, incoming)
    if anc in canonical:
        for ch in canonical[: canonical.index(anc) + 1]:
            lines.append(f'#include "{Path(ch).name}"')
    if h not in canonical:
        lines.append(f'#include "{Path(h).name}"')
    return "\n".join(lines) + "\n"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("headers", nargs="*", help="optional specific src/*.h paths to split (default: all remaining eligible)")
    ap.add_argument("--apply", action="store_true", help="write changed headers and append/create matching .cpp files")
    ap.add_argument("--skip-clang-move", action="store_true", help="skip clang-move inventory")
    ap.add_argument("--clang-move", default=os.environ.get("CLANG_MOVE", "clang-move"))
    ap.add_argument("--clang-move-jobs", type=int, default=2, help="max concurrent clang-move child processes (default 2)")
    ap.add_argument("--max-ast-rss-mb", type=int, default=16384, help="RSS cap for isolated libclang AST child (default 16384 MB)")
    args = ap.parse_args()

    # Parent never holds a libclang AST: clang-move and libclang each run in bounded child processes.
    cm_path = shutil.which(args.clang_move) or args.clang_move
    cargs = compiler_args()
    canonical = canonical_order_current()
    incoming = include_graph()
    skip_names = MAC_WINDOW_HEADERS | {"src/prelude.h", "src/game_headers.h"}
    all_h = sorted(
        p.relative_to(ROOT).as_posix()
        for p in (ROOT / "src").glob("*.h")
        if p.relative_to(ROOT).as_posix() not in skip_names
    )
    target_set = set(args.headers) if args.headers else set(all_h)

    inventory: dict[str, list[str]] = {}
    if not args.skip_clang_move:
        print(f"clang-move bounded inventory over {len(target_set)} headers (jobs={args.clang_move_jobs})...", flush=True)
        # Ensure prelude exists for wrappers without leaving it changed on dry-run cleanup confusion.
        prelude_path = ROOT / "src" / "prelude.h"
        created_prelude = not prelude_path.exists()
        if created_prelude:
            write_prelude_and_game_headers(canonical, apply=True)
        try:
            inventory = clang_move_inventory(cm_path, sorted(target_set), cargs, jobs=max(1, args.clang_move_jobs))
        finally:
            if created_prelude and not args.apply:
                prelude_path.unlink(missing_ok=True)
                (ROOT / "src" / "game_headers.h").unlink(missing_ok=True)
            gc.collect()

    print("collecting libclang AST in isolated bounded child...", flush=True)
    records = collect_ast_isolated(cargs, max_rss_mb=args.max_ast_rss_mb)
    # Filter records to requested headers (and .inc fragments belonging to them) only when restricting.
    if args.headers:
        wanted_h = set(args.headers)
        def rec_selected(r) -> bool:
            f = r["file"]
            if f in wanted_h:
                return True
            oh = owner_header_for_file(f, canonical, incoming)
            return f.endswith(".inc") and oh in wanted_h
        records = [r for r in records if rec_selected(r)]

    by_file, cpp_defs = plan_transform(records, canonical, incoming)
    moved_ext_names = {
        r["name"] for r in records
        if r.get("cat") == "func" and r.get("kind") == "FUNCTION_DECL" and not r.get("friend")
    }
    write_prelude_and_game_headers(canonical, args.apply)

    # Write ONLY files that actually changed; already-slim headers and their mtimes stay untouched.
    changed_h = 0
    changed_inc = 0
    # Also headers holding only static forward prototypes of moved free functions.
    hdr_candidates = {r for r in by_file if r.endswith((".h", ".inc"))}
    if moved_ext_names:
        for p in (ROOT / "src").glob("*.h"):
            rel = p.relative_to(ROOT).as_posix()
            if rel not in skip_names and rel in all_h:
                hdr_candidates.add(rel)
    for rel in sorted(hdr_candidates):
        edits = by_file.get(rel, [])
        p = ROOT / rel
        text = p.read_bytes().decode("utf-8", errors="surrogateescape")
        new_text = apply_edits(text, edits) if edits else text
        if rel.endswith(".h") and moved_ext_names:
            new_text = strip_static_forward_decls(new_text, moved_ext_names)
        if rel.endswith(".h") and "#pragma once" not in new_text[:300]:
            new_text = "#pragma once\n" + new_text
        if new_text != text:
            if args.apply:
                p.write_text(new_text, encoding="utf-8")
            if rel.endswith(".h"):
                changed_h += 1
            else:
                changed_inc += 1

    # Matching .cpp files: create when missing; on resume append only new blocks (never overwrite).
    written_cpps = 0
    appended_blocks = 0
    total_new_chars = 0
    for h in sorted(cpp_defs):
        defs = [d for _, d in sorted(cpp_defs[h], key=lambda x: x[0])]
        if not defs:
            continue
        cpp_rel = h[:-2] + ".cpp"
        cpp_path = ROOT / cpp_rel
        if not cpp_path.exists():
            content = (
                "// Generated by tools/split_headers.py: out-of-line definitions for " + Path(h).name + ".\n"
                + cpp_prefix_for_header(h, canonical, incoming)
                + "\n"
                + "\n".join(defs)
            )
            if args.apply:
                cpp_path.write_text(content, encoding="utf-8")
            total_new_chars += len(content)
            written_cpps += 1
        else:
            existing = cpp_path.read_text(encoding="utf-8")
            norm_existing = " ".join(existing.split())
            fresh = []
            for d in defs:
                nd = " ".join(d.split())
                if nd and nd not in norm_existing:
                    fresh.append(d)
                    norm_existing += " " + nd
            if fresh:
                chunk = "\n// Added by tools/split_headers.py (resume)\n" + "\n".join(fresh)
                if args.apply:
                    with cpp_path.open("a", encoding="utf-8") as f:
                        f.write(chunk)
                appended_blocks += len(fresh)
                total_new_chars += len(chunk)
                written_cpps += 1

    moved_funcs = sum(1 for r in records if r["cat"] == "func")
    ns_vars = sum(1 for r in records if r["cat"] == "var_ns" and not is_keep_var(r))
    mem_vars = sum(1 for r in records if r["cat"] == "var_member" and not is_keep_var(r))
    max_child_mb = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss / 1024.0
    print(f"function definitions relocated: {moved_funcs}")
    print(f"headers changed: {changed_h}; .inc changed: {changed_inc}; .cpp files created/appended: {written_cpps}; new .cpp text: {total_new_chars/1e6:.2f} MB")
    if inventory:
        print(f"clang-move --dump_decls listed {sum(len(v) for v in inventory.values())} declarations (bounded children)")
    max_self_mb = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss / 1024.0
    print(f"peak RSS: parent script {max_self_mb:.0f} MB, largest single child process {max_child_mb:.0f} MB")
    if not args.apply:
        print("dry run only; pass --apply to write changes")
    return 0


def _worker_main() -> int:
    wi = sys.argv.index("--_collect-worker")
    sep = sys.argv.index("--")
    src, out_json = sys.argv[wi + 1], sys.argv[wi + 2]
    cargs = sys.argv[sep + 1 :]
    lc_path = find_libclang()
    cindex.Config.set_library_file(lc_path)
    api = LibClangAPI(lc_path)
    recs = collect_ast(api, cargs, parse_source=src)
    Path(out_json).write_text(json.dumps(recs), encoding="utf-8")
    # Free every large structure before process exit (belt and braces).
    del recs, api
    gc.collect()
    return 0


if __name__ == "__main__":
    if "--_collect-worker" in sys.argv:
        raise SystemExit(_worker_main())
    raise SystemExit(main())
