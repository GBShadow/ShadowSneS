#!/usr/bin/env python3
"""Generates 8 crisp brand-new pixel-art XMB category icons (48x48, 24-bit BMP + C header)
in the Indigo Pixel identity for ShadowSneS.

Each icon is designed on a crisp 16x16 pixel grid and scaled 3x to 48x48.
Preserves exact BMP transparency color keys expected by psp/psp_utils.c:
  - icon_game, icon_save, icon_video, icon_sound, icon_misc, icon_cheats, icon_about: (B=0x00, G=0xFF, R=0x00) -> 0xFF00
  - icon_pad: (B=0xFF, G=0x00, R=0x00) -> 0xFF
"""

import os
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")

# Palette legend (char -> (R, G, B) or None for transparent)
PAL = {
    ".": None,                 # transparent key
    "O": (0x12, 0x0B, 0x24),   # dark outline
    "D": (0x1E, 0x1A, 0x36),   # indigo surface (dark)
    "B": (0x2E, 0x29, 0x4D),   # indigo border / mid
    "S": (0x46, 0x3E, 0x72),   # indigo highlight
    "P": (0x7E, 0x52, 0xE8),   # deep lavender
    "L": (0x9B, 0x72, 0xFF),   # primary lavender
    "H": (0xC9, 0xB5, 0xFF),   # bright lavender highlight
    "M": (0xB4, 0xAD, 0xC9),   # muted cream/gray
    "W": (0xF2, 0xEE, 0xF7),   # cream white
    "G": (0x7B, 0xC9, 0x6F),   # ok green (power LED / indicator)
}

ICONS = {
    # 0: Game — SNES US Cartridge with crisp lavender rim
    "icon_game": [
        "..LLLLLLLLLLLL..",
        ".LSSSSSSSSSSSSL.",
        "LSBBBBBBBBBBBBSL",
        "LSBDSSSSSSSSDBSL",
        "LSBDOOOOOOOODBSL",
        "LSBDOLLLLLLODBSL",
        "LSBDOLHHHHLODBSL",
        "LSBDOLLLLLLODBSL",
        "LSBDOWWMMWWODBSL",
        "LSBDOWMMMMWODBSL",
        "LSBDOOOOOOOODBSL",
        "LSBBBBBBBBBBBBSL",
        "LSBDPPPPPPPPDBSL",
        "LSBBBBBBBBBBBBSL",
        ".LLSSSSSSSSSSLL.",
        "...LLLLLLLLLL...",
    ],
    # 1: Save — Retro Floppy Disk
    "icon_save": [
        ".OOOOOOOOOOOOO..",
        "ODDDDDDDDDDDDDO.",
        "ODDBWWWWWWWBDDPO",
        "ODDBWWOOOWWBDDDO",
        "ODDBWWOOOWWBDDDO",
        "ODDBWWWWWWWBDDDO",
        "ODDBBBBBBBBBDDDO",
        "ODDDDDDDDDDDDDDO",
        "ODDOOOOOOOOOODDO",
        "ODDOLLLLLLLLODDO",
        "ODDOLHHHHHHLODDO",
        "ODDOWWWWWWWWODDO",
        "ODDOMMMMMMMMODDO",
        "ODDOOOOOOOOOODDO",
        ".ODDDDDDDDDDDDO.",
        "..OOOOOOOOOOOO..",
    ],
    # 2: Pad / Controls — SNES US Dogbone Controller (clear + D-pad, diamond ABXY)
    "icon_pad": [
        "................",
        "................",
        "..LLLL....LLLL..",
        ".LSSSSLLLLSSSSL.",
        "LSBBBBBBBBBBBBSL",
        "LSBDWDBBBBDDHDSL",
        "LSBWOWBBBBDPDLSL",
        "LSBDWDBMMBDDPDSL",
        "LSBBBBBBBBBBBBSL",
        "LSBBDDDDDDDDBBSL",
        "LSBBBBBBBBBBBBSL",
        ".LLSSLLLLLLSSLL.",
        "..LLLL....LLLL..",
        "................",
        "................",
        "................",
    ],
    # 3: Video — Retro CRT Monitor
    "icon_video": [
        "..OOOOOOOOOOOO..",
        ".OSSSSSSSSSSSSO.",
        "OSBDDDDDDDDDDBSO",
        "OSBDOOOOOOOODBSO",
        "OSBDOPPPPPPODBSO",
        "OSBDOPHHHLLODBSO",
        "OSBDOPHLPPPODBSO",
        "OSBDOPLLLPPODBSO",
        "OSBDOPPPPPPODBSO",
        "OSBDOOOOOOOODBSO",
        "OSBDDDDDDGDDDBSO",
        ".OOBBBBBBBBBBOO.",
        "....OOSSSSOO....",
        "..OOBBBBBBBBOO..",
        ".OSSSSSSSSSSSSO.",
        "..OOOOOOOOOOOO..",
    ],
    # 4: Sound — Pixel Speaker + curved lavender waves
    "icon_sound": [
        "................",
        "......OO........",
        ".....OBSO..O....",
        "....OBWWO...LO..",
        ".OOOBWWWO..O.LO.",
        "OSBWWWWWOO..L.LO",
        "OSBWWWWWO.O.L.LO",
        "OSBWWWWWO..OL.LO",
        "OSBWWWWWO..OL.LO",
        "OSBWWWWWO.O.L.LO",
        "OSBWWWWWOO..L.LO",
        ".OOOBWWWO..O.LO.",
        "....OBWWO...LO..",
        ".....OBSO..O....",
        "......OO........",
        "................",
    ],
    # 5: Misc — Crisp Settings Gear
    "icon_misc": [
        "......OOOO......",
        ".....OLWWLO.....",
        "..OO.OLLLLOO.O..",
        ".OLWOOSSSSOOLWO.",
        ".OLWSSSSSSSSLWO.",
        "..OOSBBBBBBSOO..",
        "OOOSSBWWWWBSSOOO",
        "OLWSSBWOOWBSSLWO",
        "OLWSSBWOOWBSSLWO",
        "OOOSSBWWWWBSSOOO",
        "..OOSBBBBBBSOO..",
        ".OLWSSSSSSSSLWO.",
        ".OLWOOSSSSOOLWO.",
        "..OO.OLLLLOO.O..",
        ".....OLWWLO.....",
        "......OOOO......",
    ],
    # 6: Cheats — Crisp 5-point pixel star
    "icon_cheats": [
        ".......OO.......",
        "......OLHO......",
        "......OLHO......",
        ".....OPLWPO.....",
        ".OOOOOPLWPOOOOO.",
        "OLHHHHWWWWWLLHLO",
        ".OPHHWWWWWWLLPO.",
        "..OPLLWWWWLLPO..",
        "...OPLWWWWLPO...",
        "...OPWLLWWLPO...",
        "..OPWWLOOLWWPO..",
        "..OWWPO..OPWWO..",
        ".OOWPO....OPWOO.",
        ".OOOO......OOOO.",
        "................",
        "................",
    ],
    # 7: About — Rounded Info Badge (i)
    "icon_about": [
        "....OOOOOOOO....",
        "..OOLHHHHHHLOO..",
        ".OLLSSSSSSSSLLO.",
        ".OLSSDDDDDDSSLO.",
        "OHSDDDWWWWDDDSHO",
        "OHSDDDWWWWDDDSHO",
        "OHSDDDDDDDDDDSHO",
        "OHSDDMWWWWDDDSHO",
        "OHSDDDWWWWDDDSHO",
        "OHSDDDWWWWDDDSHO",
        "OHSDDDWWWWDDDSHO",
        ".OLSDWWWWWWDSLO.",
        ".OLLSSSSSSSSLLO.",
        "..OOLPPPPPPPOO..",
        "....OOOOOOOO....",
        "................",
    ],
}

# Fix transparency keys to match psp/psp_utils.c exactly
TRANS_KEYS_BGR = {
    "icon_pad": (0xFF, 0x00, 0x00),  # icons_col[2] = 0xFF
}
DEFAULT_TRANS_BGR = (0x00, 0xFF, 0x00)  # icons_col[i] = 0xFF00


def build_bmp_24(grid, trans_bgr, scale=3):
    w = 16 * scale
    h = 16 * scale
    stride = ((w * 3 + 3) // 4) * 4
    img_size = stride * h
    file_size = 54 + img_size

    header = bytearray(54)
    header[0:2] = b"BM"
    struct.pack_into("<I", header, 2, file_size)
    struct.pack_into("<I", header, 10, 54)
    struct.pack_into("<I", header, 14, 40)
    struct.pack_into("<i", header, 18, w)
    struct.pack_into("<i", header, 22, h)
    struct.pack_into("<H", header, 26, 1)
    struct.pack_into("<H", header, 28, 24)
    struct.pack_into("<I", header, 34, img_size)
    struct.pack_into("<i", header, 38, 2835)
    struct.pack_into("<i", header, 42, 2835)

    pixels = bytearray(img_size)
    # BMP rows are stored bottom-up
    for gy in range(16):
        row_str = grid[gy]
        assert len(row_str) == 16, f"Row {gy} length {len(row_str)} != 16"
        for gx, ch in enumerate(row_str):
            rgb = PAL[ch]
            if rgb is None:
                bgr = trans_bgr
            else:
                bgr = (rgb[2], rgb[1], rgb[0])
            for sy in range(scale):
                py = h - 1 - (gy * scale + sy)
                row_off = py * stride
                for sx in range(scale):
                    px = gx * scale + sx
                    off = row_off + px * 3
                    pixels[off] = bgr[0]
                    pixels[off + 1] = bgr[1]
                    pixels[off + 2] = bgr[2]

    return bytes(header) + bytes(pixels)


def write_icon_c_and_bmp(name, data):
    bmp_path = os.path.join(DATA, f"{name}.bmp")
    with open(bmp_path, "wb") as bf:
        bf.write(data)

    guard = f"__{name}__"
    lines = [
        f"#ifndef {guard}",
        f"#define {guard}",
        "",
        f"static unsigned char {name}[] __attribute__((aligned(16))) = {{",
    ]
    for i in range(0, len(data), 16):
        lines.append("\t" + ", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + ", ")
    lines.extend(["};", "", f"#endif /* {guard} */", ""])

    c_path = os.path.join(DATA, f"{name}.c")
    with open(c_path, "w", encoding="utf-8") as cf:
        cf.write("\n".join(lines))


def main():
    for name, grid in ICONS.items():
        trans = TRANS_KEYS_BGR.get(name, DEFAULT_TRANS_BGR)
        bmp = build_bmp_24(grid, trans, scale=3)
        write_icon_c_and_bmp(name, bmp)
    print(f"Generated {len(ICONS)} crisp 48x48 pixel-art XMB icons (C + BMP).")


if __name__ == "__main__":
    main()
