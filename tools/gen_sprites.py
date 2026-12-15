#!/usr/bin/env python3
"""Генератор пиксельных спрайтов для «Сессия вдвоём» (Промпт 5b).

Рисует спрайты 16x16 попиксельно из символьных массивов и сохраняет PNG
в client/assets/. Скрипт идемпотентный: повторный запуск перезаписывает те же
файлы. Готовые PNG коммитятся в репозиторий, поэтому сборке Python не нужен.

Запуск:  python tools/gen_sprites.py
Зависимости: Pillow (pip install pillow)
"""

from __future__ import annotations

import os

from PIL import Image

CELL = 16  # размер спрайта в пикселях

# Текущая папка tools/, ассеты — в ../client/assets
OUT_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "client", "assets"))

# ---------------------------------------------------------------------------
# Палитры: символ -> RGB. '.' означает прозрачный пиксель. У каждого спрайта
# не больше 12 цветов.
# ---------------------------------------------------------------------------

PALETTES: dict[str, dict[str, tuple[int, int, int]]] = {
    "tile_wall": {
        "A": (148, 148, 156),
        "B": (122, 122, 130),
        "D": (92, 92, 100),
        "M": (70, 70, 78),
    },
    "tile_coffee": {
        "m": (74, 42, 14),
        "C": (110, 62, 24),
        "H": (150, 92, 44),
    },
    "tile_energy": {
        "k": (20, 40, 25),
        "s": (185, 185, 195),
        "g": (36, 160, 72),
        "d": (22, 100, 44),
        "W": (235, 235, 235),
    },
    "tile_deadline": {
        "k": (45, 22, 22),
        "r": (130, 30, 30),
        "R": (190, 60, 50),
        "W": (240, 240, 240),
        "O": (230, 120, 30),
    },
    "tile_exit_teacher": {
        "k": (20, 30, 60),
        "b": (30, 64, 130),
        "B": (52, 104, 192),
        "L": (90, 140, 220),
        "W": (240, 240, 240),
        "G": (230, 190, 60),
    },
    "tile_exit_student": {
        "k": (30, 16, 44),
        "p": (90, 36, 110),
        "P": (156, 64, 176),
        "L": (190, 120, 210),
        "G": (50, 140, 90),
    },
    "tile_button": {
        "k": (60, 48, 10),
        "Y": (206, 182, 42),
        "R": (178, 44, 44),
    },
    "tile_gate_closed": {
        "Y": (232, 168, 32),
        "y": (150, 100, 16),
    },
    "tile_gate_open": {
        "Y": (232, 168, 32),
        "y": (150, 100, 16),
    },
    "item_credit": {
        "k": (120, 90, 20),
        "G": (238, 196, 64),
        "W": (250, 230, 140),
        "R": (200, 50, 40),
    },
    "teacher_idle": {
        "H": (232, 184, 138),
        "D": (58, 50, 48),
        "G": (70, 70, 80),
        "W": (235, 235, 235),
        "T": (178, 48, 48),
        "P": (58, 58, 70),
        "S": (30, 30, 34),
        "E": (40, 40, 46),
        "L": (160, 200, 240),
    },
    "student_idle": {
        "H": (232, 184, 138),
        "D": (90, 60, 30),
        "o": (40, 140, 150),
        "K": (180, 80, 40),
        "W": (240, 240, 240),
        "P": (52, 72, 130),
        "S": (30, 30, 34),
    },
}

# Кадры анимации повторяют палитру соответствующего персонажа
PALETTES["teacher_walk1"] = PALETTES["teacher_idle"]
PALETTES["teacher_walk2"] = PALETTES["teacher_idle"]
PALETTES["teacher_jump"] = PALETTES["teacher_idle"]
PALETTES["student_walk1"] = PALETTES["student_idle"]
PALETTES["student_walk2"] = PALETTES["student_idle"]
PALETTES["student_jump"] = PALETTES["student_idle"]

# ---------------------------------------------------------------------------
# Спрайты: 16 строк по 16 символов. '.' — прозрачный пиксель. Персонажи
# нарисованы лицом вправо; при движении влево клиент зеркалирует кадр.
# ---------------------------------------------------------------------------

SPRITES: dict[str, list[str]] = {
    # Стена: кирпичная кладка со смещением рядов
    "tile_wall": [
        "AAAAAAAAMAAAAAAA",
        "BBBBBBBMBBBBBBBM",
        "DDDDDDDDMDDDDDDD",
        "MMMMMMMMMMMMMMMM",
        "AAAAMBBBBBBBBMBB",
        "BBBBMBBBBBBBBMBB",
        "DDDDMDDDDDDDDMDD",
        "MMMMMMMMMMMMMMMM",
        "AAAAAAAAMAAAAAAA",
        "BBBBBBBMBBBBBBBM",
        "DDDDDDDDMDDDDDDD",
        "MMMMMMMMMMMMMMMM",
        "AAAAMBBBBBBBBMBB",
        "BBBBMBBBBBBBBMBB",
        "DDDDMDDDDDDDDMDD",
        "MMMMMMMMMMMMMMMM",
    ],
    # Лужа кофе
    "tile_coffee": [
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        ".....mmmmmmmm...",
        "...mmCCCCCCCCmm.",
        "..mCHCCCCCCCCHm.",
        ".mCHHCCCCCCCCHm.",
        ".mCHCCCCCCCCCHm.",
        ".mCCCCCCCCCCCCm.",
        ".mCCCCCCCCCCCCm.",
        "..mCCCCCCCCCCm..",
        "...mmCCCCCCmm...",
        ".....mmmmmm.....",
    ],
    # Банка энергетика
    "tile_energy": [
        "................",
        "................",
        "....kkkkkkkk....",
        "....kssssssk....",
        "....kggggggk....",
        "....kggggggk....",
        "....kWWWWWWk....",
        "....kWWgggWk....",
        "....kWWggWWk....",
        "....kWWgggWk....",
        "....kggggggk....",
        "....kggggggk....",
        "....kggggggk....",
        "....kddddddk....",
        "....kkkkkkkk....",
        "................",
    ],
    # Дедлайн: красный лист-календарь с черепом
    "tile_deadline": [
        "...O........O...",
        "..OO........OO..",
        "..kkkkkkkkkkkk..",
        "..krrrrrrrrrrk..",
        "..krRRRRRRRRrk..",
        "..krRRRRRRRRrk..",
        "..krRWWRRWWRrk..",
        "..krRWWRRWWRrk..",
        "..krRRRRRRRRrk..",
        "..krRRWkkWRRrk..",
        "..krRRWkkWRRrk..",
        "..krRRRRRRRRrk..",
        "..krrrrrrrrrrk..",
        "..kkkkkkkkkkkk..",
        "................",
        "................",
    ],
    # Выход преподавателя: синяя дверь с табличкой и ручкой
    "tile_exit_teacher": [
        "................",
        ".kkkkkkkkkkkkkk.",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBBk.",
        ".kbLLLLLLLLLLbk.",
        ".kbLWWLWWLWWLbk.",
        ".kbLLLLLLLLLLbk.",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBGBk",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBBk.",
        ".kBBBBBBBBBBBBk.",
        ".kkkkkkkkkkkkkk.",
        "................",
    ],
    # Выход студента: фиолетовая дверь с рюкзаком на табличке
    "tile_exit_student": [
        "................",
        ".kkkkkkkkkkkkkk.",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPPPk.",
        ".kpLLLLLLLLLLpk.",
        ".kpLLLGGGGLLLpk.",
        ".kpLLLGGGGLLLpk.",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPGk..",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPPPk.",
        ".kPPPPPPPPPPPPk.",
        ".kkkkkkkkkkkkkk.",
        "................",
    ],
    # Кнопка ворот
    "tile_button": [
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "....kkkkkkkk....",
        "...kYYYYYYYYk...",
        "..kYYYYRRYYYYk..",
        "..kYYYYRRYYYYk..",
        "...kYYYYYYYYk...",
        "....kkkkkkkk....",
        "................",
    ],
    # Ворота закрыты: решётка
    "tile_gate_closed": [
        "..YYYYYYYYYYYY..",
        "..yyyyyyyyyyyy..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YYYYYYYYYYYY..",
        "..yyyyyyyyyyyy..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YY...YY...YY..",
        "..YYYYYYYYYYYY..",
        "..yyyyyyyyyyyy..",
    ],
    # Ворота открыты: только боковые направляющие
    "tile_gate_open": [
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "yy............yy",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "yy............yy",
        "YY............YY",
        "YY............YY",
        "YY............YY",
        "YY............YY",
    ],
    # Зачётка: золотой круг с лентой
    "item_credit": [
        "................",
        "................",
        ".....kkkkk......",
        "...kkGGGGGkk....",
        "..kGGWWGGGGk....",
        "..kGWGGGGGGk....",
        ".kGGGGGGGGGGk...",
        ".kGGGGGGGGGGk...",
        ".kGGGGGGGGGGk...",
        "..kGGGGGGGGk....",
        "...kkGGGGkk.....",
        ".....kRRk.......",
        "....kRRRRk......",
        "....kRRRRk......",
        ".....kRRk.......",
        "................",
    ],
    # Преподаватель: очки, пиджак, галстук
    "teacher_idle": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HELLELH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....GGGGGGG.....",
        "...GGGWGGGGG....",
        "...GGGTGGGGG....",
        "...GGGTGGGGG....",
        "...GGGGGGGGG....",
        "....PPPPPPP.....",
        "....PP...PP.....",
        "....PP...PP.....",
        "...SSS...SSS....",
    ],
    "teacher_walk1": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HELLELH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....GGGGGGG.....",
        "...GGGWGGGGG....",
        "...GGGTGGGGG....",
        "...GGGTGGGGG....",
        "...GGGGGGGGG....",
        "....PPPPPPP.....",
        "....PPP..PP.....",
        "...PP.....PP....",
        "..SSS......SSS..",
    ],
    "teacher_walk2": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HELLELH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....GGGGGGG.....",
        "...GGGWGGGGG....",
        "...GGGTGGGGG....",
        "...GGGTGGGGG....",
        "...GGGGGGGGG....",
        "....PPPPPPP.....",
        "....PPP.PP......",
        "....PP...PP.....",
        "...SSS..SSS.....",
    ],
    "teacher_jump": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HELLELH....",
        ".....HHHHHHH....",
        "..G..HHHHH..G...",
        "..GG.GGGGG.GG...",
        "...GGWGGGGG.....",
        "...GGGTGGGG.....",
        "...GGGTGGGG.....",
        "...GGGGGGGG.....",
        "....PPPPPPP.....",
        "....PPP.PP......",
        "....PP..PP......",
        "...SSS..SSS.....",
    ],
    # Студент: толстовка с капюшоном, лямка рюкзака
    "student_idle": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HHHHHHH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....oooooooo....",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...oooooWooo....",
        "....PPPPPPP.....",
        "....PP...PP.....",
        "....PP...PP.....",
        "...SSS...SSS....",
    ],
    "student_walk1": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HHHHHHH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....oooooooo....",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...oooooWooo....",
        "....PPPPPPP.....",
        "....PPP..PP.....",
        "...PP.....PP....",
        "..SSS......SSS..",
    ],
    "student_walk2": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HHHHHHH....",
        ".....HHHHHHH....",
        "......HHHHH.....",
        "....oooooooo....",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...ooKooooooo...",
        "...oooooWooo....",
        "....PPPPPPP.....",
        "....PPP.PP......",
        "....PP...PP.....",
        "...SSS..SSS.....",
    ],
    "student_jump": [
        "................",
        "......DDDDD.....",
        ".....DDDDDDD....",
        ".....DHHHHHD....",
        ".....HHHHHHH....",
        ".....HHHHHHH....",
        "..H..HHHHH..H...",
        "..HHooooooo.HH..",
        "...ooKoooooo....",
        "...ooKoooooo....",
        "...ooKoooooo....",
        "...oooooWoo.....",
        "....PPPPPPP.....",
        "....PPP.PP......",
        "....PP..PP......",
        "...SSS..SSS.....",
    ],
}


def validate() -> None:
    for name, palette in PALETTES.items():
        assert len(palette) <= 12, f"{name}: палитра больше 12 цветов ({len(palette)})"
    for name, rows in SPRITES.items():
        assert len(rows) == CELL, f"{name}: строк {len(rows)}, ожидалось {CELL}"
        for i, row in enumerate(rows):
            assert len(row) == CELL, f"{name}: строка {i} имеет длину {len(row)}"
            for ch in row:
                assert ch == "." or ch in PALETTES[name], f"{name}: неизвестный символ '{ch}'"


def render(name: str) -> Image.Image:
    palette = PALETTES[name]
    image = Image.new("RGBA", (CELL, CELL), (0, 0, 0, 0))
    pixels = image.load()
    for y, row in enumerate(SPRITES[name]):
        for x, ch in enumerate(row):
            if ch == ".":
                continue
            r, g, b = palette[ch]
            pixels[x, y] = (r, g, b, 255)
    return image


def contact_sheet(images: dict[str, Image.Image], scale: int = 6) -> Image.Image:
    """Лист всех спрайтов для быстрой визуальной проверки."""
    cols = 6
    rows = (len(images) + cols - 1) // cols
    cell = CELL * scale
    sheet = Image.new("RGBA", (cols * (cell + 8) + 8, rows * (cell + 8) + 8), (60, 60, 70, 255))
    for i, (name, image) in enumerate(images.items()):
        big = image.resize((cell, cell), Image.NEAREST)
        x = 8 + (i % cols) * (cell + 8)
        y = 8 + (i // cols) * (cell + 8)
        sheet.paste(big, (x, y))
    return sheet


def main() -> None:
    validate()
    os.makedirs(OUT_DIR, exist_ok=True)
    images: dict[str, Image.Image] = {}
    for name in SPRITES:
        image = render(name)
        image.save(os.path.join(OUT_DIR, f"{name}.png"))
        images[name] = image
    contact_sheet(images).save(os.path.join(OUT_DIR, "_contact.png"))
    print(f"OK: {len(SPRITES)} спрайтов записаны в {OUT_DIR}")


if __name__ == "__main__":
    main()
