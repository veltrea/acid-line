"""boss_art.py - drawing parts for a compact pedal of the Boss type (needs Pillow).

SPDX-License-Identifier: MIT
Copyright (c) 2026 veltrea

The parts follow Aqua Tremolo's art/make_art.py: a painted box with a rounded edge, the CHECK lamp,
the OUTPUT / INPUT arrows, the black rubber pad across the bottom and the knob (black ridged skirt,
silver cap, white pointer). The maker's logo and the model name are trademarks and are not drawn;
the plugin's own name is printed where the model name would be.

The MPC's plugin screen (the tab area) is 1280 x 628. A "pedalknob" shows only its value under the
knob (a 34 px line starting 4 px below it), so knob names are printed below that line.
"""

import math
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H = 1280, 628
FRAMES = 127
SWEEP = 150.0                 # degrees each side of 12 o'clock
PAD_TOP = 468                 # where the rubber pad starts
CORNER = 22
SIDE = 40                     # dark margin left and right of the box, where the jacks stick out

BOLD = ["/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"]
BLACK = ["/System/Library/Fonts/Supplemental/Arial Black.ttf"] + BOLD
BOLD_ITALIC = ["/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf",
               "/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf"] + BOLD


def font(size, paths=BOLD):
    for p in paths:
        if os.path.isfile(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def centred_text(d, cx, y, text, f, fill):
    tw = d.textlength(text, font=f)
    d.text((cx - tw / 2, y), text, font=f, fill=fill)


def paint(light, dark):
    """Painted metal: a diagonal shade from light (upper left) to dark, fine grain, a soft gloss."""
    ramp = Image.linear_gradient("L").rotate(45, expand=True, fillcolor=128)
    ramp = ramp.crop((ramp.width // 4, ramp.height // 4, ramp.width * 3 // 4, ramp.height * 3 // 4)).resize((W, H))
    img = Image.composite(Image.new("RGB", (W, H), dark), Image.new("RGB", (W, H), light), ramp)
    grain = Image.effect_noise((W, H), 20).filter(ImageFilter.GaussianBlur(0.7)).convert("RGB")
    img = Image.blend(img, ImageChops.overlay(img, grain), 0.30)
    gloss = Image.new("L", (W // 8, H // 8), 0)
    ImageDraw.Draw(gloss).ellipse([-W // 16, -H // 8, W // 20, H // 24], fill=255)
    gloss = gloss.filter(ImageFilter.GaussianBlur(14)).resize((W, H), Image.BICUBIC).point(lambda v: int(v * 0.20))
    return Image.composite(Image.new("RGB", (W, H), (255, 255, 255)), img, gloss).convert("RGBA")


def rubber_pad(img, shade):
    """The black rubber pad across the bottom: fine grain and a raised lip, no logo."""
    pad = Image.effect_noise((W, H - PAD_TOP), 26).filter(ImageFilter.GaussianBlur(0.8))
    pad = pad.point(lambda v: 22 + v // 14)
    rgb = Image.merge("RGB", (pad, pad, pad.point(lambda v: v + 2)))
    mask = Image.new("L", (W, H - PAD_TOP), 0)
    ImageDraw.Draw(mask).rounded_rectangle([SIDE + 6, 0, W - 7 - SIDE, H - PAD_TOP + 30], radius=26, fill=255)
    shadow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle([SIDE + 4, PAD_TOP - 6, W - 5 - SIDE, H + 30], radius=28, fill=shade + (150,))
    img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(5)))
    img.paste(rgb, (0, PAD_TOP), mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([SIDE + 6, PAD_TOP, W - 7 - SIDE, H + 30], radius=26, outline=(70, 72, 74), width=2)
    d.rounded_rectangle([SIDE + 9, PAD_TOP + 3, W - 10 - SIDE, H + 30], radius=24, outline=(10, 10, 12), width=2)


def box_edge(img, edge, shade):
    over = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(over)
    mask = Image.new("L", (W, H), 255)
    L, R = SIDE, W - 1 - SIDE
    ImageDraw.Draw(mask).rounded_rectangle([L, 0, R, H - 1], radius=CORNER, fill=0)
    over.paste((14, 14, 16, 255), mask=mask)
    d.rounded_rectangle([L, 0, R, H - 1], radius=CORNER, outline=edge + (255,), width=2)
    d.line([(L + 3 + CORNER, 3), (R - 3 - CORNER, 3)], fill=(255, 255, 255, 80), width=2)
    d.line([(L + 3, 3 + CORNER), (L + 3, PAD_TOP - 8)], fill=(255, 255, 255, 55), width=2)
    d.line([(R - 3, 3 + CORNER), (R - 3, PAD_TOP - 8)], fill=shade + (110,), width=2)
    img.alpha_composite(over)


def jack(img, x_side, cy, outward):
    """An input / output jack on the box's side, short and wide as on the real pedal: a flat washer
    against the side, then the hex nut, lit from above. x_side is the box's side; outward is -1 (left
    side) or +1 (right side)."""
    k = 4
    w, h = 24 * k, 96 * k
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    cy0 = h / 2
    # Drawn for the left side (sticking out to the left); flipped for the right side.
    def metal(box, top, bottom, edge=(58, 60, 64)):
        x0, y0, x1, y1 = box
        for yy in range(int(y0), int(y1)):
            t = (yy - y0) / max(1, (y1 - y0))
            c = tuple(int(top[n] + (bottom[n] - top[n]) * t) for n in range(3))
            d.line([(x0, yy), (x1, yy)], fill=c)
        d.rectangle(box, outline=edge, width=k)
    # The washer: wide and thin, its top edge lit.
    metal([w - 7 * k, cy0 - 44 * k, w - 1, cy0 + 44 * k], (226, 229, 233), (128, 132, 138))
    # The nut: three facets of a hex seen from the side.
    x0, y0, x1, y1 = w - 20 * k, cy0 - 30 * k, w - 7 * k, cy0 + 30 * k
    third = (y1 - y0) / 3
    for n, (a, b) in enumerate((((236, 238, 241), (205, 208, 213)), ((184, 188, 194), (160, 164, 170)), ((132, 136, 142), (104, 108, 114)))):
        metal([x0, y0 + n * third, x1, y0 + (n + 1) * third], a, b, edge=(84, 86, 92))
    d.rectangle([x0, y0, x1, y1], outline=(58, 60, 64), width=k)
    # The rounded end of the socket barrel inside the nut, just showing.
    d.rectangle([x0 - 3 * k, cy0 - 15 * k, x0, cy0 + 15 * k], fill=(150, 154, 160), outline=(58, 60, 64), width=k)
    im = im.resize((w // k, h // k), Image.LANCZOS)
    if outward > 0:
        im = im.transpose(Image.FLIP_LEFT_RIGHT)
    sh = Image.new("RGBA", im.size, (0, 0, 0, 0))
    sh.paste((0, 0, 0, 120), mask=im.split()[3])
    sh = sh.filter(ImageFilter.GaussianBlur(3))
    x = x_side - im.width if outward < 0 else x_side + 1
    img.alpha_composite(sh, (x + 2, int(cy - im.height / 2) + 4))
    img.alpha_composite(im, (x, int(cy - im.height / 2)))


def side_jacks(img, cy=343):
    """OUTPUT jack on the left side, INPUT jack on the right, at the height of the arrows."""
    jack(img, SIDE, cy, -1)
    jack(img, W - 1 - SIDE, cy, +1)


def lamp_glow(img, cx, cy, r=24):
    """The red light a lit lamp throws on the panel around it."""
    glow = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 40, 30, 130))
    img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(8)))


def check_lamp(img, cx, cy, ink):
    """The CHECK lamp, lit: the effect works for as long as the plugin is on the track."""
    lamp_glow(img, cx, cy)
    d = ImageDraw.Draw(img)
    centred_text(d, cx, cy - 34, "CHECK", font(15), ink)
    d.ellipse([cx - 11, cy - 9, cx + 11, cy + 13], fill=(30, 20, 10))         # the bezel's shadow
    d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(120, 124, 126))     # chrome bezel
    d.ellipse([cx - 7, cy - 7, cx + 7, cy + 7], fill=(255, 44, 30))           # the lamp, lit
    d.ellipse([cx - 4, cy - 5, cx, cy - 1], fill=(255, 225, 205))             # its shine


def arrow_label(d, x, y, text, arrow_left_of_text, f, ink):
    tw = d.textlength(text, font=f)
    if arrow_left_of_text:
        d.line([(x, y + 13), (x + 34, y + 13)], fill=ink, width=4)
        d.polygon([(x - 4, y + 13), (x + 10, y + 4), (x + 10, y + 22)], fill=ink)
        d.text((x + 44, y), text, font=f, fill=ink)
    else:
        d.text((x, y), text, font=f, fill=ink)
        ax = x + tw + 10
        d.line([(ax, y + 13), (ax + 34, y + 13)], fill=ink, width=4)
        d.polygon([(ax - 4, y + 13), (ax + 10, y + 4), (ax + 10, y + 22)], fill=ink)


def side_arrows(img, ink, y=330):
    d = ImageDraw.Draw(img)
    f = font(24)
    arrow_label(d, SIDE + 30, y, "OUTPUT", True, f, ink)
    arrow_label(d, W - SIDE - 30 - d.textlength("INPUT", font=f) - 44, y, "INPUT", False, f, ink)


def knob_names(img, knobs, size, ink, label_font=None):
    """knobs = [(name, (x, y)), ...]: the name printed under each knob's value line."""
    d = ImageDraw.Draw(img)
    f = label_font or font(26)
    for name, (x, y) in knobs:
        centred_text(d, x + size / 2, y + size + 44, name, f, ink)


# --------------------------------------------------------------------------------------------
# The knob: black ridged skirt, silver cap, white pointer
# --------------------------------------------------------------------------------------------
def knob_layers(s, shadow_colour=(20, 14, 0)):
    c = s / 2.0
    r_skirt, r_cap = s * 0.42, s * 0.25
    turn = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(turn)
    d.ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=(26, 26, 28, 255))
    for k in range(40):
        a = 2 * math.pi * k / 40
        x0, y0 = c + math.sin(a) * r_skirt * 0.80, c - math.cos(a) * r_skirt * 0.80
        x1, y1 = c + math.sin(a) * (r_skirt - 1), c - math.cos(a) * (r_skirt - 1)
        d.line([(x0, y0), (x1, y1)], fill=(52, 52, 56, 255), width=max(2, s // 120))
    d.ellipse([c - r_cap - s * 0.03, c - r_cap - s * 0.03, c + r_cap + s * 0.03, c + r_cap + s * 0.03],
              fill=(12, 12, 14, 255))
    for k in range(24):
        r = r_cap * (1 - k / 24.0)
        v = 150 + (30 if k % 2 else 0) + int(34 * k / 24)
        d.ellipse([c - r, c - r, c + r, c + r], fill=(v, v, min(255, v + 4), 255))
    d.line([(c, c - r_skirt * 0.97), (c, c - r_cap - s * 0.05)], fill=(250, 250, 250, 255), width=max(3, s // 45))
    light = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    lg = Image.new("L", (s, s), 0)
    ImageDraw.Draw(lg).ellipse([c - r_skirt, c - r_skirt * 1.3, c + r_skirt * 0.4, c + r_skirt * 0.2], fill=90)
    lg = lg.filter(ImageFilter.GaussianBlur(s / 14))
    m = Image.new("L", (s, s), 0)
    ImageDraw.Draw(m).ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=255)
    light.paste((255, 255, 255, 255), mask=ImageChops.multiply(lg, m))
    rim = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(rim).ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], outline=(0, 0, 0, 200),
                                width=max(2, s // 80))
    light.alpha_composite(rim)
    shadow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([c - r_skirt * 1.02, c - r_skirt * 0.92, c + r_skirt * 1.06, c + r_skirt * 1.12],
                                   fill=shadow_colour + (170,))
    return turn, light, shadow.filter(ImageFilter.GaussianBlur(s / 40))


def knob_frame(layers, v, size):
    turn, light, shadow = layers
    angle = -SWEEP + 2 * SWEEP * v
    frame = shadow.copy()
    frame.alpha_composite(turn.rotate(-angle, resample=Image.BICUBIC))
    frame.alpha_composite(light)
    return frame.resize((size, size), Image.LANCZOS)


def knob_strip(path, size, shadow_colour=(20, 14, 0)):
    """Writes the film strip (frame 0 = minimum); returns frame(v 0..1) for previews."""
    layers = knob_layers(size * 2, shadow_colour)
    strip = Image.new("RGBA", (size, size * FRAMES), (0, 0, 0, 0))
    for i in range(FRAMES):
        strip.paste(knob_frame(layers, i / (FRAMES - 1.0), size), (0, i * size))
    strip.save(path, optimize=True)
    return lambda v: knob_frame(layers, v, size)


def save_preview(panel_img, knobs, path):
    img = panel_img.copy()
    for frame, xy in knobs:
        img.alpha_composite(frame, xy)
    img.convert("RGB").save(path)


def plate(img, box, fill=(236, 236, 230), outline=(150, 150, 146), radius=10):
    """A light plate behind a kit control on the rubber pad, so the MPC's dark text stays readable.
    It is not on the real pedal."""
    ImageDraw.Draw(img).rounded_rectangle(box, radius=radius, fill=fill + (255,), outline=outline + (255,), width=2)
