# Changelog Noize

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
