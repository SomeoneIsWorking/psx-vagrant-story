#!/usr/bin/env python3
"""Draw the word OPTIONS for the title menu (game/ui/options_word.inc) from EB Garamond (OFL, github.com/octaviopardo/EBGaramond12).

    gen_title_options_word.py <EBGaramond[wght].ttf> <options_word.inc>

A 128x32 picture of 4-bit indices into the title's own word palette: 0 clear, 1 to 3 the dark edge, up to 15 the brightest.
"""
import sys

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT, SCALE = 128, 32, 8
CAPITAL, SMALL = 33.0, 18.8  # font sizes; the game's words stand 22 and 13 pixels tall
SQUEEZE = 0.74
BASELINE = 23


def letters(font_path):
    """The word's coverage, 0..255, at the picture's size."""
    big = Image.new("L", (WIDTH * SCALE * 2, HEIGHT * SCALE))
    draw = ImageDraw.Draw(big)
    x = 0.0
    for text, size in (("O", CAPITAL), ("PTIONS", SMALL)):
        font = ImageFont.truetype(font_path, round(size * SCALE))
        font.set_variation_by_axes([700])
        draw.text((x, BASELINE * SCALE), text, 255, font=font, anchor="ls", stroke_width=2)
        x += draw.textlength(text, font=font)
    word = big.crop((0, 0, round(x), HEIGHT * SCALE))
    width = round(x / SCALE * SQUEEZE)
    out = Image.new("L", (WIDTH, HEIGHT))
    out.paste(word.resize((width, HEIGHT), Image.LANCZOS), ((WIDTH - width) // 2, 0))
    return out


def main():
    cover = letters(sys.argv[1]).load()

    def at(x, y):
        return cover[x, y] if 0 <= x < WIDTH and 0 <= y < HEIGHT else 0

    rows = []
    for y in range(HEIGHT):
        row = ""
        for x in range(WIDTH):
            lit = at(x, y)
            shade = max(at(x - 1, y - 1), at(x - 2, y - 2), at(x - 1, y), at(x, y - 1))
            inside = min(at(x + a, y + b) for a in (-1, 0, 1) for b in (-1, 0, 1))
            if lit > 70:
                index = min(15, round(4 + 6 * lit / 255 + 4 * inside / 160))
            else:
                index = 3 if shade > 150 else 2 if shade > 80 else 1 if shade > 30 else 0
            row += f"{index:x}"
        rows.append(f'"{row}"')
    with open(sys.argv[2], "w") as out:
        out.write("// The word OPTIONS for the title menu; written by tools/gen_title_options_word.py.\n" + ",\n".join(rows) + "\n")


if __name__ == "__main__":
    main()
