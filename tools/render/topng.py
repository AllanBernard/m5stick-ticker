"""Converts the renderer's PPM files in the current directory to PNG at 3x, and writes cover.png:
quote, week, year and pinned in a 2x2 grid."""
import glob
import os
import struct
import zlib

SCALE = 3


def read_ppm(path):
    data = open(path, "rb").read()
    _, size, _, pixels = data.split(b"\n", 3)
    w, h = map(int, size.split())
    return w, h, pixels


def scale_rows(w, h, pixels):
    rows = []
    for y in range(h):
        row = pixels[y * w * 3:(y + 1) * w * 3]
        big = b"".join(row[x * 3:x * 3 + 3] * SCALE for x in range(w))
        rows += [big] * SCALE
    return rows


def write_png(path, w, h, rows):
    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", zlib.crc32(tag + body))

    raw = b"".join(b"\x00" + r for r in rows)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw)))
        f.write(chunk(b"IEND", b""))


scaled = {}
for ppm in glob.glob("*.ppm"):
    name = os.path.basename(ppm)[:-4]
    w, h, px = read_ppm(ppm)
    scaled[name] = (w * SCALE, h * SCALE, scale_rows(w, h, px))
    write_png(name + ".png", *scaled[name])

grid = ["quote", "week", "year", "pinned"]
if all(n in scaled for n in grid):
    w, h, _ = scaled["quote"]
    gap, bg = 12, b"\x20\x20\x20"

    def pair(left, right):
        return [a + bg * gap + b for a, b in zip(scaled[left][2], scaled[right][2])]

    rows = pair("quote", "week") + [bg * (2 * w + gap)] * gap + pair("year", "pinned")
    write_png("cover.png", 2 * w + gap, 2 * h + gap, rows)
