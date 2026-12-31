"""Procedural texture generator for BikiniBottom (T0.4).

Uses only the Python standard library. Writes 8-bit RGB/RGBA PNG files with
stored (uncompressed) DEFLATE blocks so the in-engine PNG loader works with or
without zlib. Re-run with:  python tools/generate_textures.py
"""

from __future__ import annotations

import math
import os
import struct
import zlib

SIZE = 256
OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "assets", "textures")


def clamp(x: float, lo: float = 0.0, hi: float = 1.0) -> float:
    return max(lo, min(hi, x))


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


def rgb(r: float, g: float, b: float) -> tuple[int, int, int, int]:
    return (int(clamp(r) * 255), int(clamp(g) * 255), int(clamp(b) * 255), 255)


def make_sand(x: float, y: float) -> tuple[int, int, int, int]:
    ripple = 0.5 + 0.5 * math.sin((y * 14.0 + math.sin(x * 2 * math.pi * 3) * 0.35) * 2 * math.pi)
    grain = fbm(x, y, 8, 4, 11)
    speck = 0.10 if hash2(int(x * SIZE), int(y * SIZE), 3) > 0.985 else 0.0
    v = 0.82 + 0.10 * ripple + 0.10 * (grain - 0.5) - speck
    return rgb(0.95 * v, 0.83 * v, 0.56 * v)


def make_rock(x: float, y: float) -> tuple[int, int, int, int]:
    n = fbm(x, y, 4, 5, 29)
    cracks = abs(math.sin((x * 5.0 + n * 1.5) * math.pi) * math.sin((y * 5.0 - n * 1.2) * math.pi))
    shade = 0.45 + 0.40 * n + 0.12 * cracks
    return rgb(0.55 * shade, 0.60 * shade, 0.66 * shade)


def make_trench(x: float, y: float) -> tuple[int, int, int, int]:
    n = fbm(x, y, 6, 4, 47)
    shade = 0.35 + 0.45 * n
    return rgb(0.32 * shade, 0.30 * shade, 0.52 * shade)


def make_pineapple(x: float, y: float) -> tuple[int, int, int, int]:
    # Diamond scale lattice with a bright center dot in each scale.
    u = (x * 8.0) % 1.0 - 0.5
    v = (y * 8.0) % 1.0 - 0.5
    diamond = abs(u) + abs(v)
    ridge = clamp((0.46 - diamond) * 8.0)
    center = clamp(1.0 - math.hypot(u, v) * 7.0)
    n = fbm(x, y, 8, 3, 71)
    val = 0.72 + 0.22 * ridge + 0.12 * center + 0.10 * (n - 0.5)
    return rgb(0.98 * val, 0.74 * val, 0.22 * val)


def make_wood(x: float, y: float) -> tuple[int, int, int, int]:
    plank = int(y * 6.0)
    seam = 1.0 if (y * 6.0) % 1.0 < 0.045 else 0.0
    grain = fbm(x * 0.5, y * 3.0, 8, 4, 91 + plank)
    val = (0.65 + 0.25 * grain) * (1.0 - 0.45 * seam)
    return rgb(0.72 * val, 0.45 * val, 0.24 * val)


def make_metal(x: float, y: float) -> tuple[int, int, int, int]:
    cell_x, cell_y = (x * 4.0) % 1.0, (y * 4.0) % 1.0
    rivet = 1.0 if math.hypot(cell_x - 0.12, cell_y - 0.12) < 0.045 else 0.0
    seam = 1.0 if (cell_x < 0.02 or cell_y < 0.02) else 0.0
    brush = fbm(x * 0.2, y * 4.0, 8, 2, 113)
    val = 0.62 + 0.12 * brush - 0.22 * seam + 0.20 * rivet
    return rgb(0.72 * val, 0.80 * val, 0.86 * val)


def make_tile(x: float, y: float) -> tuple[int, int, int, int]:
    checker = (int(x * 8.0) + int(y * 8.0)) % 2
    grout = 1.0 if ((x * 8.0) % 1.0 < 0.04 or (y * 8.0) % 1.0 < 0.04) else 0.0
    if checker == 0:
        base = (0.94, 0.92, 0.84)
    else:
        base = (0.24, 0.62, 0.68)
    shade = 1.0 - 0.35 * grout
    return rgb(base[0] * shade, base[1] * shade, base[2] * shade)


def make_road(x: float, y: float) -> tuple[int, int, int, int]:
    # Matte cool blue-gray / slate asphalt with very soft painterly shading.
    # All frequencies are integer-periodic so the tile is seamless, and the
    # amplitude stays low (no gravel, cracks or heavy grain).
    broad = fbm(x, y, 2, 3, 211)
    wash = 0.5 + 0.5 * math.sin(2.0 * math.pi * (x + y))
    soft = fbm(x, y, 4, 2, 223)
    shade = 0.975 + 0.055 * (broad - 0.5) + 0.020 * (wash - 0.5) + 0.018 * (soft - 0.5)
    return rgb(0.46 * shade, 0.53 * shade, 0.59 * shade)


def make_coral(x: float, y: float) -> tuple[int, int, int, int]:
    n = fbm(x, y, 8, 4, 137)
    spot = 0.20 if hash2(int(x * SIZE / 4), int(y * SIZE / 4), 5) > 0.88 else 0.0
    val = 0.78 + 0.25 * (n - 0.5) + spot
    return rgb(1.00 * val, 0.44 * val, 0.56 * val)


def make_glass(x: float, y: float) -> tuple[int, int, int, int]:
    streak = 0.5 + 0.5 * math.sin((x * 3.0 + y * 0.4) * 2 * math.pi)
    val = 0.86 + 0.12 * streak
    return rgb(0.72 * val, 0.95 * val, 1.00 * val)


def make_caustics(x: float, y: float) -> tuple[int, int, int, int]:
    # Tileable interference of a few sine waves produces a caustic web.
    a = math.sin((x * 4.0 + y * 2.0) * 2 * math.pi)
    b = math.sin((x * -3.0 + y * 4.0) * 2 * math.pi)
    c = math.sin((x * 5.0 - y * 5.0) * 2 * math.pi)
    web = clamp((abs(a + b + c) - 0.55) * 1.3)
    val = 0.10 + 0.90 * (web ** 2)
    return rgb(val, val, val)


def make_bubble(x: float, y: float) -> tuple[int, int, int, int]:
    dx, dy = x - 0.5, y - 0.5
    d = math.hypot(dx, dy) * 2.0
    if d > 1.0:
        return (180, 235, 255, 0)
    rim = clamp(1.0 - abs(d - 0.82) * 6.0)
    highlight = clamp(1.0 - math.hypot(dx + 0.16, dy - 0.17) * 8.0)
    alpha = clamp(0.18 + 0.65 * rim + 0.75 * highlight)
    return (int(190 + 65 * highlight), int(235 + 20 * highlight), 255, int(alpha * 255))


def make_seaweed(x: float, y: float) -> tuple[int, int, int, int]:
    veins = 0.5 + 0.5 * math.sin(x * 16.0 * math.pi)
    n = fbm(x, y, 6, 3, 163)
    val = 0.65 + 0.25 * veins + 0.15 * (n - 0.5)
    return rgb(0.16 * val, 0.70 * val, 0.35 * val)


GENERATORS = {
    "sand": make_sand,
    "rock": make_rock,
    "trench": make_trench,
    "pineapple": make_pineapple,
    "wood": make_wood,
    "metal": make_metal,
    "tile": make_tile,
    "road": make_road,
    "coral": make_coral,
    "glass": make_glass,
    "caustics": make_caustics,
    "bubble": make_bubble,
    "seaweed": make_seaweed,
}


def chunk(tag: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def stored_deflate(raw: bytes) -> bytes:
    out = bytearray([0x78, 0x01])  # zlib header, no compression
    for start in range(0, len(raw), 65535):
        block = raw[start:start + 65535]
        final = 1 if start + 65535 >= len(raw) else 0
        out += struct.pack("<BHH", final, len(block), 0xFFFF ^ len(block))
        out += block
    out += struct.pack(">I", zlib.adler32(raw) & 0xFFFFFFFF)
    return bytes(out)


def write_png(path: str, width: int, height: int, pixels: bytearray, channels: int) -> None:
    color_type = 6 if channels == 4 else 2
    raw = bytearray()
    stride = width * channels
    for y in range(height):
        raw.append(0)  # PNG filter: None
        raw += pixels[y * stride:(y + 1) * stride]
    ihdr = struct.pack(">IIBBBBB", width, height, 8, color_type, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", ihdr)
           + chunk(b"IDAT", stored_deflate(bytes(raw)))
           + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)


def main() -> None:
    os.makedirs(OUT_DIR, exist_ok=True)
    for name, fn in GENERATORS.items():
        channels = 4 if name == "bubble" else 3
        pixels = bytearray()
        for y in range(SIZE):
            for x in range(SIZE):
                pixels.extend(fn((x + 0.5) / SIZE, (y + 0.5) / SIZE))
        path = os.path.join(OUT_DIR, name + ".png")
        write_png(path, SIZE, SIZE, pixels, channels)
        print("wrote", path)


if __name__ == "__main__":
    main()
