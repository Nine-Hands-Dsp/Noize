// NOIZE (NINE HANDS | DSP) : moteur. C++17 pur, sans dependance, aucune allocation apres prepare().
// Structure identifiee sur des enregistrements (sons purs, impulsions, bruit) :
//   entree -> gate -> boucle SPEED -> transposeur a deux tetes de lecture (fenetre sinus, puissance constante) -> blend -> sortie
//   SPEED : boucle de 6 ms en phase inversee ; la meme commande regle la vitesse d'un LFO sinus (0,05 a 8 Hz)
//   CHAOS : profondeur de ce LFO, et point de lecture de chaque tete tire au hasard a chaque grain puis rejoint en douceur
//   PANIC : deux voix de plus, jusqu'a +350 et -250 cents autour de l'octave (rien d'aleatoire)
//   Tirages independants a gauche et a droite ; LFO en phase.
//   Au repos seulement : +0,58 dB et leger adoucissement de l'extreme aigu.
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
    // etalonnage (reglages caches, 1 = valeurs de Tune) : niveau et desaccord des voix de PANIC, CHAOS, reinjection SPEED, retard de la boucle, constante de temps de CHAOS, niveau traite (dB), fermeture du gate
    // ajouts a l'original (tous neutres par defaut)
    bool  clean = false;                              // raccords cales sur la forme d'onde : octave sans tremblement
    bool  both = false, bothReady = false;            // avec octave = 2 : +1 en plus ; bothReady : memoire du +1 tenue prete
    float sub = 0.0f;                                 // 0..1 : octave en dessous, pendant l'effet
    float lfoHz = 0.0f, lfoPhase = -1.0f;             // balayage de SPEED cale sur le tempo (0 = libre), phase de l'hote (-1 = inconnue)
    float calPanic = 1, calPanicRate = 1, calChaos = 1, calSpeed = 1, calLoop = 1, calKick2 = 1, calWetDb = 0, calGateRel = 1;
};

// constantes identifiees sur des sons purs et des impulsions enregistres avec The Noise dans REAPER (22 dec. 2026)
struct Tune
{
    double windowMs = 47.9140;                        // duree lue par une tete ; les deux tetes sont decalees d'une demi-fenetre
    double delayMs = 5.93;                            // retard minimal de lecture
    // CHAOS : a chaque depart de grain, le point de lecture de la tete vise un nouveau retard tire entre 0 et jitMs, rejoint en douceur
    double jitMs = 21.0, jitTau = 13.0, jitTau2 = 0.25;   // etendue (ms), constante de temps (ms, a +1 octave), part de cette constante qui suit la cadence des grains
    double jitStep = 1.2;                             // petites corrections en cours de grain (ms)
    // SPEED : boucle courte en phase inversee, dont le retard est balaye par un LFO sinus
    double fbMs = 6.0246, fbMax = 0.952, fbLevel = 0.2, fbSoft = 0.5;   // retard, reinjection (x carre), baisse de niveau (x carre)
    double lfoMin = 0.05, lfoMax = 8.0;               // Hz, loi en x carre
    double lfoMs = 2.94, lfoFall = 0.5;                // profondeur (ms, CHAOS a fond), part perdue quand SPEED monte (x carre)
    // PANIC : deux voix de plus, une au-dessus et une au-dessous de l'octave
    double upCents = 350.0, downCents = -250.0;
    double sideMix = 0.77, mainDip = 0.23, panLevel = 0.2;
    double aa1 = 0.248, aa2 = 0.148;                  // anti-repliement (x frequence d'echantillonnage) a +1 et +2 octaves
    double wetDb = 0.0;                               // niveau de la voie transposee
    double hpHz = 1.5, hpQ = 0.0;                     // coupe-bas (composante continue) de la voie transposee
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

// memoire d'entree partagee par les tetes de lecture, avec une copie decimee pour chercher vite les raccords
struct Tape
{
    std::vector<float> buf, low; int size = 0, lowSize = 0, dec = 8, acc = 0; int64_t w = 0, lw = 0; double sum = 0;
    void prepare (double fs)
    {
        size = 1; while (size < (int) (0.25 * fs)) size <<= 1;
        dec = std::max (1, (int) std::lround (fs / 6000.0)); lowSize = 1; while (lowSize < size / dec + 8) lowSize <<= 1;
        buf.assign ((size_t) size, 0.0f); low.assign ((size_t) lowSize, 0.0f); w = lw = 0; acc = 0; sum = 0;
    }
    void write (float x, bool withLow)
    {
        buf[(size_t) (w & (size - 1))] = x; ++w;
        if (! withLow) return;
        sum += x; if (++acc >= dec) { low[(size_t) (lw & (lowSize - 1))] = (float) sum; ++lw; acc = 0; sum = 0; }
    }
    void clearLow() { std::fill (low.begin(), low.end(), 0.0f); acc = 0; sum = 0; }
    float at (int64_t k) const { return buf[(size_t) (k & (size - 1))]; }
    float lowAt (int64_t k) const { return low[(size_t) (k & (lowSize - 1))]; }
    double read (double d) const
    {
        const double pos = (double) w - d; const auto i = (int64_t) std::floor (pos); const double t = pos - (double) i;
        const double a = at (i - 1), b = at (i), c = at (i + 1), e = at (i + 2);
        return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a)));
    }
};

// lecture sans tremblement : une seule tete, qui saute d'un nombre entier de periodes (cherche par correlation) quand elle rattrape l'ecriture
struct CleanVoice
{
    double d = 0, d2 = 0, x = 0, step = 0, rho = 1, jit = 0, jitTo = 0, jitLeft = 0; bool fading = false;
    void start (double fs) { d = 0.013 * fs; fading = false; jit = jitTo = 0; jitLeft = 0; }

    template <class Rnd>
    double run (const Tape& t, double fs, double ratio, double jitMax, double jitK, double grain, Rnd&& unit)
    {
        const double speed = ratio - 1.0, minD = 0.001 * fs + 4.0, sp = std::abs (speed);
        const double fade = std::min (0.012 * fs, 0.012 * fs / std::max (0.3, sp));
        d = std::max (minD, d - speed); if (fading) d2 = std::max (minD, d2 - speed);
        if (! fading)
        {
            if (speed > 0.0 && d < minD + fade * speed + 1.0) jump (t, fs, 1, fade);
            else if (speed < 0.0 && d > minD + 0.044 * fs) jump (t, fs, -1, fade);
        }
        if (jitMax > 0.0) { if ((jitLeft -= sp) <= 0.0) { jitLeft = grain; jitTo = jitMax * unit(); } } else jitTo = 0.0;       // CHAOS : meme glissement que l'original, commun aux deux lectures
        jit += jitK * (jitTo - jit);
        double y = t.read (d + jit);
        if (fading)
        {
            x += step; const double b = 0.5 - 0.5 * std::cos (kPi * std::min (1.0, x)), a = 1.0 - b;
            y = (a * y + b * t.read (d2 + jit)) / std::sqrt (a * a + b * b + 2.0 * rho * a * b);
            if (x >= 1.0) { d = d2; fading = false; }
        }
        return y;
    }

private:
    void jump (const Tape& t, double fs, int dir, double fade)
    {
        const int dec = t.dec, lo = (int) (0.0135 * fs) / dec, hi = (int) (0.042 * fs) / dec, len = (int) (0.030 * fs) / dec;     // au moins la duree mangee par le fondu, au plus la periode d'une quinte de 7 cordes
        const int64_t p0 = (int64_t) std::floor (((double) t.w - d) / dec) - 1 - (t.w / dec - t.lw), end = dir > 0 ? std::min (t.lw - 1, p0 + (int64_t) (0.010 * fs) / dec) : p0;
        double ee = 1.0e-12; for (int i = 0; i < len; ++i) { const double v = t.lowAt (end - i); ee += v * v; }
        double best = -2; int lag = lo;
        for (int L = lo; L <= hi; ++L)
        {
            double c = 0, e2 = 1.0e-12;
            for (int i = 0; i < len; ++i) { const double v = t.lowAt (end - i - dir * L); c += v * t.lowAt (end - i); e2 += v * v; }
            const double r = c / std::sqrt (ee * e2) - 0.04 * (L - lo) / (hi - lo);          // a egalite, le saut le plus court : moins de retard
            if (r > best) { best = r; lag = L; }
        }
        // affinage a l'echantillon, puis entre deux echantillons
        const int64_t q0 = (int64_t) std::floor ((double) t.w - d) - (dir > 0 ? 0 : 1); const int n = (int) (0.030 * fs), st = std::max (1, dec / 3), m = lag * dec;
        double prev = -2, cur = -2, bl = -2, br = -2, top = -2; int fine = m; double last = -2;
        double e1 = 1.0e-12; for (int i = 0; i < n; i += st) { const double v = t.at (q0 - i); e1 += v * v; }
        for (int L = m - dec; L <= m + dec; ++L)
        {
            double c = 0, e2 = 1.0e-12;
            for (int i = 0; i < n; i += st) { const double v = t.at (q0 - i - dir * L); c += v * t.at (q0 - i); e2 += v * v; }
            prev = last; cur = c / std::sqrt (e1 * e2);
            if (cur > top) { top = cur; fine = L; bl = prev; br = -2; } else if (L == fine + 1) br = cur;
            last = cur;
        }
        double f = 0; if (bl > -1.5 && br > -1.5) { const double den = bl - 2.0 * top + br; if (den < -1.0e-12) f = std::clamp (0.5 * (bl - br) / den, -0.5, 0.5); }
        rho = std::clamp (top, 0.0, 1.0); d2 = std::max (0.001 * fs + 4.0, d + dir * (fine + f)); x = 0; step = 1.0 / fade; fading = true;
    }
};

// un transposeur complet : anti-repliement, memoire, voix d'octave et voix de PANIC
class Shifter
{
public:
    double jit = 0, jitTau = 700, jitStep = 0, base = 285;          // CHAOS (echantillons), retard minimal
    double up = 1, down = 1, mainG = 1, sideG = 0;                  // PANIC

    void prepare (double sampleRate, uint32_t seed, const Tune& t)
    {
        fs = sampleRate; tune = t; rng = seed * 2654435761u + 1u; window = tune.windowMs * 0.001 * fs; tape.prepare (fs);
        for (auto& v : voice) v = {};
        for (auto& v : cv) v.start (fs);
        for (auto& f : aa) f = {};
        roll.prepare (fs); setCutoff (1.0); cleanMix = 0; cleanInc = 1.0 / (0.02 * fs);
    }
    // depart d'un effet : une seule tete au milieu de sa fenetre, l'autre a sa naissance
    void trigger()
    {
        for (auto& v : voice) { v.phase = 0.5; for (int k = 0; k < 2; ++k) { auto& h = v.head[k]; h.target = h.pos = jit * unit(); h.lastP = k == 0 ? 0.5 : 0.0; h.third = k == 0 ? 1 : 0; } }
        for (auto& v : cv) v.start (fs);
    }
    // anti-repliement a pente raide : l'aigu qui depasserait la limite une fois transpose est retire avant la lecture
    void setCutoff (double ratio, bool clean = false)
    {
        const double o = std::log2 (std::max (1.0, ratio));
        const double f = std::min (0.45, o <= 1.0 ? (clean ? 0.88 : 1.0) * tune.aa1 * std::exp2 ((1.0 - o) * 0.86) : tune.aa1 * std::pow (tune.aa2 / tune.aa1, o - 1.0) * (clean ? 0.80 : 1.0)) * fs;
        static const double q[] { 0.5098, 0.6013, 0.9000, 2.5629 }; for (int k = 0; k < 4; ++k) aa[k].lowpass (fs, f, q[k]);
    }
    void write (float x, bool withLow)
    {
        double y = roll.tick (x); for (auto& f : aa) y = f.tick (y);
        tape.write ((float) y, withLow);
    }
    double tick (double ratio, bool clean)
    {
        cleanMix = clean ? std::min (1.0, cleanMix + cleanInc) : std::max (0.0, cleanMix - cleanInc);
        double out = 0;
        if (cleanMix < 1.0)
        {
            out = mainG * run (voice[0], ratio);
            if (sideG > 1.0e-5) out += sideG * (run (voice[1], ratio * up) + run (voice[2], ratio * down));
            else { voice[1].phase = voice[2].phase = voice[0].phase; }
        }
        if (cleanMix > 0.0)
        {
            double y = mainG * runClean (cv[0], ratio);
            if (sideG > 1.0e-5) y += sideG * (runClean (cv[1], ratio * up) + runClean (cv[2], ratio * down));
            out = cleanMix >= 1.0 ? y : out * std::cos (0.5 * kPi * cleanMix) + y * std::sin (0.5 * kPi * cleanMix);
        }
        return out;
    }

private:
    struct Head { double pos = 0, target = 0, lastP = 0; int third = 0; };
    struct Voice { double phase = 0; Head head[2]; };

    double rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (double) rng / 2147483648.0 - 1.0; }
    double unit() { return 0.5 + 0.5 * rnd(); }
    double tauK (double speed) const { return 1.0 / (jitTau * (1.0 - tune.jitTau2 + tune.jitTau2 / std::clamp (speed, 0.25, 8.0))); }

    double runClean (CleanVoice& v, double ratio) { return v.run (tape, fs, ratio, jit, tauK (ratio - 1.0), 0.5 * window, [this] { return unit(); }); }
    double run (Voice& v, double ratio)
    {
        const double speed = ratio - 1.0; v.phase += speed / window;
        if (v.phase >= 1.0) v.phase -= 1.0; else if (v.phase < 0.0) v.phase += 1.0;
        const double k = tauK (speed);
        double out = 0;
        for (int i = 0; i < 2; ++i)
        {
            auto& h = v.head[i]; double p = v.phase + 0.5 * i; if (p >= 1.0) p -= 1.0;
            if (std::abs (p - h.lastP) > 0.5) { h.target = jit * unit(); h.third = 0; }                                 // nouveau grain : nouveau point vise
            else if (h.third < 2 && p * 3.0 >= h.third + 1) { ++h.third; h.target += jitStep * rnd(); }
            h.lastP = p; h.pos += k * (h.target - h.pos);
            out += tape.read (std::max (3.0, window * (1.0 - p) + base + h.pos)) * std::sin (kPi * p);
        }
        return out;
    }

    Tune tune; double fs = 48000, window = 2300, cleanMix = 0, cleanInc = 0.001; uint32_t rng = 1;
    Tape tape; Voice voice[3]; CleanVoice cv[3]; Biquad aa[4]; Rolloff roll;
};

class Channel
{
public:
    Shifter main, second;                                           // second : +1 octave quand les deux footswitchs sont allumes
    double loopN = 288, loopG = 0, lfoInc = 0, lfoDepth = 0;        // SPEED

    void prepare (double sampleRate, uint32_t seed, const Tune& t)
    {
        fs = sampleRate; tune = t; main.prepare (fs, seed, t); second.prepare (fs, seed + 5003u, t); second.setCutoff (2.0);
        subTape.prepare (fs); sub.start (fs); for (auto& f : subLp) { f = {}; } subLp[0].lowpass (fs, 1800.0, 0.5412); subLp[1].lowpass (fs, 1800.0, 1.3066);
        fb.assign ((size_t) kFb, 0.0f); fbPos = 0; lfo = 0; hp = {}; if (tune.hpHz > 0) hp.highpass (fs, tune.hpHz, tune.hpQ);
    }
    // SPEED : reinjection courte en phase inversee ; le LFO balaie le retard de la boucle, CHAOS regle sa profondeur
    float loop (float in)
    {
        lfo += lfoInc; if (lfo >= 1.0) lfo -= 1.0;
        const double d = std::min ((double) kFb - 8.0, std::max (4.0, loopN + lfoDepth * std::sin (2.0 * kPi * lfo))), i0 = std::floor (d), t = d - i0;
        auto at = [&] (int k) { return (double) fb[(size_t) ((fbPos - (int) i0 - k) & (kFb - 1))]; };
        const double a = at (-1), b = at (0), e = at (1), h = at (2);
        const double cub = b + 0.5 * t * (e - a + t * (2 * a - 5 * b + 4 * e - h + t * (3 * (b - e) + h - a))), lin = b + t * (e - b);
        const double y = in - loopG * (cub + tune.fbSoft * (lin - cub));      // lecture un peu adoucie, comme The Noise : l'aigu s'use a chaque tour
        fb[(size_t) fbPos] = std::abs (y) < 1.0e-20 ? 0.0f : (float) y; fbPos = (fbPos + 1) & (kFb - 1);
        return (float) y;
    }
    // balayage cale sur l'hote : la phase rejoint celle du morceau sans saut
    void pullLfo (double target) { double e = target - lfo; e -= std::floor (e + 0.5); lfo += 0.01 * e; lfo -= std::floor (lfo); }
    float block (double x) { return (float) (tune.hpHz > 0 ? hp.tick (x) : x); }
    void subWrite (float x) { subTape.write (x, true); }
    float subTick() { double y = sub.run (subTape, fs, 0.5, 0.0, 0.0, 1.0, [] { return 0.0; }); for (auto& f : subLp) y = f.tick (y); return (float) y; }
    void subStart() { sub.start (fs); }

private:
    static constexpr int kFb = 16384;
    Tune tune; double fs = 48000, lfo = 0; int fbPos = 0;
    std::vector<float> fb; Biquad hp, subLp[2]; Tape subTape; CleanVoice sub;
};

class Engine
{
public:
    Tune tune;
    void prepare (double sampleRate, uint32_t seed = 1)
    {
        fs = sampleRate;
        for (int c = 0; c < 2; ++c) { ch[c].prepare (fs, seed + 17u * (uint32_t) c, tune); ch[c].main.base = ch[c].second.base = tune.delayMs * 0.001 * fs; roll[c].prepare (fs); }
        bothG = 0;
        for (auto* s : { &sIn, &sOut, &sBlend, &sPanic, &sChaos, &sSpeed, &sSub }) { s->prepare (fs, 25.0); s->snap (0); }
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
        if (first) { sIn.snap (in); sOut.snap (out); sBlend.snap (p.blend); sPanic.snap (p.panic); sChaos.snap (p.chaos); sSpeed.snap (p.speed); sSub.snap (p.sub); first = false; }
        const double target = p.octave == 2 ? 24.0 : p.octave == 1 ? 12.0 : 0.0;
        // seuil reel mesure sur The Noise : -93,1 dB a -91,6 dB de course (affiche : -90 a 0 dB)
        // au-dela de 75 % de course, le seuil monte un peu plus vite (The Noise coupe le signal d'essai de -18 dBFS des 80 %)
        const float gx = (p.gateDb + 90.0f) / 90.0f, gk = std::clamp ((gx - 0.75f) / 0.05f, 0.0f, 1.0f);
        const bool gateOn = p.gateDb > -89.5f; const float thr = dbToGain (-93.14f + 91.63f * gx + 2.5f * gk * gk);
        for (int i = 0; i < n; ++i)
        {
            const float gi = sIn.tick (in), go = sOut.tick (out), bl = sBlend.tick (p.blend);
            const float pa = sPanic.tick (p.panic), chs = sChaos.tick (p.chaos), sp = sSpeed.tick (p.speed), sb = sSub.tick (p.sub);
            if ((ctr++ & 15) == 0)
            {
                const double c0 = chs, s2 = (double) sp * sp, p0 = pa, m = 1.0 - tune.mainDip * p0 * p0, sd = tune.sideMix * p0 * p.calPanic, nrm = 1.0 / std::sqrt (m * m + 2.0 * sd * sd);
                if (p.calGateRel != gateRelK) { gateRelK = p.calGateRel; gDn = (float) (1.0 - std::exp (-1000.0 / (tune.gateRelMs * gateRelK * fs))); }
                for (int c = 0; c < numCh; ++c)
                {
                    auto& h = ch[c]; const double ms = 0.001 * fs;
                    for (auto* q : { &h.main, &h.second })
                    {
                        q->jit = tune.jitMs * ms * c0 * p.calChaos; q->jitStep = tune.jitStep * ms * c0 * p.calChaos * 1.73; q->jitTau = tune.jitTau * ms * p.calKick2;
                        q->up = std::exp2 (tune.upCents * p0 * p.calPanicRate / 1200.0); q->down = std::exp2 (tune.downCents * p0 * p.calPanicRate / 1200.0);
                        q->mainG = m * nrm; q->sideG = sd * nrm;
                    }
                    h.loopN = tune.fbMs * ms * p.calLoop; h.loopG = std::min (0.985, tune.fbMax * s2 * p.calSpeed);
                    h.lfoInc = (p.lfoHz > 0 ? (double) p.lfoHz : tune.lfoMin + (tune.lfoMax - tune.lfoMin) * s2) / fs; h.lfoDepth = tune.lfoMs * ms * c0 * (1.0 - tune.lfoFall * s2);
                    if (p.lfoHz > 0 && p.lfoPhase >= 0) h.pullLfo (p.lfoPhase + i * h.lfoInc);
                }
                fbTrim = (float) ((1.0 - tune.fbLevel * s2) * (1.0 + tune.panLevel * p0 * p0)) * dbToGain (p.calWetDb + (float) tune.wetDb);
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
                if (oct == 0) for (int c = 0; c < numCh; ++c) { ch[c].main.trigger(); ch[c].second.trigger(); ch[c].subStart(); }
                from = oct == 0 ? 0.0 : semis; glide = 0; if (p.octave != 0) dest = target; oct = p.octave;
            }
            if (oct != 0)
            {
                glide = p.riseMs < 0.5f ? 1.0 : std::min (1.0, glide + 1000.0 / ((double) p.riseMs * fs));
                semis = from + (dest - from) * glide;
            }
            wet = oct != 0 ? std::min (1.0f, wet + wetUp) : std::max (0.0f, wet - wetDn);
            if (semis != ratioOf || p.clean != cleanOf)
            {
                ratioOf = semis; cleanOf = p.clean; ratio = std::exp2 (semis / 12.0); ratio2 = std::exp2 (std::min (12.0, from > 0 ? 12.0 : 0.5 * semis) / 12.0);
                for (int c = 0; c < numCh; ++c) { ch[c].main.setCutoff (ratio, p.clean); ch[c].second.setCutoff (2.0, p.clean); }
            }
            const bool two = p.both && p.octave == 2;
            if (two && bothG <= 0 && oct != 0) for (int c = 0; c < numCh; ++c) ch[c].second.trigger();
            bothG = two ? std::min (1.0f, bothG + wetUp * 0.5f) : std::max (0.0f, bothG - wetUp * 0.5f);
            for (int c = 0; c < numCh; ++c)
            {
                const float dry = io[c][i] * (gFloor + (1.0f - gFloor) * gate); { const float lp = ch[c].loop (dry); ch[c].main.write (lp, true); if (p.both || p.bothReady || bothG > 0) ch[c].second.write (lp, true); if (p.sub > 0 || sb > 1.0e-4f) ch[c].subWrite (dry); }
                const float dOut = roll[c].tick (dry) * rest; float y = dOut;
                if (wet > 0)
                {
                    double sh = ch[c].main.tick (ratio, p.clean);
                    if (bothG > 0) sh = sh * (1.0 - 0.25 * bothG) + 0.75 * bothG * ch[c].second.tick (ratio2, p.clean);       // +1 et +2 ensemble
                    float s = ch[c].block (sh) * fbTrim;
                    if (sb > 1.0e-4f) s += sb * ch[c].subTick();
                    y = dOut * (1.0f - wet) + (dry * dryG + s * wetG) * wet;
                }
                io[c][i] = y * go;
            }
            if (wet <= 0 && oct == 0) semis = 0;
        }
    }
private:
    double ratio2 = 1, fs = 48000, semis = 0, from = 0, dest = 0, glide = 1, ratio = 1, ratioOf = 0;
    Channel ch[2]; Rolloff roll[2]; Smooth sIn, sOut, sBlend, sPanic, sChaos, sSpeed, sSub;
    float gateRelK = 1, bothG = 0;
    float env = 0, gate = 1, wet = 0, envK = 0, gUp = 1, gDn = 1, wetUp = 1, wetDn = 1, fbTrim = 1, wetG = 1, dryG = 0, gFloor = 0, gCut = 0.00056f, rest = 1;
    int hold = 0, holdN = 1, oct = 0; unsigned ctr = 0; bool first = true, cleanOf = false;
};
} // namespace noize
