#!/usr/bin/env python3
"""Replace the Geometa studio splash texture with the PhysicsWorks disclaimer.

rom/graphics/studio_title.txtr is the first screen shown at startup
(TXTR v3, format 3 compressed, 512x512). This script replaces it with a
format-2 (uncompressed RGBA, single mip — the same variant the engine
already loads for ui/logo_d.txtr) texture of the same dimensions showing
the disclaimer text centred on transparency. Header: original 25 bytes
with format:=2 and mip count:=1 (u16 @17); engine clear colour shows
through the transparency.

Usage:
    python3 patches/rebrand_studio.py [studio_title.txtr] --preview out.png
    python3 patches/rebrand_studio.py [studio_title.txtr] --apply
    python3 patches/rebrand_studio.py [studio_title.txtr] --restore
"""
import argparse
import hashlib
import os
import struct
import sys
import textwrap
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

DEFAULT_PATH = "/home/cloud/.local/share/Steam/steamapps/common/Stormworks/rom/graphics/studio_title.txtr"
HEADER_LEN = 25
DISCLAIMER = ("PhysicsWorks is a heavy reworking of Stormworks, With the end goal of "
              "making Stormworks a more playable and enjoyable game; "
              "By the people for the people")
FONT_CANDIDATES = [
    "/usr/share/fonts/TTF/DejaVuSansCondensed-Bold.ttf",
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
]


def parse_header(data: bytes):
    if len(data) < HEADER_LEN or data[0:4] != b"TXTR":
        raise ValueError("not a TXTR file")
    version, fmt = struct.unpack_from("<II", data, 4)
    width, height = struct.unpack_from("<HH", data, 13)
    if version != 3:
        raise ValueError(f"expected TXTR version 3, got {version}")
    return fmt, width, height


def find_font():
    for path in FONT_CANDIDATES:
        if Path(path).is_file():
            return path
    raise FileNotFoundError(f"no candidate font found in {FONT_CANDIDATES}")


def render_disclaimer(width: int, height: int) -> Image.Image:
    """Transparent canvas, disclaimer wrapped and centred in white."""
    img = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(img)
    # Fit: start from a size that wraps to ~44 chars/line at 80% width.
    font_size = max(12, width // 26)
    font = ImageFont.truetype(find_font(), font_size)
    target_w = int(width * 0.82)
    # Measure-wrap by pixel width for reliable fitting.
    words, lines, cur = DISCLAIMER.split(), [], ""
    for word in words:
        trial = f"{cur} {word}".strip()
        if draw.textlength(trial, font=font) <= target_w or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    line_h = int(font_size * 1.35)
    total_h = line_h * len(lines)
    y = (height - total_h) // 2
    for line in lines:
        w = draw.textlength(line, font=font)
        draw.text(((width - w) / 2, y), line, font=font, fill=(255, 255, 255, 255))
        y += line_h
    return img


def pack(data: bytes, visual: Image.Image) -> bytes:
    fmt, width, height = parse_header(data)
    header = bytearray(data[:HEADER_LEN])
    struct.pack_into("<I", header, 8, 2)   # format 2 = uncompressed RGBA
    struct.pack_into("<H", header, 17, 1)  # single mip level (as in logo_d.txtr)
    struct.pack_into("<I", header, 19, width * height * 4)  # data-size field (loader validates it; fmt3 originals differ)
    header[23:25] = b"\x00\x00"
    stored = visual.transpose(Image.FLIP_TOP_BOTTOM)
    return bytes(header) + stored.tobytes()


def sha256_hex(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Replace studio_title.txtr (Geometa splash) with disclaimer texture")
    ap.add_argument("path", nargs="?", default=DEFAULT_PATH, help="path to studio_title.txtr")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--apply", action="store_true", help="rewrite the texture (backs up first)")
    mode.add_argument("--restore", action="store_true", help="restore from <path>.pre-physicsworks.bak")
    mode.add_argument("--preview", metavar="PNG", help="write a PNG preview of the replacement, no modification")
    args = ap.parse_args(argv)

    path = Path(args.path)
    if not path.is_file():
        print(f"error: no such file: {path}", file=sys.stderr)
        return 2
    backup = path.with_name(path.name + ".pre-physicsworks.bak")

    if args.restore:
        if not backup.is_file():
            print(f"error: no backup to restore: {backup}", file=sys.stderr)
            return 2
        original = backup.read_bytes()
        parse_header(original)
        tmp = path.with_name(path.name + ".tmp-rebrand")
        tmp.write_bytes(original)
        os.chmod(tmp, path.stat().st_mode & 0o7777)
        os.replace(tmp, path)
        print(f"restored {path} from {backup}")
        print(f"sha256: {sha256_hex(original)}")
        return 0

    data = path.read_bytes()
    fmt, width, height = parse_header(data)
    visual = render_disclaimer(width, height)
    result = pack(data, visual)
    print(f"texture: {path} ({width}x{height}, was fmt{fmt})")
    print(f"before sha256: {sha256_hex(data)}")

    if args.preview:
        visual.save(args.preview)
        print(f"preview written: {args.preview}")
        return 0

    if backup.exists():
        if backup.read_bytes() == data:
            print(f"note: current file equals backup (not yet applied or restored); keeping {backup}")
        else:
            print(f"error: backup exists and differs from current file; refusing to overwrite it.\n"
                  f"If the game was updated, delete/rename {backup} yourself, then re-run.", file=sys.stderr)
            return 3
    else:
        backup.write_bytes(data)
        print(f"backup written: {backup}")
    tmp = path.with_name(path.name + ".tmp-rebrand")
    tmp.write_bytes(result)
    os.chmod(tmp, path.stat().st_mode & 0o7777)
    os.replace(tmp, path)
    print(f"disclaimer texture in place; after sha256: {sha256_hex(result)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
