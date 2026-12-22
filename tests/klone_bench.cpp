// Noize passe dans les memes mesures que Klone (Analysis.h) : balayage de chaque potard.
#include "Analysis.h"
#include "../NoizeDSP.h"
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
int main (int c, char** v) {
  std::map<std::string, double*> tk { { "cm", &T.chaosMax }, { "cp", &T.chaosPow }, { "pm", &T.panicMs }, { "pp", &T.panicPow }, { "fa", &T.fbAp }, { "aa", &T.aa }, { "kt", &T.kickTauMs }, { "kr", &T.kickRatio }, { "ph", &T.panicHz }, { "hw", &T.halfWindowMs }, { "fm", &T.fbMax }, { "fp", &T.fbPow }, { "fd", &T.fbMs }, { "ps", &T.panicSplit }, { "pre", &T.fbPre }, { "ft", &T.fbTrimDb }, { "pp2", &T.panicPost }, { "tf", &T.fbTrimFrom }, { "c2", &T.chaos2 }, { "k2", &T.kick2 }, { "hx", &T.panicHeadExp }, { "cb", &T.chaosBias2 }, { "kt2", &T.kickTau2 } };
  std::string what = c > 1 ? v[1] : "all"; int steps = 11; for (int i = 2; i < c; ++i) { std::string s = v[i]; auto e = s.find ('='); if (s.substr (0, e) == "n") steps = atoi (s.c_str() + e + 1); else *tk.at (s.substr (0, e)) = atof (s.c_str() + e + 1); }
  R r; if (what == "test") { int st, ri, cp; double on, off; std::scanf ("%d %d %d %lf %lf", &st, &ri, &cp, &on, &off); Pos p; double z; while (std::scanf ("%lf", &z) == 1) p.push_back (z); Context q; q.param = cp; q.on = on; q.off = off; auto d = measure (r, p, cp >= 0 ? &q : nullptr, true, st != 0, 0.6, nullptr, ri != 0); for (int i = 0; i < ND; ++i) std::printf ("%s%.4f", i ? "," : "[[", std::isnan (d.v[(size_t) i]) ? -999. : d.v[(size_t) i]); for (int i = 0; i < kBands; ++i) std::printf ("%s%.4f", i ? "," : "],[", d.bands[(size_t) i]); std::printf ("]]"); return 0; }
  if (what == "pos") { Pos p; double z; while (std::scanf ("%lf", &z) == 1) p.push_back (z); while (p.size() < 10) p.push_back (0); Context q; q.param = p[P2] > .5 ? P2 : P1; q.on = 1; auto d = measure (r, p, &q, true, false); for (int i = 0; i < ND; ++i) std::printf ("%s%.4f", i ? "," : "[[", std::isnan (d.v[(size_t) i]) ? -999. : d.v[(size_t) i]); for (int i = 0; i < kBands; ++i) std::printf ("%s%.4f", i ? "," : "],[", d.bands[(size_t) i]); std::printf ("]]"); return 0; }
  Context cx; cx.param = P1; cx.on = 1; const char* nm[NP] = { "", "", "Panic", "Chaos", "Speed", "Rise Time", "Input Gain", "Output Gain", "Gate", "Blend" };
  Pos n0 { 1, 0, 0, 0, .5, .1, .5, .5, 0, 1 }; std::printf ("{");
  bool f0 = true; auto num = [] (double d) { if (std::isnan (d)) std::printf ("null"); else std::printf ("%.4f", d); };
  auto dump = [&] (const Desc& d) { std::printf ("{\"v\":["); for (int i = 0; i < ND; ++i) { if (i) std::printf (","); num (d.v[(size_t) i]); } std::printf ("],\"b\":["); for (int i = 0; i < kBands; ++i) { if (i) std::printf (","); num (d.bands[(size_t) i]); } std::printf ("]}"); };
  for (int k = PPANIC; k < NP; ++k) { if (what != "all" && what != nm[k]) continue; std::printf ("%s\"%s\":[", f0 ? "" : ",", nm[k]); f0 = false;
    for (int i = 0; i < steps; ++i) { Pos p = n0; p[(size_t) k] = (double) i / (steps - 1); if (i) std::printf (","); dump (measure (r, p, &cx, true, k == PGATE, 0.6, nullptr, k == PRISE)); } std::printf ("]"); }
  if (what == "all" || what == "ctx") for (int k = 0; k < 3; ++k) { Pos p = n0; p[P1] = k == 1; p[P2] = k == 2; Context c2; c2.param = k == 2 ? P2 : P1; c2.on = 1; std::printf ("%s\"ctx%d\":", f0 ? "" : ",", k); f0 = false; dump (measure (r, p, &c2, k > 0)); }
  std::printf ("}\n"); }
