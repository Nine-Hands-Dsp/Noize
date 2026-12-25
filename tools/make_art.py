"""NOIZE (NINE HANDS | DSP) : fond 2350 x 1800 px (repere 1175 x 900 unites), pedale double plein cadre.
Transparent seulement autour des jacks et des coins. Lumiere : haut gauche, 45 deg.
Encre noire dechiree en bandes decalees (glitch) sur poudre jaune acide.
Les textes, graduations et logos sont vectoriels (dessines par l'editeur ; ici seulement dans l'apercu).
Usage : python3 tools/make_art.py  -> assets/background.png + design/preview.png"""
import os, sys, math, io
import numpy as np, cv2, cairocffi as cairo
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photo_controls as pc, toggle_photo as tp
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); A = os.path.join(ROOT, 'assets')
U = 2; W, H = 1175, 900; PW, PH = W * U, H * U
ACID = np.array([200, 211, 30], np.float32); INK = np.array([19, 19, 21], np.float32); RED = (1.0, 0.16, 0.13)
JW = 14.5; BODY = (JW, 0, W - JW, H); BR = 30.0
BIG = [(190, 232), (455, 232), (720, 232), (985, 232)]; RB = 62.0
SMALL = [(190, 432), (388, 432), (787, 432), (985, 432)]; RS = 37.0
TOG = (587.5, 438); FS = [(252, 718), (923, 718)]; FLAT = 112.0; JY = 452.0
PILL = (387.5, 38, 787.5, 76)

def surf(draw):
    s = cairo.ImageSurface(cairo.FORMAT_A8, PW, PH); c = cairo.Context(s); c.scale(U, U); draw(c)
    s.flush(); return np.frombuffer(bytes(s.get_data()), np.uint8).reshape(PH, s.get_stride())[:, :PW].astype(np.float32) / 255
def rrect(c, x0, y0, x1, y1, r):
    c.new_sub_path(); c.arc(x1 - r, y0 + r, r, -math.pi / 2, 0); c.arc(x1 - r, y1 - r, r, 0, math.pi / 2)
    c.arc(x0 + r, y1 - r, r, math.pi / 2, math.pi); c.arc(x0 + r, y0 + r, r, math.pi, 1.5 * math.pi); c.close_path()
G = lambda a, s: cv2.GaussianBlur(a, (0, 0), s)
def glitch(c):
    rng = np.random.default_rng(23); c.set_source_rgba(1, 1, 1, 1)
    c.rectangle(0, 590, W, H - 590); c.fill(); y = 522.0
    while y < 590:
        h = float(rng.choice([2, 3, 5, 7, 10, 14], p=[.2, .2, .2, .18, .14, .08])); t = (y - 522) / 68
        n = rng.integers(1, 4); cover = 0.10 + 0.95 * t ** 0.8
        if rng.random() < 0.35 + 0.65 * t:
            for _ in range(n):
                w = W * cover * rng.uniform(.35, 1.1) / n ** .5; side = rng.random()
                x = -5 if side < .33 else W - w + 5 if side < .66 else rng.uniform(0, W - w)
                c.rectangle(round(x), round(y), round(w), h); c.fill()
        y += h + (0 if rng.random() < .35 + .5 * t else rng.choice([1.5, 3, 5]))

def enclosure():
    body = surf(lambda c: (rrect(c, *BODY, BR), c.fill()))
    pad = 60; d = cv2.distanceTransform((np.pad(body, pad) > .5).astype(np.uint8), cv2.DIST_L2, 5)[pad:-pad, pad:-pad] / U
    bev = 13.0; t = np.clip(d / bev, 0, 1); hp = G(np.sqrt(np.clip(1 - (1 - t) ** 2, 0, 1)) * bev, 1.6)
    gx = np.clip(cv2.Sobel(hp, cv2.CV_32F, 1, 0) / 8 * U, -3, 3); gy = np.clip(cv2.Sobel(hp, cv2.CV_32F, 0, 1) / 8 * U, -3, 3)
    nn = np.sqrt(gx * gx + gy * gy + 1); L = (-.5, -.5, .7071); shade = (-gx * L[0] - gy * L[1] + L[2]) / nn / L[2]
    hz = L[2] + 1; hn = math.sqrt(.5 + hz * hz); spec = np.clip((-gx * L[0] - gy * L[1] + hz) / nn / hn, 0, 1) ** 26 * (t < .995) * 60
    ink = surf(glitch)
    rng = np.random.default_rng(4); n = rng.normal(0, 1, (PH, PW)).astype(np.float32)
    # encre legerement usee sur ses bords
    wear = G(n, 1.1); wear /= wear.std(); ink = np.clip(ink - np.clip(wear - 3.4, 0, 1) * .35, 0, 1)
    relief = G(n, .8) + .55 * G(rng.normal(0, 1, (PH, PW)).astype(np.float32), 1.5); relief /= relief.std()
    rl = -(cv2.Sobel(relief, cv2.CV_32F, 1, 0) + cv2.Sobel(relief, cv2.CV_32F, 0, 1)); rl = -rl / rl.std() * -1
    yy, xx = np.mgrid[0:PH, 0:PW].astype(np.float32); s = (xx / PW + yy / PH)
    gain = 1.10 - .12 * s; band = 11 * np.exp(-((s - .62) / .24) ** 2)
    col = ACID[None, None] * (1 - ink[..., None]) + INK[None, None] * ink[..., None]
    grain = rl * (3.0 * (1 - ink) + 1.5 * ink)
    img = col * (gain * np.clip(shade, .22, 1.9))[..., None] + (band * (1 - .45 * ink) + spec + grain)[..., None]
    # epaisseur de l'encre : filet clair / sombre a 45 deg
    e = G(ink, .8); edge = cv2.Sobel(e, cv2.CV_32F, 1, 0) + cv2.Sobel(e, cv2.CV_32F, 0, 1); img += (np.clip(edge, 0, 3) * 5)[..., None]
    return np.clip(img, 0, 255), body, ink

def ao(img, mask, r_soft, off, k, amb=.35, under=False):
    sh = np.clip(G(np.roll(mask, (int(off * U), int(off * U)), (0, 1)), r_soft * U) * k + G(mask, r_soft * 1.7 * U) * amb, 0, .88) * (1 - mask)
    if under: sh = np.maximum(sh, G(mask, .8) * .93)               # sous le potard : noir, aucun lisere de facade au bord
    img *= (1 - sh)[..., None]
def disc(p, r): return surf(lambda c: (c.arc(p[0], p[1], r, 0, 2 * math.pi), c.fill()))
def paste(img, spr, cx, cy):
    h, w = spr.shape[:2]; x, y = int(round(cx * U - w / 2)), int(round(cy * U - h / 2)); a = spr[..., 3:4] / 255
    img[y:y + h, x:x + w] = img[y:y + h, x:x + w] * (1 - a) + spr[..., :3] * a

def background():
    img, body, ink = enclosure()
    for p in BIG: ao(img, disc(p, RB), 9, 9, .62, under=True)
    for p in SMALL: ao(img, disc(p, RS), 6, 6, .62, under=True)
    # pastille de presets encastree
    m = surf(lambda c: (rrect(c, PILL[0] - 3, PILL[1] - 3, PILL[2] + 3, PILL[3] + 3, 22), c.fill())); inn = surf(lambda c: (rrect(c, *PILL, 19), c.fill()))
    yy = np.linspace(0, 1, PH, dtype=np.float32)[:, None]; rim = np.clip(m - inn, 0, 1)
    lit = np.clip((np.mgrid[0:PH, 0:PW][0] / U - PILL[1]) / 38, 0, 1).astype(np.float32)
    img = img * (1 - m)[..., None] + (rim * (28 + 95 * lit) + inn * (9 + 9 * (1 - lit)))[..., None]
    for p in FS:
        spr, _, _, _ = pc.footswitch_sprite(FLAT, U, pad=1.9); paste(img, spr, *p)
    jl, jw, jh = pc.jack_sprite(72, U, -1, 4 / 3); jr, _, _ = pc.jack_sprite(72, U, 1, 4 / 3)   # embase entiere (ecrou + rondelle), face coupee juste sous l'arete
    out = np.zeros((PH, PW, 4), np.float32); y = int(JY * U - jl.shape[0] / 2)
    out[y:y + jl.shape[0], 0:jl.shape[1]] = jl; out[y:y + jr.shape[0], PW - jr.shape[1]:] = jr
    a = body[..., None]; out[..., :3] = out[..., :3] * (1 - a) + img * a; out[..., 3:] = np.maximum(out[..., 3:], a * 255)
    return np.clip(out, 0, 255).astype(np.uint8)

if __name__ == '__main__':
    bg = background(); Image.fromarray(bg, 'RGBA').save(os.path.join(A, 'background.png')); print(bg.shape)
    fr = [np.asarray(f) for f in tp.aligned_frames(27, 100, 4)]; Image.fromarray(np.vstack(fr).astype(np.uint8), 'RGBA').save(os.path.join(A, 'toggle_strip.png'))
    _, refl, sz, br = pc.footswitch_sprite(FLAT, 4, pad=1.9); a = refl.copy(); yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]].astype(np.float32); n = a.shape[0]
    rr = np.hypot(xx - n / 2, yy - n / 2) / 4; src = np.asarray(Image.open(os.path.join(ROOT, 'assets', 'kit', 'footswitch_photo.png')).convert('RGBA')).astype(np.float32)
    k = FLAT * 4 / pc.FS_FLATS_PX; rgb, al = pc._place(src, pc.FS_C, k, n); fall = np.clip(1 - (rr - br) / (FLAT * .62 - br), 0, 1) ** 1.4 * (rr > br * 1.02)
    Image.fromarray(np.dstack([np.full((n, n), 215.), np.full((n, n), 226.), np.full((n, n), 33.), al * fall * (.35 + .65 * rgb.mean(2) / 255) * 255 * .6]).astype(np.uint8), 'RGBA').save(os.path.join(A, 'fs_refl.png')); print('fs', sz, br)
