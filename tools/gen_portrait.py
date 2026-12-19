"""Puts your own photo on the ID page, as 48 x 48 pixel art.

Run:  pip install pillow
      python tools/gen_portrait.py photo.jpg      use this photo
      python tools/gen_portrait.py --blob         go back to Blob
"""
import os, sys
from PIL import Image, ImageOps

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "src", "Portrait.h")
HEAD = """// The photo on the ID page. While this is 0 the card shows Blob instead.
// To use your own picture, run:  python tools/gen_portrait.py photo.jpg
#pragma once
#include <stdint.h>
"""
if len(sys.argv) != 2:
    raise SystemExit(__doc__)
if sys.argv[1] == "--blob":
    body = "#define PORTRAIT_SIZE 0\nstatic const uint16_t PORTRAIT[1] = {0};\n"
else:
    im = ImageOps.exif_transpose(Image.open(sys.argv[1])).convert("RGB")
    im = ImageOps.autocontrast(ImageOps.fit(im, (48, 48), Image.LANCZOS, centering=(0.5, 0.35)), cutoff=1)
    im = im.quantize(16, dither=Image.Dither.NONE).convert("RGB")  # few colours = pixel-art look
    raw = im.tobytes()
    px = [(raw[i] >> 3) << 11 | (raw[i + 1] >> 2) << 5 | raw[i + 2] >> 3 for i in range(0, len(raw), 3)]
    body = "#define PORTRAIT_SIZE 48\nstatic const uint16_t PORTRAIT[48 * 48] = {\n"
    body += "".join("  " + ",".join(f"0x{v:04X}" for v in px[i:i + 48]) + ",\n" for i in range(0, len(px), 48)) + "};\n"
open(OUT, "w", newline="\n").write(HEAD + body)
print("wrote", OUT)
