#!/usr/bin/env python3
"""Writes UPSTREAM-LAYERS.md: which files of src/ come from upstream MMapper unchanged (as-is), which are upstream
files we changed, and which are ours alone.

    python3 tools/upstream_layers.py [UPSTREAM_REF]      # default: origin/master

Files are compared with the upstream commit this branch is based on (the merge base of HEAD and UPSTREAM_REF), so a
file upstream moved or changed after that point still counts by what we took. Files upstream changed since then are
listed apart: they are the ones a refresh from upstream would bring new content to.
"""

import collections
import os
import subprocess
import sys


def git(*args: str) -> str:
    return subprocess.run(("git",) + args, capture_output=True, text=True, check=False).stdout


def exists(ref: str, path: str) -> bool:
    return subprocess.run(("git", "cat-file", "-e", f"{ref}:{path}"), capture_output=True, check=False).returncode == 0


def changed_lines(ref_a: str, ref_b: str, path: str) -> int:
    fields = git("diff", "--numstat", ref_a, ref_b, "--", path).split()
    return int(fields[0]) + int(fields[1]) if fields and fields[0].isdigit() else 0


def main() -> None:
    upstream = sys.argv[1] if len(sys.argv) > 1 else "origin/master"
    base = git("merge-base", "HEAD", upstream).strip()
    if not base:
        sys.exit(f"no merge base with {upstream}: fetch it first (git fetch origin master)")
    files = [f for f in git("ls-files", "src").split() if f.endswith((".cpp", ".h", ".inc"))]
    rows = []
    for path in files:
        with open(path, errors="replace") as handle:
            lines = sum(1 for _ in handle)
        if not exists(base, path):
            rows.append((path, lines, "ours", 0, False))
            continue
        ours = changed_lines(base, "HEAD", path)
        moved_on = (not exists(upstream, path)) or changed_lines(base, upstream, path) > 0
        rows.append((path, lines, "as-is" if ours == 0 else "changed", ours, moved_on))

    totals = collections.defaultdict(lambda: [0, 0])
    by_dir = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    for path, lines, kind, _, _ in rows:
        totals[kind][0] += 1
        totals[kind][1] += lines
        by_dir[os.path.dirname(path)][kind][0] += 1
        by_dir[os.path.dirname(path)][kind][1] += lines

    short_base = git("rev-parse", "--short", base).strip()
    short_up = git("rev-parse", "--short", upstream).strip()
    out = [f"""# Upstream and local code in the MMapper core

What in this branch (`exp/core-backend`) comes from upstream MMapper unchanged, what is upstream code we changed, and
what is ours alone. Kept for later use: splitting the core into an "upstream, copied as-is" layer and our own layer,
refreshing from upstream by copying whole files, or leaving upstream behind.

- Compared with the upstream commit this branch is based on: `{short_base}` (the merge base with `{upstream}`, which is
  `{short_up}` now). Only `src/` C++ (`.cpp`, `.h`, `.inc`); tests, CMake and resources are not counted.
- **as-is**: identical to upstream at that commit. **changed**: an upstream file that differs; the number is lines added
  plus removed, so a mostly-deleted file counts high. **ours**: no such file upstream (the fork's frontend and line
  readers, the library, the standalone wrapper).
- **upstream moved on**: upstream changed or moved the file after our base; a refresh would bring new content there.
- Regenerate after merges: `python3 tools/upstream_layers.py` (fetch `origin master` first).

## Totals

| Kind | Files | Lines |
|---|---|---|"""]
    for kind in ("as-is", "changed", "ours"):
        out.append(f"| {kind} | {totals[kind][0]} | {totals[kind][1]:,} |")
    out.append("\n## By directory\n\n| Directory | as-is files / lines | changed files / lines | ours files / lines |\n"
               "|---|---|---|---|")
    for directory in sorted(by_dir):
        c = by_dir[directory]
        out.append(f"| `{directory}` | {c['as-is'][0]} / {c['as-is'][1]:,} | {c['changed'][0]} / {c['changed'][1]:,} "
                   f"| {c['ours'][0]} / {c['ours'][1]:,} |")
    out.append("""
## Reading it

- **Taken as-is** (candidates for a copied, never-edited upstream layer): most of `src/global/` (string, ANSI,
  character-set, flag and signal helpers), the telnet and GMCP engine in `src/proxy/` (`AbstractTelnet`,
  `telnetfilter`, `TextCodec`, `GmcpMessage/Module/Utils`, the socket interfaces), `src/clock/` and the small value
  types in `src/map/`.
- **Changed upstream files**: lightly (`MudTelnet`, `UserTelnet`: only the emoji step removed) or deeply (the session
  wiring `proxy.cpp`, `connectionlistener`, `mumesocket`; `mumexmlparser*` with our hooks into the line readers; the cut
  `abstractparser*`; `configuration`; `gameobserver.h`; `main.cpp`). Merges from upstream conflict here.
- **Ours**: `src/frontend/` (packages, replay, Log ranking, command runner), the line readers in `src/parser/` (combat,
  trade, character, rooms, doors, followers, login, …), `src/core/` (the library) and `src/standalone/`.
- `src/parser/` is mostly ours: only the XML parser, the command queue and the cut user parser come from upstream.

## Every file
""")
    for kind in ("as-is", "changed", "ours"):
        chosen = [r for r in rows if r[2] == kind]
        out.append(f"### {kind} ({len(chosen)} files)\n")
        if kind == "ours":
            out.append("| File | Lines |\n|---|---|")
            out.extend(f"| `{p}` | {n} |" for p, n, _, _, _ in sorted(chosen))
        else:
            if kind == "changed":
                chosen.sort(key=lambda r: -r[3])
                out.append("| File | Lines | Changed lines | Upstream moved on |\n|---|---|---|---|")
                out.extend(f"| `{p}` | {n} | {ch} | {'yes' if m else ''} |" for p, n, _, ch, m in chosen)
            else:
                chosen.sort()
                out.append("| File | Lines | Upstream moved on |\n|---|---|---|")
                out.extend(f"| `{p}` | {n} | {'yes' if m else ''} |" for p, n, _, _, m in chosen)
        out.append("")
    with open("UPSTREAM-LAYERS.md", "w") as handle:
        handle.write("\n".join(out))
    print({k: tuple(v) for k, v in totals.items()})


if __name__ == "__main__":
    main()
