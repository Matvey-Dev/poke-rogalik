"""Generate small, hand-authored pixel textures for the forest tiles."""

from pathlib import Path
import random
import sys

from PIL import Image, ImageDraw


SIZE = 32
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("assets/textures")
OUT.mkdir(parents=True, exist_ok=True)


def save(name, image):
    image.save(OUT / f"{name}.png", optimize=True)


def grass(seed, flowers=False):
    rng = random.Random(seed)
    image = Image.new("RGB", (SIZE, SIZE), (43, 82, 54))
    draw = ImageDraw.Draw(image)
    palette = [(51, 96, 59), (61, 110, 63), (71, 119, 68),
               (79, 128, 72), (45, 91, 62)]
    for _ in range(72):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        w, h = rng.choice((1, 2, 3)), rng.choice((1, 2, 3))
        color = rng.choice(palette)
        draw.rectangle((x, y, min(31, x + w), min(31, y + h)), fill=color)
    # Short blades and tiny leaf pairs break up the repeating ground.
    for _ in range(18):
        x, y = rng.randrange(2, 30), rng.randrange(2, 30)
        draw.point((x, y), fill=(113, 158, 79))
        draw.point((x + 1, y - 1), fill=(113, 158, 79))
    if flowers:
        for x, y, color in [(7, 9, (238, 191, 111)),
                            (23, 22, (234, 133, 119))]:
            draw.point((x, y), fill=color)
            draw.point((x - 1, y), fill=(247, 224, 159))
            draw.point((x + 1, y), fill=(247, 224, 159))
            draw.point((x, y - 1), fill=(247, 224, 159))
            draw.point((x, y + 1), fill=(247, 224, 159))
    draw.line((0, 0, 31, 0), fill=(88, 137, 75))
    draw.line((0, 0, 0, 31), fill=(74, 124, 69))
    draw.line((0, 31, 31, 31), fill=(34, 69, 49))
    draw.line((31, 0, 31, 31), fill=(37, 73, 48))
    return image


def stone(seed, moss=False):
    rng = random.Random(seed)
    image = Image.new("RGB", (SIZE, SIZE), (61, 68, 57))
    draw = ImageDraw.Draw(image)
    base = rng.choice([(133, 125, 99), (145, 132, 103), (125, 122, 102)])
    draw.polygon([(2, 4), (7, 1), (27, 2), (30, 7), (29, 26),
                  (24, 30), (4, 29), (1, 24)], fill=base)
    light = tuple(min(255, c + 22) for c in base)
    shade = tuple(max(0, c - 24) for c in base)
    draw.line((3, 5, 7, 2, 27, 3), fill=light, width=2)
    draw.line((3, 5, 2, 23, 5, 27), fill=tuple(min(255, c + 11) for c in base))
    draw.line((5, 28, 24, 29, 28, 25), fill=shade, width=2)
    draw.line((29, 7, 29, 24), fill=shade)
    # A broken, stepped crack instead of a smooth vector line.
    x, y = rng.randrange(10, 20), rng.randrange(8, 15)
    draw.line((x, y, x, y + 3, x + 3, y + 3, x + 3, y + 7),
              fill=(77, 78, 66), width=1)
    for _ in range(9):
        px, py = rng.randrange(4, 28), rng.randrange(4, 28)
        draw.rectangle((px, py, px + 1, py), fill=light if rng.random() < 0.5 else shade)
    if moss:
        for x, y in [(5, 5), (21, 24), (25, 7), (9, 26)]:
            draw.rectangle((x, y, x + 2, y + 1), fill=(69, 116, 65))
            draw.point((x + 1, y - 1), fill=(104, 151, 77))
    return image


def wall(seed):
    rng = random.Random(seed)
    image = Image.new("RGB", (SIZE, SIZE), (42, 53, 49))
    draw = ImageDraw.Draw(image)
    stones = [(83, 91, 77), (94, 98, 79), (103, 101, 80),
              (77, 88, 74), (111, 106, 82)]
    blocks = [(-1, 1, 14, 11), (16, 0, 33, 10), (2, 13, 11, 24),
              (13, 12, 27, 21), (28, 12, 33, 23), (-2, 26, 13, 33),
              (15, 23, 29, 33)]
    for box in blocks:
        x0, y0, x1, y1 = box
        color = rng.choice(stones)
        draw.rectangle(box, fill=color)
        draw.line((x0, y0, x1 - 2, y0),
                  fill=tuple(min(255, c + 22) for c in color), width=2)
        draw.line((x0, y0, x0, y1 - 2),
                  fill=tuple(min(255, c + 11) for c in color))
        draw.line((x0 + 1, y1, x1, y1),
                  fill=tuple(max(0, c - 20) for c in color), width=2)
        draw.line((x1, y0 + 1, x1, y1),
                  fill=tuple(max(0, c - 17) for c in color))
    for _ in range(26):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        draw.point((x, y), fill=rng.choice([(67, 117, 65), (85, 133, 71), (54, 95, 62)]))
    return image


for index, seed in enumerate((18, 31, 47, 63)):
    save(f"grass_{index}", grass(seed, flowers=index == 2))

for index, seed in enumerate((9, 25, 42, 58)):
    save(f"path_{index}", stone(seed, moss=index in (1, 3)))

for index, seed in enumerate((11, 29, 53)):
    save(f"wall_{index}", wall(seed))

save("arena", grass(91, flowers=True))
print(f"Generated pixel tiles in {OUT.resolve()}")
