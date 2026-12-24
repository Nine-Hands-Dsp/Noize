"""Notice Noize (francais uniquement), couverture noire minimale. Usage : python3 tools/manual.py"""
import os, re, io
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.utils import ImageReader
from reportlab.platypus import BaseDocTemplate, PageTemplate, NextPageTemplate, Frame, Paragraph, Spacer, Image as RL, Table, TableStyle, PageBreak, KeepTogether
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); FD = os.path.join(R, 'tools', 'manual_fonts')
V = re.search(r'project\(Noize VERSION ([\d.]+)', open(os.path.join(R, 'CMakeLists.txt')).read())[1]; OUT = os.path.join(R, 'docs', f'Noize_Notice_FR_v{V}.pdf')
for n, f in dict(Pop='Poppins-Regular', PopM='Poppins-Medium', PopB='Poppins-Bold', Title='BarlowCondensed-ExtraBold').items(): pdfmetrics.registerFont(TTFont(n, os.path.join(FD, f + '.ttf')))
ACC, ACCD, DARK, GREY, LIGHT = [colors.HexColor(c) for c in ('#D6E61F', '#7C8700', '#1A1A1C', '#66665F', '#F4F7D6')]
src = Image.open(os.path.join(R, 'design', 'shots', 'n_main.png')).convert('RGB'); k = src.height / 900
def buf(im, fmt='PNG', **kw): b = io.BytesIO(); im.save(b, fmt, **kw); b.seek(0); return b
# capture annotee
ann = src.copy(); d = ImageDraw.Draw(ann); fnt = ImageFont.truetype(os.path.join(FD, 'Poppins-Bold.ttf'), int(18 * k))
for n, x, y in [(1, 362, 57), (2, 108, 168), (3, 373, 168), (4, 638, 168), (5, 903, 168), (6, 128, 388), (7, 326, 388), (8, 530, 438), (9, 725, 388), (10, 923, 388), (11, 160, 772), (12, 831, 772), (13, 540, 806)]:
    r = 16 * k; x *= k; y *= k; d.ellipse((x - r, y - r, x + r, y + r), fill='white', outline=(20, 20, 22), width=int(2.5 * k)); d.text((x, y), str(n), font=fnt, fill=(20, 20, 22), anchor='mm')
def cover_image():
    a = Image.open(os.path.join(R, 'assets', 'background.png')).split()[3].resize(src.size, Image.LANCZOS); cut = Image.new('RGBA', src.size); cut.paste(src, (0, 0), a)
    w, h = cut.size; pad = int(w * .16); c = Image.new('RGBA', (w + 2 * pad, pad + int(h * 1.22)), (0, 0, 0, 255)); yy, xx = np.mgrid[0:c.height, 0:c.width].astype(np.float32)
    g = np.exp(-(((xx - c.width / 2) / (w * .6)) ** 2 + ((yy - pad - h * .45) / (h * .5)) ** 2)) * 26 * np.clip(np.minimum.reduce([xx, c.width - 1 - xx, yy, c.height - 1 - yy]) / (pad * .9), 0, 1) ** 2
    c = Image.fromarray(np.dstack([g * .84, g * .9, g * .12, np.full_like(g, 255)]).astype(np.uint8), 'RGBA')
    f = np.asarray(cut.transpose(Image.FLIP_TOP_BOTTOM)).astype(np.float32).copy(); f[..., 3] *= (np.clip(1 - np.arange(h) / (h * .2), 0, 1) ** 1.6 * .2)[:, None]
    f = Image.fromarray(f.astype(np.uint8), 'RGBA').crop((0, 0, w, c.height - pad - h - 6)); c.alpha_composite(f, (pad, pad + h + 6)); c.alpha_composite(cut, (pad, pad)); return c.convert('RGB'), w, h, pad
cov, cw, ch, pad = cover_image()
def spaced(c, t, y_top, font, size, tr, col):
    c.setFont(font, size); c.setFillColor(col); w = pdfmetrics.stringWidth(t, font, size) + tr * (len(t) - 1); o = c.beginText((A4[0] - w) / 2, A4[1] - y_top * mm - size * .72); o.setCharSpace(tr); o.textLine(t); c.drawText(o)
def cover(c, doc):
    W, H = A4; c.setFillColor(colors.black); c.rect(0, 0, W, H, fill=1, stroke=0); s = min(82 * mm / ch, 115 * mm / cw); w, h = cw * s, ch * s; top = 84 * mm + (82 * mm - h) / 2
    c.drawImage(ImageReader(buf(cov, 'JPEG', quality=93)), (W - cov.width * s) / 2, H - top - (cov.height - pad) * s, cov.width * s, cov.height * s)
    spaced(c, 'FRANÇAIS', 18, 'PopM', 8.5, 1.5, ACC); spaced(c, 'NOIZE', 194, 'Title', 30, 15, colors.white); spaced(c, 'Transposeur d’octave chaotique', 208, 'Pop', 10, 1.5, colors.HexColor('#BDC4B8'))
    lg = ImageReader(os.path.join(FD, 'nine_hands_logo_blanc.png')); lw, lh = lg.getSize(); c.drawImage(lg, (W - 38 * mm) / 2, 22 * mm, 38 * mm, 38 * mm * lh / lw, mask='auto'); c.setFillColor(ACC); c.rect(0, 0, W, 3 * mm, fill=1, stroke=0)
def page(c, doc):
    c.setFillColor(ACC); c.rect(0, A4[1] - 3 * mm, A4[0], 3 * mm, fill=1, stroke=0); c.setFont('Pop', 8); c.setFillColor(GREY); c.drawString(18 * mm, 10 * mm, f'Noize v{V}  ·  NINE HANDS | DSP'); c.drawRightString(A4[0] - 18 * mm, 10 * mm, str(doc.page - 1))
S = {n: ParagraphStyle(n, **kw) for n, kw in dict(h1=dict(fontName='PopB', fontSize=19, leading=24, textColor=ACCD, spaceBefore=5, spaceAfter=5, keepWithNext=1), h2=dict(fontName='PopM', fontSize=12.5, leading=17, textColor=DARK, spaceBefore=8, spaceAfter=3, keepWithNext=1),
     p=dict(fontName='Pop', fontSize=9.6, leading=14.2, textColor=DARK, spaceAfter=5), c=dict(fontName='Pop', fontSize=8.6, leading=11.8, textColor=DARK), cb=dict(fontName='PopM', fontSize=8.6, leading=11.8, textColor=DARK)).items()}
P = lambda t, s='p': Paragraph(t, S[s]); B = lambda L: [P('•&nbsp;&nbsp;' + t) for t in L]
def T(rows, w):
    t = Table([[P(x, 'cb' if i == 0 or j == 0 else 'c') for j, x in enumerate(r)] for i, r in enumerate(rows)], colWidths=[v * mm for v in w], repeatRows=1)
    t.setStyle(TableStyle([('VALIGN', (0, 0), (-1, -1), 'TOP'), ('BACKGROUND', (0, 0), (-1, 0), LIGHT), ('LINEBELOW', (0, 0), (-1, 0), .9, ACCD), ('LINEBELOW', (0, 1), (-1, -1), .3, colors.HexColor('#DADCC4')), ('TOPPADDING', (0, 0), (-1, -1), 2.5), ('BOTTOMPADDING', (0, 0), (-1, -1), 2.5)])); return t
W = A4[0] - 36 * mm
F = [NextPageTemplate('p'), Spacer(1, 1), PageBreak(), P('1. Présentation', 'h1'),
 P('<b>Noize</b> fait bondir la guitare d’une ou deux octaves, puis dérègle ce son jusqu’au cri. Au repos, la guitare passe telle quelle ; dès que vous appuyez sur un footswitch, elle part vers l’aigu avec le désordre que vous avez réglé.'),
 P('La pédale s’inspire de <b>The Noise</b> (Tallon Electric), une pédale née avec le groupe Alpha Wolf pour les cassures de metalcore. Son comportement a été calé sur des mesures : hauteur, instabilité, timbre, montée et gate.'),
 P('2. Installation', 'h1'), P('<b>Windows</b> : copiez <i>Noize.vst3</i> dans <i>C:\\Program Files\\Common Files\\VST3</i>.'), P('<b>macOS</b> : copiez <i>Noize.vst3</i> dans <i>~/Library/Audio/Plug-Ins/VST3</i>, puis une seule fois dans le Terminal : <i>xattr -cr ~/Library/Audio/Plug-Ins/VST3/Noize.vst3</i>.'),
 P('<b>Reaper</b> : Options &gt; Preferences &gt; Plug-ins &gt; VST &gt; Re-scan. Le plugin apparaît sous le fabricant Nine Hands DSP.'),
 P('Premiers pas', 'h2')] + B(['Mettez l’inverseur sur <b>LATCH</b> et cliquez sur <b>+1 OCTAVE</b> : l’effet reste allumé pendant que vous réglez.', 'Partez du preset <b>Clean Octave</b>, puis montez PANIC, CHAOS et SPEED un par un pour entendre ce que fait chacun.', 'Repassez sur <b>HOLD</b> pour jouer : l’effet dure tant que le footswitch est enfoncé.']) + [
 PageBreak(), P('3. Vue d’ensemble', 'h1'), RL(buf(ann), width=W * .92, height=W * .92 * ann.height / ann.width), Spacer(1, 4 * mm),
 T([['N°', 'Commande', 'Rôle'], ['1', 'Barre de presets', 'preset en cours, flèches, clic = menu ; montre les valeurs pendant un réglage'], ['2', 'PANIC', 'ajoute deux voix désaccordées autour de l’octave'], ['3', 'CHAOS', 'décalages de hauteur au hasard, profondeur du balayage de SPEED'], ['4', 'SPEED', 'résonance métallique et vitesse de son balayage'], ['5', 'RISE', 'temps de montée vers l’octave'],
    ['6', 'INPUT', 'niveau d’entrée'], ['7', 'GATE', 'coupe le bruit entre les notes'], ['8', 'LATCH / HOLD', 'fonctionnement des footswitchs'], ['9', 'BLEND', 'mélange guitare / effet'], ['10', 'OUTPUT', 'niveau de sortie'], ['11', '+1 OCTAVE', 'une octave au-dessus ; halo jaune = active'], ['12', '+2 OCTAVE', 'deux octaves au-dessus ; halo jaune = active'], ['13', 'ARP', 'arpégiateur : clic = allumer ou éteindre, clic droit = motif et vitesse']], (12, 40, 122)),
 PageBreak(), P('4. Les commandes', 'h1')]
for h, t in [('PANIC (0 à 100 %)', 'Ajoute deux voix à l’octave : l’une monte, l’autre descend. Plus vous tournez, plus elles sont fortes et désaccordées, jusqu’à +350 et -250 cents. Une note seule devient alors un accord grinçant.'),
 ('CHAOS (0 à 100 %)', 'Le son transposé est découpé en petits grains. CHAOS décale au hasard l’endroit où chaque grain est lu, ce qui donne des glissements de hauteur. Il règle aussi la profondeur du balayage de SPEED. Les tirages sont différents à gauche et à droite : plus vous montez, plus le son est large.'),
 ('SPEED (0 à 100 %)', 'Fait tourner le son de la guitare dans une boucle de 6 millisecondes avant de le transposer. Le timbre se creuse puis résonne comme un tube ; tout en haut, la résonance est très forte. SPEED règle aussi la vitesse à laquelle cette résonance est balayée, de très lente à 8 fois par seconde. Ce balayage s’entend dès que CHAOS n’est plus à zéro.'),
 ('RISE (0 à 1,5 s)', 'Temps que met la hauteur pour atteindre l’octave. La montée est régulière en demi-tons. À midi, elle dure 150 ms. Le retour est immédiat.'),
 ('INPUT et OUTPUT (−24 à +24 dB)', 'Niveaux avant et après l’effet. Ils agissent aussi quand l’effet est au repos.'),
 ('GATE (OFF, puis −90 à 0 dB)', 'Coupe le son quand la guitare passe sous le seuil. Il agit aussi au repos. Il est utile parce que l’octave rend le souffle plus audible.'),
 ('BLEND (0 à 100 %)', 'À 100 %, vous n’entendez que l’effet. Vers 50 %, la guitare reste dessous ; vers 15 %, l’octave devient une ombre. Il n’agit que lorsqu’une octave est active.')]: F.append(KeepTogether([P(h, 'h2'), P(t)]))
F += [P('5. Footswitchs et MIDI', 'h1')] + B(['<b>HOLD</b> : l’octave est active tant que vous appuyez.', '<b>LATCH</b> : un appui allume, un autre éteint. Appuyer sur l’autre footswitch change d’octave.', 'Si les deux octaves sont demandées en même temps, +2 l’emporte. Pour les mélanger, voir « Aller plus loin ».', 'En HOLD, un projet s’ouvre toujours avec l’effet au repos.'])
F += [P('MIDI Learn', 'h2'), P('Aucun CC n’est assigné d’origine. Faites un clic droit sur un potard, l’inverseur ou un footswitch, choisissez <b>MIDI Learn</b>, puis bougez la commande de votre pédalier. La barre du haut confirme le numéro.')] + B(['En HOLD, votre pédalier doit envoyer 127 à l’appui et 0 au relâchement.',
 'En LATCH, le menu MIDI propose deux réponses : <b>latching</b> (127 = allumé, 0 = éteint) ou <b>momentary</b> (chaque appui bascule).', 'Une pédale d’expression est lissée et sa course est apprise : balayez-la une fois en entier.', 'Les Program Change 1 à 15 rappellent les presets d’usine.'])
F += [P('6. Aller plus loin', 'h1'), P('Ces réglages sont dans le menu du clic droit sur la façade. Au départ, ils sont neutres : la pédale sonne comme The Noise.')]
for h, t in [('Sound : Original ou Clean', '<b>Original</b> a le grain de The Noise : les petits morceaux de son se chevauchent sans être alignés, et l’octave tremble un peu. <b>Clean</b> aligne chaque raccord sur la note : l’octave devient lisse, même sur une corde très grave ou une quinte. PANIC, CHAOS et SPEED agissent dans les deux.'),
 ('ARP : l’arpégiateur', 'Cliquez sur <b>ARP</b>, sous le nom de la pédale, pour l’allumer. Tant qu’un footswitch est actif, la note tenue devient une suite de notes : +1 reste dans une octave, +2 monte à deux. Un clic droit sur ARP choisit le motif (Octaves, Fifths, Minor, Major, Horror, Random ou le vôtre) et la vitesse, de la noire à la triple croche. Les notes tombent sur le tempo du morceau. Random tire n’importe quel demi-ton à chaque pas. RISE fait glisser d’une note à l’autre.'),
 ('Créer son motif', 'Clic droit sur ARP, puis <b>Edit my pattern</b>. Chaque colonne est un pas : cliquez ou glissez pour choisir la note, de −12 à +24 demi-tons, clic droit pour un silence, molette pour un demi-ton. <b>STEPS</b> règle la longueur, de 1 à 16 pas. Donnez un nom et cliquez sur <b>SAVE</b> ; <b>LOAD</b> rappelle un motif, <b>DELETE</b> l’efface après un second clic. Les motifs enregistrés servent dans tous vos projets. +1 joue le motif tel quel, +2 une octave plus haut.'),
 ('Rise timing', 'Cale la montée sur le tempo du projet, de 1/64 à 4 mesures (dans le DAW : <b>Rise Sync</b> et <b>Rise Rhythm</b>, comme sur The Noise). Appuyez au début de la mesure pour arriver sur l’octave au moment voulu. Le potard RISE n’agit plus tant que le calage est actif ; <b>Free</b> lui rend la main.'),
 ('Speed sweep timing', 'Cale le balayage de SPEED sur le tempo. SPEED ne règle alors plus que la force de la résonance. Il faut CHAOS au-dessus de zéro et SPEED assez haut pour bien l’entendre.'),
 ('Un son par footswitch', 'Clic droit sur un footswitch : choisissez son octave, +1 ou +2, puis <b>Assign factory preset</b> ou <b>Assign user preset</b>. Exemple : +2 direct à gauche, +2 avec une montée RISE à droite. Presser un footswitch rappelle son son et place les potards ; les tourner ne modifie que lui. INPUT, OUTPUT, GATE et LATCH / HOLD restent communs. La paire est gardée dans le projet et dans les presets User. <b>Reset both to +1 / +2</b> revient au départ.'),
 ('Both footswitches on', '<b>+2 wins</b> : une seule octave à la fois. <b>Mix +1 and +2</b> : en LATCH, les deux footswitchs peuvent rester allumés et les deux octaves se mélangent. En HOLD, il faut les tenir tous les deux avec un pédalier MIDI.'),
 ('Sub octave (-1)', 'Ajoute la guitare une octave plus bas, de 25 à 100 %, seulement pendant l’effet. PANIC, CHAOS et SPEED ne la touchent pas : elle garde une base stable. Elle s’assigne en MIDI ou s’automatise pour un réglage plus fin.'),
 ('Channels', '<b>Stereo</b> traite la gauche et la droite séparément. <b>Mono</b> les mélange et sort le même son des deux côtés.')]: F.append(KeepTogether([P(h, 'h2'), P(t)]))
F += [
 P('7. Fenêtre et menu', 'h1')] + B(['<b>Potards</b> : glisser vers le haut ou le bas, Maj pour régler finement, molette, double-clic pour la valeur d’origine.', '<b>Plugin size</b> : 60, 75 ou 100 % ; <b>Default size</b> choisit la taille des nouvelles fenêtres. Le coin permet d’agrandir jusqu’à 150 %.', '<b>Glow intensity</b> : dose le halo jaune, de 25 à 100 %.'])
import re as _r
cpp = open(os.path.join(R, 'PluginProcessor.cpp')).read(); pr = _r.findall(r'\{ "([^"]+)",\s+([\d.]+)f, ([\d.]+)f, ([\d.]+)f,\s*([\d.]+)f, ([\d.]+)f(?:, [^}]*)? \}', cpp); assert len(pr) == 15
desc = {'Alpha Panic': 'Le point de départ : désordre à mi-course.', 'Clean Octave': 'Octave propre, sans désordre (son CLEAN).', 'Breakdown Stab': 'Coup bref et instable pour les cassures.', 'Slow Siren': 'Sirène qui monte en moins d’une seconde.', 'Horror Swell': 'Montée lente et inquiétante.', 'Broken Radio': 'Métallique et tremblant.', 'Creepy Double': 'Octave mal accordée sous laquelle la guitare reste.', 'Ghost Layer': 'Ombre discrète derrière la guitare.', 'Metal Tube': 'Résonance de tube, peu de désordre.', 'Full Meltdown': 'Tout à fond, ou presque.', 'One Bar Riser': 'Montée d’une mesure au tempo, son CLEAN.', 'Tempo Wobble': 'Résonance balayée à la croche.', 'Heavy Stack': 'Guitare, octave et octave en dessous, son CLEAN.', 'Octave Runner': 'Arpège d’octaves à la double croche, son CLEAN.', 'Horror Arp': 'Arpège dissonant, son ORIGINAL.'}
ms = lambda v: '1,5 s' if float(v) >= 1500 else (v.rstrip('0').rstrip('.') or '0').replace('.', ',') + ' ms'; pc = lambda v: f'{round(float(v) * 100)} %'
F += [PageBreak(), P('8. Presets', 'h1'), P('Les presets d’usine règlent PANIC, CHAOS, SPEED, RISE et BLEND, ainsi que le son, les calages au tempo et l’octave en dessous. Ils ne touchent ni aux niveaux, ni au gate, ni aux footswitchs. Une étoile après le nom signale un réglage modifié.'),
 T([['Preset', 'Panic', 'Chaos', 'Speed', 'Rise', 'Blend', 'Caractère']] + [[n, pc(a), pc(b), pc(c), ms(d_), pc(e), desc[n]] for n, a, b, c, d_, e in pr], (32, 15, 15, 15, 17, 16, 64)),
 Spacer(1, 2 * mm), P('Neuf emplacements personnels (clic droit &gt; Save user preset) gardent aussi INPUT, GATE et OUTPUT. Ils sont communs à tous vos projets.')]
F += [PageBreak(), P('9. Conseils', 'h1')] + B(['Dans Reaper, placez Noize <b>avant</b> Ampire : l’ampli sature l’octave et la rend plus agressive.', 'Jouez une note seule ou une quinte en étouffant les autres cordes. Sur les accords, le résultat est volontairement confus.', 'Sur une guitare accordée très bas, essayez +2 OCTAVE : le résultat ressort mieux dans un mix chargé.', 'Automatisez CHAOS ou assignez-le à une pédale d’expression pour faire dérailler une note tenue.'])
F += [KeepTogether([P('10. Caractéristiques', 'h1'), T([['Élément', 'Valeur'], ['Format', 'VST3 64 bits, Windows et macOS (Apple Silicon et Intel)'], ['Canaux', 'mono, stéréo, ou mono vers stéréo ; octaves traitées séparément à gauche et à droite'], ['Latence annoncée', '0 échantillon ; au repos, le son n’est pas retardé'], ['Effet actif', 'l’octave suit la note d’environ 20 à 25 ms en Original, 15 ms en Clean'], ['Transposition', '+12 ou +24 demi-tons, montée de 0 à 1,5 s, ou de 1/64 à 4 mesures ; octave en dessous en option'], ['Gate', 'OFF, ou seuil de −90 à 0 dB ; fermé, il atténue de 108 dB'], ['Automation', 'toutes les commandes, footswitchs compris']], (42, 132))])]
doc = BaseDocTemplate(OUT, pagesize=A4, title=f'Noize - Notice v{V}', author='NINE HANDS | DSP', leftMargin=18 * mm, rightMargin=18 * mm, topMargin=16 * mm, bottomMargin=18 * mm); fr = Frame(18 * mm, 18 * mm, W, A4[1] - 32 * mm, 0, 0, 0, 0)
doc.addPageTemplates([PageTemplate('c', [fr], onPage=cover), PageTemplate('p', [fr], onPage=page)]); doc.build(F); print(OUT)
