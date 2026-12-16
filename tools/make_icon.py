"""Package the approved artwork for Android, Qt and Windows with Pillow.

Run python tools/make_icon.py from any directory. iOS has its own asset catalog.
"""

from pathlib import Path

from PIL import Image, ImageDraw, ImageOps

APP = Path(__file__).resolve().parents[1] / "app"
ART = Image.open(APP / "icons/gold-14.png").convert("RGB")
if ART.width != ART.height:
    raise ValueError("Launcher artwork must be square")


def scaled(size):
    return ART.resize((size, size), Image.Resampling.LANCZOS)


def icon(size, circle=False):
    image = scaled(size).convert("RGBA")
    mask = Image.new("L", (size * 4, size * 4))
    draw = ImageDraw.Draw(mask)
    bounds = (0, 0, mask.width - 1, mask.height - 1)
    if circle:
        draw.ellipse(bounds, fill=255)
    else:
        draw.rounded_rectangle(bounds, radius=round(mask.width * 0.19), fill=255)
    image.putalpha(mask.resize(image.size, Image.Resampling.LANCZOS))
    return image


def adaptive(size):
    # Android clips the central 72 dp of a 108 dp layer. Keep the complete
    # landscape in that window and mirror the edges into the motion allowance.
    pad = size // 6
    side = size - 2 * pad
    art = scaled(side)
    layer = Image.new("RGB", (size, size))
    layer.paste(art, (pad, pad))
    layer.paste(ImageOps.mirror(art.crop((0, 0, pad, side))), (0, pad))
    layer.paste(ImageOps.mirror(art.crop((side - pad, 0, side, side))), (size - pad, pad))
    layer.paste(ImageOps.flip(layer.crop((0, pad, size, 2 * pad))), (0, 0))
    layer.paste(ImageOps.flip(layer.crop((0, size - 2 * pad, size, size - pad))), (0, size - pad))
    return layer


for density, scale in [("mdpi", 1), ("hdpi", 1.5), ("xhdpi", 2), ("xxhdpi", 3), ("xxxhdpi", 4)]:
    directory = APP / "android/res" / f"mipmap-{density}"
    size = int(48 * scale)
    icon(size).save(directory / "ic_launcher.png")
    icon(size, circle=True).save(directory / "ic_launcher_round.png")
    adaptive(int(108 * scale)).save(directory / "ic_launcher_background.png")

icon(512).save(APP / "icons/icon.png")
sizes = [(n, n) for n in (16, 24, 32, 48, 64, 128, 256)]
icon(256).save(APP / "windows/icon.ico", sizes=sizes)
