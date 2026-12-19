"""Makes the screen pictures and the animation in docs/images, using the
card's real code (build the simulator first).

Run:  pip install pillow
      python tools/gen_images.py        (also needs Node.js)
"""
import glob, os, subprocess, tempfile
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "docs", "images")
PAPER = (38, 40, 46)
TEX = os.path.join(ROOT, "hardware", "textures")      # shown on the screens in the renders
for d in (OUT, TEX):
    os.makedirs(d, exist_ok=True)


def big(path, k=2):
    im = Image.frombytes("RGBA", (120, 140), open(path + ".big", "rb").read()).convert("RGB")
    return im.resize((120 * k, 140 * k), Image.NEAREST)


def small(path, k=2):
    raw = open(path + ".small", "rb").read()
    px = [((255, 214, 70) if i < 128 * 16 else (120, 214, 255)) if v else (7, 7, 11) for i, v in enumerate(raw)]
    im = Image.new("RGB", (128, 64))
    im.putdata(px)
    return im.resize((128 * k, 64 * k), Image.NEAREST)


def rounded(size, r):
    m = Image.new("L", (size[0] * 4, size[1] * 4), 0)
    ImageDraw.Draw(m).rounded_rectangle((0, 0, size[0] * 4 - 1, size[1] * 4 - 1), r * 4, fill=255)
    return m.resize(size, Image.LANCZOS)


def pair(path):
    """Both screens next to each other, like on the card."""
    a, b = big(path), small(path)
    im = Image.new("RGB", (240 + 256 + 60, 320), PAPER)
    ImageDraw.Draw(im).rounded_rectangle((14, 14, 14 + 251, 14 + 291), 40, fill=(20, 18, 31))
    im.paste(a, (20, 20), rounded(a.size, 36))
    ImageDraw.Draw(im).rectangle((278, 14, 278 + 267, 14 + 139), fill=(7, 7, 11))
    im.paste(b, (284, 20))
    return im


with tempfile.TemporaryDirectory() as tmp:
    print(subprocess.check_output(["node", os.path.join(ROOT, "tools", "gen_screens.mjs"), ROOT, tmp], text=True).strip())
    at = lambda n: os.path.join(tmp, n)
    for p in sorted(glob.glob(at("screen-*.big"))):
        n = os.path.basename(p)[:-4]
        pair(at(n)).save(os.path.join(OUT, n + ".png"), optimize=True)
    for n in ("photo", "whee"):
        big(at("screen-" + n), 4).save(os.path.join(TEX, f"big-{n}.png"), optimize=True)
        small(at("screen-" + n), 4).save(os.path.join(TEX, f"small-{n}.png"), optimize=True)
    sheet = Image.new("RGB", (5 * 260 + 20, 320), PAPER)
    for i in range(5):
        a = big(at(f"theme-{i}"))
        sheet.paste(a, (20 + i * 260, 20), rounded(a.size, 36))
    sheet.save(os.path.join(OUT, "colours.png"), optimize=True)
    frames = [pair(p[:-4]) for p in sorted(glob.glob(at("gif-*.big")))]
    pal = frames[60].quantize(96, dither=Image.Dither.NONE)
    frames = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    frames[0].save(os.path.join(OUT, "swing.gif"), save_all=True, append_images=frames[1:], duration=80, loop=0, optimize=True)
print("pictures written")
