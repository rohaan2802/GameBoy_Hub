"""Keep the figure gallery and the README figure list in sync.

Both are generated from tools/figures.json, so the order, headings and captions
cannot drift between the website and the README.

Usage:
    python tools/sync_figures.py
"""

from __future__ import annotations

import html
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DATA = json.loads((ROOT / "tools" / "figures.json").read_text(encoding="utf-8"))["figures"]

INDEX = ROOT / "docs" / "index.html"
README = ROOT / "README.md"

GALLERY_START = "<!-- gallery:start -->"
GALLERY_END = "<!-- gallery:end -->"
FIGURES_START = "<!-- figures:start -->"
FIGURES_END = "<!-- figures:end -->"

CATEGORY_LABEL = {
    "hub": "Hub",
    "snake": "Snake",
    "hangman": "Hangman",
    "wordle": "Wordle",
    "engineering": "Build and tests",
    "data": "Data",
}


def gallery_block() -> str:
    lines = ['<div class="gallery" id="gallery-grid">']
    for number, figure in enumerate(DATA, start=1):
        label = CATEGORY_LABEL[figure["category"]]
        lines.append(
            f'  <figure class="shot" data-cat="{figure["category"]}" '
            f'data-full="assets/figures/{figure["file"]}.png" '
            f'data-caption="{html.escape(figure["caption"], quote=True)}">'
        )
        lines.append(
            f'    <button class="shot-btn" type="button" '
            f'aria-label="Enlarge: {html.escape(figure["title"], quote=True)}">'
        )
        lines.append(
            f'      <span class="thumb"><img src="assets/thumbs/{figure["file"]}.webp" '
            f'alt="{html.escape(figure["alt"], quote=True)}" width="960" height="600" '
            f'loading="lazy" decoding="async"></span>'
        )
        lines.append("    </button>")
        lines.append(
            f'    <figcaption>{number}. {html.escape(figure["title"])}<span>{label}</span></figcaption>'
        )
        lines.append("  </figure>")
    lines.append("</div>")
    return "\n".join(lines)


# README figures are 1440x900. Full width makes each one taller than the
# screen, so they are rendered at a fixed, readable width instead (GitHub
# honours the width attribute, unlike Markdown image syntax).
README_IMAGE_WIDTH = 690


def readme_block() -> str:
    lines = []
    for number, figure in enumerate(DATA, start=1):
        src = f"docs/assets/figures/{figure['file']}.png"
        lines.append(f"#### {number}. {figure['title']}")
        lines.append("")
        lines.append(
            f'<a href="{src}"><img src="{src}" width="{README_IMAGE_WIDTH}" '
            f'alt="{html.escape(figure['alt'], quote=True)}"></a>'
        )
        lines.append("")
        lines.append(figure["caption"])
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def replace_block(path: Path, start: str, end: str, block: str) -> None:
    text = path.read_text(encoding="utf-8")
    if start not in text or end not in text:
        raise SystemExit(f"markers missing in {path.name}")
    head, rest = text.split(start, 1)
    _, tail = rest.split(end, 1)
    path.write_text(f"{head}{start}\n{block}{end}{tail}", encoding="utf-8")


def main() -> int:
    replace_block(INDEX, GALLERY_START, GALLERY_END, gallery_block())
    replace_block(README, FIGURES_START, FIGURES_END, readme_block())
    print(f"synced {len(DATA)} figures into index.html and README.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
