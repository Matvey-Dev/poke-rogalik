"""Generate softly shaded, high-resolution natural textures for the forest."""

from pathlib import Path
import random
import sys

from PIL import Image, ImageDraw, ImageFilter


SIZE = 256
OUT = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("assets/textures")
OUT.mkdir(parents=True, exist_ok=True)


def noise(seed, cells):
    rng = random.Random(seed)
    grid = Image.new("L", (cells + 1, cells + 1))
    pixels = grid.load()
    for y in range(cells):
        for x in range(cells):
            pixels[x, y] = rng.randrange(256)
    for i in range(cells):
        pixels[cells, i] = pixels[0, i]
        pixels[i, cells] = pixels[i, 0]
    pixels[cells, cells] = pixels[0, 0]
    return grid.resize((SIZE + 1, SIZE + 1), Image.Resampling.BICUBIC).crop(
        (0, 0, SIZE, SIZE)
    )


def surface(seed, base, spread):
    low = noise(seed, 5).load()
    middle = noise(seed + 101, 19).load()
    fine = noise(seed + 307, 67).load()
    grain = noise(seed + 809, 211).load()
    image = Image.new("RGB", (SIZE, SIZE))
    pixels = image.load()
    for y in range(SIZE):
        for x in range(SIZE):
            variation = ((low[x, y] - 128) * 0.48
                         + (middle[x, y] - 128) * 0.27
                         + (fine[x, y] - 128) * 0.17
                         + (grain[x, y] - 128) * 0.08)
            value = variation * spread / 128.0
            pixels[x, y] = tuple(
                max(0, min(255, int(channel + value))) for channel in base
            )
    return image


def grass(seed, tint=0):
    rng = random.Random(seed)
    bases = [(54, 91, 56), (60, 96, 59), (50, 88, 59), (66, 99, 61)]
    image = surface(seed, bases[tint % len(bases)], 28)
    draw = ImageDraw.Draw(image)
    colors = [(36, 73, 45), (43, 82, 49), (72, 111, 62),
              (83, 118, 67), (98, 127, 70)]

    def wrapped_line(x, y, end_x, end_y, color, width):
        for shift_x in (-SIZE, 0, SIZE):
            for shift_y in (-SIZE, 0, SIZE):
                if (-4 <= x + shift_x <= SIZE + 4
                        and -4 <= y + shift_y <= SIZE + 4):
                    draw.line((x + shift_x, y + shift_y,
                               end_x + shift_x, end_y + shift_y),
                              fill=color, width=width)

    for _ in range(1250):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        length = rng.randrange(3, 10)
        lean = rng.randrange(-4, 5)
        wrapped_line(x, y, x + lean, y - length,
                     rng.choice(colors), rng.choice((1, 1, 1, 2)))
    for _ in range(90):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        draw.ellipse((x - 1, y - 1, x + 1, y + 1),
                     fill=rng.choice(((126, 137, 79), (111, 125, 70), (77, 104, 60))))
    return image.filter(ImageFilter.GaussianBlur(0.35))


def soil(seed, base=(112, 99, 76)):
    rng = random.Random(seed)
    image = surface(seed, base, 32)
    draw = ImageDraw.Draw(image)
    pebbles = [(83, 79, 67), (132, 119, 91), (145, 130, 100),
               (96, 91, 76), (124, 112, 88)]
    for _ in range(950):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        radius = rng.choice((1, 1, 2, 2, 3))
        color = rng.choice(pebbles)
        draw.ellipse((x - radius, y - radius // 2,
                      x + radius, y + radius // 2 + 1), fill=color)
        if radius > 1:
            draw.point((x, y - 1), fill=(min(255, color[0] + 14),
                                         min(255, color[1] + 14),
                                         min(255, color[2] + 12)))
    return image.filter(ImageFilter.GaussianBlur(0.28))


def stone(seed, moss=False):
    rng = random.Random(seed)
    image = surface(seed, (112, 111, 96), 31)
    draw = ImageDraw.Draw(image)
    for _ in range(90):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        length = rng.randrange(5, 28)
        shade = rng.randrange(-14, 17)
        color = (max(0, 112 + shade), max(0, 109 + shade), max(0, 92 + shade))
        draw.line((x, y, x + length, y + rng.randrange(-4, 5)), fill=color,
                  width=rng.choice((1, 2, 3)))
    if moss:
        overlay = Image.new("RGBA", image.size, (0, 0, 0, 0))
        moss_draw = ImageDraw.Draw(overlay)
        for _ in range(70):
            x, y = rng.randrange(SIZE), rng.randrange(SIZE)
            r = rng.randrange(2, 13)
            moss_draw.ellipse((x - r, y - r // 2, x + r, y + r // 2),
                              fill=(57, 91, 54, rng.randrange(25, 100)))
        image = Image.alpha_composite(image.convert("RGBA"), overlay).convert("RGB")
    return image.filter(ImageFilter.GaussianBlur(0.4))


for index, seed in enumerate((18, 31, 47, 63)):
    grass(seed, index).save(OUT / f"grass_real_{index}.png", optimize=True)

for index, seed in enumerate((9, 25, 42, 58)):
    soil(seed, (108 + index * 2, 98 + index, 76 + index)).save(
        OUT / f"path_real_{index}.png", optimize=True
    )

for index, seed in enumerate((11, 29, 53)):
    stone(seed, moss=index != 1).save(OUT / f"wall_real_{index}.png", optimize=True)

grass_image = grass(91, 0)
soil_image = soil(93, (105, 94, 72))
blend = noise(117, 5).filter(ImageFilter.GaussianBlur(18)).point(
    lambda value: max(0, min(255, int((value - 80) * 2.7)))
)
Image.composite(soil_image, grass_image, blend).save(
    OUT / "arena_real.png", optimize=True
)
print(f"Generated natural environment textures in {OUT.resolve()}")
