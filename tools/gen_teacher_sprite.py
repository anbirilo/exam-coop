#!/usr/bin/env python3
"""Генератор пиксельного спрайта преподавателя из фотографии (Промпт 5b+).

Берёт tools/teacher_photo.jpg, вырезает фон по цвету углов, уменьшает до
пиксельного размера, усиливает контраст и ограничивает палитру. Результат —
client/assets/teacher_photo.png (используется GameView вместо нарисованного
спрайта преподавателя). Скрипт идемпотентный.

Запуск:  python tools/gen_teacher_sprite.py
Зависимости: Pillow
"""

from __future__ import annotations

import os

from PIL import Image, ImageEnhance

CELL_W, CELL_H = 32, 29  # пропорции близки к телу игрока (0.8 x 0.9 тайла)

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(TOOLS_DIR, "teacher_photo.jpg")
OUT_DIR = os.path.normpath(os.path.join(TOOLS_DIR, "..", "client", "assets"))
OUT = os.path.join(OUT_DIR, "teacher_photo.png")
PREVIEW = os.path.join(OUT_DIR, "_teacher_photo_preview.png")


def background_color(im: Image.Image) -> tuple[int, int, int]:
    """Средний цвет фона по нескольким точкам у верхней кромки кадра."""
    w, h = im.size
    points = [(3, 3), (w - 4, 3), (3, int(h * 0.15)), (w - 4, int(h * 0.15)),
              (int(w * 0.2), 3), (int(w * 0.8), 3)]
    samples = [im.getpixel(p) for p in points]
    return tuple(sum(ch) // len(samples) for ch in zip(*samples))


def key_out_background(im: Image.Image, bg: tuple[int, int, int], tolerance: int = 42) -> Image.Image:
    """Фон (близкие к bg пиксели) становится прозрачным."""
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

    # Кадр: голова и плечи (чуть подрезаем низ и верх)
    im = im.crop((0, int(h * 0.02), w, int(h * 0.92)))

    # Вырезаем фон и уменьшаем до пиксельного размера
    bg = background_color(im)
    keyed = key_out_background(im, bg)
    small = keyed.resize((CELL_W, CELL_H), Image.LANCZOS)

    # Пиксельный стиль: жёсткая альфа (без полупрозрачных краёв)
    pixels = small.load()
    for y in range(CELL_H):
        for x in range(CELL_W):
            r, g, b, a = pixels[x, y]
            pixels[x, y] = (r, g, b, 255 if a >= 128 else 0)

    # Контраст и насыщенность, чтобы лицо читалось в мелком размере
    rgb = small.convert("RGB")
    rgb = ImageEnhance.Contrast(rgb).enhance(1.18)
    rgb = ImageEnhance.Color(rgb).enhance(1.3)
    rgb = ImageEnhance.Brightness(rgb).enhance(1.05)

    # Ограниченная палитра (пиксельная игра): не больше 24 цветов
    quantized = rgb.quantize(colors=24, method=Image.MEDIANCUT).convert("RGBA")

    # Возвращаем альфу после квантования
    alpha = small.split()[3]
    quantized.putalpha(alpha)
    quantized.save(OUT)

    # Превью для визуальной проверки (x8, ближайший сосед)
    preview = quantized.resize((CELL_W * 8, CELL_H * 8), Image.NEAREST)
    preview.save(PREVIEW)
    print(f"OK: {OUT} ({CELL_W}x{CELL_H})")


if __name__ == "__main__":
    main()
