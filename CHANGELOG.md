# Changelog Noize

## 3.6.1 (25 déc. 2026)
- Une taille de fenêtre changée à la main (menu Plugin Size ou coin tiré à la souris) vaut tant que la session est ouverte, même si la fenêtre est fermée puis rouverte. Elle n'est plus enregistrée : à la réouverture du projet, la fenêtre est à la taille par défaut.

## 3.6.0 (25 déc. 2026)
- La fenêtre s'ouvre tout de suite à la bonne taille : la taille par défaut choisie, jamais une autre avant.
- Une taille changée dans une fenêtre (menu Plugin Size ou coin tiré à la souris) est gardée, à la taille exacte, et enregistrée avec le projet.
- Default Size : une taille par défaut pour ce plugin (This Plugin) ou pour tous les plugins NINE HANDS | DSP (All My Plugins). Le dernier choix gagne : il s'applique à toutes les fenêtres, dans tous les projets.
- Un preset rappelé ou une annulation ne change jamais la taille d'une fenêtre.

## 3.5.0 (25 déc. 2026)
- Presets dans un dossier : Load User Preset, Save User Preset et Preset Folder (clic sur la barre de presets ou clic droit) enregistrent et chargent autant de presets que voulu dans le dossier choisi, sous-dossiers compris. Un dossier par pédale, ou un seul pour toutes les pédales.
- Les anciens presets User 1 à 9 sont repris automatiquement dans ce dossier.
- Barre de presets : les flèches ◀ ▶ restent toujours affichées, même pendant un réglage, et parcourent les presets d'usine puis ceux du dossier.
- Le menu des presets s'ouvre centré sur la barre.
- L'écran des presets n'est plus jamais vide : le nom du preset reste affiché, suivi de « * » dès qu'un réglage a changé.
- Taille par défaut de la fenêtre : elle est gardée dans tous les cas (projet rouvert, chaîne ou preset rappelé), et les fenêtres déjà ouvertes la suivent.
- « Assign User Preset » propose les presets du dossier pour chaque footswitch.
- Menus communs avec une majuscule à chaque mot.

## 3.4.2 (25/12/2026)
- Rise : temps affiché en millisecondes entières (« 58 ms » au lieu de « 57.6838 ms »).

## 3.4.1 (25/12/2026)
- Façade : les footswitchs et leur texte sont remontés et centrés dans la zone noire.
- Façade : le logo NINE HANDS | DSP est plus bas, et en gris, comme le métal des footswitchs.
- Façade : les embases jack sont plus hautes d'un tiers.
- Petits potards : l'anneau et l'indicateur ont la même taille que ceux des gros potards.
- Inverseur LATCH / HOLD : chaque clic dessus change sa position.

## 3.4.0 (24/12/2026)
- Rise timing : 1/64 et 1/32 ajoutés, pour des montées très courtes calées au tempo. Dans le DAW, ils sont aussi dans Rise Rhythm.
- Les projets et les automations déjà enregistrés gardent leur rythme.

## 3.3.0 (24/12/2026)
Un son différent sur chaque footswitch.
- Clic droit sur un footswitch : octave +1 ou +2 au choix, et n'importe quel preset d'usine ou User. Chaque footswitch garde ses propres réglages PANIC, CHAOS, SPEED, RISE, BLEND, son, calages au tempo, octave en dessous et arpège.
- Les potards suivent le footswitch pressé, et le modifient lui seul. INPUT, OUTPUT, GATE et LATCH / HOLD restent communs.
- Façade : le nom du preset et l'octave s'affichent sous chaque footswitch. Celui que règlent les potards est à pleine lumière.
- Passer d'un footswitch à l'autre relance la montée RISE et l'arpège depuis le début.
- La paire est gardée dans le projet et dans les presets User. « Reset both to +1 / +2 » revient au fonctionnement d'origine.
- Changement d'octave ou de note d'arpège : le filtre glisse au lieu de sauter, le petit clic a disparu.

## 3.2.0 (23/12/2026)
Motif personnel pour l'arpégiateur, et un seul motif au hasard.
- Edit my pattern : un panneau pour dessiner son motif, de 1 à 16 pas, de -12 à +24 demi-tons, silences compris. On l'entend pendant qu'on le dessine.
- Save, Load, Delete : les motifs nommés sont communs à tous les projets. Le motif en cours est aussi gardé dans le projet et dans les presets User.
- +1 joue le motif tel quel, +2 une octave plus haut.
- Un seul motif au hasard, Random : n'importe quel demi-ton à chaque pas. Les projets qui utilisaient Random, No Logic, No Rhythm ou Total Mess jouent celui-ci.
- Façade : le mot ARP est plus grand.

## 3.1.0 (22/12/2026)
Trois motifs sans logique pour l'arpégiateur.
- No Logic : n'importe quel demi-ton, à chaque pas.
- No Rhythm : n'importe quel demi-ton et n'importe quelle durée, du demi-pas au double, toujours calés sur le morceau.
- Total Mess : notes fausses, parfois sous la note jouée, durées libres et glissades. Aucun tempo.
- La portée sous le nom montre les notes réellement tirées, et le tirage change à chaque ouverture (Random aussi).

## 3.0.0 (22/12/2026)
Nouveau moteur ; un arpégiateur s'ajoute.
- Grain et distorsion de Chaos et Panic plus justes.
- Speed : l'effet écoute la sortie de la boucle de 6 ms et non son entrée. Le balayage fait donc aussi varier la hauteur. L'écart de distorsion avec Speed et Chaos poussés disparaît.
- Arpégiateur : ARP, sous le nom de la pédale. Six motifs (Octaves, Fifths, Minor, Major, Horror, Random), de la noire à la triple croche, calés sur le morceau. +1 reste dans une octave, +2 monte à deux. RISE fait glisser d'une note à l'autre.
- MIDI Learn pour l'arpégiateur ; deux nouveaux presets, Octave Runner et Horror Arp.

## 2.2.0 (22/12/2026)
Moteur affiné. Halo des footswitchs jaune.
- Footswitchs : le halo prend la couleur du boîtier au lieu du rouge.
- Speed et Chaos : balayage plus large, frottement métallique plus juste à fond.
- Chaos : chaque grain ne change de point de lecture qu'une fois. Les corrections en cours de grain ajoutaient de la distorsion.
- Gate : seuil relevé de 3 dB, la loi est droite sur toute la course.
- Input et Output : même temps de lissage.
- Rise Sync et Rise Rhythm : nouveaux réglages et rythmes, avec 3/4 en plus. Les projets de la 2.1.0 gardent leur durée de montée.
- Channels : Stereo ou Mono, dans le menu clic droit.

## 2.1.0 (22/12/2026)
Cinq ajouts, tous dans le menu clic droit. Les projets existants gardent exactement leur son.
- Sound : ORIGINAL garde un grain brut ; CLEAN cale chaque raccord sur la forme d'onde, l'octave ne tremble plus. PANIC, CHAOS et SPEED marchent dans les deux.
- Rise timing : la montée vers l'octave dure de 1/16 à 4 mesures, au tempo du projet.
- Speed sweep timing : le balayage de SPEED suit le tempo et la position dans le morceau.
- Both footswitches on : au choix, +2 l'emporte (comme avant) ou +1 et +2 se mélangent.
- Sub octave : une octave en dessous de la guitare, de 0 à 100 %, pendant l'effet. Assignable en MIDI.
- Presets : Clean Octave passe en son CLEAN ; trois nouveaux presets, One Bar Riser, Tempo Wobble et Heavy Stack.

## 2.0.0 (22/12/2026)
Moteur réécrit. Le son des presets change, surtout avec Panic.
- Panic : ce n'est pas une variation au hasard. Il ajoute deux voix autour de l'octave, l'une jusqu'à +350 cents, l'autre jusqu'à -250 cents. Leur niveau et leur désaccord montent avec le potard.
- Speed : règle deux choses à la fois, la résonance de la boucle de 6 ms (0,95 x course²) et la vitesse d'un LFO qui balaie cette boucle (de 0,05 à 8 Hz).
- Chaos : règle la profondeur de ce LFO, et décale le point de lecture de chaque grain (jusqu'à 21 ms), rejoint en douceur. Les coups de hauteur viennent de là.
- Transposition : anti-repliement plus raide et retard réduit de 0,9 ms.
- Réglages cachés : Cal Panic dose les voix de Panic, Cal Panic Rate leur désaccord, Cal Kick 2 la douceur de Chaos.

## 1.9.0 (22/12/2026)
- Panic : moins de distorsion et variations plus rapides.
- Chaos : plage réduite de 192 à 181 cents.
- Speed : ondulation de la boucle un peu plus lente et plus ample, niveau recalé avec Chaos.

## 1.8.0 (22/12/2026)
- Grains : cadence fixe ; Chaos déplace seulement le point de départ de chaque grain (jusqu'à 6,5 ms, davantage en haut de course).
- Panic : forme retouchée (variations tenues puis lissées) ; il agit un peu plus tôt dans la course et change aussi la cadence des grains.
- Speed : ondulation du volume plus juste quand Chaos est bas, niveau plus juste au-delà de 40 % quand Chaos est engagé.
- Gate : fermeture plus lente, puis silence franc vers −65 dB.
- Timbre à +2 octaves plus juste sur la course de Panic.

## 1.7.0 (22/12/2026)
- Réglages cachés d'étalonnage, absents de la façade et des presets, visibles seulement dans la liste d'automation du DAW : Cal Panic, Cal Panic Rate, Cal Chaos, Cal Speed, Cal Loop, Cal Kick 2, Cal Wet et Cal Gate Release.
- À leur valeur de départ (x1,000 ou +0,00 dB), le son est exactement celui de la 1.6.0.

## 1.6.0 (22/12/2026)
- Speed : résonances aux bonnes fréquences à +2 octaves aussi, niveau plus juste quand Chaos est à zéro.
- Speed : l'ondulation lente du volume en haut de course est nettement plus marquée, la résonance dure plus longtemps au maximum ; Panic l'agite aussi un peu.
- Chaos : le point de départ de chaque grain varie au hasard (jusqu'à 3 ms) ; niveau et ondulation plus justes dès les premiers pour cent.
- Panic : un peu moins large entre 50 et 95 % et plus rapide.
- Input et Output : lissage plus long (environ 70 ms).

## 1.5.0 (22/12/2026)
- Moteur revu.
- Panic : la hauteur bouge autant qu'avant, sans distordre ; le niveau monte de 1,6 dB en haut de course.
- Cadence des grains : elle suit la hauteur tirée au hasard.
- Coupe-bas de 1,5 Hz sur la voie transposée.
- Speed : loi de réinjection plus forte (0,96 · x^1,8) et retard de la boucle légèrement agité par Chaos : la hauteur devient plus instable en haut de course au lieu de se figer, résonance plus longue au maximum.
- Chaos : plage réduite de 218 à 195 cents.
- Gate : fermeture progressive et plus longue (environ 850 ms jusqu'au silence complet).
- Potards : lissage plus long de Speed, Input, Output et Blend.
- Blend : son direct 0,25 dB plus bas quand l'effet est allumé ; retard minimal de lecture porté de 3 à 7 ms.

## 1.4.0 (22/12/2026)
- +2 Octave : plus de grave dès que Chaos est actif (40 à 100 Hz et vers 250 Hz).
- Chaos à +2 : décalage moyen vers le grave ramené de 12 à 8 cents.
- +1 Octave inchangé.

## 1.3.0 (22/12/2026)
- Panic : la partie commune du tremblement agit maintenant après la boucle de Speed. Les résonances de Speed ne tirent plus vers le grave la hauteur qui tremble (jusqu'à −36 cents avec Speed et Panic hauts).
- Panic : même instabilité à +1 et à +2 octaves.
- Chaos à +2 octaves : un peu moins large et légèrement tiré vers le grave.
- Speed : résonance plus discrète au milieu de la course et plus forte tout en haut (0,90 · x^2,5), baisse de niveau limitée aux 20 derniers pour cent.

## 1.2.0 (21/12/2026)
- Panic : le tremblement est en partie propre à chacune des deux têtes de lecture ; en montant Panic, le niveau remonte d'environ 2 dB et la modulation d'amplitude baisse.
- Panic : nouvelle loi de tremblement, plus juste sur toute la course.

## 1.1.1 (21/12/2026)
- Façade : embases jack ramenées à la taille de celles des autres pédales doubles (Synthetika), la bande sombre entre le bord de la fenêtre et le boîtier redevient étroite ; inscriptions IN / OUT replacées.

## 1.1.0 (21/12/2026)
- Panic : nouvelle loi de tremblement, beaucoup plus présente entre 20 et 90 %.
- Gate : nouveau seuil (de −93 à −1,5 dB), fermeture plus rapide, atténuation de 108 dB une fois fermé.
- Repos : +0,58 dB et léger adoucissement de l'extrême aigu ; effet allumé, le son direct du Blend reste neutre.
- Speed : boucle un peu moins réinjectée et légère baisse de niveau dans le dernier tiers de la course.
- Octave : 3 ms de retard en plus.
- Façade : embases jack entières (écrou et rondelle), posées contre la tranche, inscriptions IN / OUT décalées vers l'intérieur.

## 1.0.0 (21/12/2026)
- Première version : transposeur d'octave chaotique, +1 et +2 octaves au footswitch.
- Panic (tremblement de la lecture), Chaos (hauteur tirée au hasard à chaque grain, indépendante à gauche et à droite), Speed (réinjection courte), Rise (montée de 0 à 1,5 s).
- Input, Gate, Blend et Output.
- Inverseur HOLD (effet tant que le footswitch est enfoncé) / LATCH (un appui allume, un autre éteint).
- 10 presets d'usine, 9 presets utilisateur, MIDI Learn sur toutes les commandes, Program Change.
- Façade double jaune acide et noire, halo rouge sur l'octave active, réglage Glow, tailles 60 / 75 / 100 %.
