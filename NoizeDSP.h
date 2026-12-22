// NOIZE (NINE HANDS | DSP) : moteur. C++17 pur, sans dependance, aucune allocation apres prepare().
// Structure deduite de mesures (signaux envoyes a l'entree, sortie analysee) :
//   entree -> gate -> transposeur a deux tetes de lecture (fenetre sinus, croisement a puissance constante)
//          -> blend -> sortie
//   CHAOS : ecart de hauteur tire au hasard a chaque passage de tete, tenu pendant tout le passage
//   PANIC : vitesse de lecture aleatoire, presque commune aux deux tetes, qui change aussi la cadence des grains
//   Cadence des grains fixe sinon : CHAOS ne la change pas, il deplace le depart de chaque grain
//   Tirages independants a gauche et a droite.
//   Au repos seulement : +0,58 dB et leger adoucissement de l'extreme aigu (mesures de The Noise) ;
//   effet allume, le son direct du blend reste neutre.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace noize
{
constexpr double kPi = 3.14159265358979323846;
inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

struct Params
{
    float panic = 0.5f, chaos = 0.5f, speed = 0.5f;   // 0..1
    float riseMs = 0.0f;                              // 0..1500
    float inputDb = 0.0f, outputDb = 0.0f;            // -24..+24
    float gateDb = -90.0f;                            // <= -90 : coupe
    float blend = 1.0f;                               // 0..1
    int   octave = 0;                                 // 0 = repos, 1 ou 2
    // etalonnage (reglages caches, 1 = valeurs de Tune) : PANIC, cadence de PANIC, CHAOS, reinjection SPEED, retard de la boucle, coup a +2, niveau traite (dB), fermeture du gate
    float calPanic = 1, calPanicRate = 1, calChaos = 1, calSpeed = 1, calLoop = 1, calKick2 = 1, calWetDb = 0, calGateRel = 1;
};

// constantes calees sur les mesures
struct Tune
{
    double halfWindowMs = 23.958;                     // ecart entre les deux tetes (41,74 Hz a +1, 125,2 Hz a +2)
    double chaosMax = 192.0, chaosPow = 1.10;         // cents : part tenue
    double kickTau2 = 3.25;                           // duree du coup de hauteur a +2 octaves (ms)
    double chaosBias2 = 8.0;                          // decalage moyen (cents) de CHAOS a +2 octaves
    double chaos2 = 1.05, kick2 = 3.67;                  // CHAOS et son coup de hauteur a +2 octaves (x valeur a +1)
    double kickRatio = 6.0, kickTauMs = 10.4;          // part qui retombe (x part tenue)
    double pvHz = 450.0, pvAmt = 0.385, pvPow = 1.89, pvSplit = 0.1, pvTau = 0.52, pvRoom = 8.0;   // PANIC : vitesse de lecture aleatoire (tirages par seconde, ecart de rapport au maximum, part propre a chaque tete, lissage ms)
    double aa = 0.46;
    double fbMs = 6.0, fbMax = 0.936, fbPow = 1.82;
    double lmMs = 1.43, lmHz = 20.0, lmPow = 0.35, lmTone = 0.0;   // retard de la boucle SPEED agite par CHAOS (ms au maximum, tirages par seconde), aigu perdu a chaque tour
    double sjMs = 6.5, sjPow = 0.68;                  // CHAOS : point de depart de chaque grain tire au hasard (ms au maximum)
    double lmPanMs = 0.55;                            // part de l'agitation de la boucle venant de PANIC (ms au maximum)
    double fbPre = 1.0;                              // 1 : boucle SPEED avant la transposition
    double fbChaosDb = -1.5;                         // SPEED au-dela de 40 % avec CHAOS : niveau retenu
    double pvTau2 = 0.8;                             // PANIC : tirages tenus, lisses deux fois (ms)
    double phPan = 1.0;                              // idem pour PANIC
    double phFree = 0.0;                             // part de la hauteur tiree au hasard qui change la cadence des grains
    double hpHz = 1.5, hpQ = 0.0;                 // coupe-bas (composante continue) de la voie transposee
    double fbMidDb = -0.67, panicDb = 1.54;             // niveau : creux de SPEED a mi-course, hausse de PANIC au maximum
    double fbTrimDb = -1.2, fbTrimFrom = 0.8;                           // baisse de niveau de SPEED en haut de course
    double extraMs = 7.0;                             // retard minimal de lecture (latence de l'octave mesuree : 11,6 ms)
    double restDb = 0.58;                             // gain au repos (effet coupe)
    double gateEnvMs = 15.0, gateHoldMs = 5.0, gateRelMs = 112.0, gateFloorDb = -108.0;
};

class Smooth
{
public:
    void prepare (double fs, double ms) { k = (float) (1.0 - std::exp (-1000.0 / (ms * fs))); }
    void snap (float v) { y = v; }
    float tick (float t) { y += k * (t - y); return y; }
    float y = 0.0f;
private:
    float k = 1.0f;
};

// passe-bas du 2e ordre (forme transposee)
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void highpass (double fs, double f, double q)
    {
        if (q < 0.05) { const double k = std::tan (kPi * f / fs); b0 = 1.0 / (1.0 + k); b1 = -b0; b2 = a2 = 0; a1 = (k - 1.0) / (k + 1.0); return; }   // premier ordre
        const double w = 2.0 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q), a0 = 1.0 + al;
        b0 = b2 = 0.5 * (1.0 + c) / a0; b1 = -(1.0 + c) / a0; a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
    }
    void lowpass (double fs, double f, double q)
    {
        const double w = 2 * kPi * f / fs, c = std::cos (w), al = std::sin (w) / (2 * q), a0 = 1 + al;
        b1 = (1 - c) / a0; b0 = b2 = b1 * 0.5; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    }
    double tick (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

class Channel
{
public:
    void prepare (double sampleRate, uint32_t seed, const Tune& t)
    {
        fs = sampleRate; tune = t; rng = seed * 2654435761u + 1u;
        size = 1; while (size < (int) (0.40 * fs)) size <<= 1;
        buf.assign ((size_t) size, 0.0f); w = 0;
        half = tune.halfWindowMs * 0.001 * fs; window = 2.0 * half;
        fbN = tune.fbMs * 0.001 * fs; fb.assign ((size_t) kFb, 0.0f); fbPos = 0;
        phK = 1.0 - std::exp (-1000.0 / (tune.pvTau2 * fs)); pvK = 1.0 - std::exp (-1000.0 / (tune.pvTau * fs)); kickK = std::exp (-1000.0 / (tune.kickTauMs * fs));
        reset();
    }
    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f); std::fill (fb.begin(), fb.end(), 0.0f);
        head[0] = head[1] = {}; aa[0] = aa[1] = {}; hp = {}; if (tune.hpHz > 0) hp.highpass (fs, tune.hpHz, tune.hpQ); setCutoff (1.0); phase = 0; lfo = v0 = v1 = 0;
    }
    // depart d'un effet : une seule tete au milieu de sa fenetre, l'autre a sa naissance
    void trigger (double chaosC)
    {
        phase = 0.5; rNow[0] = rNow[1] = 2.0;
        launch (head[0], chaosC, 0.5, 2.0); launch (head[1], chaosC, 0.0, 2.0);
    }
    // anti-repliement : l'aigu qui depasserait la limite une fois transpose est retire avant la lecture
    void setCutoff (double ratio) { const double f = std::min (0.45 * fs, 0.5 * tune.aa * fs * std::pow (2.0 / ratio, 0.6)); aa[0].lowpass (fs, f, 0.5412); aa[1].lowpass (fs, f, 1.3066); }
    void write (float x)
    {
        buf[(size_t) (w & (size - 1))] = (float) aa[1].tick (aa[0].tick (x)); ++w;
    }
    double ph = 0, phK = 1, panicV = 0, startJ = 0, pvK = 1, rNow[2] { 2, 2 }, pvRate = 1, kick2K = 1, loopK = 1; 
    // SPEED : reinjection courte en phase inversee ; CHAOS agite le retard de la boucle
    float loop (float in, float g)
    {
        lp += tune.lmHz / fs; if (lp >= 1.0) { lp -= 1.0; l0 = l1; l1 = rnd(); }
        const double m = l0 + (l1 - l0) * (0.5 - 0.5 * std::cos (kPi * lp));
        auto tap = [&] (double mm) {
            const double d = std::min ((double) kFb - 8.0, std::max (4.0, fbN * loopK + loopMod * mm)), i0 = std::floor (d), t = d - i0;
            auto at = [&] (int k) { return (double) fb[(size_t) ((fbPos - (int) i0 - k) & (kFb - 1))]; };
            const double a = at (-1), b = at (0), c = at (1), e = at (2);
            return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a))); };
        double z = tap (m);
        z = lpz += (z - lpz) * (1.0 - tune.lmTone);
        const double y = in - g * z;
        fb[(size_t) fbPos] = std::abs (y) < 1.0e-20 ? 0.0f : (float) y; fbPos = (fbPos + 1) & (kFb - 1);
        return (float) y;
    }
    static constexpr int kFb = 16384; double fbN = 144, loopMod = 0, lp = 0, l0 = 0, l1 = 0, lpz = 0;

    // ratio : transposition de base (1..4) ; chaosC : cents ; g : reinjection
    float tick (double ratio, double chaosC, float g)
    {
        const double pvn = 0.5 * ratio * (head[0].pv + head[1].pv);
        phase += std::max (0.2 * (ratio - 1.0), ratio - 1.0 + tune.phPan * pvn + tune.phFree * (0.5 * (rNow[0] + rNow[1]) - ratio - pvn)) / window;
        if (phase >= 1.0) phase -= 1.0;
        double out = 0;
        // PANIC : la vitesse de lecture varie au hasard, sans a-coup, presque pareil pour les deux tetes : la hauteur bouge sans distordre
        lfo += tune.pvHz * pvRate / fs; const bool draw = lfo >= 1.0; if (draw) { lfo -= 1.0; v0 = v1; v1 = rnd(); }
        const double sm = 0.5 - 0.5 * std::cos (kPi * lfo); ph += (v1 - ph) * phK; const double shared = ph;
        for (int k = 0; k < 2; ++k)
        {
            auto& h = head[k];
            if (draw) { h.j0 = h.j1; h.j1 = rnd(); }
            h.pv += pvK * (panicV * ((1.0 - tune.pvSplit) * shared + tune.pvSplit * (h.j0 + (h.j1 - h.j0) * sm)) - h.pv);
            double p = phase + 0.5 * k; if (p >= 1.0) p -= 1.0;
            if (p < h.lastP - 0.25) launch (h, chaosC, p, ratio);      // la tete repart
            h.lastP = p;
            h.kick *= h.kk;
            const double r = ratio * std::exp2 (h.chaos * (1.0 / 1200.0)) * (1.0 + h.pv) + h.kick;
            rNow[k] = r;
            h.delay = std::min ((double) size - 8.0, std::max (3.0, h.delay + 1.0 - r));
            out += read (h.delay) * std::sin (kPi * p);
        }
        if (tune.hpHz > 0) out = hp.tick ((float) out);
        float y = (float) out;
        if (tune.fbPre < 0.5) y = loop (y, g);
        return y;
    }

private:
    struct Head { double delay = 0, chaos = 0, kick = 0, kk = 0, lastP = 0, j0 = 0, j1 = 0, pv = 0; };

    double rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (double) rng / 2147483648.0 - 1.0; }

    void launch (Head& h, double chaosC, double p, double ratio)
    {
        const double o2 = std::clamp ((ratio - 2.0) / 2.0, 0.0, 1.0);           // 0 a +1 octave, 1 a +2 octaves
        h.chaos = chaosC * (1.0 + (tune.chaos2 - 1.0) * o2) * rnd() - tune.chaosBias2 * o2 * std::min (1.0, chaosC / 15.0);   // a +2, CHAOS tire un peu vers le grave (mesure)
        h.kick = chaosC * tune.kickRatio * (1.0 + (tune.kick2 * kick2K - 1.0) * o2) * 0.5 * (rnd() + rnd()) * (2.0 * 0.6931471805599453 / 1200.0);   // deplacement du retard
        h.kk = std::exp (-1000.0 / ((tune.kickTauMs + (tune.kickTau2 - tune.kickTauMs) * o2) * fs));   // a +2, coup plus bref
        h.lastP = p;
        // retard de depart : fenetre nominale, allongee juste ce qu'il faut pour que la tete ne rattrape jamais l'ecriture
        const double life = window * (1.0 - p) / std::max (0.02, ratio - 1.0);      // en echantillons
        const double cMax = std::max (0.0, h.chaos), pMax = std::max (0.0, h.kick);
        const double tau = 1.0 / std::max (1.0e-9, 1.0 - h.kk);
        const double extra = std::min (life, 0.2 * fs) * ratio * (std::exp2 (cMax / 1200.0) - 1.0)
                           + tau * pMax * (1.0 - std::exp (-std::min (life, 0.2 * fs) / tau));
        h.delay = window * (1.0 - p) + extra + 4.0 + tune.extraMs * 0.001 * fs + panicV * tune.pvRoom * 0.001 * fs + (startJ > 0 ? startJ * (1.0 + rnd()) : 0.0);
    }
    double read (double d) const
    {
        const double pos = (double) w - d; const auto i = (int64_t) std::floor (pos); const double t = pos - (double) i;
        auto s = [&] (int64_t k) { return (double) buf[(size_t) (k & (size - 1))]; };
        const double a = s (i - 1), b = s (i), c = s (i + 1), e = s (i + 2);
        return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a)));
    }

    Tune tune; double fs = 48000, half = 1150, window = 2300, phase = 0, kickK = 1, lfo = 0, v0 = 0, v1 = 0;
    int size = 0, fbPos = 0; int64_t w = 0; uint32_t rng = 1;
    std::vector<float> buf, fb; Head head[2]; Biquad aa[2], hp;
};

// adoucissement de l'extreme aigu mesure sur The Noise (-0,7 dB a 8 kHz, -4,4 dB a 20 kHz) : un pole + un zero,
// coefficients ajustes pour chaque frequence d'echantillonnage (moins de 0,25 dB d'ecart de 2 a 20 kHz)
struct Rolloff
{
    double a = 1, z = 0, y = 0, x1 = 0;
    void prepare (double fs)
    {
        static const double t[][3] { { 44100, 40000, 0.20 }, { 48000, 30750, 0.20 }, { 88200, 21250, 0.40 }, { 96000, 20250, 0.40 }, { 176400, 17000, 0.36 }, { 192000, 16750, 0.32 } };
        int k = 0; while (k < 4 && fs > t[k + 1][0]) ++k;
        const double u = std::clamp ((fs - t[k][0]) / (t[k + 1][0] - t[k][0]), 0.0, 1.0);
        const double fc = t[k][1] + u * (t[k + 1][1] - t[k][1]); z = t[k][2] + u * (t[k + 1][2] - t[k][2]);
        a = 1.0 - std::exp (-2.0 * kPi * fc / fs); y = x1 = 0;
    }
    float tick (float x) { y = a * ((1.0 - z) * x + z * x1) + (1.0 - a) * y; x1 = x; if (std::abs (y) < 1.0e-25) y = 0; return (float) y; }
};

class Engine
{
public:
    Tune tune;
    void prepare (double sampleRate, uint32_t seed = 1)
    {
        fs = sampleRate;
        for (int c = 0; c < 2; ++c) { ch[c].prepare (fs, seed + 17u * (uint32_t) c, tune); roll[c].prepare (fs); }
        for (auto* s : { &sIn, &sOut, &sBlend, &sPanic, &sChaos, &sSpeed }) { s->prepare (fs, 25.0); s->snap (0); }
        sBlend.prepare (fs, 18.0); sOut.prepare (fs, 80.0); sIn.prepare (fs, 40.0); first = true; semis = 0; oct = 0; wet = 0; env = 0; gate = 1; hold = 0;
        envK = (float) std::exp (-1000.0 / (tune.gateEnvMs * fs)); wetUp = (float) (1.0 / (0.003 * fs)); wetDn = (float) (1.0 / (0.002 * fs));
        gUp = (float) (1.0 - std::exp (-1.0 / (0.0015 * fs))); gDn = (float) (1.0 - std::exp (-1000.0 / (tune.gateRelMs * fs)));
        gateRelK = 1; holdN = (int) (tune.gateHoldMs * 0.001 * fs); gFloor = dbToGain ((float) tune.gateFloorDb); rest = dbToGain ((float) tune.restDb);
    }
    float gateOpen() const { return gate; }
    float shiftNow() const { return (float) (semis / 24.0); }       // 0..1 : hauteur atteinte (animation)

    void process (float* const* io, int numCh, int n, const Params& p)
    {
        numCh = std::min (numCh, 2);
        const float in = dbToGain (p.inputDb), out = dbToGain (p.outputDb);
        if (first) { sIn.snap (in); sOut.snap (out); sBlend.snap (p.blend); sPanic.snap (p.panic); sChaos.snap (p.chaos); sSpeed.snap (p.speed); first = false; }
        const double target = p.octave == 2 ? 24.0 : p.octave == 1 ? 12.0 : 0.0;
        // seuil reel mesure sur The Noise : -93,1 dB a -91,6 dB de course (affiche : -90 a 0 dB)
        // au-dela de 75 % de course, le seuil monte un peu plus vite (The Noise coupe le signal d'essai de -18 dBFS des 80 %)
        const float gx = (p.gateDb + 90.0f) / 90.0f, gk = std::clamp ((gx - 0.75f) / 0.05f, 0.0f, 1.0f);
        const bool gateOn = p.gateDb > -89.5f; const float thr = dbToGain (-93.14f + 91.63f * gx + 2.5f * gk * gk);
        for (int i = 0; i < n; ++i)
        {
            const float gi = sIn.tick (in), go = sOut.tick (out), bl = sBlend.tick (p.blend);
            const float pa = sPanic.tick (p.panic), chs = sChaos.tick (p.chaos), sp = sSpeed.tick (p.speed);
            if ((ctr++ & 15) == 0)
            {
                for (int c = 0; c < numCh; ++c) ch[c].startJ = 0.5 * tune.sjMs * 0.001 * fs * (chs > 0 ? std::pow ((double) chs, tune.sjPow) : 0.0), ch[c].loopMod = 0.001 * fs * (tune.lmMs * std::pow ((double) chs, tune.lmPow) + tune.lmPanMs * pa);
                for (int c = 0; c < numCh; ++c) { ch[c].panicV = tune.pvAmt * p.calPanic * std::pow ((double) pa, tune.pvPow); ch[c].pvRate = p.calPanicRate; ch[c].kick2K = p.calKick2; ch[c].loopK = p.calLoop; }
                chaosC = tune.chaosMax * p.calChaos * std::pow ((double) chs, tune.chaosPow);
                fbG = (float) std::min (0.985, tune.fbMax * p.calSpeed * std::pow ((double) sp, tune.fbPow));
                if (p.calGateRel != gateRelK) { gateRelK = p.calGateRel; gDn = (float) (1.0 - std::exp (-1000.0 / (tune.gateRelMs * gateRelK * fs))); }
                { const double u = std::max (0.0, ((double) sp - tune.fbTrimFrom) / (1.0 - tune.fbTrimFrom)); fbTrim = dbToGain ((float) (tune.fbTrimDb * u * u + tune.fbMidDb * 4.0 * sp * (1.0 - sp) + tune.fbChaosDb * std::min (1.0, 1.8 * chs) * std::clamp (((double) sp - 0.4) / 0.2, 0.0, 1.0) + tune.panicDb * pa * pa * std::min (1.0, 2.0 * chs) + p.calWetDb)); }
                wetG = bl; dryG = 0.9716f * (1.0f - bl);                      // melange lineaire
            }
            // gate commun aux deux voies
            float pk = 0; for (int c = 0; c < numCh; ++c) { io[c][i] *= gi; pk = std::max (pk, std::abs (io[c][i])); }
            env = std::max (pk, env * envK);
            if (! gateOn || env >= thr) hold = holdN; else if (hold > 0) --hold;
            gate += ((hold > 0 ? 1.0f : 0.0f) - gate) * (hold > 0 ? gUp : gate < gCut ? gUp : gDn);   // sous -65 dB, silence franc

            // montee reguliere en demi-tons, retour immediat
            if (p.octave != oct)
            {
                if (oct == 0) for (int c = 0; c < numCh; ++c) ch[c].trigger (chaosC);
                from = oct == 0 ? 0.0 : semis; glide = 0; if (p.octave != 0) dest = target; oct = p.octave;
            }
            if (oct != 0)
            {
                glide = p.riseMs < 0.5f ? 1.0 : std::min (1.0, glide + 1000.0 / ((double) p.riseMs * fs));
                semis = from + (dest - from) * glide;
            }
            wet = oct != 0 ? std::min (1.0f, wet + wetUp) : std::max (0.0f, wet - wetDn);
            if (semis != ratioOf) { ratioOf = semis; ratio = std::exp2 (semis / 12.0); for (int c = 0; c < numCh; ++c) ch[c].setCutoff (ratio); }
            for (int c = 0; c < numCh; ++c)
            {
                const float dry = io[c][i] * (gFloor + (1.0f - gFloor) * gate); ch[c].write (tune.fbPre > 0.5 ? ch[c].loop (dry, fbG) : dry);
                const float dOut = roll[c].tick (dry) * rest; float y = dOut;
                if (wet > 0)
                {
                    const float s = ch[c].tick (ratio, chaosC, fbG) * fbTrim;
                    y = dOut * (1.0f - wet) + (dry * dryG + s * wetG) * wet;
                }
                io[c][i] = y * go;
            }
            if (wet <= 0 && oct == 0) semis = 0;
        }
    }
private:
    double fs = 48000, semis = 0, from = 0, dest = 0, glide = 1, ratio = 1, ratioOf = 0, chaosC = 0;
    Channel ch[2]; Rolloff roll[2]; Smooth sIn, sOut, sBlend, sPanic, sChaos, sSpeed;
    float gateRelK = 1;
    float env = 0, gate = 1, wet = 0, envK = 0, gUp = 1, gDn = 1, wetUp = 1, wetDn = 1, fbG = 0, fbTrim = 1, wetG = 1, dryG = 0, gFloor = 0, gCut = 0.00056f, rest = 1;
    int hold = 0, holdN = 1, oct = 0; unsigned ctr = 0; bool first = true;
};
} // namespace noize
