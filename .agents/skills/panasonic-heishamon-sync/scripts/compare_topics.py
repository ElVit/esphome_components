#!/usr/bin/env python3
"""Compare the Panasonic heat pump component with upstream HeishaMon.

The component in components/panasonic_heatpump implements a subset of the
HeishaMon protocol. This helper extracts the implemented TOP/XTOP/OPT/SET IDs
and compares them with upstream MQTT-Topics.md and HeishaMon/decode.h.

Usage:
    python3 .agents/skills/panasonic-heishamon-sync/scripts/compare_topics.py
    python3 .agents/skills/panasonic-heishamon-sync/scripts/compare_topics.py --ref 6f1ce61b
    python3 .agents/skills/panasonic-heishamon-sync/scripts/compare_topics.py \\
        --upstream-doc /tmp/MQTT-Topics.md --upstream-decode-h /tmp/decode.h
    python3 .agents/skills/panasonic-heishamon-sync/scripts/compare_topics.py --fail-on-drift
"""

import argparse
import difflib
import json
import re
import sys
import urllib.request
from pathlib import Path

RAW_URL = "https://raw.githubusercontent.com/heishamon/HeishaMon/{ref}/{path}"
COMMITS_URL = (
    "https://api.github.com/repos/heishamon/HeishaMon/commits"
    "?path=MQTT-Topics.md&per_page=1"
)

KINDS = ("TOP", "XTOP", "OPT", "SET")
# XTOP has to come before TOP so the alternation does not stop at "TOP" in "XTOP".
ROW_RE = re.compile(r"^(XTOP|TOP|OPT|SET)(\d+)[ \t]*\|[ \t]*([^|]*?)[ \t]*\|", re.MULTILINE)
CONF_RE = re.compile(
    r"CONF_(TOP|XTOP|OPT|SET)(\d+)(?:_\d+)?[ \t]*=[ \t]*[\"'][^\"'\n]*[\"'][ \t]*(?:#[ \t]*(.*))?$",
    re.MULTILINE,
)
SIMILARITY_THRESHOLD = 0.6


def fetch(url):
    request = urllib.request.Request(url, headers={"User-Agent": "esphome-panasonic-sync"})
    with urllib.request.urlopen(request, timeout=30) as response:
        return response.read().decode("utf-8")


def read_source(path, url):
    if path:
        return Path(path).read_text(encoding="utf-8")
    return fetch(url)


def parse_upstream_doc(text):
    """Return {(kind, id): topic_name} from MQTT-Topics.md tables."""
    entries = {}
    for kind, number, name in ROW_RE.findall(text):
        topic = name.split("/")[-1]
        entries.setdefault((kind, int(number)), topic)
    return entries


def parse_array(text, declaration):
    """Extract the initializer items of a C array such as topicBytes[]."""
    match = re.search(r"(?<![A-Za-z0-9_])" + re.escape(declaration), text)
    if not match:
        return []
    start = text.find("{", match.end())
    if start < 0:
        return []
    depth = 0
    body = None
    for index in range(start, len(text)):
        char = text[index]
        if char == "{":
            depth += 1
        elif char == "}":
            depth -= 1
            if depth == 0:
                body = text[start + 1 : index]
                break
    if body is None:
        return []
    body = re.sub(r"/\*.*?\*/", "", body, flags=re.DOTALL)
    body = re.sub(r"//[^\n]*", "", body)
    return [item.strip().strip('"') for item in body.split(",") if item.strip()]


def parse_upstream_decode(text):
    """Return {("TOP", id): {name, byte, function}} from decode.h."""
    names = parse_array(text, "topics[][MAX_TOPIC_LEN]")
    byte_indices = parse_array(text, "topicBytes[]")
    functions = parse_array(text, "topicFunctions[]")
    details = {}
    for number, name in enumerate(names):
        details[("TOP", number)] = {
            "name": name,
            "byte": byte_indices[number] if number < len(byte_indices) else "",
            "function": functions[number] if number < len(functions) else "",
        }
    return details


def parse_local(repo_root):
    """Return ({key: comment}, {key: definition_count}) for the component."""
    entries = {}
    counts = {}
    component = repo_root / "components" / "panasonic_heatpump"
    for path in sorted(component.rglob("*.py")):
        text = path.read_text(encoding="utf-8")
        for kind, number, comment in CONF_RE.findall(text):
            key = (kind, int(number))
            counts[key] = counts.get(key, 0) + 1
            if key not in entries:
                entries[key] = (comment or "").strip()
    return entries, counts


def normalize(name):
    return re.sub(r"[^a-z0-9]", "", name.lower())


def similarity(first, second):
    return difflib.SequenceMatcher(None, normalize(first), normalize(second)).ratio()


def format_counts(entries):
    parts = []
    for kind in KINDS:
        parts.append(f"{sum(1 for key in entries if key[0] == kind)} {kind}")
    return ", ".join(parts)


def format_entry(key, name, detail=None):
    kind, number = key
    line = f"{kind}{number:<4} {name:<34}"
    if detail:
        byte = detail.get("byte", "")
        function = detail.get("function", "")
        if byte:
            line += f" byte {byte:<5}"
        if function:
            line += f" {function}"
    return line.rstrip()


def upstream_commit(ref):
    try:
        data = json.loads(fetch(f"{COMMITS_URL}&sha={ref}"))
    except Exception:
        return None
    if not data:
        return None
    commit = data[0]
    return commit["sha"][:8], commit["commit"]["author"]["date"][:10]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ref", default="main", help="upstream ref (branch, tag, or commit)")
    parser.add_argument("--upstream-doc", help="local MQTT-Topics.md instead of fetching")
    parser.add_argument("--upstream-decode-h", help="local HeishaMon/decode.h instead of fetching")
    parser.add_argument(
        "--repo-root",
        default=str(Path(__file__).resolve().parents[4]),
        help="repository root (default: detected from the script location)",
    )
    parser.add_argument("--fail-on-drift", action="store_true", help="exit 1 when differences exist")
    args = parser.parse_args()

    repo_root = Path(args.repo_root).resolve()
    component = repo_root / "components" / "panasonic_heatpump"
    if not component.is_dir():
        print(f"error: {component} not found, pass --repo-root", file=sys.stderr)
        return 2

    try:
        doc_text = read_source(args.upstream_doc, RAW_URL.format(ref=args.ref, path="MQTT-Topics.md"))
        decode_text = read_source(
            args.upstream_decode_h, RAW_URL.format(ref=args.ref, path="HeishaMon/decode.h")
        )
    except Exception as error:
        print(f"error: could not read upstream sources: {error}", file=sys.stderr)
        print("hint: use --upstream-doc and --upstream-decode-h for offline runs", file=sys.stderr)
        return 2

    upstream = parse_upstream_doc(doc_text)
    details = parse_upstream_decode(decode_text)
    local, counts = parse_local(repo_root)

    missing = sorted(set(upstream) - set(local), key=lambda key: (KINDS.index(key[0]), key[1]))
    extra = sorted(set(local) - set(upstream), key=lambda key: (KINDS.index(key[0]), key[1]))
    drifted = []
    for key in sorted(set(upstream) & set(local), key=lambda key: (KINDS.index(key[0]), key[1])):
        if counts.get(key, 0) > 1:
            continue  # compound id such as SET16, split into several entities
        local_name = local[key]
        if not local_name:
            continue
        if similarity(local_name, upstream[key]) < SIMILARITY_THRESHOLD:
            drifted.append((key, upstream[key], local_name))

    commit = None if args.upstream_doc and args.upstream_decode_h else upstream_commit(args.ref)
    if commit:
        print(f"upstream: {args.ref} ({commit[0]}, {commit[1]})")
    else:
        print(f"upstream: {args.ref}")
    print(f"local:    {format_counts(local)}")
    print(f"upstream: {format_counts(upstream)}")

    if missing:
        print("\nMissing locally:")
        for key in missing:
            detail = details.get(key) if key[0] == "TOP" else None
            print("  " + format_entry(key, upstream[key], detail))
    if extra:
        print("\nPresent locally but not documented upstream:")
        for key in extra:
            print("  " + format_entry(key, local.get(key, "")))
    if drifted:
        print("\nSame id, different name (review the meaning):")
        for key, upstream_name, local_name in drifted:
            print(f"  {key[0]}{key[1]}: upstream '{upstream_name}' vs local '{local_name}'")

    if not missing and not extra and not drifted:
        print("\nNo drift detected.")

    drift = bool(missing or extra or drifted)
    return 1 if drift and args.fail_on_drift else 0


if __name__ == "__main__":
    sys.exit(main())
