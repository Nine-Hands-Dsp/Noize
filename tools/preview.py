"""Apercu complet : fond + potards en calques + inscriptions vectorielles + halos (meme rendu que l'editeur)."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_art import *
from PIL import ImageFont
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
FD = '/usr/share/fonts/truetype/google-fonts/'
class CP(BasePen):
    def __init__(s, g, c): super().__init__(g); s.c = c
    def _moveTo(s, p): s.c.move_to(p[0], -p[1])
    def _lineTo(s, p): s.c.line_to(p[0], -p[1])
    def _curveToOne(s, a, b, d): s.c.curve_to(a[0], -a[1], b[0], -b[1], d[0], -d[1])
    def _closePath(s): s.c.close_path()
F = {k: TTFont(FD + v) for k, v in dict(b='Poppins-Bold.ttf', m='Poppins-Medium.ttf', a='ofl/anton/Anton-Regular.ttf').items()}
def width(t, f, em, tr): gs = F[f].getGlyphSet(); cm = F[f].getBestCmap(); u = F[f]['head'].unitsPerEm; return sum(gs[cm[ord(c)]].width * em / u for c in t) + tr * em * (len(t) - 1)
def text(c, t, x, y, em, f='b', tr=.06, anchor=0):
    gs = F[f].getGlyphSet(); cm = F[f].getBestCmap(); u = F[f]['head'].unitsPerEm; cap = getattr(F[f]['OS/2'], 'sCapHeight', .7 * u) * em / u
    x -= width(t, f, em, tr) * (.5 if anchor == 0 else 0)
    for ch in t:
        g = gs[cm[ord(ch)]]; c.save(); c.translate(x, y + cap / 2); c.scale(em / u); g.draw(CP(gs, c)); c.restore(); x += g.width * em / u + tr * em
SL = [(0, .20, 0), (.20, .265, 13), (.265, .50, -2), (.50, .545, -24), (.545, .74, 2), (.74, .80, 17), (.80, 1, 0)]
def noize(c, cx, cy, em, col, dx=0):
    h = em * .92; top = cy - h / 2
    for a, b, o in SL:
        c.save(); c.rectangle(0, top + a * h, W, (b - a) * h + .15); c.clip(); c.set_source_rgb(*col); text(c, 'NOIZE', cx + o + dx * (1 if o > 0 else -1), cy, em, 'a', .05); c.fill(); c.restore()
def knob(img, p, r, v):
    sz = int(round(2 * r * 800 / 793 * U)); a = -135 + 270 * v; L_ = [Image.open(os.path.join(A, f'knob_{n}.png')).convert('RGBA') for n in ('couronne', 'centre', 'indicateur')]
    s = Image.new('RGBA', (800, 800)); [s.alpha_composite(i.resize((800, 800))) for i in L_]; s = s.rotate(-a, Image.BICUBIC); s.alpha_composite(Image.open(os.path.join(A, 'knob_reflet.png')).convert('RGBA'))
    paste(img, np.asarray(s.resize((sz, sz), Image.LANCZOS)).astype(np.float32), *p)
HALO = (215 / 255, 226 / 255, 33 / 255)
def ring(c, p, lvl, r):
    R = r * 1.0775; w = r * .0674
    for k in np.arange(20, 2.9, -1.5): c.set_source_rgba(*HALO, .075 * lvl); c.set_line_width(k * R / 33.2); c.arc(*p, R, 0, 7); c.stroke()
    for ww, al, co in ((w, .85, HALO), (w * .42, .9, (.97, 1, .72))): c.set_source_rgba(*co, al * lvl); c.set_line_width(ww); c.arc(*p, R, 0, 7); c.stroke()
def main(active=1, name='Alpha Panic', vals=(.62, .55, .4, .3), sm=(.5, .25, 1, .5), out='preview.png'):
    bgf = np.asarray(Image.open(os.path.join(A, 'background.png'))).astype(np.float32); img = bgf[..., :3].copy()
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, PW, PH); c = cairo.Context(s); c.scale(U, U); K = (.075, .075, .08); Y = (.84, .90, .12)
    c.set_source_rgb(*K)
    for p, t in zip(BIG, ('PANIC', 'CHAOS', 'SPEED', 'RISE')): text(c, t, p[0], p[1] - RB - 38, 27, 'b', .09); c.fill()
    for p, t in zip(SMALL, ('INPUT', 'GATE', 'BLEND', 'OUTPUT')): text(c, t, p[0], p[1] - RS - 27, 17, 'b', .08); c.fill()
    for P, r, l, w in ((BIG, RB, 9, 2.6), (SMALL, RS, 6, 2)):
        for p in P:
            for i in range(11):
                a = math.radians(-135 + 27 * i); e = l * (1.5 if i in (0, 5, 10) else 1); c.set_line_width(w); c.move_to(p[0] + (r + 7) * math.sin(a), p[1] - (r + 7) * math.cos(a)); c.line_to(p[0] + (r + 7 + e) * math.sin(a), p[1] - (r + 7 + e) * math.cos(a)); c.stroke()
    text(c, 'LATCH', TOG[0], TOG[1] - 52, 14, 'b', .08); c.fill(); text(c, 'HOLD', TOG[0], TOG[1] + 58, 14, 'b', .08); c.fill()
    text(c, 'OUT', 42, JY, 13, 'b', .06); c.fill(); text(c, 'IN', W - 40, JY, 13, 'b', .06); c.fill()
    noize(c, W / 2, 668, 142, RED, 3); noize(c, W / 2, 668, 142, Y)
    c.set_source_rgb(*Y); text(c, 'CHAOTIC OCTAVE SHIFTER', W / 2, 766, 14.5, 'm', .2); c.fill()
    for p, t in zip(FS, ('+1 OCTAVE', '+2 OCTAVE')): text(c, t, p[0], p[1] + 90, 16, 'b', .1); c.fill()
    c.set_source_rgb(.93, .93, .93); text(c, name, W / 2, 57, 23, 'm', 0); c.fill()
    for sg, x in ((-1, PILL[0] + 20), (1, PILL[2] - 20)): c.set_source_rgba(1, 1, 1, .6); c.move_to(x + sg * 5.5, 57); c.line_to(x - sg * 4.5, 51); c.line_to(x - sg * 4.5, 63); c.close_path(); c.fill()
    def comp():
        nonlocal img
        s.flush(); q = np.frombuffer(bytes(s.get_data()), np.uint8).reshape(PH, PW, 4).astype(np.float32); img = img * (1 - q[..., 3:] / 255) + q[..., 2::-1]
    comp(); c.set_operator(cairo.OPERATOR_CLEAR); c.paint(); c.set_operator(cairo.OPERATOR_OVER)
    for p, v in zip(BIG, vals): knob(img, p, RB, v)
    for p, v in zip(SMALL, sm): knob(img, p, RS, v)
    fr = tp.aligned_frames(27, 100, U) if hasattr(tp, 'aligned_frames') else tp.frames(27, 100, U); paste(img, np.asarray(fr[2]).astype(np.float32), *TOG)
    br = pc.FS_BTN_PX * FLAT / pc.FS_FLATS_PX
    if active: ring(c, FS[active - 1], 1, br)
    comp()
    from playwright.sync_api import sync_playwright
    svg = open(os.path.join(A, 'NineHandsLogoWhite.svg')).read()
    with sync_playwright() as pw:
        b = pw.chromium.launch(); pg = b.new_page(viewport=dict(width=420, height=60)); pg.set_content('<style>*{margin:0}svg{width:420px;display:block}</style>' + svg[svg.index('<svg'):]); raw = pg.locator('svg').first.screenshot(omit_background=True); b.close()
    import io; lg = Image.open(io.BytesIO(raw)).convert('RGBA'); paste(img, np.asarray(lg).astype(np.float32), W / 2, 845)
    a = bgf[..., 3:]; r = np.dstack([np.clip(img, 0, 255), a]); r[..., :3] = np.where(a > 0, r[..., :3], 0)
    im = Image.fromarray(r.astype(np.uint8), 'RGBA'); base = Image.new('RGBA', im.size, (34, 35, 38, 255)); base.alpha_composite(im); base.convert('RGB').save(os.path.join(ROOT, 'design', out)); return base
if __name__ == '__main__': main()
