// NOIZE (NINE HANDS | DSP) : moteur. C++17 pur, sans dependance, aucune allocation apres prepare().
// Structure deduite de mesures (signaux envoyes a l'entree, sortie analysee) :
//   entree -> gate -> transposeur a deux tetes de lecture (fenetre sinus, croisement a puissance constante)
//          -> SPEED (reinjection de 3 ms en phase inversee) -> blend -> sortie
//   CHAOS : ecart de hauteur tire au hasard a chaque passage de tete, tenu pendant tout le passage
//   PANIC : coup de hauteur au depart de chaque passage, qui retombe vers la note
//   Tirages independants a gauche et a droite.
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
};

// constantes calees sur les mesures
struct Tune
{
    double halfWindowMs = 23.958;                     // ecart entre les deux tetes (41,74 Hz a +1, 125,2 Hz a +2)
    double chaosMax = 218.0, chaosPow = 1.10;         // cents : part tenue
    double kickRatio = 6.0, kickTauMs = 10.4;          // part qui retombe (x part tenue)
    double panicMs = 1.40, panicPow = 2.81, panicHz = 398.0;   // amplitude du tremblement (ms), tirages par seconde
    double aa = 0.46;
    double fbMs = 3.0, fbMax = 0.9, fbPow = 2.0, fbAp = -0.2;   // fbAp : coefficient passe-tout de la boucle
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
        fbLen = std::max (1, (int) std::lround (tune.fbMs * 0.001 * fs)); fb.assign ((size_t) fbLen, 0.0f); fbPos = 0;
        kickK = std::exp (-1000.0 / (tune.kickTauMs * fs));
        reset();
    }
    void reset()
    {
        std::fill (buf.begin(), buf.end(), 0.0f); std::fill (fb.begin(), fb.end(), 0.0f);
        head[0] = head[1] = {}; aa[0] = aa[1] = {}; setCutoff (1.0); phase = 0; lfo = v0 = v1 = 0;
    }
    // depart d'un effet : une seule tete au milieu de sa fenetre, l'autre a sa naissance
    void trigger (double chaosC)
    {
        phase = 0.5;
        launch (head[0], chaosC, 0.5, 2.0); launch (head[1], chaosC, 0.0, 2.0);
        std::fill (fb.begin(), fb.end(), 0.0f);
    }
    // anti-repliement : l'aigu qui depasserait la limite une fois transpose est retire avant la lecture
    void setCutoff (double ratio) { const double f = std::min (0.45 * fs, 0.5 * tune.aa * fs * std::pow (2.0 / ratio, 0.6)); aa[0].lowpass (fs, f, 0.5412); aa[1].lowpass (fs, f, 1.3066); }
    void write (float x) { buf[(size_t) (w & (size - 1))] = (float) aa[1].tick (aa[0].tick (x)); ++w; }

    // ratio : transposition de base (1..4) ; panicS : tremblement en echantillons ; chaosC : cents ; g : reinjection
    float tick (double ratio, double panicS, double chaosC, float g)
    {
        phase += (ratio - 1.0) / window;
        if (phase >= 1.0) phase -= 1.0;
        double out = 0;
        // PANIC : tremblement aleatoire de la position de lecture, commun aux deux tetes (aucune derive lente)
        lfo += tune.panicHz / fs; if (lfo >= 1.0) { lfo -= 1.0; v0 = v1; v1 = rnd(); }
        const double jit = panicS * (1.0 + v0 + (v1 - v0) * (0.5 - 0.5 * std::cos (kPi * lfo)));
        for (int k = 0; k < 2; ++k)
        {
            auto& h = head[k];
            double p = phase + 0.5 * k; if (p >= 1.0) p -= 1.0;
            if (p < h.lastP - 0.25) launch (h, chaosC, p, ratio);      // la tete repart
            h.lastP = p;
            h.kick *= kickK;
            const double r = ratio * std::exp2 (h.chaos * (1.0 / 1200.0)) + h.kick;
            h.delay = std::min ((double) size - 8.0, std::max (3.0, h.delay + 1.0 - r));
            out += read (h.delay + jit) * std::sin (kPi * p);
        }
        // SPEED : reinjection courte en phase inversee
        const float d = fb[(size_t) fbPos], c = (float) tune.fbAp;              // boucle passe-tout (Schroeder)
        // passe-tout : z = d - c * (entree + c * d)... resolu sans retard nul grace a la boucle fermee
        const float y = ((float) out - g * (1.0f - c * c) * d) / (1.0f - g * c);
        const float v = y + c * d;
        fb[(size_t) fbPos] = std::abs (v) < 1.0e-20f ? 0.0f : v;
        if (++fbPos >= fbLen) fbPos = 0;
        return y;
    }

private:
    struct Head { double delay = 0, chaos = 0, kick = 0, lastP = 0; };

    double rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (double) rng / 2147483648.0 - 1.0; }

    void launch (Head& h, double chaosC, double p, double ratio)
    {
        h.chaos = chaosC * rnd();
        h.kick = chaosC * tune.kickRatio * 0.5 * (rnd() + rnd()) * (2.0 * 0.6931471805599453 / 1200.0);   // deplacement du retard, independant de l'octave
        h.lastP = p;
        // retard de depart : fenetre nominale, allongee juste ce qu'il faut pour que la tete ne rattrape jamais l'ecriture
        const double life = window * (1.0 - p) / std::max (0.02, ratio - 1.0);      // en echantillons
        const double cMax = std::max (0.0, h.chaos), pMax = std::max (0.0, h.kick);
        const double tau = 1.0 / std::max (1.0e-9, 1.0 - kickK);
        const double extra = std::min (life, 0.2 * fs) * ratio * (std::exp2 (cMax / 1200.0) - 1.0)
                           + tau * pMax * (1.0 - std::exp (-std::min (life, 0.2 * fs) / tau));
        h.delay = window * (1.0 - p) + extra + 4.0;
    }
    double read (double d) const
    {
        const double pos = (double) w - d; const auto i = (int64_t) std::floor (pos); const double t = pos - (double) i;
        auto s = [&] (int64_t k) { return (double) buf[(size_t) (k & (size - 1))]; };
        const double a = s (i - 1), b = s (i), c = s (i + 1), e = s (i + 2);
        return b + 0.5 * t * (c - a + t * (2 * a - 5 * b + 4 * c - e + t * (3 * (b - c) + e - a)));
    }

    Tune tune; double fs = 48000, half = 1150, window = 2300, phase = 0, kickK = 1, lfo = 0, v0 = 0, v1 = 0;
    int size = 0, fbLen = 1, fbPos = 0; int64_t w = 0; uint32_t rng = 1;
    std::vector<float> buf, fb; Head head[2]; Biquad aa[2];
};

class Engine
{
public:
    Tune tune;
    void prepare (double sampleRate, uint32_t seed = 1)
    {
        fs = sampleRate;
        for (int c = 0; c < 2; ++c) { ch[c].prepare (fs, seed + 17u * (uint32_t) c, tune); fast[c].prepare (4.0 * fs, 1); }
        for (auto* s : { &sIn, &sOut, &sBlend, &sPanic, &sChaos, &sSpeed }) { s->prepare (fs, 12.0); s->snap (0); }
        first = true; semis = 0; oct = 0; wet = 0; env = 0; gate = 1; hold = 0;
        envK = (float) std::exp (-1.0 / (0.020 * fs)); wetUp = (float) (1.0 / (0.003 * fs)); wetDn = (float) (1.0 / (0.002 * fs));
        gUp = (float) (1.0 - std::exp (-1.0 / (0.0015 * fs))); gDn = (float) (1.0 - std::exp (-1.0 / (0.030 * fs)));
    }
    float gateOpen() const { return gate; }
    float shiftNow() const { return (float) (semis / 24.0); }       // 0..1 : hauteur atteinte (animation)

    void process (float* const* io, int numCh, int n, const Params& p)
    {
        numCh = std::min (numCh, 2);
        const float in = dbToGain (p.inputDb), out = dbToGain (p.outputDb);
        if (first) { sIn.snap (in); sOut.snap (out); sBlend.snap (p.blend); sPanic.snap (p.panic); sChaos.snap (p.chaos); sSpeed.snap (p.speed); first = false; }
        const double target = p.octave == 2 ? 24.0 : p.octave == 1 ? 12.0 : 0.0;
        const bool gateOn = p.gateDb > -89.5f; const float thr = dbToGain (p.gateDb);
        for (int i = 0; i < n; ++i)
        {
            const float gi = sIn.tick (in), go = sOut.tick (out), bl = sBlend.tick (p.blend);
            const float pa = sPanic.tick (p.panic), chs = sChaos.tick (p.chaos), sp = sSpeed.tick (p.speed);
            if ((ctr++ & 15) == 0)
            {
                panicS = tune.panicMs * 0.001 * fs * std::pow ((double) pa, tune.panicPow);
                chaosC = tune.chaosMax * std::pow ((double) chs, tune.chaosPow);
                fbG = (float) (tune.fbMax * std::pow ((double) sp, tune.fbPow));
                wetG = bl; dryG = 1.0f - bl;                      // melange lineaire
            }
            // gate commun aux deux voies
            float pk = 0; for (int c = 0; c < numCh; ++c) { io[c][i] *= gi; pk = std::max (pk, std::abs (io[c][i])); }
            env = std::max (pk, env * envK);
            if (! gateOn || env >= thr) hold = (int) (0.040 * fs); else if (hold > 0) --hold;
            gate += ((hold > 0 ? 1.0f : 0.0f) - gate) * (hold > 0 ? gUp : gDn);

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
                const float dry = io[c][i] * gate; ch[c].write (dry); float y = dry;
                if (wet > 0)
                {
                    const float s = ch[c].tick (ratio, panicS, chaosC, fbG);
                    y = dry * (1.0f - wet) + (dry * dryG + s * wetG) * wet;
                }
                io[c][i] = y * go;
            }
            if (wet <= 0 && oct == 0) semis = 0;
        }
    }
private:
    double fs = 48000, semis = 0, from = 0, dest = 0, glide = 1, ratio = 1, ratioOf = 0, panicS = 0, chaosC = 0;
    Channel ch[2]; Smooth sIn, sOut, sBlend, sPanic, sChaos, sSpeed, fast[2];
    float env = 0, gate = 1, wet = 0, envK = 0, gUp = 1, gDn = 1, wetUp = 1, wetDn = 1, fbG = 0, wetG = 1, dryG = 0;
    int hold = 0, oct = 0; unsigned ctr = 0; bool first = true;
};
} // namespace noize
