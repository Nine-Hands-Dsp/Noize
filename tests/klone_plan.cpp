// Noize passe dans les memes mesures que Klone (Analysis.h) : balayage de chaque potard.
#include "Analysis.h"
#include NOIZE_H
#include <cstdio>
#include <cstdlib>
#include <string>
#include <map>
using namespace klone;
enum { P1, P2, PPANIC, PCHAOS, PSPEED, PRISE, PIN, POUT, PGATE, PBLEND, NP };
noize::Tune T;
struct R : Renderer {
  uint32_t seed = 1;
  static noize::Params conv (const Pos& p) { noize::Params q; q.panic = (float) p[PPANIC]; q.chaos = (float) p[PCHAOS]; q.speed = (float) p[PSPEED]; q.riseMs = (float) (1500 * std::pow (p[PRISE], 1 / 0.30103)); q.inputDb = (float) (-24 + 48 * p[PIN]); q.outputDb = (float) (-24 + 48 * p[POUT]); q.gateDb = (float) (-90 + 90 * p[PGATE]); q.blend = (float) p[PBLEND]; q.octave = p[P2] > .5 ? 2 : p[P1] > .5 ? 1 : 0; return q; }
  void render (const Pos& pos0, const Buf& in, Buf& l, Buf& r, const std::vector<Ev>& ev, double settle) override {
    noize::Engine e; e.tune = T; e.prepare (48000, seed++); Pos pos = pos0; const int s = (int) (settle * 48000); Buf a (s, 0.f), b = a; float* z[2] { a.data(), b.data() };
    for (int i = 0; i < s; i += 256) { float* q[2] { z[0] + i, z[1] + i }; e.process (q, 2, std::min (256, s - i), conv (pos)); }
    l = in; r = in; size_t k = 0; const int n = (int) in.size();
    for (int i = 0; i < n;) { while (k < ev.size() && ev[k].at <= i) { pos[(size_t) ev[k].param] = ev[k].value; ++k; } int m = std::min (256, n - i); if (k < ev.size()) m = std::min (m, ev[k].at - i); float* q[2] { l.data() + i, r.data() + i }; e.process (q, 2, m, conv (pos)); i += m; }
  }
};
static double smoothMs (Renderer& h, const Pos& pos, int param, double to, bool pitchFeature, bool pitched)
{
    const auto in = sine (kF0, kAmp, 1.6); Buf l, r; h.render (pos, in, l, r, { { param, to, 24000 } }, pitched ? 1.9 : 0.6); std::vector<double> t, v;
    if (pitchFeature) { for (auto& f : track (l, 12000, l.size(), false, 0.0025)) { t.push_back (f.t); v.push_back (f.c); } }
    else for (size_t a = 12000; a + 96 < l.size(); a += 96) { t.push_back ((double) (a + 48) / kFs); v.push_back (linToDb (rmsOf (l, a, 96))); }
    double before = 0, after = 0; int nb = 0, na = 0; for (size_t i = 0; i < t.size(); ++i) { if (std::isnan (v[i])) continue; if (t[i] > 0.3 && t[i] < 0.49) { before += v[i]; ++nb; } if (t[i] > 1.3) { after += v[i]; ++na; } } if (! nb || ! na) return NaN; before /= nb; after /= na;
    const double ch = after - before; if (std::abs (ch) < (pitchFeature ? 30 : 1.5)) return NaN; for (size_t i = 0; i < t.size(); ++i) if (t[i] >= 0.5 && ! std::isnan (v[i]) && std::abs (v[i] - before) >= 0.9 * std::abs (ch)) { bool stay = true; for (size_t j = i; j < std::min (t.size(), i + 8); ++j) stay = stay && (std::isnan (v[j]) || std::abs (v[j] - before) >= 0.85 * std::abs (ch)); if (stay) return std::max (0.0, (t[i] - 0.5) * 1000); } return NaN;
}
int main (int c, char** v) {
  std::map<std::string, double*> tk { { "hf", &T.hpHz }, { "hq", &T.hpQ }, { "tm", &T.fbMidDb }, { "pg", &T.panicDb }, { "sj", &T.sjMs }, { "sp", &T.sjPow }, { "pre", &T.fbPre }, { "lq", &T.lmPanMs }, { "xf", &T.phFree }, { "xp", &T.phPan }, { "pu", &T.pvTau2 }, { "fc", &T.fbChaosDb }, { "lm", &T.lmMs }, { "lh", &T.lmHz }, { "lp", &T.lmPow }, { "lt", &T.lmTone }, { "vh", &T.pvHz }, { "va", &T.pvAmt }, { "vp", &T.pvPow }, { "vs", &T.pvSplit }, { "vt", &T.pvTau }, { "vr", &T.pvRoom }, { "em", &T.extraMs }, { "cm", &T.chaosMax }, { "cp", &T.chaosPow }, { "aa", &T.aa }, { "kt", &T.kickTauMs }, { "kr", &T.kickRatio }, { "hw", &T.halfWindowMs }, { "fm", &T.fbMax }, { "fp", &T.fbPow }, { "fd", &T.fbMs }, { "ft", &T.fbTrimDb }, { "tf", &T.fbTrimFrom }, { "c2", &T.chaos2 }, { "k2", &T.kick2 }, { "cb", &T.chaosBias2 }, { "kt2", &T.kickTau2 } };
  int steps = 0; for (int i = 1; i < c; ++i) { std::string s = v[i]; auto e = s.find ('='); if (s.substr (0, e) == "n") steps = atoi (s.c_str() + e + 1); else *tk.at (s.substr (0, e)) = atof (s.c_str() + e + 1); }
  R r; std::setvbuf (stdout, nullptr, _IOLBF, 0); int st, ri, pit, cp, kind, par, pf, rep, xt, xd; double on, off, to;
  while (std::scanf ("%d %d %d %d %d %lf %lf %d %lf %d %d %d %d", &kind, &st, &ri, &pit, &cp, &on, &off, &par, &to, &pf, &rep, &xt, &xd) == 13) {
    Pos p (10); for (auto& z : p) if (std::scanf ("%lf", &z) != 1) return 1; r.seed = 1000 + 37u * (uint32_t) std::floor (1e4 * (p[2] + 3 * p[3] + 7 * p[4] + 11 * p[5] + 13 * p[6] + 17 * p[7] + 19 * p[8] + 23 * p[9]));
    auto num = [] (double d) { if (std::isnan (d) || std::isinf (d)) std::printf ("null"); else std::printf ("%.4f", d); };
    if (kind == 1) { double ms = smoothMs (r, p, par, to, pf, pit); std::printf ("{\"ms\":"); num (ms); std::printf ("}\n"); continue; }
    gRepeat = rep; gTimeFx = xt; gDyn = xd; Context q; q.param = cp; q.on = on; q.off = off; const auto d = measureAvg (r, p, cp >= 0 ? &q : nullptr, pit, st, 0.6, nullptr, ri);
    std::printf ("{"); for (int k = 0; k < ND; ++k) { std::printf ("\"d%d\":", k); num (d.v[(size_t) k]); std::printf (","); }
    std::printf ("\"thd\":"); num (d.thd); std::printf (",\"nature\":%d,\"x_rt60\":", d.nature); num (d.rt60); std::printf (",\"x_echo\":"); num (d.echo); std::printf (",\"x_fb\":"); num (d.fb); std::printf (",\"x_att\":"); num (d.att); std::printf (",\"x_rel\":"); num (d.rel);
    std::printf (",\"bands\":["); for (int b = 0; b < kBands; ++b) { if (b) std::printf (","); num (d.bands[(size_t) b]); } std::printf ("]}\n"); }
  return 0; }
