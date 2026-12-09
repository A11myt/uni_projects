#!/usr/bin/env python3
"""Convert a small PPM (P6) LED-matrix frame into an upscaled PNG where every
pixel is drawn as a round LED dot on a dark board. Python stdlib only.

Usage: ppm2png.py in.ppm out.png [scale]
       ppm2png.py --plain in.ppm out.png   (1:1, no LED dots; plotter previews)
"""
import struct
import sys
import zlib


def read_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    fields, pos = [], 0
    while len(fields) < 4:
        while data[pos:pos + 1].isspace():
            pos += 1
        if data[pos:pos + 1] == b"#":
            pos = data.index(b"\n", pos) + 1
            continue
        start = pos
        while not data[pos:pos + 1].isspace():
            pos += 1
        fields.append(data[start:pos])
    if fields[0] != b"P6":
        raise ValueError("not a binary PPM (P6)")
    w, h, maxval = int(fields[1]), int(fields[2]), int(fields[3])
    pixels = data[pos + 1:pos + 1 + w * h * 3]
    if len(pixels) != w * h * 3 or maxval > 255:
        raise ValueError("truncated or 16-bit PPM")
    return w, h, maxval, pixels


def led_png(w, h, maxval, pixels, scale):
    board = (18, 18, 20)
    off = (34, 34, 38)  # unlit LED
    radius2 = (scale * 0.42) ** 2
    centre = (scale - 1) / 2
    rows = []
    for y in range(h * scale):
        py, dy = divmod(y, scale)
        row = bytearray(b"\x00")  # PNG filter type 0
        for x in range(w * scale):
            px, dx = divmod(x, scale)
            if (dx - centre) ** 2 + (dy - centre) ** 2 > radius2:
                row += bytes(board)
                continue
            i = (py * w + px) * 3
            rgb = [pixels[i + k] * 255 // maxval for k in range(3)]
            row += bytes(off if rgb == [0, 0, 0] else rgb)
        rows.append(bytes(row))
    return encode_png(w * scale, h * scale, b"".join(rows))


def plain_png(w, h, maxval, pixels):
    if maxval != 255:
        pixels = bytes(v * 255 // maxval for v in pixels)
    rows = [b"\x00" + pixels[y * w * 3:(y + 1) * w * 3] for y in range(h)]
    return encode_png(w, h, b"".join(rows))


def encode_png(w, h, raw):
    def chunk(kind, body):
        return (struct.pack(">I", len(body)) + kind + body
                + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF))

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr)
            + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main(argv):
    if len(argv) == 4 and argv[1] == "--plain":
        w, h, maxval, pixels = read_ppm(argv[2])
        with open(argv[3], "wb") as f:
            f.write(plain_png(w, h, maxval, pixels))
        return
    if len(argv) not in (3, 4):
        sys.exit(__doc__)
    scale = int(argv[3]) if len(argv) == 4 else 10
    w, h, maxval, pixels = read_ppm(argv[1])
    with open(argv[2], "wb") as f:
        f.write(led_png(w, h, maxval, pixels, scale))


if __name__ == "__main__":
    main(sys.argv)
