"""Generate the top-down Bikini Bottom sector map (assets/textures/map.png).

Pure Python standard library; writes an 8-bit RGBA PNG with stored (uncompressed)
DEFLATE blocks so the in-engine PNG loader works with or without zlib.
Re-run with:  py -3 tools/generate_map.py
"""

from __future__ import annotations

import math
import os
import struct
import zlib

SIZE = 512
WORLD_HALF = 130.0
OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                   "assets", "textures", "map.png")

# Must stay in sync with include/bb/Config.h and src/Terrain.cpp.
ZONES = [
    (1, "RESIDENTIAL", "NEIGHBORHOOD", -55.0, -45.0, 30.0, (1.00, 0.78, 0.25)),
    (2, "KRUSTY KRAB", "& PLAZA",        38.0, -38.0, 28.0, (0.95, 0.30, 0.24)),
    (3, "REEF PARK",   "& REEFS",       -48.0,  52.0, 36.0, (1.00, 0.42, 0.62)),
    (4, "MARINE",      "HARBOR",         55.0,  48.0, 32.0, (0.30, 0.72, 0.95)),
    (5, "ROCKET",      "LAUNCH PAD",      0.0,  96.0, 24.0, (0.90, 0.88, 0.40)),
]


def clamp(x: float, lo: float = 0.0, hi: float = 1.0) -> float:
    return max(lo, min(hi, x))


def smoothstep(e0: float, e1: float, x: float) -> float:
    t = clamp((x - e0) / (e1 - e0))
    return t * t * (3.0 - 2.0 * t)


def lerp(a: float, b: float, t: float) -> float:
    return a + (b - a) * t


def lerp3(a, b, t):
    return tuple(lerp(a[i], b[i], t) for i in range(3))


def hash2(x: int, y: int, seed: int = 0) -> float:
    n = (x * 374761393 + y * 668265263 + seed * 1442695041) & 0xFFFFFFFF
    n = ((n ^ (n >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((n ^ (n >> 16)) & 0xFFFFFF) / float(0xFFFFFF)


def value_noise(x: float, y: float, period: int, seed: int = 0) -> float:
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


def fbm(x: float, y: float, base_period: int, octaves: int, seed: int = 0) -> float:
    total, amp, norm, period = 0.0, 1.0, 0.0, base_period
    for i in range(octaves):
        total += amp * value_noise(x * period, y * period, period, seed + i * 17)
        norm += amp
        amp *= 0.5
        period *= 2
    return total / norm


def trench_mask(x: float, z: float) -> float:
    trench_center = 88.0 + 13.0 * math.sin(z * 0.035)
    eastern = 1.0 - smoothstep(7.0, 19.0, abs(x - trench_center))
    d = math.hypot((x + 98.0) * 0.75, (z - 88.0))
    western = 1.0 - smoothstep(9.0, 23.0, d)
    return max(eastern, western)


def terrain_height(x: float, z: float) -> float:
    nx = x / (2.0 * WORLD_HALF) + 0.5
    nz = z / (2.0 * WORLD_HALF) + 0.5
    height = (fbm(nx, nz, 5, 4, 7) - 0.5) * 7.0
    height += (fbm(nx, nz, 9, 3, 41) - 0.5) * 2.4
    trench = trench_mask(x, z)
    trench_floor = -18.0 + 2.6 * fbm(nx, nz, 12, 3, 99)
    height = lerp(height, trench_floor, trench)
    for _, _, _, zx, zz, radius, _ in ZONES:
        dist = math.hypot(x - zx, z - zz)
        flat = 1.0 - smoothstep(radius * 0.62, radius * 1.25, dist)
        height = lerp(height, 0.0, flat)
    central = math.hypot(x, z)
    height = lerp(height, 0.0, 1.0 - smoothstep(12.0, 24.0, central))
    return height


FONT = {
    "A": ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    "B": ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    "C": ["01111", "10000", "10000", "10000", "10000", "10000", "01111"],
    "D": ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    "E": ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    "F": ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    "G": ["01111", "10000", "10000", "10111", "10001", "10001", "01111"],
    "H": ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    "I": ["11111", "00100", "00100", "00100", "00100", "00100", "11111"],
    "J": ["00111", "00010", "00010", "00010", "10010", "10010", "01100"],
    "K": ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    "L": ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    "M": ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    "N": ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    "O": ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    "P": ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    "Q": ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
    "R": ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    "S": ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    "T": ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    "U": ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    "V": ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
    "W": ["10001", "10001", "10001", "10101", "10101", "11011", "10001"],
    "X": ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
    "Y": ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    "Z": ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    "0": ["01110", "10011", "10101", "10101", "11001", "10001", "01110"],
    "1": ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    "2": ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
    "3": ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    "4": ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    "5": ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    "6": ["00110", "01000", "10000", "11110", "10001", "10001", "01110"],
    "7": ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    "8": ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    "9": ["01110", "10001", "10001", "01111", "00001", "00010", "01100"],
    "&": ["01100", "10010", "10100", "01000", "10101", "10010", "01101"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    " ": ["00000"] * 7,
}


class Canvas:
    def __init__(self, size: int):
        self.size = size
        self.pixels = bytearray(size * size * 4)

    def blend(self, x: int, y: int, color, alpha: float = 1.0) -> None:
        if not (0 <= x < self.size and 0 <= y < self.size):
            return
        idx = (y * self.size + x) * 4
        a = clamp(alpha)
        for c in range(3):
            self.pixels[idx + c] = int(clamp(self.pixels[idx + c] / 255.0 * (1 - a) + color[c] * a) * 255)
        self.pixels[idx + 3] = 255

    def world_to_px(self, x: float, z: float):
        return ((x + WORLD_HALF) / (2 * WORLD_HALF) * self.size,
                (z + WORLD_HALF) / (2 * WORLD_HALF) * self.size)

    def disc(self, cx: float, cy: float, r: float, color, alpha: float = 1.0, outline: float = 0.0) -> None:
        x0 = max(0, int(cx - r - 2))
        x1 = min(self.size - 1, int(cx + r + 2))
        y0 = max(0, int(cy - r - 2))
        y1 = min(self.size - 1, int(cy + r + 2))
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
                if d <= r:
                    if outline > 0 and d > r - outline:
                        self.blend(x, y, color, alpha)
                    elif outline == 0:
                        self.blend(x, y, color, alpha)

    def ring(self, cx: float, cy: float, r: float, thickness: float, color, alpha: float = 1.0) -> None:
        x0 = max(0, int(cx - r - thickness - 1))
        x1 = min(self.size - 1, int(cx + r + thickness + 1))
        y0 = max(0, int(cy - r - thickness - 1))
        y1 = min(self.size - 1, int(cy + r + thickness + 1))
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                d = abs(math.hypot(x + 0.5 - cx, y + 0.5 - cy) - r)
                if d <= thickness * 0.5:
                    self.blend(x, y, color, alpha)

    def line(self, x0: float, y0: float, x1: float, y1: float, color, alpha: float = 1.0, width: int = 1) -> None:
        steps = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        for i in range(steps + 1):
            t = i / steps
            px = int(round(lerp(x0, x1, t)))
            py = int(round(lerp(y0, y1, t)))
            for oy in range(width):
                for ox in range(width):
                    self.blend(px + ox, py + oy, color, alpha)

    def text(self, text: str, cx: float, cy: float, scale: int, color, alpha: float = 1.0) -> None:
        char_w = 6 * scale
        total_w = len(text) * char_w - scale
        start_x = int(round(cx - total_w / 2.0))
        start_y = int(round(cy - 3.5 * scale))
        for ci, ch in enumerate(text.upper()):
            glyph = FONT.get(ch, FONT[" "])
            for gy, row in enumerate(glyph):
                for gx, bit in enumerate(row):
                    if bit == "1":
                        for sy in range(scale):
                            for sx in range(scale):
                                self.blend(start_x + ci * char_w + gx * scale + sx,
                                           start_y + gy * scale + sy, color, alpha)


def chunk(tag: bytes, data: bytes) -> bytes:
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)


def write_png(path: str, canvas: Canvas) -> None:
    raw = bytearray()
    stride = canvas.size * 4
    for y in range(canvas.size):
        raw.append(0)
        raw += canvas.pixels[y * stride:(y + 1) * stride]

    # Stored (uncompressed) DEFLATE blocks: no zlib dependency in the loader.
    out = bytearray([0x78, 0x01])
    for start in range(0, len(raw), 65535):
        block = raw[start:start + 65535]
        final = 1 if start + 65535 >= len(raw) else 0
        out += struct.pack("<BHH", final, len(block), 0xFFFF ^ len(block))
        out += block
    out += struct.pack(">I", zlib.adler32(raw) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", canvas.size, canvas.size, 8, 6, 0, 0, 0)
    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", ihdr)
           + chunk(b"IDAT", bytes(out))
           + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)


def main() -> None:
    canvas = Canvas(SIZE)
    sand = (0.72, 0.68, 0.50)
    rock = (0.36, 0.46, 0.52)
    deep = (0.07, 0.13, 0.30)
    scale = SIZE / (2.0 * WORLD_HALF)

    # Seabed elevation shading.
    for py in range(SIZE):
        z = py / scale - WORLD_HALF
        for px in range(SIZE):
            x = px / scale - WORLD_HALF
            h = terrain_height(x, z)
            t = clamp((h + 3.0) / 7.0)
            rocky = smoothstep(0.75, 0.35, t)
            color = lerp3(sand, rock, rocky)
            color = lerp3(color, deep, trench_mask(x, z) * 0.85)
            # Depth vignette toward the edges of the map.
            edge = max(abs(x), abs(z)) / WORLD_HALF
            color = lerp3(color, (0.04, 0.16, 0.28), smoothstep(0.75, 1.0, edge) * 0.55)
            canvas.blend(px, py, color)

    # Navigation grid (every 20 world units).
    for v in range(-120, 121, 20):
        p = (v + WORLD_HALF) * scale
        grid = (0.45, 0.78, 0.90)
        canvas.line(p, 0, p, SIZE - 1, grid, 0.11)
        canvas.line(0, p, SIZE - 1, p, grid, 0.11)

    # Sector circles, labels and number badges.
    for number, line1, line2, zx, zz, radius, accent in ZONES:
        cx, cy = canvas.world_to_px(zx, zz)
        r = radius * scale
        canvas.disc(cx, cy, r, accent, 0.20)
        canvas.ring(cx, cy, r, 3.0, accent, 0.95)
        canvas.ring(cx, cy, r * 0.62, 1.0, accent, 0.35)
        badge_x = cx - r * 0.62
        badge_y = cy - r * 0.62
        canvas.disc(badge_x, badge_y, 10.0, (0.03, 0.10, 0.18), 0.95)
        canvas.ring(badge_x, badge_y, 10.0, 2.0, accent, 1.0)
        canvas.text(str(number), badge_x, badge_y, 2, (1.0, 1.0, 1.0))
        label_color = (1.0, 1.0, 1.0)
        canvas.text(line1, cx, cy + 2, 2, label_color, 0.95)
        canvas.text(line2, cx, cy + 18, 2, label_color, 0.85)

    # Central plaza hub and connecting routes.
    hub_x, hub_y = canvas.world_to_px(0.0, 0.0)
    canvas.ring(hub_x, hub_y, 11.5 * scale, 2.5, (0.55, 0.95, 1.0), 0.85)
    canvas.disc(hub_x, hub_y, 4.0, (0.85, 0.98, 1.0), 0.90)
    for _, _, _, zx, zz, _, accent in ZONES:
        tx, ty = canvas.world_to_px(zx, zz)
        canvas.line(hub_x, hub_y, tx, ty, accent, 0.28, 2)

    # Compass markers and outer frame.
    canvas.text("N", SIZE / 2, 14, 2, (0.80, 0.97, 1.0))
    canvas.text("S", SIZE / 2, SIZE - 14, 2, (0.80, 0.97, 1.0))
    canvas.text("W", 14, SIZE / 2, 2, (0.80, 0.97, 1.0))
    canvas.text("E", SIZE - 14, SIZE / 2, 2, (0.80, 0.97, 1.0))
    for i in range(SIZE):
        frame = (0.75, 0.95, 1.0)
        for t in range(3):
            canvas.blend(i, t, frame, 0.75)
            canvas.blend(i, SIZE - 1 - t, frame, 0.75)
            canvas.blend(t, i, frame, 0.75)
            canvas.blend(SIZE - 1 - t, i, frame, 0.75)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    write_png(OUT, canvas)
    print(f"Wrote {OUT} ({SIZE}x{SIZE})")


if __name__ == "__main__":
    main()
