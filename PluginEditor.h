#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include "Layout.h"
#include "NHKnob.h"
#include "NineHandsMenu.h"
#include "NineHandsWindow.h"
#include "ArpEditor.h"

//==============================================================================
// NOIZE : pedale double. Le fond (boitier, encre, jacks, footswitchs, ombres) est une image ; la serigraphie, le nom
// et le logo sont vectoriels, dessines une fois dans le cache a la resolution physique de l'ecran.
//==============================================================================
class NoizeEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NoizeEditor (NoizeProcessor&);
    ~NoizeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;
    void visibilityChanged() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static constexpr int defaultH = 495, maxH = 1114, numSizes = 3;         // 60 % (taille minimale) / 75 % / 100 %, jusqu'a 150 %
    static int sizeHeight (int i) { const int h[numSizes] { defaultH, 557, 743 }; return h[juce::jlimit (0, numSizes - 1, i)]; }
    void setWindowHeight (int h);
    juce::PopupMenu buildContextMenu (int learnIdx = -1);
    void capture (float scale);                                             // outil de rendu : etat final immediat
    void tick() { timerCallback(); }                                        // outil de controle
    NineHandsMenu::MenuLnf menuLnf;

private:
    enum class Hit { none, toggle, foot1, foot2, prev, name, next, arp };
    Hit hitAt (juce::Point<float>) const;
    static int learnIndex (Hit h) { return h == Hit::toggle ? NoizeProcessor::pMode : h == Hit::foot1 ? NoizeProcessor::pOct1 : h == Hit::foot2 ? NoizeProcessor::pOct2 : h == Hit::arp ? 12 : -1; }

    void timerCallback() override;
    void useSoftwareRenderer();
    void askRepaint (juce::Rectangle<float> units);
    void rebuildCaches();
    float k() const { return (float) getHeight() / layout::frameH; }
    float physical() const;
    void drawPrint (juce::Graphics&);
    void drawRing (juce::Graphics&, int i);
    void drawBar (juce::Graphics&);
    void drawArp (juce::Graphics&);
    void drawFeet (juce::Graphics&);
    void addFootItems (juce::PopupMenu&, int foot, bool reload);
    static constexpr int idFootUser = 400000;                 // + 50000 par footswitch : preset du dossier a lui donner
    void addArpItems (juce::PopupMenu&);
    void placeArpEditor();
    std::unique_ptr<ArpEditor> arpEditor;
public:
    void handleMenu (int r);
    void openArpEditor (bool open);                                         // panneau de dessin du motif
private:
    void flash (const juce::String&, double seconds = 2.5);
    void say (const juce::String&);
    void stepPreset (int);
    void showPresetMenu();
    void showContextMenu (int learnIdx);
    void addPresetMenus (juce::PopupMenu&);
    void releaseFeet();

    NoizeProcessor& proc;
    NineHandsWindow::HostLock hostLock;
    NineHandsWindow::SizeKeeper sizeKeeper;
    NineHandsPresets::Menus userPresets { proc.presets, *this, [this] (const juce::String& s) { say (s); } };
    juce::Typeface::Ptr regular, medium, bold;
    std::unique_ptr<juce::Drawable> logo;
    juce::Image background, toggle, reflet, bgCache, toggleCache[3], refletCache;
    std::unique_ptr<nh::Knob> knobs[NoizeProcessor::numKnobs];

    int cacheW = 0, cacheH = 0, resizeSettle = 0; float cacheScale = 0, seenScale = 0, forcedScale = 0;
    void* lastPeer = nullptr;
    double lastPaintMs = 0, askedMs = 0, scaleMs = 0, rendererMs = 0, glowMs = 0;

    int glowPc = 100, shownMode = 0, serial = 0, footDown = -1;
    juce::String drawnArpKey, drawnFeet;
    float ring[2] {}, drawnRing[2] { -1, -1 }, last[NoizeProcessor::numParams] {};
    double toggleMidUntil = 0, statusUntil = 0, learnUntil = 0; bool drawnMoving = false; int drawnMode = -1, drawnFoot = -1;
    juce::String status, learnText, drawnStatus, drawnPreset; float statusAlpha = 0, drawnAlpha = -1;
    Hit hover = Hit::none, drawnHover = Hit::none;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoizeEditor)
};
