// Reperes de la facade (tools/make_art.py) : 1175 x 900 unites = fond 2350 x 1800 px / 2, format double plein cadre
#pragma once
#include <juce_graphics/juce_graphics.h>
namespace layout
{
    using P = juce::Point<float>;
    constexpr float frameW = 1175.0f, frameH = 900.0f, cx = frameW * 0.5f;
    constexpr float bigR = 62.0f, smallR = 37.0f, knobSprite = 800.0f / 793.0f;      // cote du calque / diametre de la couronne
    // ordre des parametres : panic, chaos, speed, rise, input, gate, blend, output
    const P knobPos[8] { { 190, 232 }, { 455, 232 }, { 720, 232 }, { 985, 232 }, { 190, 432 }, { 388, 432 }, { 787, 432 }, { 985, 432 } };
    inline float knobR (int i) { return i < 4 ? bigR : smallR; }
    const P togglePos { 587.5f, 438.0f }; constexpr float toggleS = 100.0f;           // haut = LATCH, bas = HOLD
    const P footPos[2] { { 252, 772 }, { 923, 772 } };
    constexpr float footFlat = 112.0f, footR = 272.0f * footFlat / 718.0f, footSprite = footFlat * 1.9f;
    constexpr float ringR = footR * 1.0775f, ringW = footR * 0.0674f;
    const juce::Rectangle<float> presetRect { 387.5f, 38.0f, 400.0f, 38.0f };
    constexpr float presetFont = 23.0f, arrowW = 34.0f, jackY = 452.0f;
    const P titlePos { cx, 668.0f }, logoPos { cx, 845.0f }, arpPos { cx, 806.0f }; constexpr float arpW = 224.0f, arpH = 34.0f, titleEm = 142.0f, logoW = 210.0f;
}
