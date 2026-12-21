#pragma once
// NINE HANDS | DSP : potard en calques (skill potards-nine-hands-dsp). Couronne, chapeau et repere tournent ensemble,
// sans flou de mouvement ; reflets fixes (lumiere en haut a gauche a 45 deg). Image prete calculee par le timer.
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace nh
{
// reduction nette : moities successives, puis derniere mise a l'echelle de moins de 2x
inline juce::Image fitImage (juce::Image src, int w, int h)
{
    if (src.isNull() || w <= 0 || h <= 0) return {};
    while (src.getWidth() >= 2 * w && src.getHeight() >= 2 * h && (src.getWidth() > 2 * w || src.getHeight() > 2 * h))
        src = src.rescaled (juce::jmax (w, src.getWidth() / 2), juce::jmax (h, src.getHeight() / 2), juce::Graphics::highResamplingQuality);
    return src.getWidth() == w && src.getHeight() == h ? src : src.rescaled (w, h, juce::Graphics::highResamplingQuality);
}

struct KnobStyle
{
    float startAngle = juce::degreesToRadians (-135.0f), endAngle = juce::degreesToRadians (135.0f);
    float dragPixels = 250.0f;
};

class Knob : public juce::Component, private juce::Timer
{
public:
    struct Layers { juce::Image crown, cap, marker, highlight; };

    Knob (juce::RangedAudioParameter& p, Layers l, KnobStyle s = {})
        : param (p), layers (std::move (l)), style (s),
          attachment (p, [this] (float v) { target = param.convertTo0to1 (v); }, nullptr)
    {
        attachment.sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        startTimerHz (30);
    }

    std::function<void (const juce::MouseEvent&)> onRightClick;

    bool hitTest (int x, int y) override
    {
        return getLocalBounds().toFloat().getCentre().getDistanceFrom ({ (float) x, (float) y }) <= (float) getWidth() * 0.5f;
    }
    void resized() override { resizeSettle = frame.isValid() ? 3 : 1; }
    void paint (juce::Graphics& g) override
    {
        seenScale = g.getInternalContext().getPhysicalPixelScaleFactor();      // lecture seule : le timer reconstruit
        if (frame.isValid()) g.drawImage (frame, getLocalBounds().toFloat());
    }
    void prepareForCapture (float sc) { seenScale = sc; rebuildCache(); renderFrame (angleFor (target)); }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick (e); return; }
        dragging = true; lastY = e.position.y; attachment.beginGesture();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const auto range = style.dragPixels * (e.mods.isShiftDown() ? 5.0f : 1.0f);
        const auto dy = e.position.y - lastY; lastY = e.position.y;
        setNormalised (target - dy / range, true);
    }
    void mouseUp (const juce::MouseEvent&) override { if (dragging) attachment.endGesture(); dragging = false; }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) setNormalised (param.getDefaultValue(), false); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        setNormalised (target + (w.isReversed ? -w.deltaY : w.deltaY) * (e.mods.isShiftDown() ? 0.01f : 0.05f), false);
    }

private:
    float angleFor (float v) const { return style.startAngle + v * (style.endAngle - style.startAngle); }

    void setNormalised (float v, bool inGesture)
    {
        target = juce::jlimit (0.0f, 1.0f, v);
        const auto plain = param.convertFrom0to1 (target);
        if (inGesture) attachment.setValueAsPartOfGesture (plain);
        else           attachment.setValueAsCompleteGesture (plain);
    }

    void timerCallback() override
    {
        if (seenScale > 0.0f && std::abs (seenScale - scale) > 0.01f && resizeSettle == 0) resizeSettle = 1;
        if (resizeSettle > 0 && --resizeSettle == 0) { rebuildCache(); dirty = true; }
        const auto a = angleFor (target);
        if ((dirty || std::abs (a - drawnAngle) > 1.0e-4f) && stack.isValid()) { renderFrame (a); repaint(); }
    }

    void renderFrame (float a)
    {
        const int px = stack.getWidth();
        if (px <= 0) return;
        if (frame.getWidth() != px) frame = juce::Image (juce::Image::ARGB, px, px, true);
        frame.clear (frame.getBounds());
        juce::Graphics g (frame);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        const float c = (float) px * 0.5f;
        const auto t = juce::AffineTransform::rotation (a, c, c);
        g.drawImageTransformed (stack, t, false);
        if (highlight.isValid())
        {
            juce::Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (mask, t);
            g.drawImageAt (highlight, 0, 0);
        }
        drawnAngle = a; dirty = false;
    }

    void rebuildCache()
    {
        scale = seenScale > 0.0f ? seenScale : juce::jmax (1.0f, juce::Component::getApproximateScaleFactorForComponent (this));
        const int px = juce::roundToInt ((float) juce::jmin (getWidth(), getHeight()) * scale);
        if (px <= 0) return;
        highlight = fitImage (layers.highlight, px, px);
        stack = juce::Image (juce::Image::ARGB, px, px, true);
        mask  = juce::Image (juce::Image::ARGB, px, px, true);
        juce::Graphics g (stack), m (mask);
        for (auto* l : { &layers.crown, &layers.cap }) { const auto im = fitImage (*l, px, px); g.drawImageAt (im, 0, 0); m.drawImageAt (im, 0, 0); }
        g.drawImageAt (fitImage (layers.marker, px, px), 0, 0);
    }

    juce::RangedAudioParameter& param;
    Layers layers; KnobStyle style;
    float target = 0.0f, scale = 1.0f, seenScale = 0.0f, lastY = 0.0f, drawnAngle = 1.0e9f;
    juce::ParameterAttachment attachment;
    juce::Image stack, mask, highlight, frame;
    int resizeSettle = 0;
    bool dragging = false, dirty = true;
};
} // namespace nh
