"""Build the documentation figures from real program output.

Every image here is derived from something the project actually produced:
captured frames from `gameboy_capture`, the recorded snake run, the Wordle
scoring matrix, and the textual output of the build and the test suite.

The figures sit on a light paper background with a dark-on-light palette. The
game itself is dark olive, so a light canvas gives each screen a hard edge and
keeps it readable when the image is scaled down inside a gallery card.

Usage:
    python tools/build_figures.py
"""

from __future__ import annotations

import json
import textwrap
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
CAPTURES = ROOT / "data" / "captures"
FIGURES = ROOT / "docs" / "assets" / "figures"
THUMBS = ROOT / "docs" / "assets" / "thumbs"

WIDTH, HEIGHT = 1440, 900

# Hex strings so the same constants work for Pillow and matplotlib.
BG = "#f2f3ec"          # paper
PANEL = "#ffffff"       # cards and code blocks
PANEL_ALT = "#eef1e5"   # tinted panel
BORDER = "#c3cbaf"      # hairlines
INK = "#1b2116"         # primary text
MUTED = "#5a6450"       # secondary text
LEAF = "#3f6b32"        # green accent
LEAF_DARK = "#2c4d23"
GOLD = "#8a6d1f"
CHERRY = "#a3382f"
SHADOW = "#d5dcc6"

MONO = Path(matplotlib.get_data_path()) / "fonts" / "ttf" / "DejaVuSansMono.ttf"
MONO_BOLD = Path(matplotlib.get_data_path()) / "fonts" / "ttf" / "DejaVuSansMono-Bold.ttf"


def font(size: int, bold: bool = False) -> ImageFont.FreeTypeFont:
    return ImageFont.truetype(str(MONO_BOLD if bold else MONO), size)


def new_canvas(background: str = BG) -> tuple[Image.Image, ImageDraw.ImageDraw]:
    image = Image.new("RGB", (WIDTH, HEIGHT), background)
    return image, ImageDraw.Draw(image)


# ---------------------------------------------------------------------------
# Captured game frames
# ---------------------------------------------------------------------------
def compose_frame(source: Path, destination: Path) -> None:
    """Places one 960x640 capture on the canvas as large as it will fit.

    The frame is scaled to fill the canvas minus a small margin, so the text in
    the game stays legible even at gallery-card size. A soft shadow and a white
    mount separate the dark screen from the paper background.
    """
    frame = Image.open(source).convert("RGB")
    image, draw = new_canvas()

    margin = 18
    max_w, max_h = WIDTH - margin * 2, HEIGHT - margin * 2
    scale = min(max_w / frame.width, max_h / frame.height)
    new_size = (round(frame.width * scale), round(frame.height * scale))
    scaled = frame.resize(new_size, Image.LANCZOS)

    left = (WIDTH - new_size[0]) // 2
    top = (HEIGHT - new_size[1]) // 2

    pad = 7
    draw.rectangle(
        [left + 6, top + 10, left + new_size[0] + 6, top + new_size[1] + 10],
        fill=SHADOW,
    )
    draw.rectangle(
        [left - pad, top - pad, left + new_size[0] + pad, top + new_size[1] + pad],
        fill=PANEL,
        outline=BORDER,
        width=2,
    )
    image.paste(scaled, (left, top))
    image.save(destination, "PNG", optimize=True)


# ---------------------------------------------------------------------------
# Console output
# ---------------------------------------------------------------------------
def colour_for(line: str) -> str:
    lowered = line.lower()
    if "fail" in lowered or "error" in lowered:
        return CHERRY
    if line.strip().startswith("pass") or "tests passed" in lowered:
        return LEAF_DARK
    if "warning" in lowered:
        return GOLD
    if line.startswith("["):
        return MUTED
    if line.startswith("--"):
        return LEAF
    return INK


def compose_console(title: str, subtitle: str, lines: list[str], destination: Path) -> None:
    image, draw = new_canvas(PANEL_ALT)

    draw.rectangle([28, 28, WIDTH - 28, HEIGHT - 28], fill=PANEL, outline=BORDER, width=2)
    draw.rectangle([28, 28, WIDTH - 28, 96], fill=PANEL_ALT)
    draw.line([28, 96, WIDTH - 28, 96], fill=BORDER, width=2)

    draw.text((60, 46), title, font=font(26, bold=True), fill=INK)
    draw.text(
        (WIDTH - 60 - draw.textlength(subtitle, font=font(18)), 56),
        subtitle,
        font=font(18),
        fill=MUTED,
    )

    body = font(19)
    line_height = 25
    capacity = (HEIGHT - 170) // line_height

    wrapped: list[str] = []
    for raw in lines:
        wrapped.extend(textwrap.wrap(raw, width=104) or [""])

    if len(wrapped) > capacity:
        head = capacity // 2
        tail = capacity - head - 1
        shown = wrapped[:head] + ["..."] + wrapped[-tail:]
    else:
        shown = wrapped

    y = 122
    for piece in shown:
        draw.text((60, y), piece, font=body, fill=colour_for(piece))
        y += line_height

    image.save(destination, "PNG", optimize=True)


# ---------------------------------------------------------------------------
# Repository tree
# ---------------------------------------------------------------------------
TREE_ENTRIES = [
    ("GameBoy_Hub/", 0),
    ("README.md", 1),
    ("LICENSE", 1),
    ("CMakeLists.txt", 1),
    ("run.bat                (configure, build, test, play)", 1),
    ("src/", 1),
    ("main.cpp", 2),
    ("core/", 2),
    ("snake_model.cpp/.hpp", 3),
    ("hangman_model.cpp/.hpp", 3),
    ("wordle_model.cpp/.hpp", 3),
    ("records.cpp/.hpp", 3),
    ("words.cpp/.hpp", 3),
    ("rng.hpp", 3),
    ("ui/", 2),
    ("app.cpp/.hpp", 3),
    ("renderer.cpp/.hpp", 3),
    ("theme.hpp", 3),
    ("tools/", 2),
    ("capture.cpp", 3),
    ("tests/", 1),
    ("test_core.cpp", 2),
    ("data/", 1),
    ("captures/", 2),
    ("18 frames, snake_run.csv, wordle_matrix.json", 3),
    ("records.txt", 3),
    ("docs/", 1),
    ("index.html", 2),
    ("assets/css/style.css", 2),
    ("assets/js/main.js", 2),
    ("assets/figures/  (24 figures)", 2),
    ("assets/thumbs/  (24 thumbnails)", 2),
    ("assets/favicon.svg", 2),
    ("tools/", 1),
    ("build_figures.py", 2),
    ("figures.json", 2),
    ("sync_figures.py", 2),
    ("archive/", 1),
    ("original_single_file/", 2),
    ("i222327_SnakeGame.cpp", 3),
    ("README_original.md", 3),
]


def compose_tree(destination: Path) -> None:
    image, draw = new_canvas(PANEL_ALT)

    draw.rectangle([24, 24, WIDTH - 24, HEIGHT - 24], fill=PANEL, outline=BORDER, width=2)
    draw.text((56, 46), "Repository layout", font=font(24, bold=True), fill=INK)

    body = font(17)
    y = 92
    for name, depth in TREE_ENTRIES:
        x = 64 + depth * 32
        if depth > 0:
            draw.text((x - 24, y), "|", font=body, fill=BORDER)
        colour = LEAF_DARK if name.endswith("/") else INK
        draw.text((x, y), name, font=body, fill=colour)
        y += 19

    image.save(destination, "PNG", optimize=True)


# ---------------------------------------------------------------------------
# Architecture diagram
# ---------------------------------------------------------------------------
def rounded(draw: ImageDraw.ImageDraw, box, fill, outline, radius=14):
    draw.rounded_rectangle(box, radius=radius, fill=fill, outline=outline, width=2)


def compose_architecture(destination: Path) -> None:
    image, draw = new_canvas()
    title = font(30, bold=True)
    label = font(19)
    small = font(16)

    draw.text((40, 26), "GameBoy hub - code structure", font=title, fill=INK)
    draw.text(
        (40, 68),
        "Arrows show what each unit uses. The tinted band is the dependency-free core.",
        font=small,
        fill=MUTED,
    )

    draw.rounded_rectangle([36, 424, WIDTH - 36, 716], radius=20, outline=LEAF, width=2, fill="#f7f9f1")
    draw.text(
        (56, 440),
        "gameboy_core   static library - models, records, word banks, seeded RNG - built and tested without SFML",
        font=small,
        fill=LEAF_DARK,
    )

    def box(x0, y0, x1, y1, name, lines, outline=BORDER, fill=PANEL):
        rounded(draw, [x0, y0, x1, y1], fill, outline)
        draw.text((x0 + 24, y0 + 16), name, font=label, fill=INK)
        for index, line in enumerate(lines):
            draw.text((x0 + 24, y0 + 46 + index * 22), line, font=small, fill=MUTED)

    box(60, 118, 340, 198, "main.cpp", ["argument parsing", "window and events"])
    box(60, 236, 340, 326, "capture.cpp", ["offscreen frames", "run data, records sample"])
    box(386, 118, 666, 226, "ui::App", ["screen state machine", "input, timing, records"])
    box(386, 258, 666, 366, "ui::Renderer", ["menu, records, three games", "draws into any target"])
    box(706, 118, 1010, 226, "SFML 3", ["window and render targets", "text, shapes, fonts"])
    box(1050, 118, 1380, 226, "tests/test_core.cpp", ["172 checks, no framework", "exit code gates the build"])

    models = [
        ("SnakeModel", 60, "cells, food, levels"),
        ("HangmanModel", 400, "letters, hints, gallows"),
        ("WordleModel", 740, "5x5 grid, tile scoring"),
        ("Records / words / Rng", 1080, "best results, banks, RNG"),
    ]
    for name, x, caption in models:
        rounded(draw, [x, 536, x + 300, 646], "#eef3e4", LEAF, 12)
        draw.text((x + 22, 554), name, font=label, fill=INK)
        draw.text((x + 22, 588), caption, font=small, fill=MUTED)

    def arrow(start, end, colour=MUTED):
        draw.line([start, end], fill=colour, width=3)
        ex, ey = end
        sx, sy = start
        if abs(ex - sx) >= abs(ey - sy):
            step = 13 if ex > sx else -13
            draw.polygon([(ex, ey), (ex - step, ey - 7), (ex - step, ey + 7)], fill=colour)
        else:
            step = 13 if ey > sy else -13
            draw.polygon([(ex, ey), (ex - 7, ey - step), (ex + 7, ey - step)], fill=colour)

    arrow((340, 158), (386, 158))
    arrow((340, 281), (386, 300))
    arrow((526, 226), (526, 258))
    arrow((666, 158), (706, 158))
    arrow((666, 300), (740, 226), LEAF)
    arrow((430, 366), (210, 536), LEAF)
    arrow((500, 366), (550, 536), LEAF)
    arrow((570, 366), (890, 536), LEAF)
    arrow((210, 326), (150, 536), LEAF)
    arrow((1215, 226), (1230, 536), LEAF)

    draw.text(
        (40, 760),
        "The core has no SFML types, so the same code is exercised by the tests, the capture tool and the window.",
        font=small,
        fill=MUTED,
    )
    draw.text(
        (40, 790),
        "Records are read and written by gameboy_core, which is why the file format is covered by the test suite.",
        font=small,
        fill=MUTED,
    )

    image.save(destination, "PNG", optimize=True)


# ---------------------------------------------------------------------------
# Data charts
# ---------------------------------------------------------------------------
def style_axes(ax):
    ax.set_facecolor(PANEL)
    for spine in ax.spines.values():
        spine.set_color(BORDER)
    ax.tick_params(colors=MUTED, labelsize=13)
    ax.grid(True, color="#dfe4d2", linewidth=0.9)
    ax.set_axisbelow(True)


def compose_snake_chart(csv_path: Path, destination: Path) -> None:
    steps, scores, lengths, directions = [], [], [], []
    with csv_path.open(encoding="utf-8") as handle:
        next(handle)
        for row in handle:
            step, direction, score, length, _eaten = row.strip().split(",")
            steps.append(int(step))
            scores.append(int(score))
            lengths.append(int(length))
            directions.append(direction)

    figure, ax = plt.subplots(figsize=(14.4, 9), dpi=100)
    figure.patch.set_facecolor(BG)
    style_axes(ax)

    ax.plot(steps, scores, color=LEAF_DARK, linewidth=3.4, marker="o", markersize=6, label="Score")
    ax.plot(steps, lengths, color=GOLD, linewidth=2.4, linestyle="--", marker="s", markersize=5,
            label="Snake length")

    turns = [i for i in range(1, len(directions)) if directions[i] != directions[i - 1]]
    for index in turns:
        ax.axvline(steps[index], color=BORDER, linewidth=1)

    ax.set_title("Scripted feeding run, level 2 (5 frames per step)", color=INK, fontsize=22, pad=18, loc="left")
    ax.set_xlabel("Snake step", color=MUTED, fontsize=15)
    ax.set_ylabel("Score / segments", color=MUTED, fontsize=15)
    ax.set_xticks(range(0, steps[-1] + 1, 2))
    ax.legend(facecolor=PANEL, edgecolor=BORDER, labelcolor=INK, fontsize=14, loc="upper left")
    ax.annotate(f"{scores[-1]} points, {lengths[-1]} segments",
                xy=(steps[-1], scores[-1]), xytext=(-12, 6), textcoords="offset points",
                color=INK, fontsize=14, ha="right")

    figure.text(0.012, 0.02, "Source: data/captures/snake_run.csv, written by gameboy_capture. "
                             "Dotted vertical lines mark direction changes.",
                color=MUTED, fontsize=12)
    figure.tight_layout(rect=(0, 0.04, 1, 1))
    figure.savefig(destination, facecolor=BG)
    plt.close(figure)


def compose_wordle_matrix(json_path: Path, destination: Path) -> None:
    data = json.loads(json_path.read_text(encoding="utf-8"))
    guesses = data["guesses"]
    secret = data["secret"]

    colours = {
        "correct": "#4f7f4a",
        "present": "#c8a44e",
        "absent": "#a7ae9c",
    }

    figure, ax = plt.subplots(figsize=(14.4, 9), dpi=100)
    figure.patch.set_facecolor(BG)
    style_axes(ax)
    ax.grid(False)

    rows = len(guesses)
    for row_index, entry in enumerate(guesses):
        y = rows - 1 - row_index
        for column, (letter, state) in enumerate(zip(entry["guess"], entry["tiles"])):
            ax.add_patch(plt.Rectangle((column, y), 0.92, 0.92, color=colours.get(state, "#bbbbbb")))
            ax.text(column + 0.46, y + 0.46, letter.upper(), ha="center", va="center",
                    color="#ffffff" if state == "correct" else "#1b2116",
                    fontsize=26, fontweight="bold")

    ax.set_xlim(-0.1, 5.1)
    ax.set_ylim(-0.1, rows + 0.1)
    ax.set_xticks([])
    ax.set_yticks(range(rows))
    labels = [f"{rows - y}. {guesses[rows - 1 - y]['guess']}" for y in range(rows)]
    ax.set_yticklabels(labels, color=INK, fontsize=15)
    ax.set_title(f"Tile scoring for secret word \"{secret}\"", color=INK, fontsize=22, pad=18, loc="left")

    handles = [
        plt.Rectangle((0, 0), 1, 1, color=colours["correct"]),
        plt.Rectangle((0, 0), 1, 1, color=colours["present"]),
        plt.Rectangle((0, 0), 1, 1, color=colours["absent"]),
    ]
    legend = ax.legend(handles, ["correct spot", "in the word, wrong spot", "not in the word"],
                       facecolor=PANEL, edgecolor=BORDER, labelcolor=INK, fontsize=13,
                       loc="upper center", bbox_to_anchor=(0.5, -0.06), ncol=3, frameon=True)
    legend.get_frame().set_alpha(1)

    figure.text(0.012, 0.02, "Source: data/captures/wordle_matrix.json, produced by WordleModel::evaluate_guess.",
                color=MUTED, fontsize=12)
    figure.tight_layout(rect=(0, 0.04, 1, 0.96))
    figure.savefig(destination, facecolor=BG)
    plt.close(figure)


# ---------------------------------------------------------------------------
# Thumbnails
# ---------------------------------------------------------------------------
def build_thumbs() -> int:
    count = 0
    for image_path in sorted(FIGURES.glob("*.png")):
        thumb = Image.open(image_path).convert("RGB").resize((960, 600), Image.LANCZOS)
        thumb.save(THUMBS / (image_path.stem + ".webp"), "WEBP", quality=86, method=6)
        count += 1
    return count


def main() -> int:
    FIGURES.mkdir(parents=True, exist_ok=True)
    THUMBS.mkdir(parents=True, exist_ok=True)

    frames = sorted(CAPTURES.glob("[0-9][0-9]_*.png"))
    if len(frames) != 18:
        raise SystemExit(f"expected 18 captured frames, found {len(frames)} - run gameboy_capture first")

    for frame in frames:
        compose_frame(frame, FIGURES / f"{frame.stem}.png")

    compose_console(
        "Core test suite",
        "g++ -std=c++17 -Isrc src/core/*.cpp tests/test_core.cpp",
        (CAPTURES / "test_output.txt").read_text(encoding="utf-8").splitlines(),
        FIGURES / "19_test_suite.png",
    )
    compose_console(
        "CMake + Ninja build",
        "cmake --build build/cmake",
        (CAPTURES / "build_output.txt").read_text(encoding="utf-8").splitlines(),
        FIGURES / "20_build_output.png",
    )
    compose_tree(FIGURES / "21_project_structure.png")
    compose_architecture(FIGURES / "22_architecture.png")
    compose_snake_chart(CAPTURES / "snake_run.csv", FIGURES / "23_snake_run.png")
    compose_wordle_matrix(CAPTURES / "wordle_matrix.json", FIGURES / "24_wordle_matrix.png")

    thumbs = build_thumbs()
    print(f"figures written: {len(list(FIGURES.glob('*.png')))}, thumbs written: {thumbs}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
