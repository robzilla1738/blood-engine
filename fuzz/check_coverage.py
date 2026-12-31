#!/usr/bin/env python3
"""Verify every Blood parser/decoder crate has a registered fuzz target.

Blood edition of `fuzz/check_coverage.py` from upstream 80d9660b. The package
manifest is `fuzz/package.blood` and targets are `fuzz/*.blood` totality
entries rather than `cargo-fuzz` Rust binaries.
"""

from __future__ import annotations

import argparse
import json
import pathlib
import re
import sys

FORBIDDEN = ("todo!", "unimplemented!", "dbg!")


def target_files(fuzz_dir: pathlib.Path) -> dict[str, pathlib.Path]:
    targets: dict[str, pathlib.Path] = {}
    for path in sorted(fuzz_dir.glob("*.blood")):
        if path.name.endswith("_tests.blood"):
            continue
        if path.name in ("lib.blood", "package.blood"):
            continue
        targets[path.stem] = path
    return targets


def check_repo(repo_root: pathlib.Path) -> list[str]:
    errors: list[str] = []
    crates_dir = repo_root / "crates"
    fuzz_dir = repo_root / "fuzz"
    registry_path = fuzz_dir / "registry.json"
    package_path = fuzz_dir / "package.blood"

    if not registry_path.is_file():
        return [f"missing fuzz registry: {registry_path}"]
    if not package_path.is_file():
        return [f"missing Blood fuzz package manifest: {package_path}"]

    registry = json.loads(registry_path.read_text(encoding="utf-8"))
    parser_crates: dict[str, list[str]] = registry.get("parser_crates", {})
    non_parser_crates: dict[str, str] = registry.get("non_parser_crates", {})

    actual_crates = {
        p.name
        for p in crates_dir.iterdir()
        if p.is_dir() and (p / "package.blood").is_file()
    }
    overlap = sorted(set(parser_crates) & set(non_parser_crates))
    for crate in overlap:
        errors.append(f"crate listed in both parser_crates and non_parser_crates: {crate}")

    classified = set(parser_crates) | set(non_parser_crates)
    for crate in sorted(actual_crates - classified):
        errors.append(
            f"unclassified crate '{crate}': register a fuzz target in fuzz/registry.json "
            "or document it under non_parser_crates"
        )
    for crate in sorted(classified - actual_crates):
        errors.append(f"stale crate in fuzz/registry.json (not in crates/): {crate}")

    for crate, reason in sorted(non_parser_crates.items()):
        if not isinstance(reason, str) or not reason.strip():
            errors.append(f"non_parser_crates entry '{crate}' needs a non-empty reason")

    bins = target_files(fuzz_dir)
    package_text = package_path.read_text(encoding="utf-8")
    if "include: [\"fuzz/*.blood\"]" not in package_text:
        errors.append("fuzz/package.blood does not batch-include fuzz/*.blood")

    declared = registry.get("parseable_targets")
    if declared is not None:
        declared_set = set(declared)
        if declared_set != set(bins):
            missing_in_registry = sorted(set(bins) - declared_set)
            stale = sorted(declared_set - set(bins))
            if missing_in_registry:
                errors.append(f"targets missing from parseable_targets: {missing_in_registry}")
            if stale:
                errors.append(f"stale targets in parseable_targets: {stale}")

    referenced_targets: set[str] = set()
    for crate, targets in sorted(parser_crates.items()):
        if not targets:
            errors.append(f"parser crate '{crate}' has no registered fuzz targets")
            continue
        stem = crate[3:] if crate.startswith("ae-") else crate
        namespace = "ae." + stem.replace("-", ".")
        namespace_re = re.compile(rf"\b{re.escape(namespace)}\b")
        for target in targets:
            referenced_targets.add(target)
            target_path = bins.get(target)
            if target_path is None:
                errors.append(f"parser crate '{crate}' references unknown target '{target}'")
                continue
            source = target_path.read_text(encoding="utf-8")
            if not namespace_re.search(source):
                errors.append(
                    f"target '{target}' ({target_path.name}) does not reference crate "
                    f"'{crate}' ({namespace})"
                )

    for target, target_path in sorted(bins.items()):
        source = target_path.read_text(encoding="utf-8")
        if "namespace fuzz" not in source:
            errors.append(f"target '{target}' is missing `namespace fuzz`")
        for marker in FORBIDDEN:
            if marker in source:
                errors.append(f"target '{target}' contains forbidden marker {marker!r}")
        if target not in referenced_targets:
            errors.append(f"target '{target}' is not mapped to any crate in fuzz/registry.json")

    seeds_dir = fuzz_dir / "seeds"
    if not seeds_dir.is_dir():
        errors.append("missing fuzz/seeds seed corpus directory")

    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--repo-root",
        type=pathlib.Path,
        default=pathlib.Path(__file__).resolve().parent.parent,
        help="Blood repository root containing crates/ and fuzz/",
    )
    args = parser.parse_args(argv)
    repo_root = args.repo_root.resolve()
    errors = check_repo(repo_root)
    if errors:
        for error in errors:
            print(f"fuzz-coverage: FAIL: {error}", file=sys.stderr)
        return 1

    registry = json.loads((repo_root / "fuzz" / "registry.json").read_text(encoding="utf-8"))
    targets = target_files(repo_root / "fuzz")
    seeds = sum(1 for p in (repo_root / "fuzz" / "seeds").rglob("*") if p.is_file())
    print(
        f"fuzz-coverage: OK ({len(registry['parser_crates'])} parser crates, "
        f"{len(registry['non_parser_crates'])} non-parser crates, "
        f"{len(targets)} Blood fuzz targets, {seeds} seed files)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
