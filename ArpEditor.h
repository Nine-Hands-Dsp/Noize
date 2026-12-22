#pragma once
#include "PluginProcessor.h"
#include "NineHandsMenu.h"
#include <juce_gui_basics/juce_gui_basics.h>

//==============================================================================
// Editeur du motif personnel de l'arpegiateur : une colonne par pas, de -12 a +24 demi-tons.
// Clic / glisser = note, clic droit = silence, molette = demi-ton par demi-ton. Repere : 990 x 432 unites.
//==============================================================================
class ArpEditor : public juce::Component
{
public:
    static constexpr float W = 990.0f, H = 432.0f;
    std::function<void()> onClose;
    std::function<void (const juce::String&)> onMessage;

    ArpEditor (NoizeProcessor& p, NineHandsMenu::MenuLnf& l) : proc (p), lnf (l)
    {
        name.setLookAndFeel (&lnf);
        name.setMultiLine (false); name.setInputRestrictions (24); name.setSelectAllWhenFocused (true);
        name.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1d2024)); name.setColour (juce::TextEditor::textColourId, juce::Colours::white);
        name.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); name.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        name.setColour (juce::TextEditor::highlightColourId, acid.withAlpha (0.35f)); name.setColour (juce::CaretComponent::caretColourId, acid);
        name.onReturnKey = [this] { action (Save); }; name.onEscapeKey = [this] { if (onClose) onClose(); };
        addAndMakeVisible (name);
        refresh();
    }
    ~ArpEditor() override { name.setLookAndFeel (nullptr); }

    // motif change d'ailleurs (menu, preset) ou pas suivant de l'arpege : ne redessine que si besoin
    void tick()
    {
        const auto key = proc.arpText() + "|" + proc.arpName + "|" + juce::String (proc.arpStep.load());
        if (confirmUntil > 0 && juce::Time::getMillisecondCounterHiRes() > confirmUntil) { confirmUntil = 0; repaint(); }
        if (key == lastKey) return;
        if (proc.arpName != lastName) refresh();
        lastKey = key; repaint();
    }

    void resized() override
    {
        const float k = scale();
        name.setFont (juce::Font (juce::FontOptions (lnf.f.med).withPointHeight (17.0f * k)));
        name.setIndents (juce::roundToInt (10 * k), 0); name.setJustification (juce::Justification::centredLeft);
        name.setBounds ((juce::Rectangle<float> (190.0f, 14.0f, 330.0f, 34.0f) * k).toNearestInt());
        name.applyFontToAllText (name.getFont());
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        g.addTransform (AffineTransform::scale (scale()));
        g.setColour (Colour (0xff101113)); g.fillRoundedRectangle (0, 0, W, H, 16.0f);
        text (g, "MY PATTERN", { 26, 14, 160, 34 }, lnf.f.bold, 17.0f, acid, Justification::centredLeft);
        { const bool h = hot == Close; g.setColour (Colours::white.withAlpha (h ? 1.0f : 0.6f)); const Point<float> c (W - 32.0f, 31.0f); g.drawLine (c.x - 7, c.y - 7, c.x + 7, c.y + 7, 2.2f); g.drawLine (c.x - 7, c.y + 7, c.x + 7, c.y - 7, 2.2f); }

        const int n = proc.arpLen.load(), step = proc.plain (NoizeProcessor::pArp) > 0.5f ? proc.arpStep.load() : -1;
        for (int o = -12; o <= 24; o += 12)                                 // reperes d'octave
        {
            const float y = yOf ((float) o); g.setColour (Colours::white.withAlpha (o == 0 ? 0.30f : 0.11f)); g.fillRect (gx, y - 0.5f, gw, 1.0f);
            text (g, o > 0 ? "+" + String (o) : String (o), { 10, y - 10, gx - 20, 20 }, lnf.f.med, 13.0f, Colours::white.withAlpha (0.55f), Justification::centredRight);
        }
        for (int i = 0; i < NoizeProcessor::arpMax; ++i)
        {
            const int v = proc.arpSteps[i].load(); const bool in = i < n, rest = v == noize::kArpRest; const float x = gx + cw * (float) i;
            if (in && (i == step || i == hoverCol)) { g.setColour (Colours::white.withAlpha (i == step ? 0.09f : 0.045f)); g.fillRect (x + 1, gy, cw - 2, gh); }
            if (! in) { g.setColour (Colours::white.withAlpha (i == hoverCol ? 0.35f : 0.12f)); g.fillEllipse (Rectangle<float> (5, 5).withCentre ({ x + cw * 0.5f, yOf (0) })); continue; }
            if (! rest)
            {
                const float y = yOf ((float) v), y0 = yOf (0);
                g.setColour (acid.withAlpha (0.16f)); g.fillRect (x + 9, jmin (y, y0), cw - 18, std::abs (y - y0));
                g.setColour (i == step ? Colour (0xfff8ffb8) : acid); g.fillRoundedRectangle (x + 6, y - 3.5f, cw - 12, 7.0f, 3.5f);
            }
            text (g, rest ? String (CharPointer_UTF8 ("\xe2\x80\x93")) : v > 0 ? "+" + String (v) : String (v), { x - 4, gy + gh + 10, cw + 8, 20 }, lnf.f.med, 14.5f, Colours::white.withAlpha (rest ? 0.4f : 0.85f), Justification::centred);
        }
        text (g, "STEPS", { 26, 386, 66, 30 }, lnf.f.bold, 14.0f, Colours::white.withAlpha (0.6f), Justification::centredLeft);
        text (g, String (n), { 126, 386, 36, 30 }, lnf.f.bold, 18.0f, Colours::white, Justification::centred);
        for (int b : { (int) Minus, (int) Plus }) { const auto r = zone (b); const auto c = r.getCentre(); g.setColour (hot == b ? Colours::white : acid); g.fillRect (c.x - 7, c.y - 1.2f, 14.0f, 2.4f); if (b == Plus) g.fillRect (c.x - 1.2f, c.y - 7, 2.4f, 14.0f); }
        text (g, "Drag: note     Right-click: silence", { 216, 386, 300, 30 }, lnf.f.reg, 12.5f, Colours::white.withAlpha (0.45f), Justification::centredLeft);
        static const char* names[] { "NEW", "LOAD", "SAVE", "DELETE" };
        for (int b = New; b <= Delete; ++b)
        {
            const bool off = (b == Delete && ! proc.arpIsSaved (proc.arpName)) || (b == Load && proc.arpNames().isEmpty()), sure = b == Delete && confirmUntil > 0;
            text (g, sure ? "SURE ?" : names[b - New], zone (b), lnf.f.bold, 15.0f, off ? Colours::white.withAlpha (0.22f) : sure ? Colour (0xffff4a3c) : hot == b ? Colours::white : acid, Justification::centred);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        const auto u = e.position / scale(); const int h = buttonAt (u), c = h == None ? colAt (u) : -1;
        if (h != hot || c != hoverCol) { hot = h; hoverCol = c; repaint(); }
        setMouseCursor (h != None || c >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
    void mouseExit (const juce::MouseEvent&) override { hot = None; hoverCol = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const auto u = e.position / scale(); drag = false; name.giveAwayKeyboardFocus();
        if (const int b = buttonAt (u); b != None) { if (! e.mods.isPopupMenu()) action (b); return; }
        const int c = colAt (u); if (c < 0) return;
        if (c >= proc.arpLen.load()) proc.arpLen = c + 1;
        if (e.mods.isPopupMenu()) { proc.arpSteps[c] = proc.arpSteps[c].load() == noize::kArpRest ? 0 : noize::kArpRest; changed(); return; }
        drag = true; put (u);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (drag) put (e.position / scale()); }
    void mouseUp (const juce::MouseEvent&) override { drag = false; }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        const int c = colAt (e.position / scale()); if (c < 0 || c >= proc.arpLen.load() || std::abs (w.deltaY) < 1.0e-4f) return;
        const int v = proc.arpSteps[c].load(); proc.arpSteps[c] = juce::jlimit (-12, 24, (v == noize::kArpRest ? 0 : v) + (w.deltaY > 0 ? 1 : -1)); changed();
    }

    enum Button { None = -1, Close, Minus, Plus, New, Load, Save, Delete };
    void action (int b)
    {
        if (b != Delete) confirmUntil = 0;
        switch (b)
        {
            case Close: if (onClose) onClose(); return;
            case Minus: proc.arpLen = juce::jmax (1, proc.arpLen.load() - 1); changed(); break;
            case Plus:  proc.arpLen = juce::jmin (NoizeProcessor::arpMax, proc.arpLen.load() + 1); changed(); break;
            case New:   proc.setArp ("0 0 0 0 0 0 0 0", ""); refresh(); break;
            case Save:
            {
                auto n = name.getText().trim();
                if (n.isEmpty()) for (int i = 1; i < 1000; ++i) if (n = "Pattern " + juce::String (i); ! proc.arpIsSaved (n)) break;
                const bool good = proc.saveArp (n); refresh(); if (onMessage) onMessage (good ? "Saved  " + n : juce::String ("Could not save")); break;
            }
            case Delete:
                if (! proc.arpIsSaved (proc.arpName)) break;
                if (confirmUntil <= 0) { confirmUntil = juce::Time::getMillisecondCounterHiRes() + 3000.0; break; }      // second clic pour confirmer
                { confirmUntil = 0; const auto n = proc.arpName; const bool good = proc.deleteArp (n); refresh(); if (onMessage) onMessage (good ? "Deleted  " + n : juce::String ("Could not delete")); }
                break;
            case Load:
            {
                const auto names = proc.arpNames(); if (names.isEmpty()) break;
                juce::PopupMenu m; m.setLookAndFeel (&lnf);
                for (int i = 0; i < names.size(); ++i) NineHandsMenu::addItem (m, 1 + i, names[i], NineHandsMenu::icoDot, true, names[i] == proc.arpName);
                m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [s = juce::Component::SafePointer<ArpEditor> (this), names] (int r) { if (s != nullptr && r > 0) { s->proc.loadArp (names[r - 1]); s->refresh(); } });
                break;
            }
            default: break;
        }
        repaint();
    }

private:
    const juce::Colour acid { 0xffd6e61f };
    static constexpr float gx = 58.0f, gy = 66.0f, gw = 904.0f, gh = 272.0f, cw = gw / 16.0f, pad = 10.0f;
    float scale() const { return (float) getWidth() / W; }
    static float yOf (float v) { return gy + pad + (gh - 2 * pad) * (24.0f - v) / 36.0f; }
    static juce::Rectangle<float> zone (int b)
    {
        switch (b) { case Close: return { W - 54, 9, 44, 44 }; case Minus: return { 92, 384, 34, 34 }; case Plus: return { 162, 384, 34, 34 };
                     case New: return { 590, 384, 76, 34 }; case Load: return { 680, 384, 80, 34 }; case Save: return { 772, 384, 80, 34 }; case Delete: return { 862, 384, 104, 34 }; default: return {}; }
    }
    static int buttonAt (juce::Point<float> u) { for (int b = Close; b <= Delete; ++b) if (zone (b).contains (u)) return b; return None; }
    static int colAt (juce::Point<float> u) { return u.y < gy - 6 || u.y > gy + gh + 32 || u.x < gx || u.x >= gx + gw ? -1 : (int) ((u.x - gx) / cw); }
    void put (juce::Point<float> u)
    {
        const int c = juce::jlimit (0, proc.arpLen.load() - 1, (int) std::floor ((u.x - gx) / cw)), v = juce::jlimit (-12, 24, juce::roundToInt (24.0f - 36.0f * (u.y - gy - pad) / (gh - 2 * pad)));
        if (proc.arpSteps[c].load() != v) { proc.arpSteps[c] = v; changed(); }
    }
    void changed() { proc.edited = true; repaint(); }
    void refresh() { name.setText (proc.arpName, false); name.setTextToShowWhenEmpty ("Name", juce::Colours::white.withAlpha (0.35f)); lastName = proc.arpName; confirmUntil = 0; repaint(); }
    void text (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, const juce::Typeface::Ptr& face, float em, juce::Colour c, juce::Justification j)
    {
        g.setColour (c); g.setFont (juce::Font (juce::FontOptions (face).withPointHeight (em))); g.drawText (s, r, j, false);
    }

    NoizeProcessor& proc; NineHandsMenu::MenuLnf& lnf; juce::TextEditor name;
    int hot = None, hoverCol = -1; bool drag = false; double confirmUntil = 0; juce::String lastKey, lastName;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpEditor)
};
