"""The home screen icon: a skull in the pixels of an old terminal."""
import os
from PIL import Image, ImageDraw, ImageFilter
SKULL = ['...######...', '.##########.', '############', '############', '##..####..##', '##..####..##', '#####..#####', '.####..####.', '..########..', '..#.#..#.#..', '..#.#..#.#..', '............']
def draw(s=512):
    im = Image.new('RGB', (s, s), (4, 10, 6)); g = Image.new('RGB', (s, s)); d = ImageDraw.Draw(g); c = 28; x0, y0 = (s - 12 * c) // 2, 74
    for y, line in enumerate(SKULL):
        for x, ch in enumerate(line):
            if ch == '#': d.rectangle([x0 + x * c + 1, y0 + y * c + 1, x0 + x * c + c - 3, y0 + y * c + c - 3], fill=(60, 235, 110))
    d.rectangle([x0, 424, x0 + 200, 438], fill=(60, 235, 110)); d.rectangle([x0 + 220, 412, x0 + 246, 438], fill=(60, 235, 110))
    from PIL import ImageChops
    im = ImageChops.add(ImageChops.add(im, g.filter(ImageFilter.GaussianBlur(22))), g); d = ImageDraw.Draw(im)
    for y in range(0, s, 6): d.line([(0, y), (s, y)], fill=(2, 8, 4), width=1)
    return im
if __name__ == '__main__': draw().save(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'icon.png'))
