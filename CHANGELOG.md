# Changelog Noize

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
Le moteur a la même construction que The Noise, et un arpégiateur s'ajoute sous le nom.
- Calcul interne à deux fois la fréquence du projet, avec lecture en ligne droite entre deux échantillons : le grain et la distorsion de Chaos et Panic sont ceux de The Noise.
- Speed : l'effet écoute la sortie de la boucle de 6 ms et non son entrée. Le balayage fait donc aussi varier la hauteur. L'écart de distorsion avec Speed et Chaos poussés disparaît.
- Arpégiateur : ARP, sous le nom de la pédale. Six motifs (Octaves, Fifths, Minor, Major, Horror, Random), de la noire à la triple croche, calés sur le morceau. +1 reste dans une octave, +2 monte à deux. RISE fait glisser d'une note à l'autre.
- MIDI Learn pour l'arpégiateur ; deux nouveaux presets, Octave Runner et Horror Arp.

## 2.2.0 (22/12/2026)
Moteur affiné d'après une comparaison Klone de 2.1.0 et les enregistrements REAPER. Halo des footswitchs jaune.
- Footswitchs : le halo prend la couleur du boîtier au lieu du rouge.
- Speed et Chaos : le balayage de la boucle est un triangle, pas un sinus, et va plus loin (3,6 ms). Le frottement métallique à fond suit maintenant The Noise.
- Chaos : chaque grain ne change de point de lecture qu'une fois. Les corrections en cours de grain ajoutaient de la distorsion.
- Gate : seuil relevé de 3 dB, la loi est droite sur toute la course.
- Input et Output : même temps de lissage, comme The Noise.
- Rise Sync et Rise Rhythm : mêmes réglages et mêmes rythmes que The Noise, avec 3/4 en plus. Les projets de la 2.1.0 gardent leur durée de montée.
- Channels : Stereo ou Mono, dans le menu clic droit.

## 2.1.0 (22/12/2026)
Cinq ajouts, tous dans le menu clic droit. Les projets existants gardent exactement leur son.
- Sound : ORIGINAL garde le grain de The Noise ; CLEAN cale chaque raccord sur la forme d'onde, l'octave ne tremble plus. PANIC, CHAOS et SPEED marchent dans les deux.
- Rise timing : la montée vers l'octave dure de 1/16 à 4 mesures, au tempo du projet.
- Speed sweep timing : le balayage de SPEED suit le tempo et la position dans le morceau.
- Both footswitches on : au choix, +2 l'emporte (comme avant) ou +1 et +2 se mélangent.
- Sub octave : une octave en dessous de la guitare, de 0 à 100 %, pendant l'effet. Assignable en MIDI.
- Presets : Clean Octave passe en son CLEAN ; trois nouveaux presets, One Bar Riser, Tempo Wobble et Heavy Stack.

## 2.0.0 (22/12/2026)
Moteur réécrit d'après 43 enregistrements de The Noise faits dans REAPER sur des sons purs, des impulsions et du bruit. Le son des presets change, surtout avec Panic.
- Panic : ce n'est pas une variation au hasard. Il ajoute deux voix autour de l'octave, l'une jusqu'à +350 cents, l'autre jusqu'à -250 cents. Leur niveau et leur désaccord montent avec le potard.
- Speed : règle deux choses à la fois, la résonance de la boucle de 6 ms (0,95 x course²) et la vitesse d'un LFO qui balaie cette boucle (de 0,05 à 8 Hz).
- Chaos : règle la profondeur de ce LFO, et décale le point de lecture de chaque grain (jusqu'à 21 ms), rejoint en douceur. Les coups de hauteur viennent de là.
- Transposition : anti-repliement plus raide et retard réduit de 0,9 ms, comme The Noise.
- Réglages cachés : Cal Panic dose les voix de Panic, Cal Panic Rate leur désaccord, Cal Kick 2 la douceur de Chaos.

## 1.9.0 (22/12/2026)
- Panic : la hauteur bouge maintenant sur un bruit coupé net vers 140 Hz, identique pour les deux têtes de lecture. Avec Chaos à mi-course et Panic à 80 %, la distorsion passe de -59 à -66 dB (-64 sur The Noise) et la vitesse des variations de 101 à 134 par seconde (155 sur The Noise).
- Chaos : plage réduite de 192 à 181 cents.
- Speed : ondulation de la boucle un peu plus lente et plus ample, niveau recalé avec Chaos.

## 1.8.0 (22/12/2026)
- Grains : leur cadence est maintenant fixe, comme sur The Noise. Chaos ne la change plus, il déplace seulement le point de départ de chaque grain (jusqu'à 6,5 ms, davantage en haut de course). Les temps d'attaque et de relâchement se répartissent comme sur l'original.
- Panic : forme retouchée (variations tenues puis lissées) ; il agit un peu plus tôt dans la course et change aussi la cadence des grains.
- Speed : ondulation du volume plus proche de The Noise quand Chaos est bas ; niveau retenu de 1,5 dB au-delà de 40 % quand Chaos est engagé, l'écart avec The Noise tombe à moins de 0,6 dB.
- Gate : fermeture plus lente, puis silence franc vers −65 dB, comme The Noise.
- Timbre à +2 octaves : écart moyen avec The Noise ramené de 1,4 à 0,8 dB sur la course de Panic.

## 1.7.0 (22/12/2026)
- Réglages cachés d'étalonnage, absents de la façade et des presets, visibles seulement dans la liste d'automation du DAW : Cal Panic, Cal Panic Rate, Cal Chaos, Cal Speed, Cal Loop, Cal Kick 2, Cal Wet et Cal Gate Release.
- À leur valeur de départ (x1,000 ou +0,00 dB), le son est exactement celui de la 1.6.0.
- Klone 1.5 les règle lui-même pendant une comparaison avec The Noise et indique les valeurs trouvées, qui deviendront les nouvelles valeurs de Noize.

## 1.6.0 (22/12/2026)
- Speed : la boucle est maintenant placée avant la transposition (6 ms au lieu de 3 ms après), comme sur The Noise. Les résonances tombent aux bonnes fréquences à +2 octaves aussi, et le niveau suit The Noise à 0,3 dB près quand Chaos est à zéro.
- Speed : l'ondulation lente du volume en haut de course est nettement plus marquée, la résonance dure plus longtemps au maximum ; Panic l'agite aussi un peu.
- Chaos : le point de départ de chaque grain est tiré au hasard (jusqu'à 3 ms). Dès les premiers pour cent, le niveau et l'ondulation rejoignent The Noise (jusqu'à 3,4 dB d'écart avant, 1 dB maintenant).
- Panic : un peu moins large entre 50 et 95 % et plus rapide ; instabilité à moins de 10 cents de The Noise à +1 octave sur toute la course.
- Input et Output : lissage plus long (environ 70 ms), comme The Noise.

## 1.5.0 (22/12/2026)
- Moteur revu d'après la comparaison Klone de 01 h 09 et le suivi, grain par grain, des enregistrements de guitare de The Noise.
- Panic : agit maintenant sur la vitesse de lecture, presque pareil pour les deux têtes, au lieu de secouer leur position. La hauteur bouge autant qu'avant sans distordre : à 100 %, la distorsion passe de −22 à environ −52 dB (−60 sur The Noise). Le niveau monte de 1,6 dB en haut de course.
- Cadence des grains : elle suit la hauteur tirée au hasard, comme sur The Noise.
- Coupe-bas de 1,5 Hz sur la voie transposée : supprime la composante continue et reproduit la traîne mesurée sur The Noise (−38 dB).
- Speed : loi de réinjection plus forte (0,96 · x^1,8) et retard de la boucle légèrement agité par Chaos : la hauteur devient plus instable en haut de course au lieu de se figer, résonance plus longue au maximum.
- Chaos : plage réduite de 218 à 195 cents, instabilité à moins de 10 cents de The Noise sur toute la course.
- Gate : fermeture progressive et plus longue (environ 850 ms jusqu'au silence complet, comme The Noise).
- Potards : lissage plus long de Speed, Input, Output et Blend.
- Blend : son direct 0,25 dB plus bas quand l'effet est allumé ; retard minimal de lecture porté de 3 à 7 ms.

## 1.4.0 (22/12/2026)
- +2 Octave : le coup de hauteur au début de chaque grain de Chaos est cinq fois plus fort et plus bref (3 ms au lieu de 10,4). Il redonne le grave que The Noise produit à +2 octaves dès que Chaos est actif (40 à 100 Hz et vers 250 Hz) : écart de timbre à +2 réduit de 2,7 à 1,3 dB sur les mesures de Klone.
- Chaos à +2 : décalage moyen vers le grave ramené de 12 à 8 cents.
- +1 Octave inchangé.

## 1.3.0 (22/12/2026)
- Corrections tirées de la comparaison Klone du 22/12 (Noize 1.2.0 et The Noise aux mêmes positions, Panic et Chaos mesurés à +2 octaves).
- Panic : la partie commune du tremblement agit maintenant après la boucle de Speed. Les résonances de Speed ne tirent plus vers le grave la hauteur qui tremble (jusqu'à −36 cents avec Speed et Panic hauts).
- Panic : même instabilité à +1 et à +2 octaves, comme The Noise (à +2, l'écart moyen passe de 22 à 13 cents).
- Chaos à +2 octaves : un peu moins large et légèrement tiré vers le grave, comme The Noise (instabilité à 5 cents de l'original au lieu de 12, hauteur à 6 cents au lieu de 13).
- Speed : résonance plus discrète au milieu de la course et plus forte tout en haut (0,90 · x^2,5), baisse de niveau limitée aux 20 derniers pour cent.
- Réglages au hasard de Klone : hauteur à 15 cents de The Noise au lieu de 18, instabilité à 11 cents au lieu de 17, niveau à 1,0 dB au lieu de 1,2.

## 1.2.0 (21/12/2026)
- Panic : le tremblement est maintenant en partie propre à chacune des deux têtes de lecture (35 %), comme sur The Noise : en montant Panic, le niveau remonte d'environ 2 dB et la modulation d'amplitude baisse, au lieu de l'inverse.
- Panic : nouvelle loi (1,8 ms · x^1,5), recalée sur les 180 mesures de Klone faites aux mêmes positions sur les deux pédales : instabilité à 10 cents de The Noise en moyenne (25 en 1.0.0), niveau à 0,3 dB (1,0 dB).

## 1.1.1 (21/12/2026)
- Façade : embases jack ramenées à la taille de celles des autres pédales doubles (Synthetika), la bande sombre entre le bord de la fenêtre et le boîtier redevient étroite ; inscriptions IN / OUT replacées.

## 1.1.0 (21/12/2026)
- Corrections tirées de la comparaison Klone avec The Noise, mesurées sur les mêmes réglages.
- Panic : nouvelle loi de tremblement, beaucoup plus présente entre 20 et 90 % (à moins de 10 % de The Noise sur toute la course).
- Gate : seuil réel aligné sur The Noise (de −93 à −1,5 dB, coupe dès 80 % un signal de −18 dBFS), fermeture plus rapide (102 ms pour perdre 15 dB au lieu de 147), atténuation de 108 dB une fois fermé.
- Repos : +0,58 dB et léger adoucissement de l'extrême aigu (−0,7 dB à 8 kHz, −4,4 dB à 20 kHz), comme The Noise ; effet allumé, le son direct du Blend reste neutre.
- Speed : boucle un peu moins réinjectée et légère baisse de niveau dans le dernier tiers de la course.
- Octave : 3 ms de retard en plus, comme The Noise (11,6 ms mesurés sur une impulsion).
- Façade : embases jack entières (écrou et rondelle), posées contre la tranche, inscriptions IN / OUT décalées vers l'intérieur.

## 1.0.0 (21/12/2026)
- Première version : transposeur d'octave chaotique, +1 et +2 octaves au footswitch.
- Panic (tremblement de la lecture), Chaos (hauteur tirée au hasard à chaque grain, indépendante à gauche et à droite), Speed (réinjection courte), Rise (montée de 0 à 1,5 s).
- Input, Gate, Blend et Output.
- Inverseur HOLD (effet tant que le footswitch est enfoncé) / LATCH (un appui allume, un autre éteint).
- 10 presets d'usine, 9 presets utilisateur, MIDI Learn sur toutes les commandes, Program Change.
- Façade double jaune acide et noire, halo rouge sur l'octave active, réglage Glow, tailles 60 / 75 / 100 %.
