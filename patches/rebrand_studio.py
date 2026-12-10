#!/usr/bin/env python3
"""Replace the Geometa studio splash texture with the PhysicsWorks disclaimer.

rom/graphics/studio_title.txtr is the first screen shown at startup
(TXTR v3, format 3 compressed BC3/DXT5, 512x512). This script replaces
it with a format-3 BC3 texture (full mip chain, like stock) of the same
dimensions showing the disclaimer where the GEOMETA wordmark was: the
splash draws the cube from another texture and this texture's wordmark
element samples only its bottom strip (~75px of 512), flipped
vertically relative to file space, so the text lives there. (Format-2
variants and single-mip format-3 are rejected by the splash texture slot
in practice even though the TXTR loader parses them — loader/upload
traced in the binary: the splash sampler uses a mipmapped min filter,
so single-level textures are incomplete. Header layout follows the
loader's stream: magic+version (8B), format/flag/w/h block (9B), u16
level count, then per-level u32 size + data. BC3 encoding is done with
ImageMagick's DXT5 DDS writer.)

Usage:
    python3 patches/rebrand_studio.py [studio_title.txtr] --preview out.png
    python3 patches/rebrand_studio.py [studio_title.txtr] --apply
    python3 patches/rebrand_studio.py [studio_title.txtr] --restore
"""
import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import textwrap
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

DEFAULT_PATH = "/home/cloud/.local/share/Steam/steamapps/common/Stormworks/rom/graphics/studio_title.txtr"
HEADER_LEN = 25
# SHA-256 of earlier format-2 attempts written by this script. A live file
# matching one of these (with the pristine backup still present) may be
# overwritten in place; the backup is always kept.
KNOWN_PREVIOUS_OUTPUTS = {
    "cb6fb3e3af2db94d994d6a3c17959f2d92e23726a48a742e2d28548bca3516e4",  # fmt2, datasize-fixed
    "64f028f04a00cad1e6280c5f0695d123fbb66a32694fe7b6d7b9f346d394d36a",  # fmt2, logo-template header
    "a5ab42aba1ec06238822d0d20cea74beb9717778be229965cd5db0e0e88ae886",  # fmt2, first attempt
    "216b842a38f192c3c36d5a8eff0da7d02b26c0b1313d724788e4a99714c8bfa5",  # fmt3 BC3 single-mip (incomplete under mipmapped min filter)
    "2dace3e3a6c0a422ab5b22e82c07ba6489778317d57f595b381e947495bbbaa4",  # fmt3 BC3 full chain, no EOF trailer
    "125828519cb5b10b75ea3ad712346d9a2fffba87d1d11cf2c9bb06ae7f404610",  # fmt3 BC3 full chain + trailer, centred text (outside sampled strip)
    "5456633c1c216fafa10d6e42c813ee5d9d7cb3567ad1365ff13de4df66dc5588",  # two-copy test texture (centre + bottom strip)
    "66590a8772cde722915cd7afee2ec882f42203bd3d8beb830e9de7b4a51f87a2",  # strip text rotated 180 (renders mirrored)
    "dc7a8d62f3096df187dc382c172734cbf7a7a88ec511f1af66a93123ab642d2d",  # strip text flip-top-bottom (current)
}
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


def _wrap(draw, text, font, max_w):
    words, lines, cur = text.split(), [], ""
    for word in words:
        trial = f"{cur} {word}".strip()
        if draw.textlength(trial, font=font) <= max_w or not cur:
            cur = trial
        else:
            lines.append(cur)
            cur = word
    if cur:
        lines.append(cur)
    return lines


def render_disclaimer(width: int, height: int) -> Image.Image:
    """Transparent canvas with the disclaimer in the wordmark strip.

    The splash wordmark element samples only the bottom strip of this
    texture (where the stock "GEOMETA" wordmark sits, y~435-510 of 512),
    and displays it flipped vertically relative to file space. So the
    text is drawn into that strip and flipped top-bottom within the
    strip; on screen it reads correctly under the cube logo.
    """
    img = Image.new("RGBA", (width, height), (0, 0, 0, 0))
    band_h = max(16, height * 75 // 512)  # stock wordmark strip: y437-512 of 512
    strip = Image.new("RGBA", (width, band_h), (0, 0, 0, 0))
    draw = ImageDraw.Draw(strip)
    font = lines = None
    line_h = 0
    for size in range(max(12, width // 16), 7, -1):
        font = ImageFont.truetype(find_font(), size)
        lines = _wrap(draw, DISCLAIMER, font, int(width * 0.985))
        line_h = int(size * 1.12)
        if len(lines) <= 3 and line_h * len(lines) <= band_h - 2:
            break
    y = (band_h - line_h * len(lines)) // 2
    for line in lines:
        w = draw.textlength(line, font=font)
        draw.text(((width - w) / 2, y), line, font=font, fill=(255, 255, 255, 255))
        y += line_h
    strip = strip.transpose(Image.FLIP_TOP_BOTTOM)
    img.alpha_composite(strip, (0, height - band_h))
    return img


def composite_over_black(visual: Image.Image) -> Image.Image:
    canvas = Image.new("RGBA", visual.size, (0, 0, 0, 255))
    canvas.alpha_composite(visual.convert("RGBA"))
    return canvas


def encode_bc3_levels(opaque: Image.Image, width: int, height: int) -> list:
    """Encode an opaque RGBA image to all BC3 (DXT5) mip levels via ImageMagick.

    The full mip chain matters: the splash texture's sampler is set to a
    mipmapped min filter (GL_LINEAR_MIPMAP_LINEAR), so a single-level
    texture is incomplete and samples black.
    """
    magick = shutil.which("magick") or shutil.which("convert")
    if magick is None:
        raise RuntimeError("ImageMagick (`magick`) not found on PATH; needed for BC3 encoding")
    with tempfile.TemporaryDirectory() as td:
        png = os.path.join(td, "src.png")
        dds = os.path.join(td, "src.dds")
        opaque.save(png)
        subprocess.run([magick, png, "-compress", "DXT5", dds], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        data = Path(dds).read_bytes()
    if len(data) < 128 or data[84:88] != b"DXT5":
        raise RuntimeError(f"unexpected DDS output (fourcc {data[84:88]!r})")
    mipcount = struct.unpack_from("<I", data, 28)[0]
    levels, off = [], 128
    w, h = width, height
    for _ in range(mipcount):
        size = max(1, (w + 3) // 4) * max(1, (h + 3) // 4) * 16
        levels.append(data[off:off + size])
        off += size
        w, h = max(1, w // 2), max(1, h // 2)
    if off != len(data):
        raise RuntimeError(f"DDS level split mismatch: accounted {off} of {len(data)} bytes")
    return levels


def pack(data: bytes, visual: Image.Image) -> bytes:
    _fmt, width, height = parse_header(data)
    levels = encode_bc3_levels(composite_over_black(visual), width, height)
    # TXTR stream layout the loader reads: magic+version (8B), format/flag/
    # w/h block (9B), u16 level count, per-level u32 size + data.
    header = (b"TXTR" + struct.pack("<II", 3, 3) + b"\x00"
              + struct.pack("<HH", width, height)
              + struct.pack("<H", len(levels)))
    body = b"".join(struct.pack("<I", len(lvl)) + lvl for lvl in levels)
    # Stock TXTRs uniformly carry a 2-byte trailer after the last level
    # (57/58 fmt3 files parse to EOF-2); mirror it.
    return header + body + b"\x00\x00"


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
        composite_over_black(visual).save(args.preview)
        print(f"preview written: {args.preview}")
        return 0

    if backup.exists():
        if backup.read_bytes() == data:
            print(f"note: current file equals backup (not yet applied or restored); keeping {backup}")
        elif data == result or sha256_hex(data) in KNOWN_PREVIOUS_OUTPUTS:
            print(f"note: current file is a previous output of this script; keeping {backup}")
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
