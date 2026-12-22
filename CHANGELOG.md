# Changelog Noize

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
