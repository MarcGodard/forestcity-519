#!/usr/bin/env python3
"""Validate GRIDLOCK '02 agent context and selected repository boundaries.

Run with `make check` or `python3 scripts/check_repo_context.py`. Standard library only.
Errors exit nonzero; warnings do not.
"""

from __future__ import annotations

import json
import re
import sys
from datetime import datetime
from pathlib import Path
from urllib.parse import unquote


ROOT = Path(__file__).resolve().parents[1]
WIKI = ROOT / "llm-wiki"
# Nested OKF bundles: task-specific continuity that follows the same conventions as the root bundle.
NESTED_BUNDLES: tuple[Path, ...] = ()
BUNDLES = (WIKI, *NESTED_BUNDLES)
VENDOR_FILES = {"CLAUDE.md", "CLAUDE.local.md", "GEMINI.md"}
VALID_STATUSES = {"draft", "stable", "deprecated"}
CURRENT_OKF_URL = (
    "https://github.com/open-knowledge-format/open-knowledge-format/blob/main/SPEC.md"
)
SUPERSEDED_OKF_URLS = {
    "https://github.com/GoogleCloudPlatform/knowledge-catalog/blob/main/okf/SPEC.md",
    "https://github.com/GoogleCloudPlatform/open-knowledge-format/blob/main/SPEC.md",
}
LOCAL_PATH_RE = re.compile(r"/Users/[A-Za-z0-9._-]+/|/home/[A-Za-z0-9._-]+/")
LINK_RE = re.compile(r"(?<!!)\[[^\]]*\]\(([^)]+)\)")
TOP_LEVEL_KEY_RE = re.compile(r"^([A-Za-z0-9_-]+):(?:\s*(.*))?$")
FENCE_RE = re.compile(r"^(```|~~~).*?^\1", re.MULTILINE | re.DOTALL)
LOG_DATE_RE = re.compile(r"^## (\d{4}-\d{2}-\d{2})$", re.MULTILINE)
URI_SCHEME_RE = re.compile(r"^[A-Za-z][A-Za-z0-9+.-]*:")
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")
ACTOR_RE = re.compile(r"^(?:[^\s/:]+/[^\s/:]+|[A-Za-z][A-Za-z0-9+.-]*:.+)$")
EXCLUDED_DIRECTORIES = {
    ".git",
    ".venv",
    "venv",
    "target",
    "node_modules",
    ".pytest_cache",
    ".ruff_cache",
    "__pycache__",
    "build",
    "citydata",
    "shots",
}
LOCAL_DATA_DIRECTORY = ("citydata",)
REQUIRED_DIRECTORIES = ("src", "linux", "tools", "cities", "llm-wiki", "scripts")
REQUIRED_FILES = ("README.md", "AGENTS.md", "Makefile", "gridlock.cpp")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.MULTILINE)

errors: list[str] = []
warnings: list[str] = []


def relative(path: Path) -> str:
    return path.relative_to(ROOT).as_posix()


def excluded_local_tree(path: Path) -> bool:
    rel = path.relative_to(ROOT).parts
    return bool(EXCLUDED_DIRECTORIES.intersection(rel)) or rel[:1] == LOCAL_DATA_DIRECTORY


def repository_files() -> list[Path]:
    found: list[Path] = []
    stack = [ROOT]
    while stack:
        directory = stack.pop()
        for path in directory.iterdir():
            if excluded_local_tree(path):
                continue
            if path.is_dir():
                stack.append(path)
            else:
                found.append(path)
    return sorted(found)


def frontmatter(path: Path) -> tuple[dict[str, str], list[str]]:
    lines = path.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0] != "---":
        errors.append(f"{relative(path)}: missing opening YAML frontmatter")
        return {}, []
    try:
        closing = lines.index("---", 1)
    except ValueError:
        errors.append(f"{relative(path)}: missing closing YAML frontmatter")
        return {}, []

    raw = lines[1:closing]
    data: dict[str, str] = {}
    nested_keys: set[str] = set()
    list_item_keys: set[str] | None = None
    for line_number, line in enumerate(raw, start=2):
        if "\t" in line:
            errors.append(f"{relative(path)}:{line_number}: tab in YAML frontmatter")
        if re.search(r"(?:^|[\s:,\[{])![A-Za-z]", line):
            errors.append(f"{relative(path)}:{line_number}: custom YAML tag is not allowed")
        if not line or line.isspace() or line.lstrip().startswith(("#", "-")):
            stripped = line.lstrip()
            if stripped.startswith("- "):
                list_item_keys = set()
                item_match = TOP_LEVEL_KEY_RE.match(stripped[2:])
                if item_match:
                    list_item_keys.add(item_match.group(1))
            continue
        if line.startswith(" "):
            nested_match = re.match(r"^\s+([A-Za-z0-9_-]+):", line)
            if not nested_match:
                errors.append(
                    f"{relative(path)}:{line_number}: malformed nested YAML entry"
                )
                continue
            key = nested_match.group(1)
            key_set = list_item_keys if list_item_keys is not None else nested_keys
            if key in key_set:
                errors.append(
                    f"{relative(path)}:{line_number}: duplicate YAML key {key!r}"
                )
            key_set.add(key)
            continue
        match = TOP_LEVEL_KEY_RE.match(line)
        if not match:
            errors.append(f"{relative(path)}:{line_number}: malformed YAML entry")
            continue
        key = match.group(1)
        if key in data:
            errors.append(f"{relative(path)}:{line_number}: duplicate YAML key {key!r}")
        data[key] = (match.group(2) or "").strip().strip("'\"")
        nested_keys = set()
        list_item_keys = None
    return data, raw


def bundle_of(path: Path) -> Path | None:
    """The OKF bundle a file belongs to (the innermost one), if any."""
    inside = [bundle for bundle in BUNDLES if path.is_relative_to(bundle)]
    return max(inside, key=lambda bundle: len(bundle.parts)) if inside else None


def local_target(source: Path, raw_target: str) -> Path | None:
    target = raw_target.strip().strip("<>")
    if target.startswith("#") or URI_SCHEME_RE.match(target):
        return None
    target = unquote(target.split("#", 1)[0])
    if not target:
        return None
    if target.startswith("/"):
        return ((bundle_of(source) or WIKI) / target.lstrip("/")).resolve()
    return (source.parent / target).resolve()


def validate_links(path: Path) -> None:
    text = FENCE_RE.sub("", path.read_text(encoding="utf-8"))
    for raw_target in LINK_RE.findall(text):
        if " " in raw_target:
            errors.append(
                f"{relative(path)}: link target must percent-encode spaces {raw_target!r}"
            )
            continue
        target = local_target(path, raw_target)
        if target is None:
            continue
        bundle = bundle_of(path)
        if bundle is not None and not target.is_relative_to(bundle):
            errors.append(
                f"{relative(path)}: OKF v0.3 link escapes the bundle root; "
                "use an absolute URL"
            )
        elif not target.exists():
            errors.append(f"{relative(path)}: unresolved relative link {raw_target!r}")


def validate_path_fields(path: Path, raw_frontmatter: list[str]) -> None:
    for line in raw_frontmatter:
        match = re.match(
            r"^\s*(?:-\s+)?(?:resource|superseded_by|computation):\s*(.+?)\s*$",
            line,
        )
        if not match:
            continue
        raw_target = match.group(1).strip().strip("'\"")
        if " " in raw_target:
            errors.append(
                f"{relative(path)}: path field must percent-encode spaces {raw_target!r}"
            )
            continue
        target = local_target(path, raw_target)
        if target is None:
            continue
        if not target.is_relative_to(bundle_of(path) or WIKI):
            errors.append(
                f"{relative(path)}: OKF v0.3 path field escapes the bundle root; "
                "use an absolute URL"
            )
        elif not target.exists():
            errors.append(
                f"{relative(path)}: unresolved frontmatter path {raw_target!r}"
            )


def nested_events(raw_frontmatter: list[str], key: str) -> list[dict[str, str]]:
    events: list[dict[str, str]] = []
    in_block = False
    current: dict[str, str] | None = None
    for line in raw_frontmatter:
        if not in_block:
            if line == f"{key}:":
                in_block = True
            continue
        if line and not line.startswith(" "):
            break
        match = re.match(r"^\s+(-\s+)?([A-Za-z0-9_-]+):\s*(.*?)\s*$", line)
        if not match:
            continue
        starts_event, item_key, value = match.groups()
        if starts_event or current is None:
            current = {}
            events.append(current)
        current[item_key] = value.strip().strip("'\"")
    return events


def parse_rfc3339(value: str) -> datetime:
    if DATE_RE.fullmatch(value):
        return datetime.fromisoformat(f"{value}T00:00:00+00:00")
    if "T" not in value or not (value.endswith("Z") or re.search(r"[+-]\d{2}:\d{2}$", value)):
        raise ValueError
    parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
    if parsed.tzinfo is None:
        raise ValueError
    return parsed


def validate_lifecycle(path: Path, data: dict[str, str], raw: list[str]) -> None:
    parsed_events: dict[str, list[datetime]] = {}
    for key in ("generated", "verified"):
        if key not in data:
            continue
        events = nested_events(raw, key)
        if not events and data[key] != "[]":
            errors.append(f"{relative(path)}: malformed {key} lifecycle metadata")
            continue
        parsed_events[key] = []
        for index, event in enumerate(events):
            actor = event.get("by", "").strip()
            stamp = event.get("at", "").strip()
            label = f"{relative(path)}: {key}[{index}]"
            if not actor:
                errors.append(f"{label} has no actor")
            elif not ACTOR_RE.fullmatch(actor):
                errors.append(f"{label} has malformed actor {actor!r}")
            try:
                if DATE_RE.fullmatch(stamp):
                    raise ValueError
                parsed_events[key].append(parse_rfc3339(stamp))
            except ValueError:
                errors.append(f"{label} needs an RFC 3339 date-time with an offset")

    generated_times = parsed_events.get("generated", [])
    verified_times = parsed_events.get("verified", [])
    if generated_times and verified_times:
        generated_at = generated_times[0]
        if all(verified_at < generated_at for verified_at in verified_times):
            warnings.append(
                f"{relative(path)}: all verification events predate generated.at; "
                "OKF v0.3 trust tier is unverified"
            )

    stale_after = data.get("stale_after")
    if stale_after:
        try:
            parse_rfc3339(stale_after)
        except ValueError:
            errors.append(f"{relative(path)}: stale_after is not RFC 3339")


def validate_agent_instructions() -> None:
    agents = ROOT / "AGENTS.md"
    if not agents.exists():
        errors.append("AGENTS.md: missing root agent instructions")
        return
    text = agents.read_text(encoding="utf-8")
    line_count = len(text.splitlines())
    if line_count > 200:
        errors.append(f"AGENTS.md: {line_count} lines exceeds the 200-line ceiling")
    elif line_count > 150:
        warnings.append(f"AGENTS.md: {line_count} lines is in the 150-200 review range")
    if len(text.encode("utf-8")) > 12_000:
        warnings.append("AGENTS.md exceeds the 12 KB density warning")


def validate_vendor_files() -> None:
    for path in repository_files():
        if path.name in VENDOR_FILES:
            errors.append(f"{relative(path)}: obsolete vendor-specific instructions are present")


def validate_active_documents() -> None:
    documents = [
        ROOT / "AGENTS.md",
        ROOT / "README.md",
        *[path for bundle in BUNDLES for path in sorted(bundle.rglob("*.md"))],
    ]
    for path in documents:
        if not path.exists():
            continue
        text = path.read_text(encoding="utf-8")
        for old_url in SUPERSEDED_OKF_URLS:
            if old_url in text:
                errors.append(f"{relative(path)}: obsolete active OKF specification URL")
        if LOCAL_PATH_RE.search(text):
            errors.append(f"{relative(path)}: contains a local absolute path")
        validate_links(path)


def validate_wiki(bundle: Path = WIKI) -> None:
    name = relative(bundle)
    if not bundle.is_dir():
        errors.append(f"{name}/: OKF bundle is missing")
        return
    root_index = bundle / "index.md"
    if not root_index.exists():
        errors.append(f"{name}/index.md: missing OKF root index")
    else:
        index_data, _ = frontmatter(root_index)
        if index_data.get("okf_version") != "0.3":
            errors.append(f'{name}/index.md: expected okf_version: "0.3"')
        for key in ("title", "description"):
            if not index_data.get(key):
                errors.append(f"{name}/index.md: missing bundle metadata {key!r}")
        allowed_index_keys = {"okf_version", "title", "description", "license"}
        extra = {
            key
            for key in set(index_data) - allowed_index_keys
            if not key.startswith("x-")
        }
        if extra:
            errors.append(
                f"{name}/index.md: unsupported index metadata {sorted(extra)}"
            )
        if CURRENT_OKF_URL not in root_index.read_text(encoding="utf-8"):
            errors.append(f"{name}/index.md: missing current OKF v0.3 specification link")

    log = bundle / "log.md"
    if not log.exists():
        errors.append(f"{name}/log.md: missing maintenance log")
    else:
        log_text = log.read_text(encoding="utf-8")
        if log_text.startswith("---"):
            errors.append(f"{name}/log.md: reserved log must not use frontmatter")
        dates = LOG_DATE_RE.findall(log_text)
        if dates != sorted(dates, reverse=True):
            errors.append(f"{name}/log.md: dated entries must be newest first")

    for path in sorted(bundle.rglob("*.md")):
        if bundle_of(path) != bundle:
            continue
        if path.name in {"index.md", "log.md"}:
            continue
        first_line = path.read_text(encoding="utf-8").splitlines()[:1]
        if first_line != ["---"]:
            warnings.append(
                f"{relative(path)}: Markdown without concept frontmatter is skipped by OKF"
            )
            continue
        data, raw = frontmatter(path)
        if not data.get("type"):
            warnings.append(
                f"{relative(path)}: Markdown without a non-empty type is not an OKF concept"
            )
            continue
        status = data.get("status")
        if status and status not in VALID_STATUSES:
            errors.append(
                f"{relative(path)}: invalid status {status!r}; "
                f"expected one of {sorted(VALID_STATUSES)}"
            )
        if data.get("superseded_by") and status != "deprecated":
            errors.append(
                f"{relative(path)}: superseded_by is valid only with status: deprecated"
            )
        validate_path_fields(path, raw)
        validate_lifecycle(path, data, raw)


def validate_gitignore() -> None:
    path = ROOT / ".gitignore"
    if not path.exists():
        errors.append(".gitignore: missing local secret and artifact boundaries")
        return
    entries = {
        line.strip()
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    }
    # Local build output and raw downloads (AGENTS.md, Universal boundaries).
    for required in ("/build/", "/forest-city", "/citydata/", "/shots/", "__pycache__/"):
        if required not in entries:
            errors.append(f".gitignore: missing required entry {required!r}")


def validate_includes() -> None:
    """The single-program build: every quoted include resolves, and no source file is orphaned."""
    included: set[Path] = set()
    sources = [ROOT / "gridlock.cpp", *sorted((ROOT / "src").iterdir()), *sorted((ROOT / "linux").glob("*.*"))]
    for source in sources:
        if not source.is_file() or source.suffix not in {".cpp", ".h", ".inc"}:
            continue
        for name in INCLUDE_RE.findall(source.read_text(encoding="utf-8", errors="replace")):
            target = (source.parent / name).resolve()
            if not target.exists():
                errors.append(f"{relative(source)}: #include {name!r} does not resolve")
            included.add(target)
    for path in sorted((ROOT / "src").iterdir()):
        if path.suffix in {".h", ".inc"} and path.resolve() not in included:
            errors.append(f"{relative(path)}: not included anywhere; gridlock.cpp would not build it")


def validate_layout() -> None:
    for name in REQUIRED_DIRECTORIES:
        if not (ROOT / name).is_dir():
            errors.append(f"{name}/: required directory is missing")
    for name in REQUIRED_FILES:
        if not (ROOT / name).is_file():
            errors.append(f"{name}: required file is missing")


def validate_sources() -> None:
    """Every shop front and building drawn by hand says in "note" which pictures it was drawn after."""
    for path in sorted((ROOT / "tools" / "cities").glob("*.json")):
        city = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(city, dict):
            continue
        fronts, buildings = city.get("fronts"), city.get("buildings")
        named = list(fronts.items()) if isinstance(fronts, dict) else []
        if isinstance(buildings, list):
            named += [(b.get("name") or f"building {b.get('id') or b.get('at')}", b) for b in buildings if isinstance(b, dict)]
        for name, item in named:
            if isinstance(item, dict) and not item.get("note"):
                errors.append(f'{relative(path)}: {name[:80]}: no "note" that says which pictures it was drawn after, and when')


def main() -> int:
    validate_agent_instructions()
    validate_vendor_files()
    validate_active_documents()
    for bundle in BUNDLES:
        validate_wiki(bundle)
    validate_gitignore()
    validate_includes()
    validate_layout()
    validate_sources()

    for warning in warnings:
        print(f"WARNING: {warning}")
    for error in errors:
        print(f"ERROR: {error}")

    if errors:
        print(
            f"Repository context check failed with {len(errors)} error(s) "
            f"and {len(warnings)} warning(s)."
        )
        return 1

    print(f"Repository context check passed with {len(warnings)} warning(s).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
