#!/usr/bin/env python3
"""
Converts src/icons/green-terminal-7.png into a multi-resolution Windows .ico file
(16, 24, 32, 48, 64, 128, 256 px PNG-encoded frames).
Works with Pillow if installed, or embeds the original PNG directly into a valid ICO container.
"""
import io
import os
import struct
import sys


def build_ico(src_png: str, dst_ico: str) -> None:
    os.makedirs(os.path.dirname(os.path.abspath(dst_ico)), exist_ok=True)
    frames: list[tuple[int, int, bytes]] = []

    try:
        from PIL import Image  # type: ignore

        img = Image.open(src_png).convert("RGBA")
        for size in (16, 24, 32, 48, 64, 128, 256):
            resized = img.resize((size, size), Image.Resampling.LANCZOS)
            buf = io.BytesIO()
            resized.save(buf, format="PNG")
            frames.append((size, size, buf.getvalue()))
    except ImportError:
        with open(src_png, "rb") as f:
            raw = f.read()
        # Extract PNG dimensions from IHDR chunk
        w, h = struct.unpack(">II", raw[16:24])
        frames.append((min(w, 256), min(h, 256), raw))

    # Build ICO header + directory + PNG payloads
    count = len(frames)
    header = struct.pack("<HHH", 0, 1, count)
    offset = 6 + 16 * count
    entries = bytearray()
    payload = bytearray()

    for w, h, data in frames:
        bw = 0 if w >= 256 else w
        bh = 0 if h >= 256 else h
        entries += struct.pack(
            "<BBBBHHII",
            bw,          # width (0 = 256)
            bh,          # height (0 = 256)
            0,           # color palette
            0,           # reserved
            1,           # color planes
            32,          # bits per pixel
            len(data),   # image data size
            offset,      # offset from start of file
        )
        offset += len(data)
        payload += data

    with open(dst_ico, "wb") as f:
        f.write(header)
        f.write(entries)
        f.write(payload)

    print(f"Generated {dst_ico} ({count} icon frames, {os.path.getsize(dst_ico)} bytes)")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(f"Usage: {sys.argv[0]} <source.png> <output.ico>", file=sys.stderr)
        sys.exit(1)
    build_ico(sys.argv[1], sys.argv[2])
