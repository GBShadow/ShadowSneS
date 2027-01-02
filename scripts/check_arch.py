#!/usr/bin/env python3
"""
Deterministic architecture boundary checker for ShadowSneS (PSP layer).

Checks (strict mode):
- Max 450 lines for .c/.cpp files under psp/{platform,core,features,ui}/.
- Optional: psp/psp.cpp <= 650 lines with --check-root.
- No #include "psp.h" or <psp*.h> inside psp/core/.
- No #include "*.c" inside psp/{platform,core,features,ui}/.
- No circular #include graph among headers under psp/{core,platform,ui,features}/.

Usage:
    python scripts/check_arch.py --strict
    python scripts/check_arch.py --strict --check-root
    python scripts/check_arch.py --selftest
"""
from __future__ import annotations

import argparse
import os
import re
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
PSP_DIR = REPO_ROOT / "psp"
MODULAR_DIRS = ("platform", "core", "features", "ui")
SOURCE_EXTS = {".c", ".cpp", ".h"}
CODE_EXTS = {".c", ".cpp"}
HEADER_EXTS = {".h"}
MAX_LINES = 450
ROOT_MAX_LINES = 650
ROOT_FILE_REL = Path("psp/psp.cpp")

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*([<"])([^>"]+)[>"]')


def iter_files(base: Path, exts: set[str]) -> list[Path]:
    if not base.exists():
        return []
    out: list[Path] = []
    for path in sorted(base.rglob("*")):
        if path.is_file() and path.suffix.lower() in exts:
            out.append(path)
    return out


def modular_code_files(psp_dir: Path) -> list[Path]:
    files: list[Path] = []
    for name in MODULAR_DIRS:
        files.extend(iter_files(psp_dir / name, CODE_EXTS))
    return files


def modular_header_files(psp_dir: Path) -> list[Path]:
    files: list[Path] = []
    for name in MODULAR_DIRS:
        files.extend(iter_files(psp_dir / name, HEADER_EXTS))
    return files


def all_modular_files(psp_dir: Path) -> list[Path]:
    files: list[Path] = []
    for name in MODULAR_DIRS:
        files.extend(iter_files(psp_dir / name, SOURCE_EXTS))
    return files


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def line_count(path: Path) -> int:
    # Count physical lines; include final line even without trailing newline.
    text = read_text(path)
    if not text:
        return 0
    return text.count("\n") + (0 if text.endswith("\n") else 1)


def rel(path: Path, root: Path) -> str:
    try:
        return path.resolve().relative_to(root.resolve()).as_posix()
    except Exception:
        return path.as_posix()


def check_line_limits(psp_dir: Path, root: Path, check_root: bool) -> list[str]:
    errors: list[str] = []
    for path in modular_code_files(psp_dir):
        n = line_count(path)
        if n > MAX_LINES:
            errors.append(
                f"{rel(path, root)}: {n} lines (max {MAX_LINES} for modular .c/.cpp)"
            )
    if check_root:
        root_file = root / ROOT_FILE_REL
        if root_file.exists():
            n = line_count(root_file)
            if n > ROOT_MAX_LINES:
                errors.append(
                    f"{rel(root_file, root)}: {n} lines (max {ROOT_MAX_LINES} for composition root)"
                )
    return errors


def check_core_psp_includes(psp_dir: Path, root: Path) -> list[str]:
    errors: list[str] = []
    core_dir = psp_dir / "core"
    for path in iter_files(core_dir, SOURCE_EXTS):
        for lineno, line in enumerate(read_text(path).splitlines(), start=1):
            m = INCLUDE_RE.match(line)
            if not m:
                continue
            token = m.group(2).strip()
            norm = token.lower()
            base = norm.rsplit('/', 1)[-1].rsplit('\\', 1)[-1]
            # Forbid PSPSDK headers: psp.h and psp<name>.h (e.g. pspkernel.h, pspctrl.h).
            # Keep local project headers like psp_something.h out of this rule.
            is_psp_header = base == "psp.h" or bool(re.match(r"^psp[a-z0-9]+\.h$", base))
            if is_psp_header:
                errors.append(
                    f"{rel(path, root)}:{lineno}: forbidden PSPSDK include '{token}' in psp/core/"
                )
    return errors


def check_c_includes(psp_dir: Path, root: Path) -> list[str]:
    errors: list[str] = []
    for path in all_modular_files(psp_dir):
        for lineno, line in enumerate(read_text(path).splitlines(), start=1):
            m = INCLUDE_RE.match(line)
            if not m:
                continue
            token = m.group(2).strip()
            if token.lower().endswith(".c"):
                errors.append(
                    f"{rel(path, root)}:{lineno}: forbidden C source include '{token}' (unity-build)"
                )
    return errors


def resolve_include(source: Path, token: str, include_roots: list[Path]) -> Path | None:
    # Try relative to source first, then include roots.
    candidates = [source.parent / token]
    for base in include_roots:
        candidates.append(base / token)
    for cand in candidates:
        if cand.exists():
            return cand.resolve()
    return None


def build_header_graph(psp_dir: Path, root: Path) -> tuple[dict[Path, list[Path]], list[str]]:
    # Graph nodes are headers under modular dirs.
    headers = [p.resolve() for p in modular_header_files(psp_dir)]
    header_set = set(headers)
    include_roots = [root, psp_dir] + [psp_dir / name for name in MODULAR_DIRS]
    graph: dict[Path, list[Path]] = {h: [] for h in headers}
    errors: list[str] = []

    for header in headers:
        for lineno, line in enumerate(read_text(header).splitlines(), start=1):
            m = INCLUDE_RE.match(line)
            if not m:
                continue
            token = m.group(2).strip()
            resolved = resolve_include(header, token, include_roots)
            if resolved is None:
                continue
            if resolved in header_set:
                graph[header].append(resolved)
    return graph, errors


def find_cycles(graph: dict[Path, list[Path]]) -> list[list[Path]]:
    WHITE, GRAY, BLACK = 0, 1, 2
    color: dict[Path, int] = {n: WHITE for n in graph}
    stack: list[Path] = []
    pos: dict[Path, int] = {}
    cycles: list[list[Path]] = []

    def dfs(node: Path) -> None:
        color[node] = GRAY
        pos[node] = len(stack)
        stack.append(node)
        for nxt in graph.get(node, []):
            if color.get(nxt, WHITE) == WHITE:
                dfs(nxt)
            elif color.get(nxt) == GRAY:
                start = pos[nxt]
                cycles.append(stack[start:] + [nxt])
        stack.pop()
        del pos[node]
        color[node] = BLACK

    for node in sorted(graph.keys()):
        if color[node] == WHITE:
            dfs(node)
    return cycles


def check_cycles(psp_dir: Path, root: Path) -> list[str]:
    graph, _ = build_header_graph(psp_dir, root)
    cycles = find_cycles(graph)
    errors: list[str] = []
    for cycle in cycles:
        pretty = " -> ".join(rel(p, root) for p in cycle)
        errors.append(f"include cycle detected: {pretty}")
    return errors


def run_strict(psp_dir: Path, root: Path, check_root: bool) -> list[str]:
    errors: list[str] = []
    errors.extend(check_line_limits(psp_dir, root, check_root))
    errors.extend(check_core_psp_includes(psp_dir, root))
    errors.extend(check_c_includes(psp_dir, root))
    errors.extend(check_cycles(psp_dir, root))
    return errors


def _write(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(content, encoding="utf-8")


def run_selftest() -> int:
    failures: list[str] = []

    with tempfile.TemporaryDirectory(prefix="check_arch_selftest_") as tmp:
        root = Path(tmp)
        psp_dir = root / "psp"
        for name in MODULAR_DIRS:
            (psp_dir / name).mkdir(parents=True, exist_ok=True)

        # 1) Line limit violation in modular .c file.
        too_many_lines = "\n".join([f"int line_{i} = {i};" for i in range(MAX_LINES + 2)]) + "\n"
        _write(psp_dir / "core" / "too_big.c", too_many_lines)
        errors = check_line_limits(psp_dir, root, check_root=False)
        if not any("too_big.c" in e and "max 450" in e for e in errors):
            failures.append("selftest: line-limit violation was not detected")

        # 1b) Root line limit only when --check-root is enabled.
        root_psp = psp_dir / "psp.cpp"
        _write(root_psp, "\n".join(["int x;"] * (ROOT_MAX_LINES + 2)) + "\n")
        errors_no_root = check_line_limits(psp_dir, root, check_root=False)
        if any("psp.cpp" in e for e in errors_no_root):
            failures.append("selftest: root psp.cpp should be ignored without --check-root")
        errors_with_root = check_line_limits(psp_dir, root, check_root=True)
        if not any("psp.cpp" in e and "max 650" in e for e in errors_with_root):
            failures.append("selftest: root psp.cpp over-limit was not detected with --check-root")

        # 2) Forbidden PSPSDK include in psp/core.
        _write(psp_dir / "core" / "bad_include.h", '#include <pspkernel.h>\nint x;\n')
        _write(psp_dir / "core" / "bad_include2.h", '#include "psp.h"\nint y;\n')
        errors = check_core_psp_includes(psp_dir, root)
        if not any("bad_include.h" in e and "pspkernel.h" in e for e in errors):
            failures.append("selftest: <psp*.h> include in psp/core/ was not detected")
        if not any("bad_include2.h" in e and "psp.h" in e for e in errors):
            failures.append("selftest: \"psp.h\" include in psp/core/ was not detected")

        # 3) Forbidden .c include (unity-build) in modular dirs.
        _write(psp_dir / "platform" / "unity.c", '#include "helper.c"\n')
        _write(psp_dir / "platform" / "helper.c", "int helper(void){return 1;}\n")
        errors = check_c_includes(psp_dir, root)
        if not any("unity.c" in e and "helper.c" in e for e in errors):
            failures.append("selftest: unity-build .c include was not detected")

        # 4) Include cycle among modular headers.
        _write(psp_dir / "ui" / "a.h", '#ifndef A_H\n#define A_H\n#include "b.h"\n#endif\n')
        _write(psp_dir / "ui" / "b.h", '#ifndef B_H\n#define B_H\n#include "a.h"\n#endif\n')
        errors = check_cycles(psp_dir, root)
        if not any("include cycle detected" in e and "a.h" in e and "b.h" in e for e in errors):
            failures.append("selftest: header include cycle was not detected")

        # 5) A clean case should produce no errors.
        clean_root = root / "clean"
        clean_psp = clean_root / "psp"
        for name in MODULAR_DIRS:
            (clean_psp / name).mkdir(parents=True, exist_ok=True)
        _write(clean_psp / "core" / "ok.h", "#ifndef OK_H\n#define OK_H\nint ok(void);\n#endif\n")
        _write(clean_psp / "core" / "ok.c", '#include "ok.h"\nint ok(void){return 0;}\n')
        clean_errors = run_strict(clean_psp, clean_root, check_root=False)
        if clean_errors:
            failures.append("selftest: clean fixture produced unexpected errors: " + " | ".join(clean_errors))

    if failures:
        print("check_arch selftest: FAIL")
        for f in failures:
            print(f"- {f}")
        return 1

    print("check_arch selftest: PASS")
    print("- line limit rule: ok")
    print("- root check-root gating: ok")
    print("- psp/core PSPSDK include rule: ok")
    print("- unity-build .c include rule: ok")
    print("- header cycle rule: ok")
    print("- clean fixture: ok")
    return 0


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Check ShadowSneS PSP modular architecture boundaries.")
    parser.add_argument("--strict", action="store_true", help="Run strict boundary checks (exit non-zero on violations).")
    parser.add_argument("--selftest", action="store_true", help="Run synthetic self-tests for the checker rules.")
    parser.add_argument("--check-root", action="store_true", help="Also enforce psp/psp.cpp <= 650 lines.")
    parser.add_argument("--root", default=str(REPO_ROOT), help="Repository root (default: script's parent repo).")
    args = parser.parse_args(argv)

    if args.selftest:
        return run_selftest()

    if not args.strict:
        parser.print_usage(sys.stderr)
        print("error: use --strict or --selftest", file=sys.stderr)
        return 2

    root = Path(args.root).resolve()
    psp_dir = root / "psp"
    errors = run_strict(psp_dir, root, check_root=args.check_root)
    if errors:
        print("check_arch strict: FAIL")
        for err in errors:
            print(f"- {err}")
        print(f"Total violations: {len(errors)}")
        return 1

    print("check_arch strict: PASS")
    print(f"- scanned modular dirs: {', '.join('psp/' + d for d in MODULAR_DIRS)}")
    print(f"- max modular lines: {MAX_LINES}")
    if args.check_root:
        print(f"- root limit: {ROOT_FILE_REL.as_posix()} <= {ROOT_MAX_LINES}")
    else:
        print(f"- root limit: skipped ({ROOT_FILE_REL.as_posix()} checked only with --check-root)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
