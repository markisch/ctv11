#!/usr/bin/env python3
"""Convert a picture for FTV, Ron Lebel's program for the Color TV.

FTV 35 reads pictures in a format from Stanford.  A file consists of 36-bit
words.  Word 0 is -1, word 1 has the bits per point, here 4, and word 2 the
words per line.  The points follow from word 128 on, 9 in a word.

FTV has some habits that this program takes into account.

- Its buffer has room for 12288 words.  So a wide picture can't be high.
- It goes to a new line when it loads the last word of a line, and not after
  drawing it.  So each line has to begin with the last word of the one before.
- It draws 32 points at a time and leaves out the rest of a line.

The result is written in the format of itstar, which stores each word in five
bytes.  Pillow is needed to read the picture.
"""

import argparse
import sys

from PIL import Image, ImageEnhance, ImageOps

BUFFER_WORDS = 12288
HEADER_WORDS = 128
POINTS_PER_WORD = 9
GROUP = 32                  # points that FTV draws at a time
GROUPS_MAX = 17             # FTV starts at the second group of the 18 in a line
SCREEN_HEIGHT = 454
COLORS = 16


def words_per_line(groups):
    """The fewest words with which FTV draws so many groups in every line.
    The first line has one word less than the others, and FTV loads the next
    word before it draws a group."""
    return (groups * GROUP) // POINTS_PER_WORD + 2


def choose_size(width, height):
    """Return the largest width and height with the proportions of the picture,
    and the words per line."""
    best = None
    for groups in range(1, GROUPS_MAX + 1):
        words = words_per_line(groups)
        lines = min(SCREEN_HEIGHT, (BUFFER_WORDS - HEADER_WORDS) // words)
        scale = min(groups * GROUP / width, lines / height)
        size = max(1, int(width * scale)), max(1, int(height * scale)), words
        if best is None or size[0] * size[1] > best[0] * best[1]:
            best = size
    return best


def gray_palette():
    """Evenly spaced grays from black to white, for slots 0 to 15."""
    return [(level * 17,) * 3 for level in range(COLORS)]


def shown_grays():
    """The grays that FTV loads.  The intensity grows by 31 with each slot, and
    511 would be white."""
    return [(round(31 * level * 255 / 511),) * 3 for level in range(COLORS)]


def color_palette(image):
    """Black and the 15 colors that suit the picture best."""
    colors = image.quantize(COLORS - 1, kmeans=3).getpalette()[:3 * (COLORS - 1)]
    colors += [0] * (3 * (COLORS - 1) - len(colors))
    return [(0, 0, 0)] + [tuple(colors[i:i + 3]) for i in range(0, len(colors), 3)]


def dither(image, palette):
    """Return lines of numbers from 0 to 15, the colors of the points."""
    flat = [part for color in palette for part in color]
    carrier = Image.new('P', (1, 1))
    carrier.putpalette(flat + [0] * (768 - len(flat)))
    points = image.quantize(palette=carrier, dither=Image.Dither.FLOYDSTEINBERG).tobytes()
    # The unused places of the palette are black, like color 0.
    points = [point if point < COLORS else 0 for point in points]
    width = image.width
    return [points[i:i + width] for i in range(0, len(points), width)]


def make_words(lines, line_words):
    """Return the words of the file."""
    data = [0] * (line_words * len(lines))
    for y, line in enumerate(lines):
        start = max(0, line_words * y - 1)
        for x, point in enumerate(line):
            shift = 4 * (POINTS_PER_WORD - 1 - x % POINTS_PER_WORD)
            data[start + x // POINTS_PER_WORD] |= point << shift
    header = [(1 << 36) - 1, 4, line_words]
    return header + [0] * (HEADER_WORDS - len(header)) + data


def evacuate(words):
    """Return the words in the format of itstar."""
    return b''.join((0xF << 36 | word).to_bytes(5, 'big') for word in words)


def draw_like_ftv(words):
    """Return the lines that FTV draws, by following its loop."""
    line_words = words[2]
    lines, line, group = [], [], []
    loaded = 0              # words of the current line, as FTV counts them
    for word in words[HEADER_WORDS:]:
        loaded += 1
        if loaded == line_words:
            lines.append(line)
            loaded, line, group = 0, [], []
        elif len(group) == GROUP:
            line += group
            group = []
        for i in reversed(range(POINTS_PER_WORD)):
            if len(group) == GROUP:
                line += group
                group = []
            group.append(word >> 4 * i & 15)
    lines.append(line)
    return lines


def preview(lines, palette):
    """Return a picture of what the TV shows."""
    image = Image.new('RGB', (18 * GROUP, SCREEN_HEIGHT))
    for y, line in enumerate(lines[:SCREEN_HEIGHT]):
        for x, point in enumerate(line):
            image.putpixel((GROUP + x, y), palette[point])
    return image


def spiro_commands(palette):
    """Return the commands for SPIRO that load the palette.  SPIRO shows the
    planes inverted, so color 0 is in slot 15, which is its background."""
    def octal(color):
        return '%o' % sum(round(part * 511 / 255) << 9 * (2 - i)
                          for i, part in enumerate(color))
    pens = [f'P{COLORS - 1 - i} C{octal(palette[i])} ' for i in range(COLORS - 1, 0, -1)]
    return pens + [f'B{octal(palette[0])} ']


def load(name):
    """Read a picture upright, with black where it is transparent."""
    image = ImageOps.exif_transpose(Image.open(name)).convert('RGBA')
    black = Image.new('RGBA', image.size, 'black')
    return Image.alpha_composite(black, image).convert('RGB')


def main():
    parser = argparse.ArgumentParser(
        description="Convert a picture for FTV, a program for the Color TV on ITS.")
    parser.add_argument('picture', help='a picture in any format that Pillow reads')
    parser.add_argument('output', help='the file for itstar, such as logop/plama.1')
    parser.add_argument('-c', '--color', action='store_true',
                        help='use 16 colors, and print the commands for SPIRO that load them')
    parser.add_argument('-p', '--preview', metavar='FILE',
                        help='also save a picture of what the TV will show')
    parser.add_argument('-k', '--keep-contrast', action='store_true',
                        help='do not stretch the contrast to the full range')
    parser.add_argument('-s', '--saturation', type=float, default=1.0, metavar='FACTOR',
                        help='make the colors stronger, for example 1.5')
    options = parser.parse_args()

    try:
        image = load(options.picture)
    except OSError as error:
        sys.exit(f"ftv-picture: can't read {options.picture}: {error}")
    width, height, line_words = choose_size(*image.size)
    image = image.resize((width, height), Image.Resampling.LANCZOS)
    if not options.color:
        image = image.convert('L')
    if not options.keep_contrast:
        image = ImageOps.autocontrast(image, cutoff=1)
    image = image.convert('RGB')
    if options.color:
        image = ImageEnhance.Color(image).enhance(options.saturation)

    palette = color_palette(image) if options.color else gray_palette()
    words = make_words(dither(image, palette), line_words)
    try:
        with open(options.output, 'wb') as output:
            output.write(evacuate(words))
        if options.preview:
            shown = palette if options.color else shown_grays()
            preview(draw_like_ftv(words), shown).save(options.preview)
    except OSError as error:
        sys.exit(f"ftv-picture: can't write: {error}")
    print(f'{width} by {height} points', file=sys.stderr)
    if options.color:
        print('\n'.join(spiro_commands(palette)))


if __name__ == '__main__':
    main()
