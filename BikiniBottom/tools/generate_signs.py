"""Generate the multi-line wooden zone requirement sign textures.

Writes 8-bit RGBA PNGs with stored (uncompressed) DEFLATE blocks so the
in-engine PNG loader works with or without zlib. Re-run with:
    python tools/generate_signs.py
"""

from __future__ import annotations

import math
import os
import struct
import zlib

WIDTH = 1024
HEIGHT = 384
SCALE = 5
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "textures")

# 5x7 pixel font, MSB is the leftmost pixel of each row.
FONT: dict[str, tuple[int, ...]] = {
    "A": (0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11),
    "B": (0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E),
    "C": (0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E),
    "D": (0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E),
    "E": (0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F),
    "F": (0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10),
    "G": (0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0E),
    "H": (0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11),
    "I": (0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E),
    "J": (0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C),
    "K": (0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11),
    "L": (0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F),
    "M": (0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11),
    "N": (0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11),
    "O": (0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
    "P": (0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10),
    "Q": (0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D),
    "R": (0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11),
    "S": (0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E),
    "T": (0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04),
    "U": (0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E),
    "V": (0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04),
    "W": (0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11),
    "X": (0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11),
    "Y": (0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04),
    "Z": (0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F),
    "0": (0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E),
    "1": (0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E),
    "2": (0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F),
    "3": (0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E),
    "4": (0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02),
    "5": (0x1F, 0x10, 0x10, 0x1E, 0x01, 0x01, 0x1E),
    "6": (0x0E, 0x10, 0x10, 0x1E, 0x11, 0x11, 0x0E),
    "7": (0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08),
    "8": (0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E),
    "9": (0x0E, 0x11, 0x11, 0x0F, 0x01, 0x01, 0x0E),
    ":": (0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00),
    ",": (0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08),
    ".": (0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C),
    "/": (0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10),
    "-": (0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00),
    "+": (0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00),
    "&": (0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D),
    " ": (0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00),
}

# Title line followed by three requirement lines per sign.
SIGNS = {
    "sign_zone1": (
        ("ZONE 1: RESIDENTIAL", "ROCK, PINEAPPLE, TIKI,", "CONCH SHELL, TEAPOT", "HOUSES ON NORTH SIDE"),
        (255, 200, 64),
    ),
    "sign_pad": (
        ("ROCKET LAUNCH PAD", "ROCKET + LAUNCH TOWER", "ON ITS LEFT AT THE", "NORTH END OF SPUR"),
        (230, 224, 102),
    ),
    "sign_zone2": (
        ("ZONE 2: KRUSTY KRAB", "KRUSTY KRAB + CHUM", "BUCKET ACROSS SIDE ST.", "VENDOR STALLS SOUTH"),
        (242, 76, 61),
    ),
    "sign_zone3": (
        ("ZONE 3: REEF PARK", "ENTRANCE SIGN + CORAL", "ARCHES, FERRIS WHEEL,", "CAROUSEL + SLIDES EAST"),
        (255, 107, 158),
    ),
    "sign_zone4": (
        ("ZONE 4: MARINE HARBOR", "BOARDWALK, PIER, BAIT", "SHACK, CARGO CRANE,", "BOATS, SUB + LIGHTHOUSE"),
        (77, 184, 242),
    ),
}


def clamp(v: float) -> float:
    return max(0.0, min(1.0, v))


def hash2(ix: int, iy: int, seed: int) -> float:
    n = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFFFF) / float(0xFFFFFF)


def noise(x: float, y: float, period: int, seed: int) -> float:
    xi, yi = math.floor(x), math.floor(y)
    xf, yf = x - xi, y - yi
    u = xf * xf * (3.0 - 2.0 * xf)
    v = yf * yf * (3.0 - 2.0 * yf)

    def sample(ix: int, iy: int) -> float:
        return hash2(ix % period, iy % period, seed)

    a = sample(xi, yi)
    b = sample(xi + 1, yi)
    c = sample(xi, yi + 1)
    d = sample(xi + 1, yi + 1)
    return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v


def fbm(x: float, y: float, base_period: int, octaves: int, seed: int) -> float:
    total, amp, norm, period = 0.0, 1.0, 0.0, base_period
    for o in range(octaves):
        total += amp * noise(x * period, y * period, period, seed + o * 17)
        norm += amp
        amp *= 0.5
        period *= 2
    return total / norm


def set_pixel(buf: bytearray, x: int, y: int, color: tuple[int, int, int, int]) -> None:
    if 0 <= x < WIDTH and 0 <= y < HEIGHT:
        idx = (y * WIDTH + x) * 4
        buf[idx:idx + 4] = bytes(color)


def draw_text(buf: bytearray, text: str, start_x: int, start_y: int,
              color: tuple[int, int, int, int], bold: bool = False) -> None:
    advance = 6 * SCALE
    for i, ch in enumerate(text.upper()):
        glyph = FONT.get(ch, FONT[" "])
        gx = start_x + i * advance
        for row, bits in enumerate(glyph):
            for col in range(5):
                if bits & (0x10 >> col):
                    for dy in range(SCALE):
                        for dx in range(SCALE):
                            set_pixel(buf, gx + col * SCALE + dx,
                                      start_y + row * SCALE + dy, color)
                            if bold:
                                set_pixel(buf, gx + col * SCALE + dx + 1,
                                          start_y + row * SCALE + dy, color)


def make_sign(lines: tuple[str, str, str, str], accent: tuple[int, int, int]) -> bytes:
    buf = bytearray(WIDTH * HEIGHT * 4)
    plank_h = HEIGHT // 4
    frame = 16
    shadow = (38, 22, 12, 255)
    cream = (250, 240, 214, 255)
    accent_rgba = (accent[0], accent[1], accent[2], 255)

    for y in range(HEIGHT):
        plank = min(3, y // plank_h)
        local_y = y - plank * plank_h
        seam = local_y < 3 or local_y >= plank_h - 3
        bevel = local_y == 3
        for x in range(WIDTH):
            # Horizontal wavy wood grain with soft plank-to-plank color shifts.
            warp = fbm(x / WIDTH, y / HEIGHT, 4, 3, 91 + plank * 7)
            grain = 0.5 + 0.5 * math.sin((y * 0.19 + warp * 5.5 + plank * 1.3) * math.pi)
            broad = fbm(x / WIDTH * 0.4, y / HEIGHT, 3, 2, 157 + plank)
            val = 0.86 + 0.16 * (grain - 0.5) + 0.16 * (broad - 0.5)
            tint = 0.94 + 0.04 * (plank % 2)
            r = 166 * val * tint
            g = 108 * val * tint
            b = 62 * val * tint

            if seam:
                r, g, b = 58, 34, 20
            elif bevel:
                r, g, b = 206 * val, 148 * val, 92 * val

            # Nail heads at both ends of each plank.
            for nx in (34, WIDTH - 35):
                d = math.hypot(x - nx, y - (plank * plank_h + plank_h // 2))
                if d < 5.0:
                    r, g, b = (62, 44, 32) if d < 3.6 else (196, 168, 134)
                elif d < 7.0:
                    r, g, b = 96, 62, 38

            # Outer wooden frame and a thin zone-colored inlay strip at the top.
            if x < frame or x >= WIDTH - frame or y < frame or y >= HEIGHT - frame:
                frame_grain = 0.5 + 0.5 * math.sin((x * 0.08 + y * 0.22 + warp * 4.0) * math.pi)
                r, g, b = 96 + 22 * frame_grain, 60 + 16 * frame_grain, 34 + 10 * frame_grain
                if x == frame or x == WIDTH - frame - 1 or y == frame or y == HEIGHT - frame - 1:
                    r, g, b = 44, 26, 15
            elif y < frame + 7:
                r, g, b = accent_rgba[0], accent_rgba[1], accent_rgba[2]

            set_pixel(buf, x, y, (int(clamp(r / 255.0) * 255),
                                  int(clamp(g / 255.0) * 255),
                                  int(clamp(b / 255.0) * 255), 255))

    for i, line in enumerate(lines):
        advance = 6 * SCALE
        text_width = len(line) * advance - SCALE
        start_x = (WIDTH - text_width) // 2
        start_y = i * plank_h + (plank_h - 7 * SCALE) // 2 + 2
        bold = i == 0
        draw_text(buf, line, start_x + 3, start_y + 3, shadow, bold)
        draw_text(buf, line, start_x, start_y, cream, bold)

    raw = bytearray()
    for y in range(HEIGHT):
        raw.append(0)  # PNG filter: None
        raw += buf[y * WIDTH * 4:(y + 1) * WIDTH * 4]
    return bytes(raw)


def chunk(tag: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def stored_deflate(raw: bytes) -> bytes:
    out = bytearray([0x78, 0x01])
    for start in range(0, len(raw), 65535):
        block = raw[start:start + 65535]
        final = 1 if start + 65535 >= len(raw) else 0
        out += struct.pack("<BHH", final, len(block), 0xFFFF ^ len(block))
        out += block
    out += struct.pack(">I", zlib.adler32(raw) & 0xFFFFFFFF)
    return bytes(out)


def write_png(path: str, raw: bytes) -> None:
    ihdr = struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 6, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
    png += chunk(b"IDAT", stored_deflate(raw)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)


def main() -> None:
    for name, (lines, accent) in SIGNS.items():
        write_png(os.path.join(OUT_DIR, f"{name}.png"), make_sign(lines, accent))
        print(f"wrote {name}.png ({len(lines)} lines)")


if __name__ == "__main__":
    main()
