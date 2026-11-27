#!/usr/bin/env python3
"""Score the pixel reconstruction against the source PNG for several cell sizes.

    python3 tools/branding_score.py

Writes one recon_<cell>.png per candidate cell size next to the generated
previews so the best size can be picked by eye as well as by score.
"""
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets", "logo_source.png")
OUT_DIR = os.path.join(ROOT, "assets")
PAL = {
    1: (0, 0, 0),          # shadow  (dark)
    2: (255, 255, 255),    # white
    3: (224, 27, 27),      # bright red
    4: (142, 15, 15),      # dark red
}
BG, SHADOW, WHITE, RED_BRIGHT, RED_DARK = 0, 1, 2, 3, 4


def classify(r, g, b):
    if r < 14 and g < 14 and b < 14:
        return BG
    if r < 90 and g < 60 and b < 60:
        return SHADOW
    if min(r, g, b) > 185:
        return WHITE
    if r > 140 and g < 95:
        return RED_BRIGHT
    if r >= 55:
        return RED_DARK
    return SHADOW


def build(cell):
    im = Image.open(SRC).convert("RGB")
    px = im.load()
    xs, ys = [], []
    for y in range(0, im.size[1], 2):
        for x in range(0, im.size[0], 2):
            r, g, b = px[x, y]
            if max(r, g, b) > 24:
                xs.append(x); ys.append(y)
    x0, y0, x1, y1 = min(xs), min(ys), max(xs), max(ys)
    bw, bh = x1 - x0 + 1, y1 - y0 + 1
    cols = int(round(128.0 / cell))
    rows = int(round(cols * bh / bw))
    cw, ch = bw / cols, bh / rows

    grid = []
    for ry in range(rows):
        line = []
        for rx in range(cols):
            tally = {BG: 0, SHADOW: 0, WHITE: 0, RED_BRIGHT: 0, RED_DARK: 0}
            for sy in range(4):
                for sx in range(4):
                    qx = min(int(x0 + rx * cw + (sx + 0.5) * cw / 4), im.size[0] - 1)
                    qy = min(int(y0 + ry * ch + (sy + 0.5) * ch / 4), im.size[1] - 1)
                    tally[classify(*px[qx, qy])] += 1
            best = max(tally, key=lambda k: (tally[k], k != BG))
            line.append(best)
        grid.append(line)

    runs = 0
    for ry in range(rows):
        rx = 0
        while rx < cols:
            cls = grid[ry][rx]
            if cls == BG:
                rx += 1
                continue
            runs += 1
            while rx < cols and grid[ry][rx] == cls:
                rx += 1

    # reconstruct at source resolution and compare
    src = im.crop((x0, y0, x0 + bw, y0 + bh))
    out = Image.new("RGB", (bw, bh), (0, 0, 0))
    op = out.load()
    for ry in range(rows):
        for rx in range(cols):
            cls = grid[ry][rx]
            if cls == BG:
                continue
            col = PAL[cls]
            for yy in range(int(ry * ch), min(int((ry + 1) * ch), bh)):
                for xx in range(int(rx * cw), min(int((rx + 1) * cw), bw)):
                    op[xx, yy] = col
    s = src.load()
    err = 0
    n = bw * bh
    mask_src = mask_out = inter = 0
    for yy in range(0, bh, 2):
        for xx in range(0, bw, 2):
            a = s[xx, yy]
            b = op[xx, yy]
            err += abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2])
            sa = max(a) > 40
            ob = max(b) > 40
            mask_src += sa
            mask_out += ob
            inter += 1 if (sa and ob) else 0
    err /= (n / 4.0) * 3.0
    iou = inter / float(mask_src + mask_out - inter)
    out.save(os.path.join(OUT_DIR, "recon_%s.png" % str(cell).replace(".", "_")))
    return runs, cols, rows, err, iou


for cell in (1.2, 1.6, 2.0, 2.4, 3.2):
    runs, cols, rows, err, iou = build(cell)
    print("cell %.1f -> %dx%d cells, %d runs, mean colour error %5.1f/255, silhouette IoU %.3f"
          % (cell, cols, rows, runs, err, iou))
