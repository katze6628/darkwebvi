"""What's in someone's wallet, drawn: papers/*.png, 256 x 256. Only needed to change them (the lettering: Caveat and
Kalam, OFL, as .ttf in $FONTS). papers.py turns the pictures into what the phone shows."""
import math, os, random
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__)); F = os.environ.get('FONTS', '/tmp/font'); S = 1024
MONO = '/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf'; SANS = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def font(n, s): return ImageFont.truetype(n if n.startswith('/') else os.path.join(F, n + '.ttf'), s)
def sheet(w, h, color, seed, folds=(), stain=0):
    """A worn piece of paper: grain, soft folds, darker edges."""
    r = random.Random(seed); im = Image.new('RGB', (w, h), color); g = Image.effect_noise((w // 3, h // 3), 26).resize((w, h), Image.BICUBIC).convert('RGB')
    im = Image.blend(im, ImageChops.multiply(im, ImageChops.add(g, Image.new('RGB', (w, h), (110, 110, 110)))), .35)
    d = ImageDraw.Draw(im, 'RGBA')
    for axis, at in folds:
        at = int(at * (w if axis == 'x' else h))
        for k, a in ((-2, 40), (-1, 60), (0, 85), (2, -60), (3, -40)):
            c = (0, 0, 0, a // 2) if a > 0 else (255, 255, 255, -a)
            d.line([(at + k * 2, 0), (at + k * 2, h)] if axis == 'x' else [(0, at + k * 2), (w, at + k * 2)], fill=c, width=3)
    if stain:
        o = Image.new('L', (w, h), 0); e = ImageDraw.Draw(o); x, y = r.randint(w // 2, w - 200), r.randint(h // 2, h - 200); e.ellipse((x, y, x + 230, y + 225), outline=110, width=16); im.paste((120, 78, 40), (0, 0), o.filter(ImageFilter.GaussianBlur(5)))
    v = Image.new('L', (w, h), 0); ImageDraw.Draw(v).rectangle((22, 22, w - 22, h - 22), fill=255); v = v.filter(ImageFilter.GaussianBlur(28))
    return Image.composite(im, ImageChops.multiply(im, Image.new('RGB', (w, h), (205, 195, 180))), v)
def lay(paper, turn):
    """On the dark of a table, a little askew, with a shadow."""
    bg = Image.new('RGB', (S, S), (17, 19, 21)); p = paper.convert('RGBA').rotate(turn, Image.BICUBIC, expand=True); at = ((S - p.width) // 2, (S - p.height) // 2)
    sh = Image.new('L', (S, S), 0); sh.paste(p.getchannel('A').point(lambda v: v * 200 // 255), (at[0] + 14, at[1] + 20)); bg.paste((0, 0, 0), (0, 0), sh.filter(ImageFilter.GaussianBlur(18))); bg.paste(p, at, p); return bg
def write(d, xy, text, f, ink, r, step=0):
    x, y = xy
    for ch in text: d.text((x, y + r.uniform(-3, 3)), ch, font=f, fill=ink); x += d.textlength(ch, font=f) + step
def licence():
    im = Image.new('RGB', (930, 590), (216, 226, 222)); d = ImageDraw.Draw(im)
    for y in range(0, 590, 9): d.line([(x, y + 7 * math.sin(x / 38 + y / 50)) for x in range(0, 931, 6)], fill=(198, 214, 210), width=2)
    d.rectangle((0, 0, 930, 96), fill=(38, 92, 104)); d.text((34, 20), 'LEONIDA', font=font(SANS, 52), fill=(236, 240, 232)); d.text((520, 32), 'DRIVER LICENSE', font=font(SANS, 38), fill=(214, 228, 222))
    d.rectangle((36, 132, 316, 492), fill=(168, 184, 188)); d.ellipse((116, 184, 236, 330), fill=(108, 122, 128)); d.pieslice((66, 344, 286, 640), 180, 360, fill=(108, 122, 128)); d.rectangle((36, 492, 316, 590), fill=(216, 226, 222))
    for y, t in ((128, 'NAME'), (268, 'BORN'), (408, 'ORGAN DONOR')): d.text((350, y), t, font=font(SANS, 26), fill=(84, 112, 116))
    d.text((350, 442), 'YES', font=font(SANS, 44), fill=(40, 52, 56)); write(d, (44, 500), 'signature on file', font('caveat-700', 58), (40, 48, 92), random.Random(1)); m = Image.new('L', im.size, 0); ImageDraw.Draw(m).rounded_rectangle((0, 0, 929, 589), 40, fill=255); im.putalpha(m); return lay(im, 0)
def receipt():
    im = sheet(560, 940, (238, 236, 228), 2, [('y', .5)]); d = ImageDraw.Draw(im); f = font(MONO, 34)
    d.text((110, 50), 'CORNER STORE', font=font(MONO, 46), fill=(50, 50, 54)); d.text((130, 116), 'TODAY  08:12', font=f, fill=(80, 80, 84))
    for i, (a, b) in enumerate([('COFFEE', '1.90'), ('SANDWICH x2', '7.00'), ('AA BATTERIES', '4.49'), ('CANDLES', '2.25'), ('CARD: BIRTHDAY', '3.50')]): d.text((44, 220 + i * 74), a, font=f, fill=(56, 56, 60)); d.text((516, 220 + i * 74), b, font=f, fill=(56, 56, 60), anchor='ra')
    d.line((44, 610, 516, 610), fill=(90, 90, 94), width=3); d.text((44, 640), 'TOTAL', font=font(MONO, 44), fill=(40, 40, 44)); d.text((516, 640), '19.14', font=font(MONO, 44), fill=(40, 40, 44), anchor='ra'); d.text((280, 790), 'SEE YOU TOMORROW!', font=f, fill=(80, 80, 84), anchor='ma'); return lay(im, -5)
def drawing():
    im = sheet(860, 800, (245, 242, 230), 3, [('x', .5), ('y', .5)]); d = ImageDraw.Draw(im); r = random.Random(5)
    def crayon(pts, c, w):
        for _ in range(5): d.line([(x + r.uniform(-4, 4), y + r.uniform(-4, 4)) for x, y in pts], fill=c, width=w, joint='curve')
    crayon([(20, 640), (240, 628), (500, 648), (840, 630)], (70, 160, 70), 12)
    crayon([(520, 630), (520, 380), (780, 380), (780, 630)], (190, 70, 60), 10); crayon([(500, 386), (650, 250), (802, 386)], (190, 70, 60), 10); crayon([(620, 630), (620, 500), (690, 500), (690, 630)], (90, 70, 50), 9)
    crayon([(100 + 62 * math.cos(a / 6), 110 + 62 * math.sin(a / 6)) for a in range(40)], (240, 180, 30), 12)
    for a in range(0, 360, 45): crayon([(100 + 82 * math.cos(math.radians(a)), 110 + 82 * math.sin(math.radians(a))), (100 + 118 * math.cos(math.radians(a)), 110 + 118 * math.sin(math.radians(a)))], (240, 180, 30), 9)
    for x, h, c in ((180, 230, (50, 90, 180)), (330, 130, (200, 70, 140))):
        y = 630 - h; q = h / 230; crayon([(x + 40 * q * math.cos(a / 5), y - 30 * q + 40 * q * math.sin(a / 5)) for a in range(33)], (60, 50, 50), 8); crayon([(x, y + 10 * q), (x, y + 140 * q)], c, 11); crayon([(x - 42 * q, 630), (x, y + 140 * q), (x + 42 * q, 630)], c, 10)
        crayon([(x - 64 * q, y + 50 * q), (x, y + 40 * q), (x + 64 * q, y + 66 * q)], c, 9); crayon([(x - 15 * q, y - 22 * q), (x, y - 12 * q), (x + 15 * q, y - 22 * q)], (60, 50, 50), 5)
    crayon([(244, 474), (290, 520)], (60, 50, 50), 7); write(d, (200, 660), 'ME AND YOU', font('kalam-700', 96), (60, 70, 170), r, 6); return lay(im, 4)
def shopping():
    im = sheet(640, 900, (250, 236, 160), 4, [('y', .33), ('y', .66)], 1); d = ImageDraw.Draw(im); r = random.Random(8); f = font('caveat-700', 94)
    for i, t in enumerate(['milk', 'the good bread', 'lightbulbs!!', 'dog food', 'something nice', '   for you']): write(d, (58, 60 + i * 124), t, f, (44, 50, 96), r)
    d.line((52, 122, 200, 112), fill=(44, 50, 96), width=6); d.line((52, 250, 470, 238), fill=(44, 50, 96), width=6); return lay(im, 6)
def strip():
    im = Image.new('RGB', (400, 960), (226, 222, 212)); r = random.Random(3)
    for i in range(3):
        c = Image.new('RGB', (344, 286), (112, 104, 98)); d = ImageDraw.Draw(c); lean = (0, 18, -14)[i]
        for x, s, sk in ((112 + lean, 1.0, (54, 48, 46)), (232 + lean, .94, (74, 66, 62))):
            d.ellipse((x - 54 * s, 78 - lean, x + 54 * s, 78 - lean + 138 * s), fill=sk); d.pieslice((x - 96 * s, 200, x + 96 * s, 400), 180, 360, fill=sk)
            d.arc((x - 24, 142 - lean, x + 24, 182 - lean), 15, 165, fill=(196, 188, 180), width=6)
        if i == 2: d.line((232, 210, 262, 96), fill=(74, 66, 62), width=20); d.line((262, 100, 254, 62), fill=(74, 66, 62), width=9); d.line((266, 100, 284, 66), fill=(74, 66, 62), width=9)
        c = c.filter(ImageFilter.GaussianBlur(2.4)); c = Image.blend(c, Image.effect_noise(c.size, 50).convert('RGB'), .12); im.paste(c, (28, 28 + i * 308))
    d = ImageDraw.Draw(im); d.line((0, 700, 60, 690), fill=(240, 236, 226), width=4); return lay(im, -7)
def tickets():
    im = Image.new('RGBA', (900, 640), (0, 0, 0, 0))
    for k, (x, y, t) in enumerate(((10, 30, 5), (30, 190, -4))):
        p = sheet(820, 330, (226, 150, 96) if not k else (232, 160, 104), 6 + k); d = ImageDraw.Draw(p); d.text((60, 46), 'SATURDAY', font=font(SANS, 84), fill=(70, 34, 24)); d.text((62, 160), 'DOORS 7 PM   ADMIT ONE', font=font(MONO, 38), fill=(84, 44, 30)); d.text((62, 224), 'ROW F   SEAT %d' % (11 + k), font=font(MONO, 46), fill=(70, 34, 24))
        for q in range(0, 330, 22): d.line((690, q, 690, q + 11), fill=(120, 66, 44), width=5)
        q = p.convert('RGBA').rotate(t, Image.BICUBIC, expand=True); im.alpha_composite(q, (x, y))
    return lay(im, 0)
if __name__ == '__main__':
    random.seed(1)
    for f in (licence, receipt, drawing, shopping, strip, tickets): f().resize((256, 256), Image.LANCZOS).save(os.path.join(HERE, f.__name__ + '.png'))
