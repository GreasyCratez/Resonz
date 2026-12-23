#!/usr/bin/env python3
"""Resonz skin: only the page's SPEC; the Lab set's shared kit (tools/lab_*.py) paints, bakes and writes everything.

    XY pad:                  |  Center       Curve        Stereo       Wander
    Center across,           |  Span         Random       Tilt         Glide
    Span up and down         |  Filters      Retune       Drive        Mix
                             |  Resonance    Slide        Scale        Level

Usage:  make_skin.py <build/params.json> <out skins dir> [--preview <dir>]
"""
from PIL import ImageDraw

import lab_skin


def pad_art(im, colours):
    """The bank: rows of resonance peaks, close together at the bottom (small Span), spread wide at the top."""
    d = ImageDraw.Draw(im, "RGBA")
    w, h = im.size
    rows, peaks = 6, 7
    x0, x1 = 90, w - 30
    for r in range(rows):
        base = 170 + r * (h - 310) / (rows - 1)
        half = (x1 - x0) * 0.46 * (1.0 - 0.165 * r)          # half the width of the bank
        col = lab_skin.grad(colours, r / (rows - 1))
        pts = []
        for x in range(x0, x1 + 1, 2):
            y = 0.0
            for k in range(peaks):
                cx = (x0 + x1) / 2 - half + 2 * half * k / (peaks - 1)
                q = (x - cx) / 7.0
                y = max(y, (0.55 + 0.45 * (1 - abs(k - 3) / 3.0)) / (1.0 + q * q))      # the shape of a resonance
            pts.append((x, base - 104 * y))
        d.polygon([(x0, base)] + pts + [(x1, base)], fill=col + (75,))
        d.line(pts, fill=col + (190,), width=5, joint="curve")


def icon(d, colours):
    """three ringing peaks on one line"""
    a, b, c = colours
    for col, x, top in ((a, 130, 170), (c, 350, 215), (b, 240, 60)):
        pts = [(x + q, 330 - (330 - top) / (1 + (q / 20.0) ** 2)) for q in range(-90, 91, 3)]
        d.polygon([(x - 90, 345)] + pts + [(x + 90, 345)], fill=col)
    d.line([(60, 340), (420, 340)], fill=(244, 238, 226), width=20)


SPEC = {
    "name": "Resonz",
    "type": "Filter",
    "colours": [(62, 190, 142), (172, 146, 226), (236, 180, 70)],
    "tagline": "resonator bank",
    "columns": [["Center", "Span", "Filters", "Resonance"],
                ["Curve", "Random", "Retune", "Slide"],
                ["Stereo", "Tilt", "Drive", "Scale"]],
    "bipolar": {"Curve", "Tilt", "Drive"},
    "tabs": ["Bank", "Motion", "Tone"],
    "pad_title": "Center / Span",
    "pad": {"x": "Center", "y": "Span", "x_label": "Center", "y_label": "Span"},
    "pad_art": pad_art,
    "icon": icon,
}

if __name__ == "__main__":
    lab_skin.run(SPEC)
