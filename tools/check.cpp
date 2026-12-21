// Captures de la fenetre et des menus, et controles automatiques (son, footswitchs, MIDI, etat, scintillement).
#include "PluginEditor.h"
#include <iostream>
using namespace juce;
static int bad = 0;
static void ok (bool c, const String& t) { std::cout << (c ? "ok    " : "ECHEC ") << t << std::endl; if (! c) ++bad; }
static void save (const Image& im, const File& f) { f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (im, o); }
static Image shot (NoizeEditor& e, float sc) { Image im (Image::RGB, roundToInt (e.getWidth() * sc), roundToInt (e.getHeight() * sc), true); Graphics g (im); g.addTransform (AffineTransform::scale (sc)); e.paintEntireComponent (g, true); return im; }
static double diff (const Image& a, const Image& b, Rectangle<int> r) { double m = 0; for (int y = r.getY(); y < r.getBottom(); ++y) for (int x = r.getX(); x < r.getRight(); ++x) { auto p = a.getPixelAt (x, y), q = b.getPixelAt (x, y); m = jmax (m, (double) std::abs (p.getRed() - q.getRed()), (double) std::abs (p.getGreen() - q.getGreen()), (double) std::abs (p.getBlue() - q.getBlue())); } return m; }
static void pump (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); }

int main (int c, char** v)
{
    ScopedJuceInitialiser_GUI gui; const File out (File::getCurrentWorkingDirectory().getChildFile (c > 1 ? v[1] : "shots")); out.createDirectory();
    using P = NoizeProcessor; P p; const int n = 512; const double sr = 48000; p.setRateAndBufferSizeDetails (sr, n); p.prepareToPlay (sr, n);
    AudioBuffer<float> b (2, n); double ph = 0; const float restG = Decibels::decibelsToGain (0.58f); float pk = 0; bool fin = true;
    auto run = [&] (int blocks, MidiBuffer* first = nullptr, AudioBuffer<float>* rec = nullptr) { pk = 0; for (int k = 0; k < blocks; ++k) { for (int i = 0; i < n; ++i) { const float s = 0.2f * (float) std::sin (ph); ph += 2 * MathConstants<double>::pi * 196.0 / sr; b.setSample (0, i, s); b.setSample (1, i, s); } AudioBuffer<float> dry (b); MidiBuffer m; if (k == 0 && first) m = *first; p.processBlock (b, m); for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < n; ++i) { const float x = b.getSample (ch, i); fin = fin && std::isfinite (x); pk = jmax (pk, std::abs (x)); if (rec) rec->setSample (ch, k * n + i, x - restG * dry.getSample (ch, i)); } } };
    auto rms = [&] (AudioBuffer<float>& r) { return r.getRMSLevel (0, 0, r.getNumSamples()); };
    AudioBuffer<float> d (2, 40 * n);
    run (40, nullptr, &d); ok (rms (d) < 2e-3f, "repos : +0,58 dB et aigu adouci, comme The Noise (" + String (rms (d)) + ")");
    p.pressFoot (0, true); run (40, nullptr, &d); ok (rms (d) > 0.05f && p.octaveNow() == 1, "HOLD : appui = +1 octave");
    p.pressFoot (0, false); run (4); run (40, nullptr, &d); ok (rms (d) < 2e-3f, "HOLD : relache = son direct");
    p.setPlain (P::pMode, 1); p.pressFoot (1, true); p.pressFoot (1, false); ok (p.octaveNow() == 2, "LATCH : un appui reste sur +2"); p.pressFoot (0, true); p.pressFoot (0, false); ok (p.octaveNow() == 1, "LATCH : +1 remplace +2"); p.pressFoot (0, true); ok (p.octaveNow() == 0, "LATCH : second appui eteint"); p.setPlain (P::pMode, 0);
    auto cc = [&] (int num, int val, int at = 0) { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, num, val), at); run (1, &m); };
    p.learnTarget = P::pOct2; cc (30, 127); cc (30, 0); pump (60); ok (p.ccMap[P::pOct2].load() == 30 && p.octaveNow() == 0, "MIDI Learn : le CC d'apprentissage n'agit pas");
    cc (30, 127); run (30, nullptr, &d); ok (rms (d) > 0.05f, "MIDI : effet immediat, avant le thread de messages"); pump (60); ok (p.octaveNow() == 2, "MIDI HOLD : 127 = allume"); cc (30, 0); pump (60); ok (p.octaveNow() == 0, "MIDI HOLD : 0 = eteint");
    p.setPlain (P::pMode, 1); p.setPlain (P::pMidiFs, 1); cc (30, 127); cc (30, 0); pump (60); ok (p.octaveNow() == 2, "MIDI LATCH momentane : un appui bascule"); cc (30, 127); cc (30, 0); pump (60); ok (p.octaveNow() == 0, "MIDI LATCH momentane : second appui eteint"); p.setPlain (P::pMidiFs, 0); p.setPlain (P::pMode, 0);
    p.learnTarget = P::pPanic; cc (11, 64); for (int q = 0; q < 128; ++q) cc (11, q); pump (60); ok (p.plain (P::pPanic) > 0.999f, "pedale d'expression : 100 % atteint"); { MidiBuffer m; m.addEvent (MidiMessage::programChange (1, 3), 0); run (1, &m); pump (60); ok (p.currentPreset.load() == 3, "Program Change : preset 4"); }
    for (double r : { 44100.0, 96000.0, 192000.0 }) { p.prepareToPlay (r, n); for (int o = 1; o <= 2; ++o) for (int q = 0; q < p.getNumPrograms(); ++q) { p.setCurrentProgram (q); p.setPlain (P::pOct1, o == 1); p.setPlain (P::pOct2, o == 2); run (60); ok (fin && pk < 3.0f, String (r, 0) + " Hz +" + String (o) + " " + p.getProgramName (q) + " : crete " + String (pk, 2)); } }
    p.setPlain (P::pOct2, 0); p.prepareToPlay (sr, n); p.setPlain (P::pSpeed, 1); p.setPlain (P::pMode, 1); p.setPlain (P::pOct1, 1); MemoryBlock st; p.getStateInformation (st); { P z; z.setStateInformation (st.getData(), (int) st.getSize()); ok (z.plain (P::pSpeed) == 1.0f && z.octaveNow() == 1 && z.ccMap[P::pOct2].load() == 30, "projet : reglages et MIDI retrouves"); } p.setPlain (P::pMode, 0); p.getStateInformation (st); { P z; z.setStateInformation (st.getData(), (int) st.getSize()); ok (z.octaveNow() == 0, "projet en HOLD : aucune octave bloquee"); } p.setPlain (P::pOct1, 0);

    p.setCurrentProgram (0);
    std::unique_ptr<NoizeEditor> e (static_cast<NoizeEditor*> (p.createEditor())); ok (e->getHeight() == 495 && e->getConstrainer()->getMinimumHeight() == 495, "fenetre 60 % = taille minimale");
    e->tick(); e->capture (1); auto a = shot (*e, 1); save (a, out.getChildFile ("60.png")); ok (diff (a, shot (*e, 1), a.getBounds()) == 0, "deux dessins identiques");
    p.setPlain (P::pChaos, 0.62f); e->tick(); e->capture (1); auto s = shot (*e, 1); save (s, out.getChildFile ("etat.png")); auto low = a.getBounds().withTrimmedTop (roundToInt (495 * 0.40f)); ok (diff (a, s, low) == 0, "ligne d'etat : le reste de la facade ne change pas"); ok (p.presetName().endsWith ("*"), "preset marque modifie");
    p.setCurrentProgram (4); e->tick(); ok (! p.presetName().contains ("*"), "nouveau preset : pas d'etoile"); e->capture (1); save (shot (*e, 1), out.getChildFile ("preset.png")); p.setCurrentProgram (0);
    p.setPlain (P::pMode, 1); p.setPlain (P::pOct1, 1); for (int i = 0; i < 90; ++i) { e->tick(); Thread::sleep (30); } e->setWindowHeight (743); e->tick(); e->capture (2); save (shot (*e, 2), out.getChildFile ("100x2.png")); e->capture (1.25f); save (shot (*e, 1.25f), out.getChildFile ("100x125.png"));
    std::function<void (const PopupMenu&, int)> dump = [&] (const PopupMenu& m, int dp) { for (PopupMenu::MenuItemIterator it (m); it.next();) { auto& i = it.getItem(); std::cout << String::repeatedString ("   ", dp) << (i.isSeparator ? "---" : (i.isTicked ? "[x] " : "") + i.text + (i.isEnabled || i.isSectionHeader ? "" : "  (gris)")) << std::endl; if (i.subMenu) dump (*i.subMenu, dp + 1); } };
    dump (e->buildContextMenu(), 0); std::cout << "== potard" << std::endl; dump (e->buildContextMenu (0), 0);
    e.reset(); std::cout << (bad ? String (bad) + " echec(s)" : String ("TOUT EST BON")) << std::endl; return bad;
}
