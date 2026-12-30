from __future__ import annotations

import pathlib
import sys


def choose_delimiter(text: str) -> str:
    base = "IDAI18N"
    delimiter = base
    counter = 0
    while f"){delimiter}\"" in text:
        counter += 1
        delimiter = f"{base}{counter}"
    return delimiter


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: embed_catalog.py <input.tsv> <output.cpp>", file=sys.stderr)
        return 2
    source = pathlib.Path(sys.argv[1])
    target = pathlib.Path(sys.argv[2])
    text = source.read_text(encoding="utf-8-sig")
    delimiter = choose_delimiter(text)
    content = (
        "#include <cstddef>\n\n"
        "extern const char kEmbeddedCatalogData[];\n"
        "extern const std::size_t kEmbeddedCatalogSize;\n\n"
        f'const char kEmbeddedCatalogData[] = R"{delimiter}({text}){delimiter}";\n'
        "const std::size_t kEmbeddedCatalogSize = sizeof(kEmbeddedCatalogData) - 1;\n"
    )
    target.parent.mkdir(parents=True, exist_ok=True)
    if not target.exists() or target.read_text(encoding="utf-8") != content:
        target.write_text(content, encoding="utf-8", newline="\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
