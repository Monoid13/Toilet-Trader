"""Export the original iOS launcher icon. Pass the DejaVu Sans Bold font path as the first argument."""
import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = sys.argv[1] if len(sys.argv) > 1 else "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
BLUE_LIGHT = (42, 98, 230)
BLUE_DARK = (10, 36, 112)
GOLD_TOP = (255, 228, 140)
GOLD_MID = (232, 182, 52)
GOLD_BOTTOM = (176, 124, 16)
SS = 4  # supersampling for smooth edges


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def blue_background(size):
    """Radial blue gradient, lighter towards the top left."""
    img = Image.new("RGB", (size, size))
    px = img.load()
    cx, cy = size * 0.35, size * 0.3
    maxd = ((size - cx) ** 2 + (size - cy) ** 2) ** 0.5
    for y in range(size):
        for x in range(size):
            d = ((x - cx) ** 2 + (y - cy) ** 2) ** 0.5 / maxd
            px[x, y] = lerp(BLUE_LIGHT, BLUE_DARK, min(1.0, d))
    return img


def gold_fill(size):
    """Vertical gold gradient."""
    img = Image.new("RGB", (size, size))
    draw = ImageDraw.Draw(img)
    for y in range(size):
        t = y / max(1, size - 1)
        c = lerp(GOLD_TOP, GOLD_MID, t / 0.5) if t < 0.5 else lerp(GOLD_MID, GOLD_BOTTOM, (t - 0.5) / 0.5)
        draw.line([(0, y), (size, y)], fill=c)
    return img


def gold_text_layer(size, text_height_frac):
    """Transparent layer with a gold "13" centred, about text_height_frac of the size tall."""
    big = size * SS
    font = ImageFont.truetype(FONT, int(big * text_height_frac * 1.35))
    mask = Image.new("L", (big, big), 0)
    draw = ImageDraw.Draw(mask)
    l, t, r, b = draw.textbbox((0, 0), "13", font=font)
    draw.text(((big - (r - l)) / 2 - l, (big - (b - t)) / 2 - t), "13", font=font, fill=255)

    layer = Image.new("RGBA", (big, big), (0, 0, 0, 0))
    shadow = Image.new("RGBA", (big, big), (4, 12, 40, 150))
    shadow_mask = mask.filter(ImageFilter.GaussianBlur(big * 0.012)).transform(
        (big, big), Image.AFFINE, (1, 0, -big * 0.012, 0, 1, -big * 0.018))
    layer.paste(shadow, (0, 0), shadow_mask)
    gold = gold_fill(big).convert("RGBA")
    layer.paste(gold, (0, 0), mask)
    return layer.resize((size, size), Image.LANCZOS)


def save(img, *parts):
    path = os.path.join(ROOT, *parts)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, optimize=True)


# iOS: one opaque, square 1024px icon; iOS rounds the corners itself.
ios = blue_background(1024).convert("RGBA")
ios.alpha_composite(gold_text_layer(1024, 0.42))
save(ios.convert("RGB"), "app", "ios", "Assets.xcassets", "AppIcon.appiconset", "icon-1024.png")
print("icons written")
