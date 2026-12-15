#!/usr/bin/env python3
"""Render the app's background scene: golden temples on moonlit hills above water.

Writes app/images/scene-portrait.jpg (phones), app/images/scene-landscape.jpg (desktop), and three small overlays
the app animates cheaply on top: mist.png and wave.png (both tile seamlessly left to right) and glow.png (a lantern
glow). Prints the positions the app's animated
overlays use (as fractions of the image), which PageBackground.qml repeats.

Needs numpy and Pillow. Run from the repository root:  python3 tools/render_scene.py
"""
import json
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = os.path.join(os.path.dirname(__file__), "..", "app", "images")


def lerp(a, b, t):
    return a + (b - a) * t


def value_noise_2d(rng, h, w, base, octaves, persistence=0.5):
    """Smooth fractal noise in [0, 1] built from upsampled random grids."""
    total = np.zeros((h, w), np.float32)
    amp, norm = 1.0, 0.0
    for o in range(octaves):
        gh = max(2, int(base[0] * 2 ** o))
        gw = max(2, int(base[1] * 2 ** o))
        grid = (rng.random((gh, gw)) * 255).astype(np.uint8)
        layer = np.asarray(Image.fromarray(grid).resize((w, h), Image.BICUBIC), np.float32) / 255.0
        total += layer * amp
        norm += amp
        amp *= persistence
    return total / norm


def fbm_1d(rng, n, octaves, base=4, persistence=0.55):
    """Smooth 1-D fractal noise in [0, 1] (each octave resampled with a cubic filter, so no corners)."""
    total = np.zeros(n, np.float32)
    amp, norm = 1.0, 0.0
    for o in range(octaves):
        k = base * 2 ** o + 1
        pts = (rng.random((1, k)) * 255).astype(np.uint8)
        layer = np.asarray(Image.fromarray(pts).resize((n, 1), Image.BICUBIC), np.float32)[0] / 255.0
        total += layer * amp
        norm += amp
        amp *= persistence
    return total / norm


def blur(arr, radius):
    """Gaussian blur of an H×W or H×W×3 float array in [0, 1]."""
    if arr.ndim == 2:
        im = Image.fromarray(np.clip(arr * 255, 0, 255).astype(np.uint8))
        return np.asarray(im.filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255.0
    return np.stack([blur(arr[..., c], radius) for c in range(3)], axis=-1)


def blur_hdr(arr, radius):
    """Blur that keeps values above 1 (scaled through 8-bit in two halves)."""
    scale = max(1e-6, float(arr.max()))
    return blur(arr / scale, radius) * scale


class Mask:
    """An anti-aliased polygon mask, kept only for its bounding box."""

    def __init__(self, h, w, polys, supersample=3):
        xs = [x for p in polys for x, _ in p]
        ys = [y for p in polys for _, y in p]
        self.x0 = max(0, int(math.floor(min(xs))) - 1)
        self.y0 = max(0, int(math.floor(min(ys))) - 1)
        x1 = min(w, int(math.ceil(max(xs))) + 2)
        y1 = min(h, int(math.ceil(max(ys))) + 2)
        bw, bh = max(1, x1 - self.x0), max(1, y1 - self.y0)
        im = Image.new("L", (bw * supersample, bh * supersample), 0)
        d = ImageDraw.Draw(im)
        for p in polys:
            d.polygon([((x - self.x0) * supersample, (y - self.y0) * supersample) for x, y in p], fill=255)
        self.a = np.asarray(im.resize((bw, bh), Image.LANCZOS), np.float32) / 255.0
        self.sl = (slice(self.y0, self.y0 + bh), slice(self.x0, self.x0 + bw))

    def full(self, h, w):
        out = np.zeros((h, w), np.float32)
        out[self.sl] = self.a
        return out


def mask_from_polygons(h, w, polys, supersample=3):
    return Mask(h, w, polys, supersample)


def composite(img, mask, color, alpha=1.0):
    m = (mask.a * alpha)[..., None]
    img[mask.sl] = img[mask.sl] * (1 - m) + np.asarray(color, np.float32) * m


def curve(p0, p1, p2, n=12):
    pts = []
    for i in range(n + 1):
        t = i / n
        x = (1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t * t * p2[0]
        y = (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t * t * p2[1]
        pts.append((x, y))
    return pts


def ridge_layer(rng, w, base_y, amp, octaves, roughness=0.55):
    prof = fbm_1d(rng, w, octaves, base=3, persistence=roughness)
    prof = (prof - prof.min()) / max(1e-6, prof.max() - prof.min())
    return base_y - prof * amp


def fill_below(h, w, profile):
    ys = np.arange(h)[:, None]
    # Anti-aliased edge.
    return np.clip(ys - profile[None, :] + 0.5, 0, 1).astype(np.float32)


def draw_pagoda(img, glow, cx, base, s, moon_dir, tiers=5, haze=0.0, haze_color=(0, 0, 0)):
    """A tiered pagoda: stone plinth, wooden storeys with lit windows, golden curved roofs, a spire."""
    h, w, _ = img.shape
    gold_lit = np.array([1.0, 0.80, 0.42])
    gold_shade = np.array([0.55, 0.36, 0.13])
    wood = np.array([0.30, 0.10, 0.07])
    stone = np.array([0.26, 0.24, 0.30])
    window = np.array([1.0, 0.78, 0.38])

    def shade(mask, lit, dark, x0, x1, ambient=0.0):
        # Lit from the moon's side, darker on the far side.
        xs = np.arange(mask.sl[1].start, mask.sl[1].stop, dtype=np.float32)
        t = np.clip((xs - x0) / max(1.0, x1 - x0), 0, 1)
        if moon_dir < 0:
            t = 1 - t
        col = dark[None, :] * (1 - t[:, None]) + lit[None, :] * t[:, None]
        col = col * (1 - haze) + np.asarray(haze_color) * haze
        m = mask.a[..., None]
        img[mask.sl] = img[mask.sl] * (1 - m) + col[None, :, :] * m

    def add_glow(mask, colour):
        glow[mask.sl] += mask.a[..., None] * colour

    # Plinth: two stone steps.
    polys = [[(cx - 44 * s, base), (cx + 44 * s, base), (cx + 40 * s, base - 6 * s), (cx - 40 * s, base - 6 * s)],
             [(cx - 34 * s, base - 6 * s), (cx + 34 * s, base - 6 * s), (cx + 31 * s, base - 11 * s), (cx - 31 * s, base - 11 * s)]]
    shade(mask_from_polygons(h, w, polys), stone * 1.6, stone * 0.7, cx - 44 * s, cx + 44 * s)

    y = base - 11 * s
    for t in range(tiers):
        bw = (24 - t * 3.6) * s       # half-width of the storey
        bh = (15 - t * 1.2) * s       # storey height
        # Storey walls with pillars.
        walls = mask_from_polygons(h, w, [[(cx - bw, y), (cx + bw, y), (cx + bw, y - bh), (cx - bw, y - bh)]])
        shade(walls, wood * 1.8, wood * 0.6, cx - bw, cx + bw)
        # Lit windows (three on the lower storeys, one higher up).
        count = 3 if t < 2 else 1
        for k in range(count):
            wx = cx + (k - (count - 1) / 2) * bw * 0.6
            win = [(wx - 2.4 * s, y - bh * 0.25), (wx + 2.4 * s, y - bh * 0.25), (wx + 2.4 * s, y - bh * 0.8), (wx - 2.4 * s, y - bh * 0.8)]
            wm = mask_from_polygons(h, w, [win])
            composite(img, wm, window * (1 - haze * 0.6) + np.asarray(haze_color) * haze * 0.6)
            add_glow(wm, window * 1.6 * (1 - haze))
        # Gold trim along the top of the walls.
        trim = mask_from_polygons(h, w, [[(cx - bw, y - bh), (cx + bw, y - bh), (cx + bw, y - bh - 1.6 * s), (cx - bw, y - bh - 1.6 * s)]])
        shade(trim, gold_lit, gold_shade, cx - bw, cx + bw)
        y -= bh + 1.6 * s
        # Roof: wide eaves sweeping up at the tips, rising to the next storey.
        rw = bw * 1.75 + 4 * s
        rh = 9 * s
        top_w = bw * 0.62
        left = curve((cx - rw, y - 4.5 * s), (cx - rw * 0.78, y + 1.5 * s), (cx - rw * 0.45, y + 0.5 * s))
        right = curve((cx + rw * 0.45, y + 0.5 * s), (cx + rw * 0.78, y + 1.5 * s), (cx + rw, y - 4.5 * s))
        roof = left + right + curve((cx + rw, y - 4.5 * s), (cx + rw * 0.55, y - rh * 0.55), (cx + top_w, y - rh)) \
            + curve((cx - top_w, y - rh), (cx - rw * 0.55, y - rh * 0.55), (cx - rw, y - 4.5 * s))
        rm = mask_from_polygons(h, w, [roof])
        shade(rm, gold_lit, gold_shade, cx - rw, cx + rw)
        # A faint sheen of moonlight on the gold.
        add_glow(rm, gold_lit * 0.18 * (1 - haze))
        # Bells at the eave tips.
        for sx in (-1, 1):
            bx, by = cx + sx * rw, y - 3 * s
            bm = mask_from_polygons(h, w, [[(bx - 1.2 * s, by), (bx + 1.2 * s, by), (bx + 1.2 * s, by + 3.5 * s), (bx - 1.2 * s, by + 3.5 * s)]])
            shade(bm, gold_lit, gold_shade, bx - 2, bx + 2)
        y -= rh
    # Spire with rings and a finial.
    sp = mask_from_polygons(h, w, [[(cx - 1.6 * s, y), (cx + 1.6 * s, y), (cx + 0.9 * s, y - 26 * s), (cx - 0.9 * s, y - 26 * s)]])
    shade(sp, gold_lit, gold_shade, cx - 2 * s, cx + 2 * s)
    for k in range(4):
        ry = y - (5 + k * 5) * s
        rm = mask_from_polygons(h, w, [[(cx - 3.4 * s, ry), (cx + 3.4 * s, ry), (cx + 3.4 * s, ry - 1.4 * s), (cx - 3.4 * s, ry - 1.4 * s)]])
        shade(rm, gold_lit, gold_shade, cx - 4 * s, cx + 4 * s)
    fin = [(cx + 3 * s * math.cos(a), y - 30 * s + 3 * s * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 16)]
    fm = mask_from_polygons(h, w, [fin])
    shade(fm, gold_lit * 1.1, gold_shade, cx - 3 * s, cx + 3 * s)
    add_glow(fm, gold_lit * 0.8 * (1 - haze))
    return y - 30 * s


def trees_along(rng, profile, x0, x1, size, density, avoid=()):
    """Conifer silhouettes along a ridge line."""
    polys = []
    x = x0
    while x < x1:
        if all(abs(x - a) > r for a, r in avoid):
            hgt = size * (0.5 + rng.random())
            wid = hgt * (0.28 + rng.random() * 0.12)
            gy = profile[int(min(len(profile) - 1, max(0, x)))] + 2
            # A tree: stacked triangles for a ragged outline.
            for k in range(3):
                ty = gy - hgt * (k * 0.28)
                tw = wid * (1 - k * 0.25)
                polys.append([(x - tw, ty), (x + tw, ty), (x, ty - hgt * 0.55)])
        x += size * (0.35 + rng.random() * density)
    return polys


def render(W, H, layout, seed=11):
    rng = np.random.default_rng(seed)
    yw = int(H * layout["water"])               # the waterline
    img = np.zeros((H, W, 3), np.float32)
    glow = np.zeros((H, W, 3), np.float32)

    # ---- Sky: deep night overhead, warming to a dusky amber at the horizon ----
    stops = [(0.0, (0.020, 0.030, 0.090)), (0.40, (0.060, 0.075, 0.190)), (0.70, (0.170, 0.150, 0.320)),
             (0.88, (0.420, 0.270, 0.360)), (1.0, (0.800, 0.500, 0.340))]
    ys = np.clip(np.arange(H) / yw, 0, 1)
    sky = np.zeros((H, 3), np.float32)
    for i in range(len(stops) - 1):
        a, ca = stops[i]
        b, cb = stops[i + 1]
        sel = (ys >= a) & (ys <= b)
        t = ((ys[sel] - a) / (b - a))[:, None]
        sky[sel] = np.asarray(ca) * (1 - t) + np.asarray(cb) * t
    img[:] = sky[:, None, :]

    # A faint band of the galaxy, and stars thinning towards the horizon.
    milky = value_noise_2d(rng, H, W, (6, 4), 6)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    band = np.exp(-(((xx / W) * 0.9 + (yy / yw) - 0.75) ** 2) / 0.02)
    img += (band * np.clip(milky - 0.35, 0, 1) * 0.22 * np.clip(1 - yy / (yw * 0.7), 0, 1))[..., None] * np.array([0.7, 0.75, 1.0])
    stars = np.zeros((H, W), np.float32)
    n = int(W * yw / 900)
    sx = rng.integers(0, W, n)
    sy = (rng.random(n) ** 1.6 * yw * 0.8).astype(int)
    stars[sy, sx] = rng.random(n) ** 3 * 1.6 + 0.15
    stars = blur_hdr(stars, 0.7) * 2.2
    img += stars[..., None] * np.array([0.95, 0.95, 1.0])

    # Thin clouds lit faintly by the moon.
    clouds = value_noise_2d(rng, H, W, (3, 2), 7)
    clouds = np.clip((clouds - 0.55) * 3.2, 0, 1)
    cloud_band = np.exp(-((yy / yw - 0.42) ** 2) / 0.012)
    img = img * (1 - (clouds * cloud_band * 0.35)[..., None]) + (clouds * cloud_band * 0.35)[..., None] * np.array([0.30, 0.28, 0.42])

    # ---- The moon, with a soft halo and darker seas ----
    mx, my, mr = W * layout["moon"][0], yw * layout["moon"][1], W * layout["moon"][2]
    d = np.sqrt((xx - mx) ** 2 + (yy - my) ** 2)
    halo = np.exp(-d / (mr * 6)) * 0.55 + np.exp(-d / (mr * 1.8)) * 0.6
    img += halo[..., None] * np.array([1.0, 0.82, 0.55]) * 0.55
    disc = np.clip(mr - d + 0.5, 0, 1)
    maria = value_noise_2d(rng, H, W, (60, 60), 4)
    moon_col = np.array([1.0, 0.95, 0.82])[None, None, :] * (0.82 + 0.18 * maria[..., None]) \
        * (1 - 0.18 * np.clip((xx - mx + mr * 0.3) / mr, 0, 1))[..., None]
    img = img * (1 - disc[..., None]) + moon_col * disc[..., None]
    glow += disc[..., None] * np.array([1.0, 0.9, 0.7]) * 0.9
    moon_dir = 1 if mx > W / 2 else -1

    horizon = np.array([0.34, 0.32, 0.48])

    # ---- Hills, far to near, each hazier with distance, with mist at their feet ----
    layers = layout["layers"]
    profiles = []
    tex_all = value_noise_2d(rng, H, W, (max(4, H // 90), max(4, W // 90)), 5)
    for li, (base, amp, octv, col, haze) in enumerate(layers):
        prof = ridge_layer(rng, W, yw * base, yw * amp, octv, roughness=0.5)
        profiles.append(prof)
        m = fill_below(H, W, prof)
        below = (yy - prof[None, :]).clip(0)
        depth = np.clip(below / (yw * 0.14), 0, 1)
        # Moonlight on the slopes that face the moon, fading down from the crest.
        k = max(9, W // 60) | 1
        smooth = np.convolve(np.pad(prof, k // 2, mode="edge"), np.hanning(k) / np.hanning(k).sum(), mode="valid")
        slope = np.gradient(smooth)
        facing = np.clip(-slope * moon_dir * 0.9, 0, 1)[None, :] * np.exp(-below / (yw * 0.022)) * 0.7
        rim = np.exp(-below / 2.5) * 0.22 * (1 - haze)
        base_col = np.asarray(col) * (1 - haze) + horizon * haze
        tex = 0.92 + 0.16 * tex_all
        colr = base_col[None, None, :] * (1.1 - 0.4 * depth[..., None]) * tex[..., None] \
            + facing[..., None] * np.array([0.30, 0.27, 0.24]) * (0.5 + 0.5 * (1 - haze)) \
            + rim[..., None] * np.array([1.0, 0.85, 0.6])
        img = img * (1 - m[..., None]) + colr * m[..., None]
        # The temples on this layer.
        for tx, ts, tiers in layout["temples"].get(li, []):
            x = int(W * tx)
            win = prof[max(0, x - 40):x + 40]
            px = max(0, x - 40) + int(np.argmin(win))
            draw_pagoda(img, glow, px, prof[px] + 6 * ts, ts, moon_dir, tiers=tiers, haze=haze * 0.8, haze_color=horizon)
            layout.setdefault("placed", []).append((px / W, (prof[px] + 6 * ts) / H, ts))
            # A path of lanterns winding down the hill from the temple.
            for k in range(1, 9):
                lx = px + math.sin(k * 0.9) * 22 * ts + k * 7 * ts * (-moon_dir)
                ly = prof[px] + 10 * ts + k * 13 * ts
                if ly < yw - 4:
                    r2 = (xx - lx) ** 2 + (yy - ly) ** 2
                    glow += (np.exp(-r2 / (2.2 * ts) ** 2) * 1.4 * (1 - haze))[..., None] * np.array([1.0, 0.72, 0.35])
        # Trees along the nearer ridges.
        if layout.get("trees") and li >= 1:
            avoid = [(W * t[0], 70 * t[1]) for t in layout["temples"].get(li, [])]
            tm = mask_from_polygons(H, W, trees_along(rng, prof, 0, W, 9 + li * 5, 1.4, avoid))
            composite(img, tm, base_col * 0.7)
        # Mist rising from the valley below this layer.
        mist = np.exp(-((yy - (yw * (base + amp * 0.15))) ** 2) / (2 * (yw * 0.025) ** 2))
        mist = mist * np.clip(value_noise_2d(rng, H, W, (3, 10), 4) * 1.6 - 0.45, 0, 1) * 0.22 * (1 - li * 0.2)
        img = img * (1 - mist[..., None]) + mist[..., None] * np.array([0.55, 0.50, 0.65])

    # Bloom: blur the bright bits and add them back.
    img += blur_hdr(glow, 6) * 0.9 + blur_hdr(glow, 22) * 0.6

    # ---- Water: a rippled reflection of everything above the waterline ----
    hw = H - yw
    refl = img[yw - 1::-1][:hw].copy() if yw >= hw else np.concatenate([img[yw - 1::-1], np.zeros((hw - yw, W, 3), np.float32)])
    out = np.zeros_like(refl)
    ripple = value_noise_2d(rng, hw, W, (int(hw / 6) + 2, 3), 3)
    for i in range(hw):
        t = i / hw
        amp = 2 + t * 16
        shift = (np.sin(i * 0.55 + ripple[i] * 6.0) * amp + (ripple[i] - 0.5) * amp * 2).astype(np.int32)
        idx = np.clip(np.arange(W) - shift, 0, W - 1)
        out[i] = refl[i][idx]
    out = blur(np.clip(out, 0, 1), 1.2)
    fres = np.linspace(0.85, 0.4, hw)[:, None, None]
    water_col = np.array([0.025, 0.04, 0.09])
    streaks = value_noise_2d(rng, hw, W, (int(hw / 3) + 2, 2), 3)
    lines = (0.85 + 0.3 * streaks)[..., None]
    water = (out * fres + water_col * (1 - fres)) * lines
    # The moon's glitter path.
    gl = np.zeros((hw, W), np.float32)
    for i in range(0, hw, 2):
        spread = 6 + i * 0.55
        for _ in range(3):
            x0 = int(mx + (rng.random() - 0.5) * spread * 2)
            ln = int(4 + rng.random() * spread * 0.6)
            gl[i, max(0, x0 - ln // 2):min(W, x0 + ln // 2)] += (1 - i / hw) * (0.6 + rng.random() * 0.6)
    water += blur_hdr(gl, 0.8)[..., None] * np.array([1.0, 0.85, 0.55]) * 0.9
    img[yw:] = water
    # A soft light line along the shore.
    img[yw:yw + 2] = img[yw:yw + 2] * 0.6 + np.array([0.9, 0.7, 0.45]) * 0.12

    # ---- Finish: gentle vignette, a darker top for the title bar, fine grain ----
    vig = 1 - 0.35 * (((xx / W - 0.5) * 1.3) ** 2 + ((yy / H - 0.55) * 1.1) ** 2)
    top = 0.7 + 0.3 * np.clip(yy / (H * 0.12), 0, 1)
    img *= (vig * top)[..., None]
    img += (rng.random((H, W, 1)) - 0.5) * 0.018
    # Tone map softly so highlights roll off instead of clipping.
    img = 1 - np.exp(-np.clip(img, 0, None) * 1.25)
    return Image.fromarray(np.clip(img * 255, 0, 255).astype(np.uint8)), layout


def mist_band(W=512, H=128, seed=5):
    """A mist band that tiles seamlessly left to right (built from whole sine periods)."""
    rng = np.random.default_rng(seed)
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    v = np.zeros((H, W), np.float32)
    for k in range(1, 9):
        ph = rng.random() * 6.28
        fy = rng.random() * 0.05
        v += np.sin(2 * math.pi * k * xx / W + ph + yy * fy) / k
    v = (v - v.min()) / (v.max() - v.min())
    prof = np.exp(-((yy - H / 2) ** 2) / (2 * (H * 0.2) ** 2))
    a = np.clip(v * 1.4 - 0.25, 0, 1) * prof
    a = blur(a, 6)
    rgba = np.zeros((H, W, 4), np.uint8)
    rgba[..., 0] = 200
    rgba[..., 1] = 192
    rgba[..., 2] = 225
    rgba[..., 3] = np.clip(a * 255, 0, 255).astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def wave_strip(W=512, H=24, periods=4):
    """A strip of wave lines with glints on the crests; whole sine periods, so it tiles left to right."""
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    crest = H / 2 + np.sin(xx / W * periods * 2 * math.pi) * H * 0.18
    line = np.exp(-((yy - crest) ** 2) / 1.2)
    glint = np.exp(-((yy - (H / 2 - H * 0.18)) ** 2) / 1.0) * (np.cos(xx / W * periods * 2 * math.pi - math.pi / 2) > 0.92)
    a = np.clip(line * 0.8 + glint, 0, 1)
    rgba = np.zeros((H, W, 4), np.uint8)
    rgba[..., 0] = 205
    rgba[..., 1] = 225
    rgba[..., 2] = 255
    rgba[..., 3] = (a * 255).astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def glow_dot(S=64):
    """A warm, soft round glow for the lanterns."""
    yy, xx = np.mgrid[0:S, 0:S].astype(np.float32)
    d = np.sqrt((xx - S / 2 + 0.5) ** 2 + (yy - S / 2 + 0.5) ** 2) / (S / 2)
    a = np.clip(1 - d, 0, 1) ** 2
    rgba = np.zeros((S, S, 4), np.uint8)
    rgba[..., 0] = 255
    rgba[..., 1] = 205
    rgba[..., 2] = 120
    rgba[..., 3] = (a * 255).astype(np.uint8)
    return Image.fromarray(rgba, "RGBA")


def main():
    os.makedirs(OUT, exist_ok=True)
    portrait = {
        "water": 0.86, "moon": (0.74, 0.2, 0.052), "trees": True,
        # base, amplitude (fractions of the waterline height), octaves, colour, haze
        "layers": [(0.66, 0.14, 4, (0.16, 0.17, 0.30), 0.45), (0.79, 0.12, 4, (0.08, 0.09, 0.18), 0.12),
                   (0.92, 0.06, 5, (0.035, 0.04, 0.08), 0.0), (0.995, 0.02, 6, (0.02, 0.025, 0.045), 0.0)],
        # layer index -> [(x fraction, scale, tiers)]
        "temples": {0: [(0.42, 0.7, 3)], 1: [(0.2, 1.55, 5), (0.78, 1.25, 4)]},
    }
    landscape = {
        "water": 0.84, "moon": (0.8, 0.22, 0.03), "trees": True,
        "layers": [(0.64, 0.2, 5, (0.16, 0.17, 0.30), 0.45), (0.77, 0.16, 5, (0.08, 0.09, 0.18), 0.12),
                   (0.92, 0.08, 6, (0.035, 0.04, 0.08), 0.0), (0.995, 0.02, 7, (0.02, 0.025, 0.045), 0.0)],
        "temples": {0: [(0.55, 0.8, 3), (0.12, 0.6, 3)], 1: [(0.3, 1.7, 5), (0.72, 1.35, 4), (0.9, 1.0, 3)]},
    }
    info = {}
    # Rendered large for detail, then saved small: light to load and to keep in graphics memory on slow phones.
    for name, (w, h), (ow, oh), lay in (("portrait", (1200, 2600), (720, 1560), portrait),
                                         ("landscape", (2400, 1350), (1600, 900), landscape)):
        im, lay = render(w, h, lay)
        im = im.resize((ow, oh), Image.LANCZOS)
        im.save(os.path.join(OUT, f"scene-{name}.jpg"), quality=84, optimize=True, progressive=False)
        info[name] = {"size": [ow, oh], "water": lay["water"],
                      "moon": [lay["moon"][0], lay["moon"][1] * lay["water"]],
                      "temples": [[round(float(x), 4), round(float(y), 4), float(s)] for x, y, s in lay["placed"]]}
    mist_band(512, 128).save(os.path.join(OUT, "mist.png"), optimize=True)
    wave_strip().save(os.path.join(OUT, "wave.png"), optimize=True)
    glow_dot().save(os.path.join(OUT, "glow.png"), optimize=True)
    print(json.dumps(info, indent=1))


if __name__ == "__main__":
    main()
