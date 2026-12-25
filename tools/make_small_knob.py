# Calques des petits potards : anneau et indicateur a la meme epaisseur, a l'ecran, que ceux des gros potards.
import os, numpy as np, cv2
A = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'assets')
K = 62.0 / 37.0                                              # gros rayon / petit rayon (Layout.h)
def load(n):
    a = cv2.imread(os.path.join(A, f'knob_{n}.png'), cv2.IMREAD_UNCHANGED).astype(np.float32); a[..., :3] *= a[..., 3:] / 255; return a
def save(n, a):
    al = a[..., 3:]; a = a.copy(); a[..., :3] = np.where(al > 0, a[..., :3] * 255 / np.maximum(al, 1e-3), 0)
    cv2.imwrite(os.path.join(A, f'knob_petit_{n}.png'), np.clip(a + .5, 0, 255).astype(np.uint8))
c = 399.5; yy, xx = np.mgrid[0:800, 0:800].astype(np.float32); dx, dy = xx - c, yy - c; r = np.hypot(dx, dy)
cap, mk = load('centre'), load('indicateur')
prof = cap[400, 400:, :3].mean(1); ri = int(np.argmax(prof > 110)); ro = int(np.max(np.where(cap[400, 400:, 3] > 128)[0])) + 1     # anneau d'origine
rows = np.where(mk[:, 400, 3] > 128)[0]; mo = c - rows[0]                                                    # bord exterieur de l'indicateur
ni = ro - (ro - ri) * K; no = ni - (ri - mo) * K                                                             # nouveaux rayons
src = np.interp(r, [0, ni, ro, 600], [0, ri, ro, 600]).astype(np.float32); f = np.where(r > 1e-3, src / np.maximum(r, 1e-3), ri / ni).astype(np.float32)
for n in ('centre', 'reflet'):
    save(n, cv2.remap(load(n), (c + dx * f).astype(np.float32), (c + dy * f).astype(np.float32), cv2.INTER_LINEAR))
save('indicateur', cv2.remap(mk, (c + dx / K).astype(np.float32), ((c - mo) + (yy - (c - no)) / K).astype(np.float32), cv2.INTER_LINEAR, borderValue=(0, 0, 0, 0)))
print('anneau', ri, ro, '->', round(ni, 1), ro, ' indicateur', mo, '->', round(no, 1), 'longueur', len(rows), '->', round(len(rows) * K))
