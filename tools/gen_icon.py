"""Generate the XiaoLiuRen app icon: a 3x3 palace grid with the centre palace lit."""
import math
import os
from PIL import Image, ImageDraw

OUT = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(OUT)


def rounded_mask(size, radius):
    m = Image.new("L", (size, size), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, size - 1, size - 1], radius=radius, fill=255)
    return m


def vertical_gradient(size, top, bottom):
    img = Image.new("RGB", (size, size))
    d = ImageDraw.Draw(img)
    for y in range(size):
        t = y / (size - 1)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3))
        d.line([(0, y), (size - 1, y)], fill=c)
    return img


def radial_glow(size, center, radius, color):
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    px = img.load()
    cx, cy = center
    for y in range(size):
        for x in range(size):
            dist = math.hypot(x - cx, y - cy)
            if dist < radius:
                a = int(color[3] * (1 - dist / radius) ** 2)
                px[x, y] = (color[0], color[1], color[2], a)
    return img


def draw_icon(size, with_background=True):
    s = size
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))

    if with_background:
        bg = vertical_gradient(s, (26, 31, 58), (44, 27, 52)).convert("RGBA")
        bg.putalpha(rounded_mask(s, int(s * 0.21)))
        img = Image.alpha_composite(img, bg)
        img = Image.alpha_composite(img, radial_glow(s, (int(s * 0.5), int(s * 0.68)),
                                                     int(s * 0.55), (216, 72, 60, 120)))

    d = ImageDraw.Draw(img)

    if with_background:
        inset = int(s * 0.045)
        d.rounded_rectangle([inset, inset, s - inset, s - inset],
                            radius=int(s * 0.19), outline=(201, 164, 92, 150),
                            width=max(2, int(s * 0.007)))

    total = s * (0.56 if with_background else 0.64)
    gap = total * 0.06
    cell = (total - 2 * gap) / 3
    x0 = (s - total) / 2
    y0 = (s - total) / 2

    for row in range(3):
        for col in range(3):
            x = x0 + col * (cell + gap)
            y = y0 + row * (cell + gap)
            box = [x, y, x + cell, y + cell]
            if row == 1 and col == 1:
                d.rounded_rectangle(box, radius=cell * 0.22, fill=(210, 75, 63, 255))
                inner = [x + cell * 0.24, y + cell * 0.24,
                         x + cell * 0.76, y + cell * 0.76]
                d.rounded_rectangle(inner, radius=cell * 0.12, fill=(245, 240, 230, 255))
            else:
                d.rounded_rectangle(box, radius=cell * 0.22, fill=(240, 238, 232, 235))
    return img


def main():
    icons_dir = os.path.join(ROOT, "icons")
    res_dir = os.path.join(ROOT, "android", "res")
    os.makedirs(icons_dir, exist_ok=True)

    master = draw_icon(1024)
    master.save(os.path.join(icons_dir, "app.png"))

    # Windows .ico (multi-resolution)
    sizes = [16, 24, 32, 48, 64, 128, 256]
    master.save(os.path.join(icons_dir, "app.ico"), format="ICO",
                sizes=[(n, n) for n in sizes])

    # Android legacy launcher icons
    densities = {"mdpi": 48, "hdpi": 72, "xhdpi": 96, "xxhdpi": 144, "xxxhdpi": 192}
    for name, px in densities.items():
        folder = os.path.join(res_dir, "mipmap-" + name)
        os.makedirs(folder, exist_ok=True)
        master.resize((px, px), Image.LANCZOS).save(os.path.join(folder, "ic_launcher.png"))

    # Android adaptive icon: solid background + transparent foreground in the safe zone
    fg_master = draw_icon(1024, with_background=False)
    for name, px in densities.items():
        folder = os.path.join(res_dir, "mipmap-" + name)
        # foreground bitmap is 1.5x the legacy icon size (108dp equivalent)
        fg_px = int(px * 2.25)
        fg_master.resize((fg_px, fg_px), Image.LANCZOS).save(
            os.path.join(folder, "ic_launcher_foreground.png"))
    print("icons written to", icons_dir, "and", res_dir)


if __name__ == "__main__":
    main()
