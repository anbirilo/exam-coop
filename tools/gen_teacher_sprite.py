#!/usr/bin/env python3

from __future__ import annotations

import os

from PIL import Image, ImageEnhance

CELL_W, CELL_H = 32, 29

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(TOOLS_DIR, "teacher_photo.jpg")
OUT_DIR = os.path.normpath(os.path.join(TOOLS_DIR, "..", "client", "assets"))
OUT = os.path.join(OUT_DIR, "teacher_photo.png")
PREVIEW = os.path.join(OUT_DIR, "_teacher_photo_preview.png")

def background_color(im: Image.Image) -> tuple[int, int, int]:

    w, h = im.size
    points = [(3, 3), (w - 4, 3), (3, int(h * 0.15)), (w - 4, int(h * 0.15)),
              (int(w * 0.2), 3), (int(w * 0.8), 3)]
    samples = [im.getpixel(p) for p in points]
    return tuple(sum(ch) // len(samples) for ch in zip(*samples))

def key_out_background(im: Image.Image, bg: tuple[int, int, int], tolerance: int = 42) -> Image.Image:

    rgba = im.convert("RGBA")
    pixels = rgba.load()
    w, h = rgba.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = pixels[x, y]
            dist = abs(r - bg[0]) + abs(g - bg[1]) + abs(b - bg[2])
            if dist < tolerance:
                pixels[x, y] = (r, g, b, 0)
    return rgba

def main() -> None:
    im = Image.open(SRC).convert("RGB")
    w, h = im.size

    im = im.crop((0, int(h * 0.02), w, int(h * 0.92)))

    bg = background_color(im)
    keyed = key_out_background(im, bg)
    small = keyed.resize((CELL_W, CELL_H), Image.LANCZOS)

    pixels = small.load()
    for y in range(CELL_H):
        for x in range(CELL_W):
            r, g, b, a = pixels[x, y]
            pixels[x, y] = (r, g, b, 255 if a >= 128 else 0)

    rgb = small.convert("RGB")
    rgb = ImageEnhance.Contrast(rgb).enhance(1.18)
    rgb = ImageEnhance.Color(rgb).enhance(1.3)
    rgb = ImageEnhance.Brightness(rgb).enhance(1.05)

    quantized = rgb.quantize(colors=24, method=Image.MEDIANCUT).convert("RGBA")

    alpha = small.split()[3]
    quantized.putalpha(alpha)
    quantized.save(OUT)

    preview = quantized.resize((CELL_W * 8, CELL_H * 8), Image.NEAREST)
    preview.save(PREVIEW)
    print(f"OK: {OUT} ({CELL_W}x{CELL_H})")

if __name__ == "__main__":
    main()
