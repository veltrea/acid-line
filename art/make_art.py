#!/usr/bin/env python3
"""Draws the Acid Line screen art into ../assets/ (needs Pillow: pip install pillow).

    panel.png   1280 x 628   a brushed silver panel: the six knob names in the order of the
                             original's top row, the plugin's name, a lower band for Waveform and Volume
    knob.png    150 x 150 per frame, 127 frames  silver ridged skirt, light cap, black pointer
    ../art/preview.png       the panel with the knobs at the default program

The panel is our own design. The maker's logo, the model name and the original's printing are
not drawn. The knob is drawn here (silver, after the user's reference picture); helpers come from boss_art.py (copied from Blue Drive, MIT, veltrea).
The knob positions match ui.json (a "free" page). Rerun after moving anything.
"""
import math
import os
from boss_art import *

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "assets")
KNOB = 150
KNOB_Y = 110
KNOBS = [(name, (45 + i * 200, KNOB_Y)) for i, name in
         enumerate(["TUNING", "CUT OFF FREQ", "RESONANCE", "ENV MOD", "DECAY", "ACCENT"])]
BAND_TOP = 420
INK = (28, 28, 30)


def brushed(light, dark):
    """Brushed aluminium: horizontal streaks over a soft vertical shade."""
    shade = Image.linear_gradient("L").resize((W, H))
    img = Image.composite(Image.new("RGB", (W, H), dark), Image.new("RGB", (W, H), light), shade.point(lambda v: v // 3))
    streak = Image.effect_noise((W // 16, H), 40).resize((W, H), Image.BICUBIC).filter(ImageFilter.GaussianBlur(0.6))
    return Image.blend(img, ImageChops.overlay(img, streak.convert("RGB")), 0.35).convert("RGBA")


def silver_knob_layers(s):
    """A silver knob: finely ridged skirt, flat light-grey cap, black pointer line."""
    c = s / 2.0
    r_skirt, r_cap = s * 0.40, s * 0.30
    turn = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(turn)
    d.ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=(150, 152, 156, 255))
    for k in range(60):
        a = 2 * math.pi * k / 60
        x0, y0 = c + math.sin(a) * r_cap * 1.02, c - math.cos(a) * r_cap * 1.02
        x1, y1 = c + math.sin(a) * (r_skirt - 1), c - math.cos(a) * (r_skirt - 1)
        d.line([(x0, y0), (x1, y1)], fill=(206, 208, 212, 255), width=max(2, s // 140))
    for k in range(30):
        r = r_cap * (1 - k / 30.0)
        v = 214 + int(30 * k / 30)
        d.ellipse([c - r, c - r, c + r, c + r], fill=(v, v, min(255, v + 2), 255))
    d.ellipse([c - r_cap, c - r_cap, c + r_cap, c + r_cap], outline=(120, 122, 126, 255), width=max(2, s // 100))
    d.line([(c, c - r_cap * 0.95), (c, c - r_cap * 0.30)], fill=(20, 20, 22, 255), width=max(4, s // 32))
    light = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    rim = ImageDraw.Draw(light)
    rim.ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], outline=(40, 42, 46, 220), width=max(2, s // 70))
    shadow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([c - r_skirt * 1.03, c - r_skirt * 0.95, c + r_skirt * 1.08, c + r_skirt * 1.14],
                                   fill=(30, 30, 34, 150))
    return turn, light, shadow.filter(ImageFilter.GaussianBlur(s / 40))


def silver_knob_strip(path, size):
    layers = silver_knob_layers(size * 2)
    strip = Image.new("RGBA", (size, size * FRAMES), (0, 0, 0, 0))
    for i in range(FRAMES):
        strip.paste(knob_frame(layers, i / (FRAMES - 1.0), size), (0, i * size))
    strip.save(path, optimize=True)
    return lambda v: knob_frame(layers, v, size)


def ticks(d, x, y, size):
    """11 scale marks around a knob, printed on the panel."""
    cx, cy = x + size / 2, y + size / 2
    for k in range(11):
        a = math.radians(-SWEEP + 2 * SWEEP * k / 10)
        r0, r1 = size * 0.44, size * (0.53 if k in (0, 5, 10) else 0.50)
        d.line([(cx + math.sin(a) * r0, cy - math.cos(a) * r0), (cx + math.sin(a) * r1, cy - math.cos(a) * r1)],
               fill=INK, width=3)


def panel():
    img = brushed((214, 216, 218), (176, 179, 183))
    d = ImageDraw.Draw(img)
    # the lower band, a little darker, with a groove above it
    band = brushed((150, 153, 157), (128, 131, 135)).crop((0, BAND_TOP, W, H))
    img.paste(band, (0, BAND_TOP))
    d.line([(0, BAND_TOP - 1), (W, BAND_TOP - 1)], fill=(96, 98, 102), width=2)
    d.line([(0, BAND_TOP + 1), (W, BAND_TOP + 1)], fill=(236, 238, 240), width=1)
    f = font(24)
    for name, (x, y) in KNOBS:
        centred_text(d, x + KNOB / 2, y - 52, name, f, INK)   # names above the knobs
        ticks(d, x, y, KNOB)
    # thin rules between the knobs and the lower band
    d.line([(30, 30), (30, BAND_TOP - 30)], fill=INK, width=2)
    d.line([(W - 30, 30), (W - 30, BAND_TOP - 30)], fill=INK, width=2)
    d.text((45, 438), "Acid Line", font=font(64, BOLD_ITALIC), fill=(250, 250, 250))
    d.text((48, 516), "MONOPHONIC BASS SYNTHESIZER", font=font(20), fill=(236, 238, 240))
    # screws in the corners
    for x, y in [(18, 18), (W - 18, 18), (18, H - 18), (W - 18, H - 18)]:
        d.ellipse([x - 7, y - 7, x + 7, y + 7], fill=(120, 122, 126), outline=(70, 72, 76))
        d.line([(x - 5, y - 5), (x + 5, y + 5)], fill=(60, 62, 66), width=2)
    return img


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    p = panel()
    p.convert("RGB").save(os.path.join(OUT, "panel.png"), optimize=True)
    frame = silver_knob_strip(os.path.join(OUT, "knob.png"), KNOB)
    # defaults: Tune 0, Cutoff 500 Hz, Resonance 50 %, Env Mod 25 %, Decay 400 ms, Accent 50 %
    vals = [0.5, 0.25, 0.5, 0.25, 0.27, 0.5]
    save_preview(p, [(frame(v), xy) for v, (_, xy) in zip(vals, KNOBS)], os.path.join(HERE, "preview.png"))
    print("wrote", os.path.normpath(OUT), "and art/preview.png")
