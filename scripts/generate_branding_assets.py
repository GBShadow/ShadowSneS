#!/usr/bin/env python3
"""Deterministic pixel-art asset generator for ShadowSneS (Indigo Pixel identity).

Generates:
  - data/icon0.png     (144x80  RGB PNG)
  - data/pic0.png      (310x180 RGBA PNG, transparent background)
  - data/pic1.png      (480x272 RGB PNG)
  - data/splash.png    (480x272 RGB PNG)
  - data/no_cover.png  (124x84  RGB PNG)
  - psp/no_cover_art.h (124x84  BGR555 C header)
And recolors data/icon_*.c + data/icon_*.bmp to Indigo Pixel palette while
preserving exact transparency keys.

Uses Python standard library only (no Pillow required).
"""

import os
import re
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "data")
PSP = os.path.join(ROOT, "psp")

# Indigo Pixel palette
GROUND     = (0x0D, 0x0C, 0x18)
GROUND2    = (0x15, 0x13, 0x26)
SURFACE    = (0x1E, 0x1A, 0x36)
SURFACE_HI = (0x2A, 0x25, 0x4A)
BORDER     = (0x2E, 0x29, 0x4D)
BORDER_HI  = (0x46, 0x3E, 0x72)
INK        = (0xF2, 0xEE, 0xF7)
MUTED      = (0xB4, 0xAD, 0xC9)
ACCENT     = (0x9B, 0x72, 0xFF)
ACCENT_2   = (0x7E, 0x52, 0xE8)
ACCENT_HI  = (0xC9, 0xB5, 0xFF)
FOCUS_FG   = (0x12, 0x0B, 0x24)
TRANSP     = (0, 0, 0, 0)

# Compact 5x7 uppercase/lowercase-friendly bitmap font
FONT_5X7 = {
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    "D": ["11100", "10010", "10001", "10001", "10001", "10010", "11100"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "G": ["01110", "10001", "10000", "10111", "10001", "10001", "01110"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "I": ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "V": ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
    " ": ["00000", "00000", "00000", "00000", "00000", "00000", "00000"],
    "a": ["00000", "00000", "01110", "00001", "01111", "10001", "01111"],
    "d": ["00001", "00001", "01111", "10001", "10001", "10001", "01111"],
    "e": ["00000", "00000", "01110", "10001", "11111", "10000", "01110"],
    "h": ["10000", "10000", "11110", "10001", "10001", "10001", "10001"],
    "n": ["00000", "00000", "11110", "10001", "10001", "10001", "10001"],
    "o": ["00000", "00000", "01110", "10001", "10001", "10001", "01110"],
    "w": ["00000", "00000", "10001", "10001", "10101", "11011", "10001"],
}


class Canvas:
    def __init__(self, w, h, fill=GROUND, rgba=False):
        self.w = w
        self.h = h
        self.rgba = rgba
        if rgba:
            c = fill if len(fill) == 4 else (fill[0], fill[1], fill[2], 255)
        else:
            c = (fill[0], fill[1], fill[2])
        self.buf = [c] * (w * h)

    def set(self, x, y, col):
        if 0 <= x < self.w and 0 <= y < self.h:
            if self.rgba:
                if len(col) == 3:
                    col = (col[0], col[1], col[2], 255)
                if col[3] == 0:
                    return
                if col[3] == 255:
                    self.buf[y * self.w + x] = col
                else:
                    dr, dg, db, da = self.buf[y * self.w + x]
                    a = col[3] / 255.0
                    nr = int(col[0] * a + dr * (1 - a))
                    ng = int(col[1] * a + dg * (1 - a))
                    nb = int(col[2] * a + db * (1 - a))
                    na = min(255, int(col[3] + da * (1 - a)))
                    self.buf[y * self.w + x] = (nr, ng, nb, na)
            else:
                self.buf[y * self.w + x] = (col[0], col[1], col[2])

    def rect(self, x1, y1, x2, y2, col):
        for y in range(int(y1), int(y2) + 1):
            for x in range(int(x1), int(x2) + 1):
                self.set(x, y, col)

    def frame(self, x1, y1, x2, y2, col, thick=1):
        for t in range(thick):
            for x in range(int(x1) + t, int(x2) - t + 1):
                self.set(x, int(y1) + t, col)
                self.set(x, int(y2) - t, col)
            for y in range(int(y1) + t, int(y2) - t + 1):
                self.set(int(x1) + t, y, col)
                self.set(int(x2) - t, y, col)

    def hline(self, x1, x2, y, col):
        for x in range(int(x1), int(x2) + 1):
            self.set(x, int(y), col)

    def vline(self, x, y1, y2, col):
        for y in range(int(y1), int(y2) + 1):
            self.set(int(x), y, col)

    def blend_px(self, x, y, col, alpha):
        if 0 <= x < self.w and 0 <= y < self.h:
            p = self.buf[y * self.w + x]
            nr = int(p[0] * (1 - alpha) + col[0] * alpha)
            ng = int(p[1] * (1 - alpha) + col[1] * alpha)
            nb = int(p[2] * (1 - alpha) + col[2] * alpha)
            self.buf[y * self.w + x] = (nr, ng, nb, p[3]) if self.rgba else (nr, ng, nb)

    def draw_text(self, x, y, text, col, scale=1, spacing=1, shadow=None, bold=False):
        extra = max(1, scale // 2) if bold else 0
        cx = x
        for ch in text:
            glyph = FONT_5X7.get(ch) or FONT_5X7.get(ch.upper(), FONT_5X7[" "])
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == "1":
                        if shadow:
                            sh_off = max(1, scale // 2)
                            self.rect(
                                cx + gx * scale + sh_off,
                                y + gy * scale + sh_off,
                                cx + gx * scale + scale - 1 + sh_off + extra,
                                y + gy * scale + scale - 1 + sh_off,
                                shadow,
                            )
            cx += (5 + spacing) * scale + extra
        cx = x
        for ch in text:
            glyph = FONT_5X7.get(ch) or FONT_5X7.get(ch.upper(), FONT_5X7[" "])
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == "1":
                        self.rect(
                            cx + gx * scale,
                            y + gy * scale,
                            cx + gx * scale + scale - 1 + extra,
                            y + gy * scale + scale - 1,
                            col,
                        )
            cx += (5 + spacing) * scale + extra

    def text_width(self, text, scale=1, spacing=1, bold=False):
        if not text:
            return 0
        extra = max(1, scale // 2) if bold else 0
        return len(text) * ((5 + spacing) * scale + extra) - spacing * scale

    def draw_brackets(self, x1, y1, x2, y2, size, thick, col):
        # Top-left
        self.rect(x1, y1, x1 + size, y1 + thick - 1, col)
        self.rect(x1, y1, x1 + thick - 1, y1 + size, col)
        # Top-right
        self.rect(x2 - size, y1, x2, y1 + thick - 1, col)
        self.rect(x2 - thick + 1, y1, x2, y1 + size, col)
        # Bottom-left
        self.rect(x1, y2 - thick + 1, x1 + size, y2, col)
        self.rect(x1, y2 - size, x1 + thick - 1, y2, col)
        # Bottom-right
        self.rect(x2 - size, y2 - thick + 1, x2, y2, col)
        self.rect(x2 - thick + 1, y2 - size, x2, y2, col)

    def save_png(self, path):
        raw = bytearray()
        color_type = 6 if self.rgba else 2
        for y in range(self.h):
            raw.append(0)  # filter type None
            row_off = y * self.w
            for x in range(self.w):
                p = self.buf[row_off + x]
                raw.extend(p[:4] if self.rgba else p[:3])

        def chunk(ctype, data):
            c = ctype + data
            return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c) & 0xFFFFFFFF)

        ihdr = struct.pack(">IIBBBBB", self.w, self.h, 8, color_type, 0, 0, 0)
        idat = zlib.compress(bytes(raw), 9)
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n")
            f.write(chunk(b"IHDR", ihdr))
            f.write(chunk(b"IDAT", idat))
            f.write(chunk(b"IEND", b""))


def draw_snes_cartridge(c, cx, cy, scale=1, show_s=False, mini_art=False):
    """Draws a crisp pixel-art SNES US cartridge centered at (cx, cy)."""
    w = 64 * scale
    h = 40 * scale
    x1 = cx - w // 2
    y1 = cy - h // 2
    x2 = x1 + w - 1
    y2 = y1 + h - 1

    # Drop shadow
    c.rect(x1 + 2 * scale, y2 + 1, x2 + 2 * scale, y2 + 3 * scale, (6, 5, 12))

    # Outer lavender accent rim
    c.rect(x1 - scale, y1 - scale, x2 + scale, y2 + scale, ACCENT)
    c.rect(x1 + 2 * scale, y1 - 2 * scale, x2 - 2 * scale, y1 - scale, ACCENT)

    # Cartridge body (Indigo Surface)
    c.rect(x1, y1, x2, y2, SURFACE)
    c.rect(x1 + 2 * scale, y1 - scale, x2 - 2 * scale, y1, SURFACE_HI)
    # Top ridges
    for rx in range(x1 + 5 * scale, x2 - 5 * scale, 4 * scale):
        c.rect(rx, y1 + 2 * scale, rx + scale, y1 + 5 * scale, BORDER)
    # Recessed side notches (SNES US characteristic!)
    c.rect(x1, y1 + 10 * scale, x1 + 3 * scale, y2 - 6 * scale, GROUND2)
    c.rect(x2 - 3 * scale, y1 + 10 * scale, x2, y2 - 6 * scale, GROUND2)
    # Bottom lip shadow
    c.rect(x1 + 6 * scale, y2 - 4 * scale, x2 - 6 * scale, y2 - 1, GROUND2)

    # Label window
    lx1, ly1 = x1 + 9 * scale, y1 + 9 * scale
    lx2, ly2 = x2 - 9 * scale, y2 - 8 * scale
    c.rect(lx1, ly1, lx2, ly2, GROUND2)
    c.frame(lx1, ly1, lx2, ly2, BORDER_HI, max(1, scale // 2))

    if show_s:
        tw = c.text_width("S", scale=max(2, 3 * scale), bold=True)
        th = 7 * max(2, 3 * scale)
        c.draw_text(cx - tw // 2, (ly1 + ly2 - th) // 2 + 1, "S", INK,
                    scale=max(2, 3 * scale), shadow=ACCENT_2, bold=True)
    elif mini_art:
        # Clean geometric label mimicking ShadowGBA's cartridge splash
        c.rect(lx1 + 3 * scale, ly1 + 3 * scale, lx2 - 3 * scale, ly1 + 7 * scale, ACCENT)
        c.rect(lx1 + 3 * scale, ly1 + 10 * scale, lx1 + 18 * scale, ly1 + 12 * scale, INK)
        c.rect(lx1 + 3 * scale, ly1 + 14 * scale, lx1 + 12 * scale, ly1 + 16 * scale, MUTED)
        c.rect(lx2 - 7 * scale, ly2 - 6 * scale, lx2 - 3 * scale, ly2 - 2 * scale, ACCENT_2)


def make_icon0():
    c = Canvas(144, 80, GROUND)
    # Subtle outer frame + inner inset matching ShadowGBA ICON0
    c.frame(2, 2, 141, 77, BORDER, 2)
    c.frame(6, 6, 137, 73, GROUND2, 1)
    # Subtle dot pattern
    for y in range(10, 70, 8):
        for x in range(10, 134, 8):
            c.blend_px(x, y, BORDER, 0.35)
    c.draw_brackets(2, 2, 141, 77, 8, 2, ACCENT)

    draw_snes_cartridge(c, 68, 42, scale=1, show_s=True)

    # Small lavender sparkle/bolt (sibling nod to ShadowGBA ICON0)
    bx, by = 114, 15
    bolt = [(2,0),(3,0),(1,1),(2,1),(0,2),(1,2),(2,2),(3,2),(4,2),(2,3),(3,3),(1,4),(2,4),(0,5),(1,5),(0,6)]
    for dx, dy in bolt:
        c.rect(bx + dx * 2, by + dy * 2, bx + dx * 2 + 1, by + dy * 2 + 1, ACCENT)
        c.set(bx + dx * 2, by + dy * 2, ACCENT_HI)

    c.save_png(os.path.join(DATA, "icon0.png"))


def draw_outlined_text(c, x, y, text, col, outline, scale=1, spacing=1, bold=False):
    """Draws pixel text with a crisp 1px dark outline so transparent PIC0 stays legible on any wallpaper."""
    for ox in (-1, 0, 1):
        for oy in (-1, 0, 1):
            if ox == 0 and oy == 0:
                continue
            c.draw_text(x + ox, y + oy, text, outline, scale=scale, spacing=spacing, bold=bold)
    c.draw_text(x, y, text, col, scale=scale, spacing=spacing, bold=bold)


def make_pic0():
    def render(rgba_bg):
        c = Canvas(310, 180, rgba_bg, rgba=(len(rgba_bg) == 4))
        c.draw_brackets(54, 48, 255, 131, 14, 2, ACCENT)
        s1, s2 = "Shadow", "SneS"
        scale = 3
        w1 = c.text_width(s1, scale=scale, spacing=1, bold=True)
        w2 = c.text_width(s2, scale=scale, spacing=1, bold=True)
        gap = 4
        tx = (310 - (w1 + gap + w2)) // 2
        ty = 65
        draw_outlined_text(c, tx, ty, s1, INK, FOCUS_FG, scale=scale, spacing=1, bold=True)
        draw_outlined_text(c, tx + w1 + gap, ty, s2, ACCENT, FOCUS_FG, scale=scale, spacing=1, bold=True)

        # Divider line
        c.rect(68, 97, 241, 99, FOCUS_FG)
        c.rect(68, 98, 241, 98, ACCENT)

        sub = "FOR PSP"
        sw = c.text_width(sub, scale=1, spacing=2)
        draw_outlined_text(c, (310 - sw) // 2, 108, sub, INK, FOCUS_FG, scale=1, spacing=2)
        return c

    render(TRANSP).save_png(os.path.join(DATA, "pic0.png"))
    render(GROUND).save_png(os.path.join(DATA, "pic0_solid.png"))


def make_pic1():
    c = Canvas(480, 272, GROUND)
    # Fading pixel grid in the center-left (like ShadowGBA PIC1)
    for y in range(16, 256, 16):
        for x in range(80, 440):
            dx = (x - 255) / 170.0
            dy = (y - 136) / 120.0
            d = dx * dx + dy * dy
            if d < 1.0:
                c.blend_px(x, y, BORDER_HI, (1.0 - d) * 0.28)
    for x in range(80, 440, 16):
        for y in range(16, 256):
            dx = (x - 255) / 170.0
            dy = (y - 136) / 120.0
            d = dx * dx + dy * dy
            if d < 1.0:
                c.blend_px(x, y, BORDER_HI, (1.0 - d) * 0.28)

    # Pixel floor shadow under console
    c.rect(250, 214, 466, 216, SURFACE)
    for i in range(0, 180, 7):
        c.rect(262 + i, 219 + (i % 3) * 2, 268 + i + (i % 5), 220 + (i % 3) * 2, GROUND2)

    # Detailed pixel-art SNES US console (right side, leaving left dark for XMB icons)
    x1, y1, x2, y2 = 276, 130, 424, 206
    # Shadow
    c.rect(x1 + 6, y2 + 1, x2 + 6, y2 + 7, (5, 4, 10))
    # Outer rim light
    c.rect(x1 - 2, y1 - 2, x2 + 2, y2 + 2, BORDER_HI)
    c.hline(x1 + 10, x2 - 10, y1 - 2, ACCENT)
    # Lower chassis
    c.rect(x1, y1 + 36, x2, y2, GROUND2)
    c.frame(x1, y1 + 36, x2, y2, BORDER_HI, 1)
    # Front bevel stripe
    c.rect(x1 + 8, y1 + 48, x2 - 8, y1 + 70, SURFACE)
    c.frame(x1 + 8, y1 + 48, x2 - 8, y1 + 70, BORDER, 1)
    # Controller ports (left & right)
    for px in (x1 + 24, x2 - 64):
        c.rect(px, y1 + 52, px + 40, y1 + 66, GROUND)
        c.frame(px, y1 + 52, px + 40, y1 + 66, BORDER_HI, 1)
        for pin in range(6):
            c.rect(px + 6 + pin * 5, y1 + 58, px + 8 + pin * 5, y1 + 60, ACCENT_2)
    # Power LED
    c.rect(x1 + 14, y1 + 56, x1 + 19, y1 + 59, ACCENT)
    c.rect(x1 + 15, y1 + 57, x1 + 17, y1 + 58, ACCENT_HI)

    # Upper deck (sloped SNES US top)
    c.rect(x1 + 4, y1, x2 - 4, y1 + 38, SURFACE)
    c.rect(x1 + 8, y1 + 2, x2 - 8, y1 + 14, SURFACE_HI)
    # Center cartridge door
    c.rect(x1 + 34, y1 + 6, x2 - 34, y1 + 22, GROUND2)
    c.frame(x1 + 34, y1 + 6, x2 - 34, y1 + 22, BORDER_HI, 1)
    c.hline(x1 + 38, x2 - 38, y1 + 14, BORDER)
    # Purple Power & Reset sliders (classic SNES US!)
    c.rect(x1 + 14, y1 + 24, x1 + 40, y1 + 33, ACCENT_2)
    c.rect(x1 + 16, y1 + 25, x1 + 38, y1 + 29, ACCENT)
    c.rect(x2 - 40, y1 + 24, x2 - 14, y1 + 33, ACCENT_2)
    c.rect(x2 - 38, y1 + 25, x2 - 16, y1 + 29, ACCENT)
    # Center EJECT button bar
    c.rect(x1 + 56, y1 + 25, x2 - 56, y1 + 32, BORDER_HI)
    c.hline(x1 + 58, x2 - 58, y1 + 27, MUTED)

    # Small cartridge resting upright to the right
    cx1, cy1, cx2, cy2 = 412, 162, 456, 212
    c.rect(cx1 - 2, cy1 - 2, cx2 + 2, cy2 + 2, ACCENT_2)
    c.rect(cx1, cy1, cx2, cy2, SURFACE)
    c.frame(cx1, cy1, cx2, cy2, BORDER_HI, 1)
    c.rect(cx1 + 7, cy1 + 10, cx2 - 7, cy2 - 10, GROUND2)
    c.frame(cx1 + 7, cy1 + 10, cx2 - 7, cy2 - 10, ACCENT, 1)
    c.rect(cx1 + 11, cy1 + 16, cx2 - 11, cy1 + 20, ACCENT)
    c.rect(cx1 + 11, cy1 + 24, cx1 + 26, cy1 + 26, INK)

    # Tiny pixel stars
    stars = [(260, 88), (294, 72), (344, 62), (382, 86), (438, 96), (452, 128), (322, 102), (402, 114)]
    for i, (sx, sy) in enumerate(stars):
        col = ACCENT_HI if i % 2 == 0 else MUTED
        c.set(sx, sy, col)
        if i % 3 == 0:
            c.set(sx - 1, sy, ACCENT)
            c.set(sx + 1, sy, ACCENT)
            c.set(sx, sy - 1, ACCENT)
            c.set(sx, sy + 1, ACCENT)

    c.save_png(os.path.join(DATA, "pic1.png"))


def make_splash():
    c = Canvas(480, 272, GROUND)
    # Horizontal band texture matching ShadowGBA SPLASH.PNG
    for y in range(20, 74):
        if y % 4 < 2:
            c.hline(14, 465, y, GROUND2)
    for y in range(198, 252):
        if y % 4 < 2:
            c.hline(14, 465, y, GROUND2)
    # Clean central stage
    c.rect(14, 74, 465, 197, GROUND)
    c.frame(10, 10, 469, 261, BORDER, 2)
    c.frame(14, 14, 465, 257, GROUND2, 1)
    c.draw_brackets(10, 10, 469, 261, 14, 2, ACCENT)

    # Centered cartridge emblem
    draw_snes_cartridge(c, 240, 112, scale=2, mini_art=True)

    # Wordmark: Shadow (cream) + SneS (lavender)
    s1, s2 = "Shadow", "SneS"
    scale = 4
    w1 = c.text_width(s1, scale=scale, spacing=1, bold=True)
    w2 = c.text_width(s2, scale=scale, spacing=1, bold=True)
    gap = 6
    tx = (480 - (w1 + gap + w2)) // 2
    ty = 166
    c.draw_text(tx, ty, s1, INK, scale=scale, spacing=1, shadow=FOCUS_FG, bold=True)
    c.draw_text(tx + w1 + gap, ty, s2, ACCENT, scale=scale, spacing=1, shadow=FOCUS_FG, bold=True)

    sub = "PSP HOMEBREW EDITION"
    sw = c.text_width(sub, scale=1, spacing=2)
    c.draw_text((480 - sw) // 2, 206, sub, MUTED, scale=1, spacing=2)

    c.save_png(os.path.join(DATA, "splash.png"))


def make_no_cover():
    w, h = 124, 84
    c = Canvas(w, h, GROUND)
    c.frame(2, 2, w - 3, h - 3, BORDER, 1)
    c.frame(4, 4, w - 5, h - 5, GROUND2, 1)
    # Corner accent dots
    for cx, cy in ((6, 6), (w - 8, 6), (6, h - 8), (w - 8, h - 8)):
        c.rect(cx, cy, cx + 1, cy + 1, ACCENT)

    # Cartridge silhouette
    c.rect(36, 16, 87, 46, GROUND2)
    c.frame(36, 16, 87, 46, BORDER_HI, 1)
    c.rect(40, 16, 83, 21, SURFACE)
    c.rect(44, 24, 79, 41, GROUND)
    c.frame(44, 24, 79, 41, BORDER, 1)
    # Accent dot inside label
    c.rect(72, 28, 75, 31, ACCENT)

    label = "NO COVER"
    tw = c.text_width(label, scale=1, spacing=2)
    c.draw_text((w - tw) // 2, 58, label, INK, scale=1, spacing=2)

    c.save_png(os.path.join(DATA, "no_cover.png"))

    # Emit psp/no_cover_art.h (BGR555 15-bit)
    lines = [
        "/* Auto-generated by scripts/generate_branding_assets.py — Indigo Pixel NO_COVER (124x84 BGR555) */",
        "#ifndef SHADOWSNES_NO_COVER_ART_H",
        "#define SHADOWSNES_NO_COVER_ART_H",
        "",
        "static const unsigned short no_cover_art_pixels[124 * 84] = {",
    ]
    vals = []
    for r, g, b in c.buf:
        v = (((b >> 3) & 0x1F) << 10) | (((g >> 3) & 0x1F) << 5) | ((r >> 3) & 0x1F)
        vals.append(f"0x{v:04X}")
    for i in range(0, len(vals), 12):
        lines.append("\t" + ", ".join(vals[i:i + 12]) + ",")
    lines.extend(["};", "", "#endif /* SHADOWSNES_NO_COVER_ART_H */", ""])
    with open(os.path.join(PSP, "no_cover_art.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines))


def recolor_icon_c(path):
    """Recolors a 24-bit uncompressed BMP embedded in data/icon_*.c to Indigo Pixel."""
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    m = re.search(r"\{([^}]+)\}", text)
    if not m:
        return False
    hex_vals = re.findall(r"0x[0-9a-fA-F]{2}", m.group(1))
    data = bytearray(int(h, 16) for h in hex_vals)
    if len(data) < 54 or data[:2] != b"BM":
        return False

    off = struct.unpack_from("<I", data, 10)[0]
    w = struct.unpack_from("<i", data, 18)[0]
    h = abs(struct.unpack_from("<i", data, 22)[0])
    bpp = struct.unpack_from("<H", data, 28)[0]
    if bpp != 24:
        return False

    stride = ((w * 3 + 3) // 4) * 4
    # Detect transparent color key from corner pixel (BGR order in BMP)
    tb, tg, tr = data[off], data[off + 1], data[off + 2]

    for y in range(h):
        row = off + y * stride
        for x in range(w):
            idx = row + x * 3
            if idx + 2 >= len(data):
                break
            b, g, r = data[idx], data[idx + 1], data[idx + 2]
            if b == tb and g == tg and r == tr:
                continue
            lum = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0
            sat = (max(r, g, b) - min(r, g, b)) / 255.0
            if lum < 0.18:
                nr, ng, nb = GROUND2
            elif lum < 0.34:
                nr, ng, nb = BORDER
            elif sat > 0.25 and lum < 0.70:
                nr, ng, nb = ACCENT_2
            elif sat > 0.25:
                nr, ng, nb = ACCENT
            elif lum < 0.58:
                nr, ng, nb = MUTED
            elif lum < 0.80:
                nr, ng, nb = ACCENT_HI
            else:
                nr, ng, nb = INK
            data[idx], data[idx + 1], data[idx + 2] = nb, ng, nr

    # Rewrite formatted byte array
    formatted = []
    for i in range(0, len(data), 16):
        formatted.append("\t" + ", ".join(f"0x{byte:02x}" for byte in data[i:i + 16]) + ", ")
    new_body = "\n" + "\n".join(formatted) + "\n"
    new_text = text[:m.start(1)] + new_body + text[m.end(1):]
    with open(path, "w", encoding="utf-8") as f:
        f.write(new_text)

    # Also update matching .bmp if present
    bmp_path = os.path.splitext(path)[0] + ".bmp"
    if os.path.exists(bmp_path):
        with open(bmp_path, "wb") as bf:
            bf.write(data)
    return True


def main():
    make_icon0()
    make_pic0()
    make_pic1()
    make_splash()
    make_no_cover()
    print("Generated icon0/pic0/pic0_solid/pic1/splash/no_cover + psp/no_cover_art.h.")
    print("Note: XMB category icons are generated separately by scripts/generate_xmb_icons.py.")


if __name__ == "__main__":
    main()
