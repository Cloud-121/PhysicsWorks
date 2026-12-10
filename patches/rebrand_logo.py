#!/usr/bin/env python3
"""Rebrand the Stormworks title logo texture to "PHYSICSWORKS".

The title/loading logo is a texture, not text: rom/graphics/ui/logo_d.txtr
(TXTR v3, format 2 = uncompressed RGBA, 25-byte header, 2048x2048).
This script rewrites only the wordmark band of that texture (white
letters with the original green drop-shadow), preserving the header,
dimensions, and the icon above the text byte-for-byte outside the band.

Usage:
    python3 patches/rebrand_logo.py [logo_d.txtr] --preview out.png
    python3 patches/rebrand_logo.py [logo_d.txtr] --apply    (backs up to <file>.pre-physicsworks.bak)
    python3 patches/rebrand_logo.py [logo_d.txtr] --restore  (copy backup back)
"""
import argparse
import hashlib
import os
import struct
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

DEFAULT_PATH = "/home/cloud/.local/share/Steam/steamapps/common/Stormworks/rom/graphics/ui/logo_d.txtr"
HEADER_LEN = 25
TEXT = "PHYSICSWORKS"
SHADOW_RGB = (80, 255, 40)
SHADOW_OFFSET = (10, 12)
FONT_CANDIDATES = [
    "/usr/share/fonts/TTF/DejaVuSansCondensed-Bold.ttf",
    "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
    "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
]


def parse_txtr(data: bytes):
    """Return (width, height) for a format-2 TXTR, validating the container."""
    if len(data) < HEADER_LEN or data[0:4] != b"TXTR":
        raise ValueError("not a TXTR file")
    version, fmt = struct.unpack_from("<II", data, 4)
    if version != 3 or fmt != 2:
        raise ValueError(f"expected TXTR v3 format 2 (uncompressed), got v{version} fmt{fmt}")
    width, height = struct.unpack_from("<HH", data, 13)
    if len(data) != HEADER_LEN + width * height * 4:
        raise ValueError(f"size mismatch: file {len(data)} bytes, expected {HEADER_LEN + width * height * 4} for {width}x{height} RGBA")
    return width, height


def text_band(alpha_rows):
    """Last contiguous alpha band (the wordmark) from per-row alpha maxima."""
    rows = [y for y, v in enumerate(alpha_rows) if v > 0]
    if not rows:
        raise ValueError("texture has no opaque pixels")
    bands = []
    start = prev = rows[0]
    for y in rows[1:]:
        if y > prev + 1:
            bands.append((start, prev))
            start = y
        prev = y
    bands.append((start, prev))
    if len(bands) < 2:
        raise ValueError(f"expected at least icon+text bands, found {bands}")
    return bands[-1], bands


def find_font():
    for path in FONT_CANDIDATES:
        if Path(path).is_file():
            return path
    raise FileNotFoundError(f"no candidate font found in {FONT_CANDIDATES}")


def render_wordmark(width, height, text, font_path):
    """Render TEXT-sized mask fitted into (width, height), return L mask."""
    font = ImageFont.truetype(font_path, 300)
    mask = Image.new("L", (2600, 420), 0)
    ImageDraw.Draw(mask).text((20, 20), text, font=font, fill=255)
    crop = mask.crop(mask.getbbox())
    scale = min(width / crop.width, height / crop.height)
    return crop.resize((max(1, int(crop.width * scale)), max(1, int(crop.height * scale))), Image.LANCZOS)


def rebrand_image(visual: Image.Image) -> Image.Image:
    """visual: RGBA image in display orientation (stored rows flipped).
    Clears the lowest alpha band (wordmark) and draws TEXT in its place."""
    import numpy as np

    arr = np.array(visual)
    alpha = arr[:, :, 3]
    (y0, y1), _bands = text_band(alpha.max(axis=1))
    xs = np.where(alpha[y0:y1 + 1].max(axis=0) > 0)[0]
    text_w, text_h = int(xs[-1] - xs[0] + 1), int(y1 - y0 + 1)
    centre_x, centre_y = (int(xs[0]) + int(xs[-1])) // 2, (y0 + y1) // 2

    arr[max(0, y0 - 5):y1 + 6, :] = 0  # clear old wordmark band (gap above icon is >> 5px)
    cleared = Image.fromarray(arr)

    fitted = render_wordmark(text_w, text_h, TEXT, find_font())
    x = centre_x - fitted.width // 2
    y = centre_y - fitted.height // 2
    shadow = Image.new("RGBA", fitted.size, SHADOW_RGB + (255,))
    shadow.putalpha(fitted)
    cleared.alpha_composite(shadow, (x + SHADOW_OFFSET[0], y + SHADOW_OFFSET[1]))
    white = Image.new("RGBA", fitted.size, (255, 255, 255, 255))
    white.putalpha(fitted)
    cleared.alpha_composite(white, (x, y))
    return cleared


def load_visual(path: Path):
    data = path.read_bytes()
    width, height = parse_txtr(data)
    img = Image.frombytes("RGBA", (width, height), data[HEADER_LEN:])
    return data, width, height, img.transpose(Image.FLIP_TOP_BOTTOM)


def pack(data: bytes, visual: Image.Image) -> bytes:
    stored = visual.transpose(Image.FLIP_TOP_BOTTOM)
    return data[:HEADER_LEN] + stored.tobytes()


def sha256_hex(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description="Rebrand logo_d.txtr title logo to PHYSICSWORKS")
    ap.add_argument("path", nargs="?", default=DEFAULT_PATH, help="path to logo_d.txtr")
    mode = ap.add_mutually_exclusive_group(required=True)
    mode.add_argument("--apply", action="store_true", help="rewrite the texture (backs up first)")
    mode.add_argument("--restore", action="store_true", help="restore from <path>.pre-physicsworks.bak")
    mode.add_argument("--preview", metavar="PNG", help="write a visual-orientation PNG preview, no modification")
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
        parse_txtr(original)
        tmp = path.with_name(path.name + ".tmp-rebrand")
        tmp.write_bytes(original)
        os.chmod(tmp, path.stat().st_mode & 0o7777)
        os.replace(tmp, path)
        print(f"restored {path} from {backup}")
        print(f"sha256: {sha256_hex(original)}")
        return 0

    data, width, height, visual = load_visual(path)
    print(f"texture: {path} ({width}x{height})")
    print(f"before sha256: {sha256_hex(data)}")
    rebranded_visual = rebrand_image(visual)
    result = pack(data, rebranded_visual)
    assert len(result) == len(data) and result[:HEADER_LEN] == data[:HEADER_LEN]

    if args.preview:
        rebranded_visual.save(args.preview)
        print(f"preview written: {args.preview}")
        return 0

    # --apply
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
    print(f"rebranded in place; after sha256: {sha256_hex(result)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
