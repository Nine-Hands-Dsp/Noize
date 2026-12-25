#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

const std::vector<NoizePreset>& NoizeProcessor::factoryPresets()
{
    // les presets ne touchent ni aux gains, ni au gate, ni aux footswitchs
    static const std::vector<NoizePreset> p {
        //  nom                panic  chaos  speed  rise    blend
        { "Alpha Panic",       0.50f, 0.50f, 0.50f,   0.7f, 1.00f },
        { "Clean Octave",      0.00f, 0.00f, 0.00f,   0.0f, 1.00f, 1 },
        { "Breakdown Stab",    0.35f, 0.60f, 0.35f,   0.0f, 1.00f },
        { "Slow Siren",        0.20f, 0.25f, 0.30f, 700.0f, 1.00f },
        { "Horror Swell",      0.55f, 0.75f, 0.60f, 1500.f, 1.00f },
        { "Broken Radio",      0.70f, 0.20f, 0.90f,   5.0f, 1.00f },
        { "Creepy Double",     0.15f, 0.20f, 0.15f,  20.0f, 0.50f },
        { "Ghost Layer",       0.25f, 0.35f, 0.40f, 120.0f, 0.18f },
        { "Metal Tube",        0.05f, 0.10f, 1.00f,   0.0f, 1.00f },
        { "Full Meltdown",     1.00f, 1.00f, 0.85f,  60.0f, 1.00f },
        // 2.1.0 : son propre, tempo, octave en dessous
        { "One Bar Riser",     0.15f, 0.10f, 0.20f,   0.0f, 1.00f, 1, 6, 0, 0.00f },
        { "Tempo Wobble",      0.20f, 0.55f, 0.80f,   0.0f, 1.00f, 0, 0, 2, 0.00f },
        { "Heavy Stack",       0.00f, 0.00f, 0.00f,   0.0f, 0.50f, 1, 0, 0, 0.75f },
        // 3.0.0 : arpegiateur
        { "Octave Runner",     0.00f, 0.00f, 0.00f,   0.0f, 1.00f, 1, 0, 0, 0.00f, 1, 3 },
        { "Horror Arp",        0.20f, 0.30f, 0.35f,   0.0f, 1.00f, 0, 0, 0, 0.00f, 5, 3 } };
    return p;
}

const char* NoizeProcessor::id (int i)
{
    static const char* s[] = { "panic", "chaos", "speed", "rise", "input", "gate", "blend", "output", "mode", "oct1", "oct2", "midiFs",
                               "calPanic", "calPanicRate", "calChaos", "calSpeed", "calLoop", "calKick2", "calWet", "calGateRel",
                               "sound", "riseSync", "speedSync", "sub", "both", "riseRhythm", "channels", "arp", "arpPattern", "arpRate" };
    return s[jlimit (0, (int) numParams - 1, i)];
}
const char* NoizeProcessor::label (int i)
{
    static const char* s[] = { "Panic", "Chaos", "Speed", "Rise", "Input", "Gate", "Blend", "Output", "Hold / Latch", "+1 Octave", "+2 Octave", "MIDI Footswitch",
                               "Cal Panic", "Cal Panic Rate", "Cal Chaos", "Cal Speed", "Cal Loop", "Cal Kick 2", "Cal Wet", "Cal Gate Release",
                               "Sound", "Rise Sync", "Speed Sync", "Sub Octave", "Both Octaves", "Rise Rhythm", "Channels", "Arp", "Arp Pattern", "Arp Rate" };
    return s[jlimit (0, (int) numParams - 1, i)];
}

const char* NoizeProcessor::syncName (int i)
{
    static const char* s[] = { "Free", "1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars", "4 bars" };
    return s[jlimit (0, numSync - 1, i)];
}

const char* NoizeProcessor::arpRateName (int i)
{
    static const char* s[] = { "1/4", "1/8", "1/8 triplet", "1/16", "1/16 triplet", "1/32", "1/8 dotted" };
    return s[jlimit (0, numArpRates - 1, i)];
}
const char* NoizeProcessor::riseName (int i)
{
    static const char* s[] = { "Free", "1/16", "1/8", "1/4", "1/2", "3/4", "1 bar", "2 bars", "4 bars", "1/64", "1/32" };
    return s[jlimit (0, numRise - 1, i)];
}
void NoizeProcessor::setRiseTiming (int i)
{
    if (i >= 1 && i != 8) setPlain (pRiseRhythm, (float) (i > 8 ? i - 1 : i));
    setPlain (pRiseSync, i <= 0 ? 0.0f : i == 8 ? 1.0f : 2.0f);
}

// Rise Rhythm : 1/64 et 1/32 ajoutes en fin de liste (les projets gardent leur numero) et places, pour l'hote, entre 0/0 et 1/16 :
// les positions des anciens choix (k/7) ne bougent pas, une automation deja ecrite reste juste.
struct RiseRhythmParam : AudioParameterChoice
{
    RiseRhythmParam (const ParameterID& i, const String& n, int def)
        : AudioParameterChoice (i, n, { "0/0", "1/16", "1/8", "1/4", "1/2", "3/4", "1/1", "2/1", "1/64", "1/32" }, def), dflt ((float) def / 7.0f),
          map (0.0f, 9.0f,
               [] (float, float, float v) { const int k = roundToInt (jlimit (0.0f, 1.0f, v) * 21.0f); return k == 1 ? 8.0f : k == 2 ? 9.0f : (float) roundToInt ((float) k / 3.0f); },
               [] (float, float, float v) { const int r = roundToInt (v); return r == 8 ? 1.0f / 21.0f : r == 9 ? 2.0f / 21.0f : jlimit (0.0f, 1.0f, (float) r / 7.0f); },
               [] (float, float, float v) { return (float) jlimit (0, 9, roundToInt (v)); }) { map.interval = 1.0f; }
    const NormalisableRange<float>& getNormalisableRange() const override { return map; }
    float getDefaultValue() const override { return dflt; }
    int getNumSteps() const override { return 22; }
    float dflt; NormalisableRange<float> map;
};

AudioProcessorValueTreeState::ParameterLayout NoizeProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto flt = [&p] (int i, NormalisableRange<float> r, float def, std::function<String (float, int)> f, std::function<float (const String&)> back)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id (i), 1 }, label (i), r, def,
                                                            AudioParameterFloatAttributes().withStringFromValueFunction (f).withValueFromStringFunction (back)));
    };
    auto pc  = [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; };
    auto unpc = [] (const String& s) { return s.getFloatValue() * 0.01f; };
    auto db  = [] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; };
    auto num = [] (const String& s) { return s.getFloatValue(); };
    const NormalisableRange<float> unit (0.0f, 1.0f);
    flt (pPanic, unit, 0.5f, pc, unpc);
    flt (pChaos, unit, 0.5f, pc, unpc);
    flt (pSpeed, unit, 0.5f, pc, unpc);
    NormalisableRange<float> rise (0.0f, 1500.0f); rise.setSkewForCentre (150.0f);
    flt (pRise, rise, 0.7f, [] (float v, int) { return v >= 1000.0f ? String (v * 0.001f, 2) + " s" : (v < 10.0f ? String (v, 1) : String (roundToInt (v))) + " ms"; },
         [] (const String& s) { return s.containsIgnoreCase ("ms") ? s.getFloatValue() : (s.containsIgnoreCase ("s") ? s.getFloatValue() * 1000.0f : s.getFloatValue()); });
    flt (pInput, { -24.0f, 24.0f }, 0.0f, db, num);
    flt (pGate, { -90.0f, 0.0f }, -90.0f, [] (float v, int) { return v <= -89.5f ? String ("OFF") : String (roundToInt (v)) + " dB"; },
         [] (const String& s) { return s.containsIgnoreCase ("off") ? -90.0f : s.getFloatValue(); });
    flt (pBlend, unit, 1.0f, pc, unpc);
    flt (pOutput, { -24.0f, 24.0f }, 0.0f, db, num);
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pMode), 1 }, label (pMode), StringArray { "Hold", "Latch" }, 0));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id (pOct1), 1 }, label (pOct1), false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id (pOct2), 1 }, label (pOct2), false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pMidiFs), 1 }, label (pMidiFs), StringArray { "Latching (127 / 0)", "Momentary (toggle)" }, 0));
    // etalonnage : facteurs multiplicatifs (x1.00 = Noize tel que livre), milieu de course = x1.00
    auto fac = [] (float lo, float hi) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (1.0f); return r; };
    auto xs = [] (float v, int) { return "x" + String (v, 3); };
    auto unx = [] (const String& s) { return s.trimCharactersAtStart ("xX ").getFloatValue(); };
    flt (pCalPanic, fac (0.5f, 2.0f), 1.0f, xs, unx);
    flt (pCalPanicRate, fac (0.5f, 2.0f), 1.0f, xs, unx);
    flt (pCalChaos, fac (0.5f, 2.0f), 1.0f, xs, unx);
    flt (pCalSpeed, fac (0.85f, 1.05f), 1.0f, xs, unx);
    flt (pCalLoop, fac (0.7f, 1.4f), 1.0f, xs, unx);
    flt (pCalKick2, fac (0.5f, 2.0f), 1.0f, xs, unx);
    flt (pCalWet, { -3.0f, 3.0f }, 0.0f, [] (float v, int) { return (v > 0.004f ? "+" : "") + String (v, 2) + " dB"; }, num);
    flt (pCalGateRel, fac (0.5f, 2.0f), 1.0f, xs, unx);
    StringArray sync; for (int i = 0; i < numSync; ++i) sync.add (syncName (i));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pSound), 1 }, label (pSound), StringArray { "Original", "Clean" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pRiseSync), 1 }, label (pRiseSync), StringArray { "Off", "4 bars", "On" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pSpeedSync), 1 }, label (pSpeedSync), sync, 0));
    flt (pSub, unit, 0.0f, [] (float v, int) { return v < 0.005f ? String ("OFF") : String (roundToInt (v * 100.0f)) + " %"; }, [] (const String& s) { return s.containsIgnoreCase ("off") ? 0.0f : s.getFloatValue() * 0.01f; });
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id (pBoth), 1 }, label (pBoth), false));
    p.push_back (std::make_unique<RiseRhythmParam> (ParameterID { id (pRiseRhythm), 1 }, label (pRiseRhythm), 2));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pChannels), 1 }, label (pChannels), StringArray { "Mono", "Stereo" }, 1));
    StringArray pats, rates; for (int i = 0; i < noize::numArpPatterns; ++i) pats.add (noize::arpPattern (i).name); pats.add ("Custom"); pats.add ("Random"); for (int i = 0; i < numArpRates; ++i) rates.add (arpRateName (i));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { id (pArp), 1 }, label (pArp), false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pArpPattern), 1 }, label (pArpPattern), pats, 2));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id (pArpRate), 1 }, label (pArpRate), rates, 3));
    return { p.begin(), p.end() };
}

NoizeProcessor::NoizeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true).withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NOIZE", createLayout())
{
    for (int i = 0; i < numParams; ++i) { raw[i] = apvts.getRawParameterValue (id (i)); prm[i] = apvts.getParameter (id (i)); pending[i] = 0.0f; pendingSet[i] = false; }
    clearMidi();
    setArp ("0 12 7 12", "");
    startTimerHz (60);
}

bool NoizeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    const auto mono = AudioChannelSet::mono(), st = AudioChannelSet::stereo();
    return (out == st && (in == st || in == mono)) || (out == mono && in == mono);
}

void NoizeProcessor::prepareToPlay (double rate, int)
{
    sr = rate;
    engine.prepare (sr, (uint32_t) Random::getSystemRandom().nextInt (1 << 20) + 1u);
    for (auto& r : ramps) { r.active = false; r.left = 0; }
    setLatencySamples (0);
}

//============================================================================== thread audio -> thread de messages
void NoizeProcessor::queue (int i, float v)
{
    pending[i].store (v, std::memory_order_relaxed);
    pendingSet[i].store (true, std::memory_order_release);
}
void NoizeProcessor::timerCallback()
{
    {
        const SpinLock::ScopedLockType sl (footLock);                       // le thread audio n'attend pas : il reessaie au bloc suivant
        if (split.load()) { updateFeet(); noteMeta (metaFoot); }
    for (int i = 0; i < numParams; ++i)
        if (pendingSet[i].load (std::memory_order_acquire))
        {
            const float v = pending[i].load (std::memory_order_relaxed);
            prm[i]->setValueNotifyingHost (prm[i]->convertTo0to1 (v));
            // la file ne se vide qu'apres l'ecriture : le son ne revient jamais a l'ancienne valeur ; une valeur arrivee entre-temps reste en file
            if (pending[i].load (std::memory_order_relaxed) == v) pendingSet[i].store (false, std::memory_order_release);
        }
        if (footChanged.exchange (false))                                   // nom du preset et etoile du footswitch qui vient de prendre la main
        {
            metaFoot = activeFoot.load(); showMeta (metaFoot); ++presetSerial;
        }
        if (split.load()) storeActive();
    }
    if (const int p = pendingProgram.exchange (-1); p >= 0) setCurrentProgram (p);
}

//============================================================================== footswitchs personnels
void NoizeProcessor::noteMeta (int f) { auto& m = meta[f]; m.preset = currentPreset.load(); m.edited = edited.load(); m.arpName = arpName; m.user = presets.user(); }
void NoizeProcessor::showMeta (int f)
{
    const auto m = meta[f];
    currentPreset = m.preset; edited = m.edited; arpName = m.arpName;
    if (m.preset >= NineHandsPresets::userIndex) presets.noteUser (m.user); else presets.noteFactory (m.preset);
}
void NoizeProcessor::updateFeet()
{
    const bool a = live (pOct1) > 0.5f, b = live (pOct2) > 0.5f; int want = activeFoot.load();
    if (a && b) { if (b && ! wasOn[1]) want = 1; else if (a && ! wasOn[0]) want = 0; }      // les deux : le dernier appuye
    else if (a) want = 0;
    else if (b) want = 1;
    wasOn[0] = a; wasOn[1] = b;
    if (want != activeFoot.load()) activate (want);
}
void NoizeProcessor::storeActive()
{
    const int f = activeFoot.load();
    for (int k = 0; k < numFootParams; ++k) footVal[f][k].store (live (footParam (k)), std::memory_order_relaxed);
    footLen[f] = arpLen.load(); for (int i = 0; i < arpMax; ++i) footSteps[f][i].store (arpSteps[i].load (std::memory_order_relaxed), std::memory_order_relaxed);
}
void NoizeProcessor::activate (int f)
{
    storeActive();                                                          // dernieres retouches du footswitch quitte
    for (int k = 0; k < numFootParams; ++k) if (const float v = footVal[f][k].load (std::memory_order_relaxed); v != live (footParam (k))) queue (footParam (k), v);
    for (int i = 0; i < arpMax; ++i) arpSteps[i].store (footSteps[f][i].load (std::memory_order_relaxed), std::memory_order_relaxed);
    arpLen = footLen[f].load(); activeFoot = f; ++trig; footChanged = true;
}
String NoizeProcessor::footLabel (int f) const
{
    const String o ("+" + String (footOctave (f)));
    return footName (f).isEmpty() ? o + " OCTAVE" : footName (f).toUpperCase() + "  " + o;
}
NoizeProcessor::Sound NoizeProcessor::soundOf (int preset) const
{
    Sound s; s.preset = preset;
    auto at = [&s] (int id) -> float& { for (int k = 0; k < numFootParams; ++k) if (footParam (k) == id) return s.v[k]; jassertfalse; return s.v[0]; };
    auto rise = [&at] (int i) { if (i >= 1 && i <= 7) at (pRiseRhythm) = (float) i; at (pRiseSync) = i <= 0 ? 0.0f : i == 8 ? 1.0f : 2.0f; };
    for (int k = 0; k < numFootParams; ++k) s.v[k] = prm[footParam (k)]->convertFrom0to1 (prm[footParam (k)]->getDefaultValue());
    s.steps = "0 12 7 12";
    const auto& p = factoryPresets()[(size_t) jlimit (0, (int) factoryPresets().size() - 1, preset)]; s.name = p.name;
    at (pPanic) = p.panic; at (pChaos) = p.chaos; at (pSpeed) = p.speed; at (pRise) = p.rise; at (pBlend) = p.blend; at (pSound) = (float) p.sound;
    rise (p.riseSync); at (pSpeedSync) = (float) p.speedSync; at (pSub) = p.sub;
    if (p.arp > 0) { at (pArp) = 1.0f; at (pArpPattern) = (float) (p.arp - 1); at (pArpRate) = (float) p.arpRate; }
    return s;
}
NoizeProcessor::Sound NoizeProcessor::soundOf (const NineHandsPresets::Entry& entry) const
{
    Sound s; s.preset = NineHandsPresets::userIndex;
    const auto e = XmlDocument::parse (entry.file);
    if (e == nullptr) return s;
    auto at = [&s] (int id) -> float& { for (int k = 0; k < numFootParams; ++k) if (footParam (k) == id) return s.v[k]; jassertfalse; return s.v[0]; };
    auto rise = [&at] (int i) { if (i >= 1 && i <= 7) at (pRiseRhythm) = (float) i; at (pRiseSync) = i <= 0 ? 0.0f : i == 8 ? 1.0f : 2.0f; };
    s.name = entry.name; s.user = entry.id(); s.steps = "0 12 7 12";
    for (int k = 0; k < numFootParams; ++k) s.v[k] = (float) e->getDoubleAttribute (id (footParam (k)), prm[footParam (k)]->convertFrom0to1 (prm[footParam (k)]->getDefaultValue()));
    if (e->hasAttribute ("arpSteps")) { s.steps = e->getStringAttribute ("arpSteps"); s.arpName = e->getStringAttribute ("arpName"); }
    else if (roundToInt (at (pArpPattern)) == noize::arpCustom) at (pArpPattern) = (float) noize::arpRandom;
    if (e->hasAttribute (id (pRiseSync)) && ! e->hasAttribute (id (pRiseRhythm))) { const int o = roundToInt (e->getDoubleAttribute (id (pRiseSync))); rise (o <= 4 ? o : jmin (8, o + 1)); }
    return s;
}
void NoizeProcessor::putSound (int f, const Sound& s)
{
    for (int k = 0; k < numFootParams; ++k) footVal[f][k] = s.v[k];
    const auto t = StringArray::fromTokens (s.steps, " ", ""); footLen[f] = jlimit (1, arpMax, t.size());
    for (int i = 0; i < arpMax; ++i) footSteps[f][i] = i >= t.size() ? 0 : t[i] == "-" ? noize::kArpRest : jlimit (-12, 24, t[i].getIntValue());
    meta[f] = { s.name, s.arpName, s.user, s.preset, s.edited };
}
void NoizeProcessor::startSplit()                                           // les deux footswitchs partent du son en cours, +1 et +2
{
    if (split.load()) return;
    const bool a = live (pOct1) > 0.5f, b = live (pOct2) > 0.5f; const int f = b ? 1 : a ? 0 : activeFoot.load();
    for (int i = 0; i < 2; ++i) { activeFoot = i; storeActive(); footOct[i] = i + 1; meta[i] = {}; noteMeta (i); }
    wasOn[0] = a; wasOn[1] = b; activeFoot = metaFoot = f; split = true;
}
bool NoizeProcessor::assignPreset (int f, int preset) { return assignSound (f, soundOf (preset)); }
bool NoizeProcessor::assignUser (int f, const NineHandsPresets::Entry& e) { return assignSound (f, soundOf (e)); }
bool NoizeProcessor::assignSound (int f, const Sound& s)
{
    if (s.name.isEmpty()) return false;
    timerCallback();
    {
        const SpinLock::ScopedLockType sl (footLock);
        startSplit(); const bool off = live (pOct1) < 0.5f && live (pOct2) < 0.5f;
        if (f == activeFoot.load() || off)                                  // au repos, le footswitch regle passe a l'ecran
        {
            if (f != activeFoot.load()) { storeActive(); noteMeta (metaFoot); }
            putSound (f, s);
            for (int k = 0; k < numFootParams; ++k) queue (footParam (k), s.v[k]);
            for (int i = 0; i < arpMax; ++i) arpSteps[i] = footSteps[f][i].load();
            arpLen = footLen[f].load(); activeFoot = metaFoot = f; ++trig;
            showMeta (f); footChanged = true;
        }
        else putSound (f, s);
    }
    timerCallback(); return true;
}
void NoizeProcessor::setFootOctave (int f, int o) { const SpinLock::ScopedLockType sl (footLock); startSplit(); footOct[f] = jlimit (1, 2, o); }
void NoizeProcessor::copyFoot (int from, int to)
{
    timerCallback();
    {
        const SpinLock::ScopedLockType sl (footLock); startSplit();
        storeActive();
        for (int k = 0; k < numFootParams; ++k) footVal[to][k] = footVal[from][k].load();
        for (int i = 0; i < arpMax; ++i) footSteps[to][i] = footSteps[from][i].load();
        footLen[to] = footLen[from].load(); footOct[to] = footOct[from].load(); meta[to] = meta[from];
        if (to == activeFoot.load())
        {
            for (int k = 0; k < numFootParams; ++k) queue (footParam (k), footVal[to][k].load());
            for (int i = 0; i < arpMax; ++i) arpSteps[i] = footSteps[to][i].load();
            arpLen = footLen[to].load(); showMeta (to); ++trig; footChanged = true;
        }
    }
    timerCallback();
}
void NoizeProcessor::resetFeet() { timerCallback(); const SpinLock::ScopedLockType sl (footLock); split = false; footOct[0] = 1; footOct[1] = 2; for (auto& m : meta) m = {}; ++trig; ++presetSerial; }
void NoizeProcessor::renameSelected()                                       // preset choisi dans la barre : il va au footswitch qui a la main
{
    if (! split.load()) return;
    const int c = currentPreset.load(); meta[metaFoot].name = c >= NineHandsPresets::userIndex ? presets.userName() : String (factoryPresets()[(size_t) c].name); meta[metaFoot].user = presets.user();
}
String NoizeProcessor::feetText()
{
    if (! split.load()) return {};
    timerCallback();
    XmlElement x ("Feet"); x.setAttribute ("active", activeFoot.load());
    for (int f = 0; f < 2; ++f)
    {
        auto* e = x.createNewChildElement ("Foot"); String s;
        for (int i = 0; i < footLen[f].load(); ++i) { const int v = footSteps[f][i].load(); s << (i > 0 ? " " : "") << (v == noize::kArpRest ? String ("-") : String (v)); }
        e->setAttribute ("octave", footOct[f].load()); e->setAttribute ("name", meta[f].name); e->setAttribute ("user", meta[f].user); e->setAttribute ("preset", meta[f].preset); e->setAttribute ("edited", meta[f].edited ? 1 : 0);
        e->setAttribute ("arpSteps", s); e->setAttribute ("arpName", meta[f].arpName);
        for (int k = 0; k < numFootParams; ++k) e->setAttribute (id (footParam (k)), (double) footVal[f][k].load());
    }
    return x.toString (XmlElement::TextFormat().singleLine().withoutHeader());
}
void NoizeProcessor::setFeetText (const String& t)
{
    const auto x = XmlDocument::parse (t);
    const SpinLock::ScopedLockType sl (footLock);
    split = false; footOct[0] = 1; footOct[1] = 2; footChanged = false;
    if (x == nullptr || ! x->hasTagName ("Feet") || x->getNumChildElements() != 2) return;
    int f = 0;
    for (auto* e : x->getChildIterator())
    {
        Sound s; s.name = e->getStringAttribute ("name"); s.steps = e->getStringAttribute ("arpSteps", "0 12 7 12"); s.arpName = e->getStringAttribute ("arpName");
        const int was = e->getIntAttribute ("preset");                       // 101 a 109 : « User 1 » a « User 9 » d'avant les dossiers
        s.user = e->getStringAttribute ("user"); if (s.user.isEmpty() && was > NineHandsPresets::userIndex) s.user = "User " + String (was - NineHandsPresets::userIndex);
        s.preset = was >= NineHandsPresets::userIndex ? NineHandsPresets::userIndex : jlimit (0, (int) factoryPresets().size() - 1, was); s.edited = e->getIntAttribute ("edited") != 0;
        for (int k = 0; k < numFootParams; ++k) { auto* q = prm[footParam (k)]; s.v[k] = q->convertFrom0to1 (jlimit (0.0f, 1.0f, q->convertTo0to1 ((float) e->getDoubleAttribute (id (footParam (k)), q->convertFrom0to1 (q->getDefaultValue()))))); }
        putSound (f, s); footOct[f] = jlimit (1, 2, e->getIntAttribute ("octave", f + 1)); ++f;
    }
    f = jlimit (0, 1, x->getIntAttribute ("active"));
    for (int k = 0; k < numFootParams; ++k) queue (footParam (k), footVal[f][k].load());
    for (int i = 0; i < arpMax; ++i) arpSteps[i] = footSteps[f][i].load();
    arpLen = footLen[f].load(); activeFoot = metaFoot = f; wasOn[0] = live (pOct1) > 0.5f; wasOn[1] = live (pOct2) > 0.5f;
    showMeta (f); split = true; footChanged = true;
}

//============================================================================== MIDI
void NoizeProcessor::footFromMidi (int which, int v)
{
    const int me = which == 0 ? pOct1 : pOct2, other = which == 0 ? pOct2 : pOct1;
    const bool down = v >= 64, was = prevCC[which] >= 64;
    prevCC[which] = v;
    if (live (pMode) < 0.5f || live (pMidiFs) < 0.5f)                      // HOLD, ou pedalier a accrochage : 127 = allume, 0 = eteint
    {
        if (down != (live (me) > 0.5f)) queue (me, down ? 1.0f : 0.0f);
        if (down && live (pMode) > 0.5f && ! mixing() && live (other) > 0.5f) queue (other, 0.0f);
    }
    else if (down && ! was)                                                // LATCH + pedalier momentane : chaque appui bascule
    {
        const bool on = live (me) < 0.5f;
        queue (me, on ? 1.0f : 0.0f);
        if (on && ! mixing() && live (other) > 0.5f) queue (other, 0.0f);
    }
}

void NoizeProcessor::handleEvent (const MidiMessage& m)
{
    if (m.isProgramChange()) { if (m.getProgramChangeNumber() < (int) factoryPresets().size()) pendingProgram = m.getProgramChangeNumber(); return; }
    if (! m.isController()) return;
    const int cc = m.getControllerNumber(), v = m.getControllerValue();
    if (const int lt = learnTarget.load(); lt >= 0 && lt < numLearn && cc < 120)
    {
        for (auto& c : ccMap) if (c.load() == cc) c = -1;
        ccMap[lt] = cc;
        if (lt < numKnobs) ramps[lt] = {};
        if (lt == pOct1) prevCC[0] = v;
        if (lt == pOct2) prevCC[1] = v;
        learnTarget = -1; lastLearned = lt;
        return;
    }
    auto knob = [&] (int k, float x)
    {
        auto& r = ramps[k];
        r.lo = jmin (r.lo, x); r.hi = jmax (r.hi, x);
        if (r.hi - r.lo > 0.4f) x = (x - r.lo) / (r.hi - r.lo);            // 0 et 100 % exacts meme si la pedale n'envoie que 2-116
        x = jlimit (0.0f, 1.0f, (x - 0.02f) / 0.96f);
        if (! r.active) r.value = prm[k]->convertTo0to1 (live (k));
        r.left = (int) jlimit (0.002 * sr, 0.040 * sr, (double) (clock - r.last));
        r.last = clock; r.target = x; r.step = (x - r.value) / (float) r.left; r.active = true;
        queue (k, prm[k]->convertFrom0to1 (x));
    };
    for (int j = 0; j < numLearn; ++j)
        if (ccMap[j].load (std::memory_order_relaxed) == cc)
        {
            if (j < numKnobs)      { ramps[j].msb = v; knob (j, (float) v / 127.0f); }
            else if (j == pMode)   { queue (pMode, v >= 64 ? 1.0f : 0.0f); }
            else if (learnParam (j) == pArp)
            {
                if (live (pMidiFs) < 0.5f) queue (pArp, v >= 64 ? 1.0f : 0.0f);      // pedalier a accrochage
                else if (v >= 64 && prevArp < 64) queue (pArp, live (pArp) < 0.5f ? 1.0f : 0.0f);
                prevArp = v;
            }
            else if (learnParam (j) == pSub) { queue (pSub, jlimit (0.0f, 1.0f, ((float) v / 127.0f - 0.02f) / 0.96f)); }     // le moteur lisse
            else                   footFromMidi (j - pOct1, v);
            return;
        }
    for (int k = 0; k < numKnobs; ++k)                                      // CC 14 bits : CC n + CC n+32
        if (const int c = ccMap[k].load (std::memory_order_relaxed); c >= 0 && c < 32 && cc == c + 32 && ramps[k].msb >= 0)
            { knob (k, (float) (ramps[k].msb * 128 + v) / 16383.0f); return; }
}

//==============================================================================
void NoizeProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buf.getNumSamples();
    const int nOut = jmin (2, getTotalNumOutputChannels(), buf.getNumChannels());
    if (getTotalNumInputChannels() == 1 && nOut == 2) buf.copyFrom (1, 0, buf, 0, 0, n);

    // tempo de l'hote : vitesse de la montee et du balayage
    double ppq = -1.0;
    if (auto* ph = getPlayHead())
        if (const auto info = ph->getPosition())
        {
            if (const auto t = info->getBpm(); t.hasValue() && *t > 1.0) bpm = *t;
            if (const auto ts = info->getTimeSignature(); ts.hasValue() && ts->numerator > 0 && ts->denominator > 0) barBeats = 4.0 * ts->numerator / ts->denominator;
            if (const auto q = info->getPpqPosition(); q.hasValue() && info->getIsPlaying()) ppq = *q;
        }

    auto render = [&] (int from, int len)
    {
        while (len > 0)
        {
            if (split.load()) if (const SpinLock::ScopedTryLockType tl (footLock); tl.isLocked()) updateFeet();
            const int m = jmin (len, 64);                                   // rampes de la pedale d'expression suivies de pres
            float v[numKnobs];
            for (int k = 0; k < numKnobs; ++k)
            {
                auto& r = ramps[k];
                if (r.active)
                {
                    const int adv = jmin (r.left, m);
                    r.value += r.step * (float) adv; r.left -= adv;
                    if (r.left <= 0) { r.value = r.target; r.active = false; }
                    v[k] = prm[k]->convertFrom0to1 (jlimit (0.0f, 1.0f, r.value));
                }
                else v[k] = live (k);
            }
            noize::Params p;
            p.panic = v[pPanic]; p.chaos = v[pChaos]; p.speed = v[pSpeed]; p.riseMs = v[pRise];
            p.inputDb = v[pInput]; p.outputDb = v[pOutput]; p.gateDb = v[pGate]; p.blend = v[pBlend];
            p.clean = live (pSound) > 0.5f; p.sub = live (pSub); p.bothReady = mixing(); p.both = p.bothReady && live (pOct1) > 0.5f && live (pOct2) > 0.5f;
            if (const double b = riseBeats(); b >= 0.0) p.riseMs = (float) (b * 60000.0 / bpm);
            if (const int q = roundToInt (live (pSpeedSync)); q > 0)
            {
                const double beats = syncBeats (q); p.lfoHz = (float) (bpm / (60.0 * beats));
                if (ppq >= 0.0) { const double c = (ppq + from * bpm / (60.0 * sr)) / beats; p.lfoPhase = (float) (c - std::floor (c)); }
            }
            p.arp = live (pArp) > 0.5f; p.arpPattern = roundToInt (live (pArpPattern)); p.arpLen = arpLen.load (std::memory_order_relaxed); for (int k = 0; k < arpMax; ++k) p.arpSteps[k] = arpSteps[k].load (std::memory_order_relaxed);
            { const double beats = arpBeats(); p.arpStepMs = beats * 60000.0 / bpm; p.arpPos = ppq >= 0.0 ? (ppq + from * bpm / (60.0 * sr)) / beats : -1.0; }
            p.octave = live (pOct2) > 0.5f ? 2 : live (pOct1) > 0.5f ? 1 : 0; p.trig = trig.load (std::memory_order_relaxed);
            if (split.load() && p.octave > 0) p.octave = footOct[activeFoot.load()].load();
            p.calPanic = live (pCalPanic); p.calPanicRate = live (pCalPanicRate); p.calChaos = live (pCalChaos); p.calSpeed = live (pCalSpeed);
            p.calLoop = live (pCalLoop); p.calKick2 = live (pCalKick2); p.calWetDb = live (pCalWet); p.calGateRel = live (pCalGateRel);
            float* io[2] { buf.getWritePointer (0, from), nOut > 1 ? buf.getWritePointer (1, from) : nullptr };
            const bool mono = nOut > 1 && live (pChannels) < 0.5f;          // Channels = Mono : gauche et droite melangees, un seul traitement
            if (mono) for (int i = 0; i < m; ++i) io[0][i] = 0.5f * (io[0][i] + io[1][i]);
            engine.process (io, mono ? 1 : nOut, m, p);
            if (mono) std::copy (io[0], io[0] + m, io[1]);
            from += m; len -= m; clock += m;
        }
    };
    int pos = 0;
    for (const auto meta : midi)                                            // footswitchs MIDI a l'echantillon pres
    {
        const int at = jlimit (pos, n, meta.samplePosition);
        render (pos, at - pos); pos = at;
        if (meta.numBytes <= 3) handleEvent (meta.getMessage());
    }
    render (pos, n - pos);
    for (int i = 0; i < 8; ++i) arpNotes[i].store (engine.arpNotes[i], std::memory_order_relaxed);
    arpStep.store (engine.arpStep(), std::memory_order_relaxed);
    midi.clear();
}

//============================================================================== commandes
void NoizeProcessor::setPlain (int i, float v)
{
    prm[i]->beginChangeGesture(); prm[i]->setValueNotifyingHost (prm[i]->convertTo0to1 (v)); prm[i]->endChangeGesture();
}
String NoizeProcessor::valueText (int i) const { return prm[i]->getCurrentValueAsText(); }

void NoizeProcessor::pressFoot (int which, bool down)
{
    const int me = which == 0 ? pOct1 : pOct2, other = which == 0 ? pOct2 : pOct1;
    if (! isLatch()) { setPlain (me, down ? 1.0f : 0.0f); if (feetSplit()) timerCallback(); return; }
    if (! down) return;
    const bool on = plain (me) < 0.5f;
    setPlain (me, on ? 1.0f : 0.0f);                                        // allume avant d'eteindre l'autre : pas de trou dans le son
    if (feetSplit()) timerCallback();
    if (on && ! mixing() && plain (other) > 0.5f) setPlain (other, 0.0f);
    if (feetSplit()) timerCallback();
}

//============================================================================== motif personnel de l'arpegiateur
String NoizeProcessor::arpText() const
{
    String s; const int n = jlimit (1, arpMax, arpLen.load());
    for (int i = 0; i < n; ++i) { const int v = arpSteps[i].load(); s << (i > 0 ? " " : "") << (v == noize::kArpRest ? String ("-") : String (v)); }
    return s;
}
void NoizeProcessor::setArp (const String& steps, const String& name)
{
    const auto t = StringArray::fromTokens (steps, " ", ""); const int n = jlimit (1, arpMax, t.size());
    for (int i = 0; i < arpMax; ++i) arpSteps[i] = i >= t.size() ? 0 : t[i] == "-" ? noize::kArpRest : jlimit (-12, 24, t[i].getIntValue());
    arpLen = n; arpName = name;
}
File NoizeProcessor::arpFile() { return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile (nhd::folderName()).getChildFile ("Noize").getChildFile ("ArpPatterns.xml"); }
static std::unique_ptr<XmlElement> readArps()
{
    auto x = XmlDocument::parse (NoizeProcessor::arpFile());
    return x != nullptr && x->hasTagName ("ArpPatterns") ? std::move (x) : std::make_unique<XmlElement> ("ArpPatterns");
}
StringArray NoizeProcessor::arpNames() const { StringArray s; const auto x = readArps(); for (auto* e : x->getChildIterator()) s.add (e->getStringAttribute ("name")); s.sortNatural(); return s; }
bool NoizeProcessor::saveArp (const String& name)
{
    // fichier present mais illisible : mis de cote plutot qu'ecrase
    const auto f = arpFile(); if (f.existsAsFile() && XmlDocument::parse (f) == nullptr) f.moveFileTo (f.getNonexistentSibling());
    f.getParentDirectory().createDirectory();
    auto x = readArps(); if (auto* old = x->getChildByAttribute ("name", name)) x->removeChildElement (old, true);
    auto* e = x->createNewChildElement ("Pattern"); e->setAttribute ("name", name); e->setAttribute ("steps", arpText());
    if (! x->writeTo (f)) return false;
    arpName = name; return true;
}
bool NoizeProcessor::loadArp (const String& name)
{
    auto x = readArps(); auto* e = x->getChildByAttribute ("name", name); if (e == nullptr) return false;
    setArp (e->getStringAttribute ("steps"), name); edited = true; return true;
}
bool NoizeProcessor::deleteArp (const String& name)
{
    auto x = readArps(); auto* e = x->getChildByAttribute ("name", name); if (e == nullptr) return false;
    x->removeChildElement (e, true); if (! x->writeTo (arpFile())) return false;
    if (arpName == name) arpName = {};                                       // le motif reste a l'ecran, sans nom
    return true;
}

//============================================================================== presets
const String NoizeProcessor::getProgramName (int i) { return factoryPresets()[(size_t) jlimit (0, getNumPrograms() - 1, i)].name; }

void NoizeProcessor::setCurrentProgram (int i)
{
    const auto& p = factoryPresets()[(size_t) jlimit (0, getNumPrograms() - 1, i)];
    setPlain (pPanic, p.panic); setPlain (pChaos, p.chaos); setPlain (pSpeed, p.speed); setPlain (pRise, p.rise); setPlain (pBlend, p.blend);
    setPlain (pSound, (float) p.sound); setRiseTiming (p.riseSync); setPlain (pSpeedSync, (float) p.speedSync); setPlain (pSub, p.sub);
    if (p.arp > 0) { setPlain (pArpPattern, (float) (p.arp - 1)); setPlain (pArpRate, (float) p.arpRate); }
    setPlain (pArp, p.arp > 0 ? 1.0f : 0.0f);
    currentPreset = jlimit (0, getNumPrograms() - 1, i); presets.noteFactory (currentPreset.load()); edited = false; renameSelected(); ++presetSerial;
}
// 2.1.0 : un seul reglage a 8 positions (libre, 1/16, 1/8, 1/4, 1/2, 1, 2, 4 mesures)
static int riseFrom210 (int old) { return old <= 4 ? jmax (0, old) : jmin (8, old + 1); }

void NoizeProcessor::writeUser (XmlElement& x)
{
    const auto feet = feetText();
    NineHandsPresets::writeParameters (*this, x, notInPresets());
    x.setAttribute ("arpSteps", arpText()); x.setAttribute ("arpName", arpName);      // le motif personnel suit le preset
    if (feet.isNotEmpty()) x.setAttribute ("feet", feet);                             // la paire gauche + droite aussi
}
void NoizeProcessor::readUser (const XmlElement& x)
{
    NineHandsPresets::readParameters (*this, x, notInPresets());
    for (int i : { (int) pSound, (int) pRiseSync, (int) pSpeedSync, (int) pSub, (int) pArp })             // preset enregistre avant la 2.1.0 : ajouts au neutre
        if (! x.hasAttribute (id (i))) setPlain (i, 0.0f);
    if (x.hasAttribute ("arpSteps")) setArp (x.getStringAttribute ("arpSteps"), x.getStringAttribute ("arpName"));
    else if (roundToInt (plain (pArpPattern)) == noize::arpCustom) setPlain (pArpPattern, (float) noize::arpRandom);      // 3.0 / 3.1 : cette place etait Random
    if (x.hasAttribute (id (pRiseSync)) && ! x.hasAttribute (id (pRiseRhythm))) setRiseTiming (riseFrom210 (roundToInt (x.getDoubleAttribute (id (pRiseSync)))));
    const auto feet = x.getStringAttribute ("feet");
    if (feet.isNotEmpty()) { setFeetText (feet); timerCallback(); }
    renameAfterLoad = feet.isEmpty();                                       // une paire garde le nom de ses deux sons
}
void NoizeProcessor::userChosen()                                          // preset du dossier charge ou enregistre
{
    currentPreset = NineHandsPresets::userIndex; edited = false;
    if (renameAfterLoad) renameSelected();
    renameAfterLoad = false; ++presetSerial;
}
String NoizeProcessor::presetName() const
{
    return presets.line (edited.load() ? NineHandsPresets::editedIndex : currentPreset.load(), (int) factoryPresets().size(), [] (int i) { return String (factoryPresets()[(size_t) i].name); });
}

//============================================================================== etat
void NoizeProcessor::getStateInformation (MemoryBlock& dest)
{
    const auto feet = feetText();
    auto st = apvts.copyState();
    st.setProperty ("feet", feet, nullptr);
    st.setProperty ("preset", currentPreset.load(), nullptr); presets.store (st);
    st.setProperty ("edited", edited.load(), nullptr);
    st.setProperty ("arpSteps", arpText(), nullptr); st.setProperty ("arpName", arpName, nullptr);
    for (int i = 0; i < numLearn; ++i) st.setProperty (String ("cc_") + id (learnParam (i)), ccMap[i].load(), nullptr);
    if (auto x = st.createXml()) { ownSize.save (*x); copyXmlToBinary (*x, dest); }
}
void NoizeProcessor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size);
    if (x != nullptr) ownSize.load (*x);
    if (x == nullptr || ! x->hasTagName (apvts.state.getType())) return;
    auto st = ValueTree::fromXml (*x);
    {
        const int was = (int) st.getProperty ("preset", 0);
        currentPreset = presets.restore (st, was >= NineHandsPresets::userIndex ? was : jlimit (0, getNumPrograms() - 1, was));
    }
    edited = (bool) st.getProperty ("edited", false);
    if (st.hasProperty ("arpSteps")) setArp (st["arpSteps"].toString(), st["arpName"].toString());
    for (int i = 0; i < numLearn; ++i) ccMap[i] = jlimit (-1, 127, (int) st.getProperty (String ("cc_") + id (learnParam (i)), -1));
    const int oldRise = st.getChildWithProperty ("id", id (pRiseRhythm)).isValid() ? -1 : roundToInt ((float) st.getChildWithProperty ("id", id (pRiseSync)).getProperty ("value", 0.0f));
    apvts.replaceState (st);
    if (! st.hasProperty ("arpSteps") && roundToInt (plain (pArpPattern)) == noize::arpCustom) setPlain (pArpPattern, (float) noize::arpRandom);      // 3.0 / 3.1 : cette place etait Random
    if (oldRise > 0) setRiseTiming (riseFrom210 (oldRise));              // projet de la 2.1.0
    if (! isLatch()) for (int i : { (int) pOct1, (int) pOct2 }) if (plain (i) > 0.5f) prm[i]->setValueNotifyingHost (0.0f);   // HOLD : jamais d'octave restee enfoncee
    setFeetText (st.getProperty ("feet", "").toString());
    timerCallback();
    ++presetSerial;
}

AudioProcessorEditor* NoizeProcessor::createEditor() { return new NoizeEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NoizeProcessor(); }
