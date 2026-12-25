#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "NoizeDSP.h"
#include "NineHandsPresets.h"
#include "NineHandsSize.h"

//==============================================================================
// NOIZE (NINE HANDS | DSP) : transposeur d'octave chaotique (+1 / +2), voir NoizeDSP.h.
// Anti-gel v2 : aucun appel a l'hote ni recherche de parametre par nom depuis le thread audio.
//==============================================================================
struct NoizePreset { const char* name; float panic, chaos, speed, rise, blend; int sound = 0, riseSync = 0, speedSync = 0; float sub = 0; int arp = 0, arpRate = 3; };   // arp : 0 = coupe, 1 + motif   // 0..1, rise en ms

class NoizeProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    enum Id { pPanic, pChaos, pSpeed, pRise, pInput, pGate, pBlend, pOutput, pMode, pOct1, pOct2, pMidiFs,
              // reglages caches d'etalonnage (absents de la facade et des presets) : les regle pour coller
              pCalPanic, pCalPanicRate, pCalChaos, pCalSpeed, pCalLoop, pCalKick2, pCalWet, pCalGateRel,
              // ajouts de la 2.1.0 (a la fin : les numeros des autres reglages ne bougent pas), neutres par defaut
              pSound, pRiseSync, pSpeedSync, pSub, pBoth,
              // 2.2.0 : comme (Rise Sync, Rise Rhythm, Channels)
              pRiseRhythm, pChannels,
              // 3.0.0 : arpegiateur
              pArp, pArpPattern, pArpRate, numParams };
    static constexpr int firstCal = pCalPanic;
    static constexpr int numKnobs = 8, numLearn = 13;         // commandes assignables : potards, inverseur, footswitchs, octave en dessous
    static constexpr int learnParam (int j) { return j < pMidiFs ? j : j == 11 ? (int) pSub : (int) pArp; }
    static constexpr int numSync = 8;                         // 0 = libre, puis 1/16 ... 4 mesures
    static const char* syncName (int i);
    // montee au tempo : 0 = libre (potard RISE), 1..7 = rythmes (1/16... 2/1), 8 = 4 mesures, 9 = 1/64, 10 = 1/32
    static constexpr int numRise = 11;
    static const char* riseName (int i);
    int riseTiming() const { const int s = juce::roundToInt (plain (pRiseSync)); return s == 0 ? 0 : s == 1 ? 8 : riseOf (juce::roundToInt (plain (pRiseRhythm))); }
    static int riseOf (int rhythm) { return rhythm >= 8 ? rhythm + 1 : rhythm; }          // Rise Rhythm : 8 = 1/64, 9 = 1/32
    void setRiseTiming (int i);
    static constexpr int numArpRates = 7;
    static const char* arpRateName (int i);
    // motif personnel : 1 a 16 pas de -12 a +24 demi-tons (noize::kArpRest = silence) ; les motifs nommes sont communs a tous les projets
    static constexpr int arpMax = noize::kArpMax;
    std::atomic<int> arpLen { 4 }, arpSteps[arpMax];
    juce::String arpName;                                     // thread de messages
    juce::String arpText() const;
    void setArp (const juce::String& steps, const juce::String& name);
    static juce::File arpFile();
    juce::StringArray arpNames() const;
    bool arpIsSaved (const juce::String& n) const { return n.isNotEmpty() && arpNames().contains (n); }
    bool saveArp (const juce::String& name);
    bool loadArp (const juce::String& name);
    bool deleteArp (const juce::String& name);
    std::atomic<int> arpNotes[8] {};                          // notes tirees au hasard
    std::atomic<int> arpStep { -1 };                          // pas en cours, pour la facade
    static const char* id (int i);
    static const char* label (int i);

    NoizeProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Noize"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.2; }

    static const std::vector<NoizePreset>& factoryPresets();
    int getNumPrograms() override { return (int) factoryPresets().size(); }
    int getCurrentProgram() override { const int c = currentPreset.load(); return c >= 0 && c < getNumPrograms() ? c : 0; }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::String presetName() const;
    void setPlain (int i, float plain);                       // thread de messages, avec geste
    float plain (int i) const { return raw[i]->load (std::memory_order_relaxed); }
    juce::String valueText (int i) const;
    bool isLatch() const { return plain (pMode) > 0.5f; }
    bool isBoth() const { return plain (pBoth) > 0.5f; }
    bool footOn (int i) const { const bool a = plain (pOct1) > 0.5f, b = plain (pOct2) > 0.5f; if (feetSplit()) return (i == 0 ? a : b) && (! (a && b) || activeFoot.load() == i); return i == 1 ? b : a && (! b || isBoth()); }
    int octaveNow() const { if (feetSplit()) return plain (pOct1) > 0.5f || plain (pOct2) > 0.5f ? footOct[activeFoot.load()].load() : 0; return plain (pOct2) > 0.5f ? 2 : plain (pOct1) > 0.5f ? 1 : 0; }
    void pressFoot (int which, bool down);                    // footswitch de la facade (0 = +1, 1 = +2)
    // footswitchs personnels : chacun garde son propre son (potards utiles, calages, arpege, octave). Coupe : +1 a gauche, +2 a droite.
    // Presser un footswitch recopie son son dans les reglages ; tourner un potard modifie le footswitch choisi en dernier.
    static constexpr int numFootParams = 13;
    static int footParam (int k) { static const int s[numFootParams] { pPanic, pChaos, pSpeed, pRise, pBlend, pSound, pRiseSync, pRiseRhythm, pSpeedSync, pSub, pArp, pArpPattern, pArpRate }; return s[k]; }
    struct Sound { float v[numFootParams] {}; juce::String steps, arpName, name, user; int preset = 0; bool edited = false; };
    bool feetSplit() const { return split.load(); }
    int footSelected() const { return activeFoot.load(); }
    int footOctave (int f) const { return feetSplit() ? footOct[f].load() : f + 1; }
    juce::String footLabel (int f) const;
    juce::String footName (int f) const { return feetSplit() ? meta[f].name : juce::String(); }
    juce::String footUser (int f) const { return feetSplit() && meta[f].name.isNotEmpty() && meta[f].preset >= NineHandsPresets::userIndex ? meta[f].user : juce::String(); }
    bool assignPreset (int f, int preset);                    // preset d'usine
    bool assignUser (int f, const NineHandsPresets::Entry&);   // preset du dossier
    void setFootOctave (int f, int octave);
    void copyFoot (int from, int to);
    void resetFeet();
    void clearMidi() { for (auto& c : ccMap) c = -1; }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> ccMap[numLearn], learnTarget { -1 }, lastLearned { -1 };
    std::atomic<int> currentPreset { 0 };                     // 0.. usine, 100 = preset du dossier (son nom est dans presets)
    std::atomic<bool> edited { false };                       // reglages modifies depuis le chargement du preset
    std::atomic<int> presetSerial { 0 };
    NineHandsSize::OwnSize ownSize;          // taille choisie pour cette fenêtre, enregistrée avec le projet
    // presets du dossier choisi (NineHandsPresets.h)
    NineHandsPresets::Library presets { "Noize", [this] (juce::XmlElement& x) { writeUser (x); }, [this] (const juce::XmlElement& x) { readUser (x); }, [this] { userChosen(); }, [] (NineHandsPresets::Library& l) { l.importSlots (l.appData().getChildFile ("Noize").getChildFile ("UserPresets.xml")); } };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::StringArray notInPresets() { return { "oct1", "oct2", "mode", "midiFs", "calPanic", "calPanicRate", "calChaos", "calSpeed", "calLoop", "calKick2", "calWet", "calGateRel", "both", "channels" }; }
    void timerCallback() override;
    void handleEvent (const juce::MidiMessage&);
    void queue (int i, float plainValue);
    float live (int i) const { return pendingSet[i].load (std::memory_order_acquire) ? pending[i].load (std::memory_order_relaxed) : plain (i); }
    void footFromMidi (int which, int value);
    bool mixing() const { return live (pBoth) > 0.5f && ! split.load(); }

    std::atomic<bool> split { false }, footChanged { false };
    std::atomic<int> activeFoot { 0 }, footOct[2] { 1, 2 }, trig { 0 };
    std::atomic<float> footVal[2][numFootParams]; std::atomic<int> footLen[2] { 4, 4 }, footSteps[2][noize::kArpMax];
    struct Meta { juce::String name, arpName, user; int preset = 0; bool edited = false; } meta[2]; int metaFoot = 0;      // thread de messages
    juce::SpinLock footLock;                                  // le thread audio essaie seulement, il n'attend jamais
    bool wasOn[2] {};
    void updateFeet();                                        // sous footLock : quel footswitch a la main
    void activate (int f);
    void storeActive();
    void putSound (int f, const Sound&);
    void startSplit();
    void renameSelected();
    Sound soundOf (int preset) const;
    Sound soundOf (const NineHandsPresets::Entry&) const;     // nom vide : fichier illisible
    bool assignSound (int f, const Sound&);
    void noteMeta (int f);                                    // preset affiche -> footswitch
    void showMeta (int f);                                    // footswitch -> preset affiche
    void writeUser (juce::XmlElement&);
    void readUser (const juce::XmlElement&);
    void userChosen();
    bool renameAfterLoad = false;
    juce::String feetText();
    void setFeetText (const juce::String&);

    std::atomic<float>* raw[numParams] {};
    juce::RangedAudioParameter* prm[numParams] {};
    std::atomic<float> pending[numParams]; std::atomic<bool> pendingSet[numParams];
    std::atomic<int> pendingProgram { -1 };

    // pedale d'expression : rampe entre deux CC, course apprise automatiquement
    struct Ramp { bool active = false; float value = 0, target = 0, step = 0, lo = 1, hi = 0; int left = 0, msb = -1; juce::int64 last = 0; } ramps[numKnobs];
    double bpm = 120.0, barBeats = 4.0;
    double syncBeats (int i) const { static const double b[] { 0, 0.25, 0.5, 1, 2 }; return i <= 4 ? b[juce::jmax (0, i)] : barBeats * (1 << (i - 5)); }
    double arpBeats() const { static const double b[] { 1, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125, 0.75 }; return b[juce::jlimit (0, numArpRates - 1, juce::roundToInt (live (pArpRate)))]; }
    double riseBeats() const                                  // duree en noires ; -1 = libre
    {
        static const double b[] { 0, 0.25, 0.5, 1, 2, 3 };
        const int s = juce::roundToInt (live (pRiseSync)), r = juce::roundToInt (live (pRiseRhythm));
        return s == 0 ? -1.0 : s == 1 ? barBeats * 4 : r >= 8 ? (r == 8 ? 0.0625 : 0.125) : r <= 5 ? b[juce::jmax (0, r)] : barBeats * (r - 5);
    }
    int prevCC[2] {}, prevArp = 0;
    juce::int64 clock = 0;
    double sr = 48000;
    noize::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoizeProcessor)
};
