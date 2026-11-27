#!/usr/bin/env python3
"""Rasterise the AS monogram PNG into the Pawn TextDraw box table.

The SA-MP client cannot blit a bitmap inside a TextDraw, so the badge is rebuilt
from axis-aligned boxes: one box per horizontal run of same-coloured cells.

Three things keep it readable at badge size instead of turning into the
checkerboard the phone client showed as "pecah":

* the white rim is drawn only where the silhouette meets the *outside* (flood
  fill from the border), so counters inside A and S stay transparent and the
  letterforms survive;
* colour comes from one diagonal projection (bright top-left -> maroon bottom
  right), never per-pixel tone, so neighbouring cells never alternate;
* a one-cell drop shadow sits behind the mark, like the source artwork.

Paths are resolved from this file, never from the caller's cwd, so the source
image and the generated include cannot drift apart when the repo is moved.

    python3 tools/branding_badge.py
    BRAND_TARGET_W=52 BRAND_CELL=1.0 python3 tools/branding_badge.py
"""
import os
import sys

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "logo_source.png")
OUT = os.path.join(ROOT, "textdraw-branding-pixels.inc")
PREVIEW = os.path.join(ROOT, "assets", "branding_preview.png")

TARGET_W = float(os.environ.get("BRAND_TARGET_W", "46.1"))  # badge width on the 640 grid
CELL = float(os.environ.get("BRAND_CELL", "0.7"))           # starting units per cell
MAX_BOXES = int(os.environ.get("BRAND_MAX_BOXES", "180"))   # client drops sprites past ~195 per pass
FLAT = os.environ.get("BRAND_FLAT", "1") == "1"            # 3 tones (no maroon) keeps boxes low
TONES = int(os.environ.get("BRAND_TONES", "2"))            # 2 = flat white+red interior (no dithering)
SMOOTH = os.environ.get("BRAND_SMOOTH", "1") == "1"        # majority filter: straightens stair-steps
BEVEL = os.environ.get("BRAND_BEVEL", "0") == "1"          # dark ring inside the rim (costs ~30% more boxes)
SHADOW_ON = os.environ.get("BRAND_SHADOW", "0") == "1"
RIM_CELLS = int(os.environ.get("BRAND_RIM", "1"))   # outline thickness in cells
OPEN_ON = os.environ.get("BRAND_OPEN", "0") == "1"   # off: erosion eats the monogram's 1-cell strokes      # off: at 32 units the shadow smears
CENTER_X = float(os.environ.get("BRAND_CENTER", "320.0"))
TOP_Y = float(os.environ.get("BRAND_TOP", "11.0"))
BLEED = 0.80         # must match BRAND_BLEED in textdraw-branding-config.inc

# Class indexes must match BRAND_PIXEL_COLOURS in textdraw-branding-config.inc.
BG, SHADOW, WHITE, RED_BRIGHT, RED_MID, RED_DARK = 0, 1, 2, 3, 4, 5

PREVIEW_COLOURS = {
    SHADOW: (40, 21, 21, 255),
    WHITE: (254, 253, 253, 255),
    RED_BRIGHT: (212, 17, 19, 255),
    RED_MID: (162, 21, 23, 255),
    RED_DARK: (119, 45, 47, 255),
}


def content_box(im):
    """Bounding box of the artwork, ignoring the transparent/black margin."""
    px = im.load()
    xs, ys = [], []
    for y in range(0, im.size[1], 2):
        for x in range(0, im.size[0], 2):
            if max(px[x, y]) > 24:
                xs.append(x)
                ys.append(y)
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def body_grid(px, im, bbox, cols, rows, cw, ch):
    """Silhouette: a cell is body when at least 2 of 9 samples hit the artwork.

    A majority-of-9 vote keeps one-cell strokes (the monogram's thin joins)
    alive instead of eroding them, which a single-sample rule does at this size.
    """
    x0, y0 = bbox[0], bbox[1]
    body = []
    for ry in range(rows):
        line = []
        for rx in range(cols):
            hit = 0
            for sy in range(3):
                for sx in range(3):
                    qx = min(int(x0 + rx * cw + (sx + 0.5) * cw / 3), im.size[0] - 1)
                    qy = min(int(y0 + ry * ch + (sy + 0.5) * ch / 3), im.size[1] - 1)
                    if max(px[qx, qy]) > 40:
                        hit += 1
            line.append(hit >= 2)
        body.append(line)
    return body


def outside_mask(body, cols, rows):
    """Background cells reachable from the border without crossing the mark.

    Cells left over are the counters inside A and S -- they must stay
    transparent, not be painted as rim, or the letters close up.
    """
    outside = [[False] * cols for _ in range(rows)]
    stack = []

    def push(x, y):
        if not body[y][x] and not outside[y][x]:
            outside[y][x] = True
            stack.append((x, y))

    for x in range(cols):
        push(x, 0)
        push(x, rows - 1)
    for y in range(rows):
        push(0, y)
        push(cols - 1, y)

    while stack:
        x, y = stack.pop()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if 0 <= nx < cols and 0 <= ny < rows:
                push(nx, ny)
    return outside


def build_grid(body, cols, rows, px, im, x0, y0, cw, ch):
    """Class per cell: white rim on the outer edge, source colour inside."""
    outside = outside_mask(body, cols, rows)
    grid = [[BG] * cols for _ in range(rows)]

    for ry in range(rows):
        for rx in range(cols):
            if not body[ry][rx]:
                continue

            rim = False
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    if dx == 0 and dy == 0:
                        continue
                    nx, ny = rx + dx, ry + dy
                    if nx < 0 or ny < 0 or nx >= cols or ny >= rows:
                        rim = True
                    elif outside[ny][nx]:
                        rim = True
            if rim:
                grid[ry][rx] = WHITE
                continue

            # Interior: take the mean colour of the source under this cell so the
            # artwork's own white strokes, bright top-left and maroon bevel come
            # through. At 0.3-0.4 unit cells the source is dense enough that this
            # does not alternate cell to cell (the "pecah" case was 1.0+ units).
            rs = gs = bs = 0
            n = 0
            for sy in range(3):
                for sx in range(3):
                    qx = min(int(x0 + rx * cw + (sx + 0.5) * cw / 3), im.size[0] - 1)
                    qy = min(int(y0 + ry * ch + (sy + 0.5) * ch / 3), im.size[1] - 1)
                    r, g, b = px[qx, qy]
                    rs += r
                    gs += g
                    bs += b
                    n += 1
            r = rs // n
            g = gs // n
            b = bs // n

            if min(r, g, b) >= 185 and (max(r, g, b) - min(r, g, b)) <= 45:
                grid[ry][rx] = WHITE
            elif TONES <= 2:
                # One flat fill: per-cell tone at this budget dithers, and the
                # dithering is exactly what reads as "pixel pecah" on the phone.
                grid[ry][rx] = RED_BRIGHT
            elif r >= 170 and g < 85:
                grid[ry][rx] = RED_BRIGHT
            elif r >= 110 and g < 105:
                grid[ry][rx] = RED_MID
            elif r >= 45:
                grid[ry][rx] = RED_MID if FLAT else RED_DARK
            else:
                grid[ry][rx] = SHADOW if not FLAT else RED_MID

    # Morphological opening on the silhouette: thin 1-cell features (the artwork's
    # hairline top band, stray tips) are what read as "pecah" at phone scale -- they
    # quantise into a broken line. Erode then dilate to delete anything thinner than
    # a cell, keeping the solid monogram intact.
    if OPEN_ON:
        body_cells = [(rx, ry) for ry in range(rows) for rx in range(cols)
                      if grid[ry][rx] not in (BG, WHITE)]
        body_set = set(body_cells)
        eroded = set()
        for (rx, ry) in body_set:
            if all((rx + dx, ry + dy) in body_set
                   for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
                eroded.add((rx, ry))
        grown = set(eroded)
        for (rx, ry) in eroded:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    grown.add((rx + dx, ry + dy))
        for (rx, ry) in body_set:
            if not (0 <= rx < cols and 0 <= ry < rows):
                continue
            if (rx, ry) not in grown:
                grid[ry][rx] = BG

    # Extra outline passes: the reference mark carries a bold white contour, and a
    # single cell at 0.45 unit is ~1.6 px on the phone -- thin enough to read as
    # ragged. Each pass grows the ring outward into background cells only.
    for _pass in range(max(0, RIM_CELLS - 1)):
        add = []
        for ry in range(rows):
            for rx in range(cols):
                if grid[ry][rx] != BG or not outside[ry][rx]:
                    continue
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = rx + dx, ry + dy
                        if 0 <= nx < cols and 0 <= ny < rows and grid[ny][nx] == WHITE:
                            add.append((rx, ry))
                            break
                    else:
                        continue
                    break
        for rx, ry in add:
            grid[ry][rx] = WHITE

    # Uniform bevel: body cells touching the white rim get the dark tone. One
    # solid ring, never dithered, so it reads as the artwork's 3D edge instead of
    # speckle. (Per-cell tone sampling at this budget is what looked "pecah".)
    if BEVEL:
        ring = []
        for ry in range(rows):
            for rx in range(cols):
                if grid[ry][rx] not in (RED_BRIGHT, RED_MID, RED_DARK):
                    continue
                touch = False
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = rx + dx, ry + dy
                        if 0 <= nx < cols and 0 <= ny < rows and grid[ny][nx] == WHITE:
                            touch = True
                if touch:
                    ring.append((rx, ry))
        for rx, ry in ring:
            grid[ry][rx] = RED_MID

    # Optional one-cell drop shadow behind the mark (offset right/down), like the
    # source artwork. Off at badge size: a 1-cell offset there reads as a smear.
    if SHADOW_ON:
        shadow = [[False] * cols for _ in range(rows)]
        for ry in range(rows):
            for rx in range(cols):
                if body[ry][rx]:
                    sx, sy = rx + 1, ry + 1
                    if sx < cols and sy < rows and not body[sy][sx]:
                        shadow[sy][sx] = True
        for ry in range(rows):
            for rx in range(cols):
                # Only on exterior background: a counter inside A/S must stay a
                # hole, otherwise the shadow fills the letterform and S closes up.
                if shadow[ry][rx] and grid[ry][rx] == BG and outside[ry][rx]:
                    grid[ry][rx] = SHADOW

    return grid


def merge_rects(grid, cols, rows):
    """Greedy maximal-rectangle packing instead of per-row runs.

    A dense tone grid produces one run per colour change per row, which blows
    past the client's sprite budget. Growing each box down while the whole span
    still matches collapses solid areas into a few tall rectangles, so the same
    detail needs far fewer TextDraws.
    """
    visited = [[False] * cols for _ in range(rows)]
    boxes = []
    for ry in range(rows):
        for rx in range(cols):
            cls = grid[ry][rx]
            if cls == BG or visited[ry][rx]:
                continue
            w = 0
            while (rx + w < cols and grid[ry][rx + w] == cls
                   and not visited[ry][rx + w]):
                w += 1
            h = 1
            while ry + h < rows:
                ok = True
                for xx in range(rx, rx + w):
                    if grid[ry + h][xx] != cls or visited[ry + h][xx]:
                        ok = False
                        break
                if not ok:
                    break
                h += 1
            for yy in range(ry, ry + h):
                for xx in range(rx, rx + w):
                    visited[yy][xx] = True
            boxes.append([rx, ry, w, h, cls])
    return boxes


def merge_runs(grid, cols, rows):
    """Horizontal runs, then vertical merge of identical spans."""
    runs = []
    for ry in range(rows):
        rx = 0
        while rx < cols:
            cls = grid[ry][rx]
            if cls == BG:
                rx += 1
                continue
            start = rx
            while rx < cols and grid[ry][rx] == cls:
                rx += 1
            merged = False
            for prev in runs:
                if (prev[4] == cls and prev[0] == start and prev[2] == rx - start
                        and prev[1] + prev[3] == ry):
                    prev[3] += 1
                    merged = True
                    break
            if not merged:
                runs.append([start, ry, rx - start, 1, cls])
    return runs


def smooth(body, cols, rows, passes=1):
    """3x3 majority filter: removes single-cell spikes and notches.

    The sprite budget caps the grid at ~46 columns, so the silhouette carries
    stair-steps that read as "pecah" even when the shape is right. A majority
    pass straightens those edges into longer runs without adding a single box.
    """
    for _ in range(passes):
        out = [[False] * cols for _ in range(rows)]
        for ry in range(rows):
            for rx in range(cols):
                hit = 0
                for dy in (-1, 0, 1):
                    for dx in (-1, 0, 1):
                        nx, ny = rx + dx, ry + dy
                        if 0 <= nx < cols and 0 <= ny < rows and body[ny][nx]:
                            hit += 1
                out[ry][rx] = hit >= 5
        body = out
    return body


def build_once(px, im, bbox, cell):
    """One rasterisation pass at a given cell size -> (cols, rows, runs)."""
    x0, y0, x1, y1 = bbox
    bw, bh = x1 - x0, y1 - y0
    cols = max(4, int(round(TARGET_W / cell)))
    rows = max(4, int(round(cols * bh / bw)))
    body = body_grid(px, im, bbox, cols, rows, bw / cols, bh / rows)
    if SMOOTH:
        body = smooth(body, cols, rows, 1)
    grid = build_grid(body, cols, rows, px, im, x0, y0, bw / cols, bh / rows)
    return cols, rows, merge_rects(grid, cols, rows)


def main():
    if not os.path.exists(SRC):
        sys.exit("sumber logo tidak ada: %s" % SRC)

    im = Image.open(SRC).convert("RGB")
    px = im.load()
    bbox = content_box(im)

    # The mobile client stops drawing after roughly three hundred sprites per
    # pass, so a dense grid renders as a cut-off half badge. Cap the box count
    # and grow the cell until it fits instead of trusting one fixed size.
    cell = CELL
    cols, rows, runs = build_once(px, im, bbox, cell)
    for _ in range(24):
        if len(runs) <= MAX_BOXES:
            break
        cell *= 1.08
        cols, rows, runs = build_once(px, im, bbox, cell)

    left = CENTER_X - cols * cell / 2.0

    with open(OUT, "w") as f:
        f.write("#if defined _tdb_pixels_included\n    #endinput\n#endif\n")
        f.write("#define _tdb_pixels_included\n\n")
        f.write("/**\n")
        f.write(" * Generated from assets/logo_source.png by tools/branding_badge.py.\n")
        f.write(" * Do not hand-edit: re-run the generator instead.\n")
        f.write(" *\n")
        f.write(" * %dx%d cells of %.2f units, %d boxes after run-length merge.\n"
                % (cols, rows, cell, len(runs)))
        f.write(" * Columns: x, y, width, height (cells), class.\n")
        f.write(" * Class -> colour lives in textdraw-branding-config.inc (BRAND_PIXEL_COLOURS).\n")
        f.write(" */\n\n")
        f.write("#define BRAND_PIX_COLS      (%d)\n" % cols)
        f.write("#define BRAND_PIX_ROWS      (%d)\n" % rows)
        f.write("#define BRAND_PIX_CELL      (%.2f)\n" % cell)
        f.write("#define BRAND_PIX_RUNS      (%d)\n" % len(runs))
        f.write("#define BRAND_PIX_LEFT      (%.2f)\n" % left)
        f.write("#define BRAND_PIX_TOP       (%.2f)\n" % TOP_Y)
        f.write("\nnew const BrandPixelRun[BRAND_PIX_RUNS][5] =\n{\n")
        for i, (x, y, w, h, cls) in enumerate(runs):
            f.write("    {%d, %d, %d, %d, %d}%s\n"
                    % (x, y, w, h, cls, "," if i + 1 < len(runs) else ""))
        f.write("};\n")

    # Visual proof at 4x so the layout can be checked without the game client.
    scale = 4
    canvas = Image.new("RGBA", (640 * scale, 160 * scale), (38, 38, 44, 255))
    draw = ImageDraw.Draw(canvas)
    for (rx, ry, rw, rh, cls) in runs:
        colour = PREVIEW_COLOURS.get(cls)
        if colour is None:
            continue
        x = (left + rx * cell - BLEED) * scale
        y = (TOP_Y + ry * cell - BLEED) * scale
        w = (rw * cell + 2 * BLEED) * scale
        h = (rh * cell + 2 * BLEED) * scale
        draw.rectangle([x, y, x + w, y + h], fill=colour)
    os.makedirs(os.path.dirname(PREVIEW), exist_ok=True)
    canvas.save(PREVIEW)

    print("%dx%d cells, %d boxes, %.1f x %.1f units, x %.1f..%.1f"
          % (cols, rows, len(runs), cols * cell, rows * cell, left, left + cols * cell))
    print("preview: %s" % PREVIEW)


if __name__ == "__main__":
    main()
