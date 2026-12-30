from __future__ import annotations

import collections
import pathlib
import re
import sys


def normalize_key(raw: str) -> str:
    s = raw.strip()
    out: list[str] = []
    i = 0
    while i < len(s):
        ch = s[i]
        if ch == "&":
            if i + 1 < len(s) and s[i + 1] == "&":
                out.append("&")
                i += 2
                continue
            if i + 1 < len(s) and s[i + 1].isascii() and s[i + 1].isalnum():
                out.append(s[i + 1])
                i += 2
                continue
        elif ch == "~" and i + 2 < len(s) and s[i + 1].isascii() and s[i + 1].isalnum() and s[i + 2] == "~":
            out.append(s[i + 1])
            i += 3
            continue
        out.append(ch)
        i += 1
    s = "".join(out).rstrip()
    if s.endswith("..."):
        s = s[:-3].rstrip()
    elif s.endswith("…"):
        s = s[:-1].rstrip()
    if s.endswith((":", "：")):
        s = s[:-1].rstrip()
    return re.sub(r"\s+", " ", s).strip()


PLACEHOLDER_RE = re.compile(r"%(?:\d+\$)?[-+#0' ]*\d*(?:\.\d+)?[diuoxXfFeEgGaAcCsp%]|\{\d+\}|\$\{[A-Za-z0-9_]+\}")


def placeholders(text: str) -> list[str]:
    return sorted(PLACEHOLDER_RE.findall(text))


def main() -> int:
    path = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "data/zh_CN.tsv")
    raw = path.read_text(encoding="utf-8-sig")
    entries: dict[str, tuple[str, int]] = {}
    errors: list[str] = []
    warnings: list[str] = []
    for lineno, line in enumerate(raw.splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        if "\t" not in line:
            errors.append(f"{lineno}: missing tab separator")
            continue
        source, value = line.split("\t", 1)
        source = source.strip()
        value = value.strip()
        key = normalize_key(source)
        if not key:
            errors.append(f"{lineno}: empty key")
            continue
        if not value:
            errors.append(f"{lineno}: empty translation for {source!r}")
            continue
        if placeholders(source) != placeholders(value):
            errors.append(
                f"{lineno}: placeholder mismatch for {source!r}: "
                f"{placeholders(source)} != {placeholders(value)}"
            )
        trailing_punct_expected = (
            value.endswith(("...", "…")) and source.strip().endswith(("...", "…"))
        ) or (
            value.endswith((":", "：")) and source.strip().endswith((":", "："))
        )
        if value.endswith(("...", "…", ":", "：")) and not trailing_punct_expected:
            warnings.append(f"{lineno}: value has trailing punctuation that runtime strips: {value!r}")
        if re.search(r"\(&[A-Za-z0-9]\)", value):
            errors.append(f"{lineno}: translation contains an explicit accelerator: {value!r}")
        if key in entries:
            previous, prevline = entries[key]
            if previous != value:
                errors.append(
                    f"{lineno}: conflicting duplicate key {key!r}: "
                    f"line {prevline} has {previous!r}, line {lineno} has {value!r}"
                )
            continue
        entries[key] = (value, lineno)

    print(f"entries={len(entries)} errors={len(errors)} warnings={len(warnings)}")
    for msg in errors:
        print(f"ERROR: {msg}")
    for msg in warnings[:200]:
        print(f"WARN: {msg}")
    if len(warnings) > 200:
        print(f"WARN: ... {len(warnings) - 200} more warnings")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())

