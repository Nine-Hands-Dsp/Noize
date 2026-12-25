#include "PluginEditor.h"
#include "BinaryData.h"
#include "TitlePath.h"
using namespace juce;

namespace
{
    const Colour steel (0xffa8a19d), ink (0xff131315), acid (0xffd6e61f), red (0xffff2a22), halo (0xffd7e221), ringCore (0xfff8ffb8), menuAccent (0xffd6e61f);
    Image png (const void* d, int n) { return ImageCache::getFromMemory (d, n); }
    Rectangle<float> around (Point<float> c, float s) { return Rectangle<float> (s, s).withCentre (c); }

    Path textPath (const Typeface::Ptr& face, const String& s, Point<float> c, float em, float track)
    {
        const Font f (FontOptions (face).withPointHeight (em));
        const float tr = track * em;
        float x = 0; GlyphArrangement ga;
        for (int i = 0; i < s.length(); ++i)
        {
            const auto ch = String::charToString (s[i]);
            ga.addLineOfText (f, ch, x, 0.0f);
            x += GlyphArrangement::getStringWidth (f, ch) + tr;
        }
        Path p, cap; ga.createPath (p);
        GlyphArrangement h; h.addLineOfText (f, "H", 0, 0); h.createPath (cap);        // centrage vertical sur la hauteur des capitales
        p.applyTransform (AffineTransform::translation (c.x - (x - tr) * 0.5f, c.y - cap.getBounds().getCentreY()));
        return p;
    }
}

//==============================================================================
NoizeEditor::NoizeEditor (NoizeProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    background = png (BinaryData::background_png, BinaryData::background_pngSize);
    toggle     = png (BinaryData::toggle_strip_png, BinaryData::toggle_strip_pngSize);
    reflet     = png (BinaryData::fs_refl_png, BinaryData::fs_refl_pngSize);
    regular = Typeface::createSystemTypefaceFor (BinaryData::PoppinsRegular_ttf, BinaryData::PoppinsRegular_ttfSize);
    medium  = Typeface::createSystemTypefaceFor (BinaryData::PoppinsMedium_ttf, BinaryData::PoppinsMedium_ttfSize);
    bold    = Typeface::createSystemTypefaceFor (BinaryData::PoppinsBold_ttf, BinaryData::PoppinsBold_ttfSize);
    menuLnf.f = { regular, medium, bold };
    if (auto x = XmlDocument::parse (String::fromUTF8 (BinaryData::NineHandsLogoWhite_svg, BinaryData::NineHandsLogoWhite_svgSize))) logo = Drawable::createFromSVG (*x);
    if (logo != nullptr) logo->replaceColour (Colours::white, steel);         // gris du bouton des footswitchs

    const nh::Knob::Layers l { png (BinaryData::knob_couronne_png, BinaryData::knob_couronne_pngSize), png (BinaryData::knob_centre_png, BinaryData::knob_centre_pngSize),
                               png (BinaryData::knob_indicateur_png, BinaryData::knob_indicateur_pngSize), png (BinaryData::knob_reflet_png, BinaryData::knob_reflet_pngSize) };
    const nh::Knob::Layers small { l.crown, png (BinaryData::knob_petit_centre_png, BinaryData::knob_petit_centre_pngSize),      // meme epaisseur d'anneau et d'indicateur
                                   png (BinaryData::knob_petit_indicateur_png, BinaryData::knob_petit_indicateur_pngSize), png (BinaryData::knob_petit_reflet_png, BinaryData::knob_petit_reflet_pngSize) };
    for (int i = 0; i < NoizeProcessor::numKnobs; ++i)
    {
        knobs[i] = std::make_unique<nh::Knob> (*proc.apvts.getParameter (NoizeProcessor::id (i)), i < 4 ? l : small);
        knobs[i]->onRightClick = [this, i] (const MouseEvent&) { showContextMenu (i); };
        knobs[i]->setTitle (NoizeProcessor::label (i));
        addAndMakeVisible (*knobs[i]);
    }
    for (int i = 0; i < NoizeProcessor::numParams; ++i) last[i] = proc.plain (i);
    glowPc = NineHandsGlow::percent ("Noize");
    shownMode = proc.isLatch() ? 1 : 0; serial = proc.presetSerial.load(); drawnPreset = proc.presetName();
    for (int i = 0; i < 2; ++i) ring[i] = proc.footOn (i) ? 1.0f : 0.0f;

    const double ar = (double) layout::frameW / layout::frameH;
    const int w0 = roundToInt (defaultH * ar), w1 = roundToInt (maxH * ar);
    setResizable (true, true);
    setResizeLimits (w0, defaultH, w1, maxH);
    getConstrainer()->setFixedAspectRatio (ar);
    hostLock.setLimits (w0, defaultH, w1, maxH);
    setOpaque (true);
    const int h = sizeHeight (NineHandsWindow::openIndex ("Noize", proc.uiSizeIdx.load(), numSizes));
    setSize (roundToInt (h * ar), h);
    rebuildCaches();
    startTimerHz (30);
}

NoizeEditor::~NoizeEditor()
{
    PopupMenu::dismissAllActiveMenus();
    stopTimer();
    releaseFeet();
}

//============================================================================== anti-gel v2
void NoizeEditor::useSoftwareRenderer()
{
    auto* peer = getPeer();
    if (peer != lastPeer) { lastPeer = peer; repaint(); }
   #if JUCE_WINDOWS
    if (peer != nullptr)
    {
        const int sw = jmax (0, peer->getAvailableRenderingEngines().indexOf ("Software Renderer"));
        if (peer->getCurrentRenderingEngine() != sw) peer->setCurrentRenderingEngine (sw);
    }
   #endif
}
void NoizeEditor::parentHierarchyChanged() { useSoftwareRenderer(); hostLock.track (*this); }
void NoizeEditor::visibilityChanged()      { useSoftwareRenderer(); if (isShowing()) repaint(); }

float NoizeEditor::physical() const
{
    if (forcedScale > 0) return forcedScale;
    return jlimit (1.0f, 4.0f, seenScale > 0 ? seenScale : (float) Component::getApproximateScaleFactorForComponent (this));
}
void NoizeEditor::askRepaint (Rectangle<float> u)
{
    if (askedMs <= 0) askedMs = Time::getMillisecondCounterHiRes();
    repaint (u.transformedBy (AffineTransform::scale (k())).getSmallestIntegerContainer().expanded (2));
}
void NoizeEditor::resized()
{
    for (int i = 0; i < NoizeProcessor::numKnobs; ++i)
        knobs[i]->setBounds (around (layout::knobPos[i] * k(), 2.0f * layout::knobR (i) * layout::knobSprite * k()).toNearestInt());
    resizeSettle = 4;
    placeArpEditor();
}
void NoizeEditor::placeArpEditor()
{
    if (arpEditor != nullptr) arpEditor->setBounds ((Rectangle<float> (ArpEditor::W, ArpEditor::H).withCentre ({ layout::cx, 312.0f }) * k()).toNearestInt());
}
void NoizeEditor::openArpEditor (bool open)
{
    if (! open) { arpEditor.reset(); repaint(); return; }
    proc.setPlain (NoizeProcessor::pArpPattern, (float) noize::arpCustom); proc.setPlain (NoizeProcessor::pArp, 1.0f);
    if (arpEditor != nullptr) return;
    arpEditor = std::make_unique<ArpEditor> (proc, menuLnf);
    arpEditor->onClose = [s = Component::SafePointer<NoizeEditor> (this)] { MessageManager::callAsync ([s] { if (s != nullptr) s->openArpEditor (false); }); };
    arpEditor->onMessage = [this] (const String& t) { flash (t); };
    addAndMakeVisible (*arpEditor); placeArpEditor();
}
void NoizeEditor::setWindowHeight (int h)
{
    h = jlimit (defaultH, maxH, h);
    setSize (roundToInt ((double) h * layout::frameW / layout::frameH), h);
    hostLock.enforce();
}

void NoizeEditor::rebuildCaches()
{
    const float sc = physical(); const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0 || (w == cacheW && h == cacheH && std::abs (sc - cacheScale) < 0.01f && bgCache.isValid())) return;
    cacheW = w; cacheH = h; cacheScale = sc;
    const int pw = roundToInt ((float) w * sc), ph = roundToInt ((float) h * sc);
    const auto bg = nh::fitImage (background, pw, ph);
    Image c (Image::RGB, pw, ph, false);
    {
        Graphics g (c);
        g.fillAll (Colour (0xff17181a));                                    // derriere les jacks et les coins transparents
        g.drawImageAt (bg, 0, 0);
        g.addTransform (AffineTransform::scale ((float) pw / layout::frameW, (float) ph / layout::frameH));
        drawPrint (g);
    }
    bgCache = c;
    const int tp = roundToInt (layout::toggleS * k() * sc), fs = toggle.getWidth();
    for (int i = 0; i < 3; ++i) toggleCache[i] = nh::fitImage (toggle.getClippedImage ({ 0, i * fs, fs, fs }).createCopy(), tp, tp);
    const int rp = roundToInt (layout::footSprite * k() * sc);
    refletCache = nh::fitImage (reflet, rp, rp);
    repaint();
}

//============================================================================== serigraphie vectorielle (dans le cache)
void NoizeEditor::drawPrint (Graphics& g)
{
    using namespace layout;
    g.setColour (ink);
    static const char* names[] { "PANIC", "CHAOS", "SPEED", "RISE", "INPUT", "GATE", "BLEND", "OUTPUT" };
    for (int i = 0; i < 8; ++i)
    {
        const auto c = knobPos[i]; const float r = knobR (i); const bool big = i < 4;
        g.fillPath (textPath (bold, names[i], { c.x, c.y - r - (big ? 38.0f : 27.0f) }, big ? 27.0f : 17.0f, big ? 0.09f : 0.08f));
        for (int t = 0; t <= 10; ++t)
        {
            const float a = degreesToRadians (-135.0f + 27.0f * (float) t), len = (big ? 9.0f : 6.0f) * (t % 5 == 0 ? 1.5f : 1.0f), r0 = r + 7.0f;
            const Point<float> d (std::sin (a), -std::cos (a));
            g.drawLine (Line<float> (c + d * r0, c + d * (r0 + len)), big ? 2.6f : 2.0f);
        }
    }
    g.fillPath (textPath (bold, "LATCH", { togglePos.x, togglePos.y - 52.0f }, 14.0f, 0.08f));
    g.fillPath (textPath (bold, "HOLD",  { togglePos.x, togglePos.y + 58.0f }, 14.0f, 0.08f));
    g.fillPath (textPath (bold, "OUT", { 44.0f, jackY }, 13.0f, 0.06f));
    g.fillPath (textPath (bold, "IN",  { frameW - 41.0f, jackY }, 13.0f, 0.06f));

    // NOIZE : lettres coupees en tranches decalees, ombre rouge
    struct Slice { float a, b, dx; };
    static const Slice sl[] { { 0, .20f, 0 }, { .20f, .265f, 13 }, { .265f, .50f, -2 }, { .50f, .545f, -24 }, { .545f, .74f, 2 }, { .74f, .80f, 17 }, { .80f, 1, 0 } };
    const auto title = Drawable::parseSVGPath (kTitlePath);
    const float h = titleEm * 0.92f, top = titlePos.y - h * 0.5f;
    for (int pass = 0; pass < 2; ++pass)
        for (const auto& s : sl)
        {
            Graphics::ScopedSaveState ss (g);
            Path clip; clip.addRectangle (0.0f, top + s.a * h, frameW, (s.b - s.a) * h + 0.15f);
            g.reduceClipRegion (clip);
            g.setColour (pass == 0 ? red : acid);
            g.fillPath (title, AffineTransform::scale (titleEm * 0.001f).translated (titlePos.x + s.dx + (pass == 0 ? (s.dx > 0 ? 3.0f : -3.0f) : 0.0f), titlePos.y));
        }
    g.setColour (acid);
    g.fillPath (textPath (medium, "CHAOTIC OCTAVE SHIFTER", { cx, 766.0f }, 14.5f, 0.20f));
    if (logo != nullptr) logo->drawWithin (g, Rectangle<float> (logoW, 40.0f).withCentre (logoPos), RectanglePlacement::centred, 1.0f);
}

//============================================================================== dessin
void NoizeEditor::paint (Graphics& g)
{
    seenScale = g.getInternalContext().getPhysicalPixelScaleFactor();       // lecture seule : le timer reconstruit
    lastPaintMs = Time::getMillisecondCounterHiRes(); askedMs = 0;
    g.fillAll (Colour (0xff17181a));
    g.setOpacity (1.0f);
    g.drawImage (bgCache.isValid() ? bgCache : background, getLocalBounds().toFloat());
    g.addTransform (AffineTransform::scale (k()));
    const bool moving = lastPaintMs < toggleMidUntil;
    g.setOpacity (1.0f);
    g.drawImage (toggleCache[moving ? 1 : shownMode == 1 ? 0 : 2], around (layout::togglePos, layout::toggleS));
    for (int i = 0; i < 2; ++i) drawRing (g, i);
    drawBar (g);
    drawArp (g);
    drawFeet (g);
}

// sous chaque footswitch : son octave, ou le preset qu'on lui a donne ; le footswitch que reglent les potards est a pleine lumiere
void NoizeEditor::drawFeet (Graphics& g)
{
    Graphics::ScopedSaveState ss (g);
    for (int f = 0; f < 2; ++f)
    {
        g.setColour (acid.withAlpha (! proc.feetSplit() || proc.footSelected() == f ? 1.0f : 0.5f));
        const auto t = proc.footLabel (f); const Point<float> c (layout::footPos[f].x, layout::footPos[f].y + 90.0f);
        auto p = textPath (bold, t, c, 16.0f, 0.10f);
        if (const float w = p.getBounds().getWidth(); w > 300.0f) p = textPath (bold, t, c, 16.0f * 300.0f / w, 0.10f);
        g.fillPath (p);
    }
}

// ARP, sous le nom : presque eteint au repos ; allume, une petite portee suit les notes
void NoizeEditor::drawArp (Graphics& g)
{
    using Pr = NoizeProcessor; using namespace layout;
    const bool on = proc.plain (Pr::pArp) > 0.5f; const int step = on ? proc.arpStep.load() : -1;
    const int pt = roundToInt (proc.plain (Pr::pArpPattern)), o = proc.octaveNow() == 2 ? 1 : 0; const bool own = pt == noize::arpCustom, dice = pt == noize::arpRandom;
    const auto& pat = noize::arpPattern (pt); const int n = own ? jlimit (1, Pr::arpMax, proc.arpLen.load()) : dice ? 8 : pat.n[o];
    Graphics::ScopedSaveState ss (g);
    const float x0 = arpPos.x - 95.0f, y = arpPos.y;
    g.setColour (acid.withAlpha (on ? 1.0f : hover == Hit::arp ? 0.8f : 0.5f));
    g.fillPath (textPath (medium, "ARP", { on ? x0 + 24.0f : arpPos.x, y }, 18.0f, 0.18f));
    if (! on) return;
    const float sx = x0 + 64.0f, w = 126.0f / (float) n, dash = jmin (17.0f, w - (n > 8 ? 2.5f : 5.0f));
    int lo = 0, hi = o == 1 ? 24 : 12;
    if (own) { hi = 12; for (int i = 0; i < n; ++i) if (const int v = proc.arpSteps[i].load(); v != noize::kArpRest) { lo = jmin (lo, v); hi = jmax (hi, v); } }
    for (int i = 0; i < n; ++i)
    {
        const int v = own ? proc.arpSteps[i].load() : dice ? (step >= 0 ? proc.arpNotes[i].load() : noize::kArpRest) : pat.step[o][i];
        if (v == noize::kArpRest) { g.setColour (acid.withAlpha (i == step ? 0.6f : 0.22f)); g.fillEllipse (Rectangle<float> (2.6f, 2.6f).withCentre ({ sx + w * (float) i + dash * 0.5f, y })); continue; }
        const float yy = y + 8.0f - 16.0f * (float) (v - lo) / (float) (hi - lo);
        g.setColour ((i == step ? Colour (0xfff8ffb8) : acid).withAlpha (i == step ? 1.0f : 0.5f));
        g.fillRoundedRectangle (sx + w * (float) i, yy - 1.4f, dash, 2.8f, 1.4f);
    }
}

void NoizeEditor::drawRing (Graphics& g, int i)                             // halo d'Octopus, dans la gorge du footswitch
{
    using namespace layout;
    const auto c = footPos[i]; const float lv = ring[i], glow = (float) glowPc * 0.01f;
    if (lv > 0.003f)
    {
        { Graphics::ScopedSaveState ss (g); g.setOpacity (0.55f * lv * glow); g.drawImage (refletCache, around (c, footSprite)); }
        Path p; p.addEllipse (around (c, ringR * 2.0f));
        for (float w = 20.0f; w > 2.9f; w -= 1.5f) { g.setColour (halo.withAlpha (0.075f * glow * lv)); g.strokePath (p, PathStrokeType (w * ringR / 33.2f)); }
        g.setColour (halo.withAlpha (0.85f * lv));     g.strokePath (p, PathStrokeType (ringW));
        g.setColour (ringCore.withAlpha (0.9f * lv)); g.strokePath (p, PathStrokeType (ringW * 0.42f));
    }
    if (footDown == i) { g.setColour (Colours::black.withAlpha (0.25f)); g.fillEllipse (around (c, footR * 1.96f)); }
}

void NoizeEditor::drawBar (Graphics& g)                                     // pastille unique : fleches toujours la, et entre elles le preset ou la ligne d'etat
{
    Graphics::ScopedSaveState ss (g);
    const auto r = layout::presetRect; const Colour w (0xffededed); const bool st = statusAlpha > 0.0f;
    g.setFont (Font (FontOptions (medium).withHeight (layout::presetFont)));
    auto arrow = [&] (float x, float s, bool hot) { Path p; const float y = r.getCentreY(); p.addTriangle (x + s * 5.5f, y, x - s * 4.5f, y - 5.5f, x - s * 4.5f, y + 5.5f); g.setColour (w.withAlpha (hot ? 1.0f : 0.6f)); g.fillPath (p); };
    arrow (r.getX() + 20.0f, -1.0f, hover == Hit::prev); arrow (r.getRight() - 20.0f, 1.0f, hover == Hit::next);
    g.setColour (w.withAlpha (st || hover == Hit::name ? 1.0f : 0.92f));
    g.drawFittedText (st ? status : proc.presetName(), r.reduced (layout::arrowW, 0).toNearestInt(), Justification::centred, 1, 0.6f);
}

void NoizeEditor::capture (float sc)
{
    forcedScale = sc; cacheW = 0; rebuildCaches();
    for (auto& kn : knobs) kn->prepareForCapture (sc);
    for (int i = 0; i < 2; ++i) ring[i] = proc.footOn (i) ? 1.0f : 0.0f;
    shownMode = proc.isLatch() ? 1 : 0; toggleMidUntil = 0;
}

//============================================================================== timer
void NoizeEditor::flash (const String& t, double s) { status = t; statusUntil = Time::getMillisecondCounterHiRes() + s * 1000.0; }
void NoizeEditor::say (const String& t)                                    // message a la place du nom, meme si un preset vient d'etre charge ou enregistre
{
    flash (t);
    serial = proc.presetSerial.load(); for (int i = 0; i < NoizeProcessor::numParams; ++i) last[i] = proc.plain (i);
}

void NoizeEditor::timerCallback()
{
    using Pr = NoizeProcessor;
    const double now = Time::getMillisecondCounterHiRes();
    if (getPeer() != lastPeer || now - rendererMs > 1000.0) { rendererMs = now; useSoftwareRenderer(); }
    hostLock.track (*this);
    sizeKeeper.tick (*this, getHeight(), [this] { return sizeHeight (NineHandsWindow::openIndex ("Noize", proc.uiSizeIdx.load(), numSizes)); }, [this] (int h) { setWindowHeight (h); });
    if (resizeSettle > 0) { if (--resizeSettle == 0) rebuildCaches(); }
    else if (now - scaleMs > 250.0) { scaleMs = now; if (std::abs (physical() - cacheScale) > 0.01f) rebuildCaches(); }
    if (askedMs > 0 && isShowing() && now - askedMs > 1500.0 && lastPaintMs < askedMs) { askedMs = 0; lastPeer = nullptr; useSoftwareRenderer(); repaint(); }
    if (now - glowMs > 3000.0) { glowMs = now; if (const int g = NineHandsGlow::percent ("Noize"); g != glowPc) { glowPc = g; repaint(); } }

    // changement de preset : valeurs recopiees sans ligne d'etat ; sinon le dernier reglage bouge s'affiche
    const int sn = proc.presetSerial.load(); const bool loaded = sn != serial; serial = sn;
    if (loaded) statusUntil = 0;
    for (int i = 0; i < Pr::numParams; ++i)
    {
        const float v = proc.plain (i);
        if (std::abs (v - last[i]) < 1.0e-5f) continue;
        last[i] = v;
        if (loaded) continue;
        if (i < Pr::numKnobs)
        {
            const int sy = i == Pr::pRise ? proc.riseTiming() : 0;
            flash (sy > 0 ? "Rise  " + String (Pr::riseName (sy)) + "  (tempo)" : String (Pr::label (i)) + "  " + proc.valueText (i));
            const bool inFactory = i == Pr::pPanic || i == Pr::pChaos || i == Pr::pSpeed || i == Pr::pRise || i == Pr::pBlend;
            if (inFactory || proc.currentPreset.load() >= NineHandsPresets::userIndex) proc.edited = true;
        }
        else if (i == Pr::pMode)  flash (v > 0.5f ? "Latch : press to toggle" : "Hold : on while pressed");
        else if (i == Pr::pBoth)  flash (v > 0.5f ? "Both octaves : +1 and +2 mixed" : "Both octaves : +2 wins");
        else if (i == Pr::pRiseSync || i == Pr::pRiseRhythm)
        {
            const int t = proc.riseTiming();
            flash (t > 0 ? "Rise  " + String (Pr::riseName (t)) + "  (tempo)" : i == Pr::pRiseSync ? String ("Rise  Free") : String (Pr::label (i)) + "  " + proc.valueText (i));
            proc.edited = true;
        }
        else if (i == Pr::pArp || i == Pr::pArpPattern || i == Pr::pArpRate)
        {
            flash (i == Pr::pArp ? (v > 0.5f ? "Arp  On  " + String (CharPointer_UTF8 ("\xc2\xb7  ")) + proc.valueText (Pr::pArpPattern) + "  " + proc.valueText (Pr::pArpRate) : String ("Arp  Off")) : "Arp  " + (i == Pr::pArpPattern && roundToInt (v) == noize::arpCustom ? (proc.arpName.isNotEmpty() ? proc.arpName : String ("My pattern")) : proc.valueText (i)));
            proc.edited = true;
        }
        else if (i == Pr::pChannels) flash (v > 0.5f ? "Channels : stereo" : "Channels : mono");
        else if (i == Pr::pSound || i == Pr::pSpeedSync || i == Pr::pSub)
        {
            flash (String (Pr::label (i)) + "  " + proc.valueText (i));
            proc.edited = true;
        }
    }
    if (const int lt = proc.learnTarget.load(); lt >= 0) flash (String (CharPointer_UTF8 ("MIDI LEARN  \xc2\xb7  ")) + Pr::label (Pr::learnParam (lt)), 0.25);
    if (const int li = proc.lastLearned.exchange (-1); li >= 0) flash (String (Pr::label (Pr::learnParam (li))) + " = CC " + String (proc.ccMap[li].load()));
    statusAlpha = now < statusUntil && status.isNotEmpty() ? 1.0f : 0.0f;       // la ligne d'etat remplace le nom du preset (sans fondu, jamais d'ecran vide) ; les fleches restent

    // lumieres : fondus bornes sur la cible (jamais d'oscillation a l'arrivee)
    for (int i = 0; i < 2; ++i) { const float t = proc.footOn (i) ? 1.0f : 0.0f; ring[i] = t > ring[i] ? jmin (t, ring[i] + 0.45f) : jmax (t, ring[i] - 0.28f); }
    const int mode = proc.isLatch() ? 1 : 0;
    if (mode != shownMode) { shownMode = mode; toggleMidUntil = now + 55.0; }

    // redessins limites a ce qui change
    for (int i = 0; i < 2; ++i)
        if (std::abs (ring[i] - drawnRing[i]) > 0.002f || footDown != drawnFoot) { drawnRing[i] = ring[i]; askRepaint (around (layout::footPos[i], layout::footSprite)); }
    drawnFoot = footDown;
    const bool moving = now < toggleMidUntil;
    if (moving != drawnMoving || shownMode != drawnMode) { drawnMoving = moving; drawnMode = shownMode; askRepaint (around (layout::togglePos, layout::toggleS)); }
    if (arpEditor != nullptr) arpEditor->tick();
    const String ak = String ((proc.plain (NoizeProcessor::pArp) > 0.5f ? 1000 + proc.arpStep.load() : 0) + 100 * roundToInt (proc.plain (NoizeProcessor::pArpPattern)) + (proc.octaveNow() == 2 ? 50 : 0) + (hover == Hit::arp ? 25 : 0)) + (roundToInt (proc.plain (NoizeProcessor::pArpPattern)) == noize::arpCustom ? proc.arpText() : String());
    if (ak != drawnArpKey) { drawnArpKey = ak; askRepaint (Rectangle<float> (layout::arpW, layout::arpH).withCentre (layout::arpPos)); }
    const String fk = proc.footLabel (0) + "|" + proc.footLabel (1) + "|" + String (proc.feetSplit() ? proc.footSelected() : -1);
    if (fk != drawnFeet) { drawnFeet = fk; for (auto fp : layout::footPos) askRepaint (Rectangle<float> (320.0f, 26.0f).withCentre ({ fp.x, fp.y + 90.0f })); }
    const auto name = proc.presetName();
    if (std::abs (statusAlpha - drawnAlpha) > 0.002f || status != drawnStatus || name != drawnPreset || hover != drawnHover)
    { drawnAlpha = statusAlpha; drawnStatus = status; drawnPreset = name; drawnHover = hover; askRepaint (layout::presetRect); }
}

//============================================================================== souris
NoizeEditor::Hit NoizeEditor::hitAt (Point<float> p) const
{
    const auto u = p / k();
    if (std::abs (u.x - layout::togglePos.x) < 46.0f && std::abs (u.y - layout::togglePos.y) < 66.0f) return Hit::toggle;
    if (u.getDistanceFrom (layout::footPos[0]) < layout::footFlat * 0.58f) return Hit::foot1;
    if (u.getDistanceFrom (layout::footPos[1]) < layout::footFlat * 0.58f) return Hit::foot2;
    if (Rectangle<float> (layout::arpW, layout::arpH).withCentre (layout::arpPos).contains (u)) return Hit::arp;
    const auto r = layout::presetRect;
    if (r.contains (u)) return u.x < r.getX() + layout::arrowW ? Hit::prev : u.x > r.getRight() - layout::arrowW ? Hit::next : Hit::name;
    return Hit::none;
}
void NoizeEditor::mouseMove (const MouseEvent& e)
{
    hover = hitAt (e.position);
    setMouseCursor (hover == Hit::none ? MouseCursor::NormalCursor : MouseCursor::PointingHandCursor);
}
void NoizeEditor::mouseExit (const MouseEvent&) { hover = Hit::none; }
void NoizeEditor::mouseDown (const MouseEvent& e)
{
    const auto h = hitAt (e.position);
    if (e.mods.isPopupMenu()) { showContextMenu (learnIndex (h)); return; }
    switch (h)
    {
        case Hit::toggle: { const bool latch = ! proc.isLatch();                              // chaque clic bascule LATCH / HOLD
                            proc.setPlain (NoizeProcessor::pMode, latch ? 1.0f : 0.0f); if (! latch) for (int i : { (int) NoizeProcessor::pOct1, (int) NoizeProcessor::pOct2 }) if (proc.plain (i) > 0.5f) proc.setPlain (i, 0.0f); break; }
        case Hit::foot1: footDown = 0; proc.pressFoot (0, true); break;
        case Hit::foot2: footDown = 1; proc.pressFoot (1, true); break;
        case Hit::prev:  stepPreset (-1); break;
        case Hit::next:  stepPreset (1); break;
        case Hit::name:  showPresetMenu(); break;
        case Hit::arp:   proc.setPlain (NoizeProcessor::pArp, proc.plain (NoizeProcessor::pArp) > 0.5f ? 0.0f : 1.0f); break;
        case Hit::none:  break;
    }
}
void NoizeEditor::releaseFeet() { if (footDown >= 0) { const int f = footDown; footDown = -1; proc.pressFoot (f, false); } }
void NoizeEditor::mouseUp (const MouseEvent&) { releaseFeet(); }
void NoizeEditor::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (hitAt (e.position) == Hit::toggle && std::abs (w.deltaY) > 0.0f && (w.deltaY > 0) != proc.isLatch()) proc.setPlain (NoizeProcessor::pMode, w.deltaY > 0 ? 1.0f : 0.0f);
}

//============================================================================== presets et menus
void NoizeEditor::stepPreset (int d)                                        // presets d'usine, puis ceux du dossier
{
    userPresets.step (d, proc.currentPreset.load(), proc.getNumPrograms(), [this] (int i) { proc.setCurrentProgram (i); });
    proc.updateHostDisplay (AudioProcessor::ChangeDetails().withProgramChanged (true));
    statusUntil = 0;
}
void NoizeEditor::addPresetMenus (PopupMenu& m)
{
    const int c = proc.currentPreset.load();
    PopupMenu f; for (int i = 0; i < proc.getNumPrograms(); ++i) NineHandsMenu::addItem (f, 100 + i, String (i + 1) + ". " + proc.getProgramName (i), NineHandsMenu::icoDot, true, c == i);
    m.addSubMenu ("Factory Presets", f);
    userPresets.add (m, c);
}
void NoizeEditor::showPresetMenu()
{
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    NineHandsMenu::addHeader (m, menuLnf.f, NineHandsMenu::icoPreset, menuAccent, "Presets", proc.presetName());
    const int c = proc.currentPreset.load();
    for (int i = 0; i < proc.getNumPrograms(); ++i) NineHandsMenu::addItem (m, 100 + i, String (i + 1) + ". " + proc.getProgramName (i), NineHandsMenu::icoDot, true, c == i);
    m.addSeparator();
    userPresets.add (m, c);
    const auto a = layout::presetRect.transformedBy (AffineTransform::scale (k())).getSmallestIntegerContainer();
    m.showMenuAsync (NineHandsWindow::centredOn (m, menuLnf, localAreaToGlobal (a)), [s = Component::SafePointer<NoizeEditor> (this)] (int r) { if (s != nullptr) s->handleMenu (r); });
}

void NoizeEditor::addArpItems (PopupMenu& a)
{
    using namespace NineHandsMenu; using Pr = NoizeProcessor;
    const int pt = roundToInt (proc.plain (Pr::pArpPattern)), rt = roundToInt (proc.plain (Pr::pArpRate)); const bool on = proc.plain (Pr::pArp) > 0.5f;
    NineHandsMenu::addItem (a, 460, "Off", icoDot, true, ! on); NineHandsMenu::addItem (a, 461, "On", icoDot, true, on);
    a.addSeparator();
    for (int i = 0; i < noize::numArpPatterns; ++i) NineHandsMenu::addItem (a, 470 + i, noize::arpPattern (i).name, icoDot, true, pt == i);
    NineHandsMenu::addItem (a, 477, "Random", icoDot, true, pt == noize::arpRandom);
    a.addSeparator();
    NineHandsMenu::addItem (a, 475, "My Pattern" + (proc.arpName.isNotEmpty() ? ":  " + proc.arpName : String()), icoDot, true, pt == noize::arpCustom);
    NineHandsMenu::addItem (a, 476, "Edit My Pattern", icoSettings, true);
    const auto names = proc.arpNames(); PopupMenu lo, de;
    for (int i = 0; i < jmin (90, names.size()); ++i) { NineHandsMenu::addItem (lo, 600 + i, names[i], icoDot, true, pt == noize::arpCustom && names[i] == proc.arpName); NineHandsMenu::addItem (de, 700 + i, names[i], icoClear, true); }
    a.addSubMenu ("Load Pattern", lo, ! names.isEmpty()); a.addSubMenu ("Delete Pattern", de, ! names.isEmpty());
    a.addSeparator();
    static const int order[] { 0, 6, 1, 2, 3, 4, 5 };
    for (int i : order) NineHandsMenu::addItem (a, 480 + i, Pr::arpRateName (i), icoDot, true, rt == i);
}

void NoizeEditor::addFootItems (PopupMenu& m, int f, bool reload)
{
    using namespace NineHandsMenu; const int b = 2000 + 200 * f, o = proc.footOctave (f); const bool sp = proc.feetSplit(); const auto nm = proc.footName (f);
    NineHandsMenu::addItem (m, b, "+1 Octave", icoDot, true, o == 1); NineHandsMenu::addItem (m, b + 1, "+2 Octaves", icoDot, true, o == 2);
    m.addSeparator();
    PopupMenu fa, us;
    for (int i = 0; i < proc.getNumPrograms(); ++i) NineHandsMenu::addItem (fa, b + 10 + i, String (i + 1) + ". " + proc.getProgramName (i), icoDot, true, sp && nm == proc.getProgramName (i));
    userPresets.addList (us, idFootUser + 50000 * f, sp && proc.footUser (f).isNotEmpty() ? userPresets.lib.indexOf (proc.footUser (f)) : -1, reload);
    m.addSubMenu ("Assign Factory Preset", fa); m.addSubMenu ("Assign User Preset", us, us.getNumItems() > 0);
    NineHandsMenu::addItem (m, b + 2, f == 0 ? "Copy From Right Footswitch" : "Copy From Left Footswitch", icoLoad, sp);
    NineHandsMenu::addItem (m, b + 3, "Reset Both To +1 / +2", icoClear, sp);
}

PopupMenu NoizeEditor::buildContextMenu (int li)
{
    using namespace NineHandsMenu; using Pr = NoizeProcessor;
    PopupMenu m; m.setLookAndFeel (&menuLnf);
    auto cc = [this] (int i) { const int c = proc.ccMap[i].load(); return c >= 0 ? "CC " + String (c) : String ("Not Assigned"); };
    const int lt = proc.learnTarget.load();
    if (li >= 0)
    {
        const int foot = li == Pr::pOct1 ? 0 : li == Pr::pOct2 ? 1 : -1;
        const String n = foot >= 0 ? String (foot == 0 ? "Left footswitch" : "Right footswitch") : String (Pr::label (Pr::learnParam (li)));
        addHeader (m, menuLnf.f, li < Pr::numKnobs ? icoKnob : icoSwitch, menuAccent, n, "MIDI: " + cc (li));
        if (Pr::learnParam (li) == Pr::pArp) { addArpItems (m); m.addSeparator(); }
        if (foot >= 0) { addFootItems (m, foot, true); m.addSeparator(); }
        NineHandsMenu::addItem (m, 1000 + li, "MIDI Learn: " + n, icoMidi, true, lt == li);
        NineHandsMenu::addItem (m, 1100 + li, "Clear MIDI: " + n, icoClear, proc.ccMap[li].load() >= 0);
        NineHandsMenu::addItem (m, 1200, "Cancel MIDI Learn", icoClear, lt >= 0);
        return m;
    }
    addHeader (m, menuLnf.f, icoPedal, menuAccent, "Noize", "Chaotic Octave Shifter  v" + String (JucePlugin_VersionString));
    addPresetMenus (m);
    m.addSeparator();
    {
        const bool cl = proc.plain (Pr::pSound) > 0.5f;
        PopupMenu so; NineHandsMenu::addItem (so, 400, "Original  (Raw Grain)", icoDot, true, ! cl); NineHandsMenu::addItem (so, 401, "Clean  (Smooth Octave)", icoDot, true, cl);
        m.addSubMenu ("Sound", so);
        PopupMenu ar; addArpItems (ar); m.addSubMenu ("Arpeggiator", ar);
        PopupMenu ri, sp; const int rs = proc.riseTiming(), ss = roundToInt (proc.plain (Pr::pSpeedSync));
        for (int i = 0; i < Pr::numSync; ++i)
        {
            NineHandsMenu::addItem (sp, 420 + i, i == 0 ? String ("Free  (SPEED Knob)") : String (Pr::syncName (i)), icoDot, true, ss == i);
            if (i == 0) sp.addSeparator();
        }
        for (int i : { 0, 9, 10, 1, 2, 3, 4, 5, 6, 7, 8 })
        {
            NineHandsMenu::addItem (ri, 490 + i, i == 0 ? String ("Free  (RISE Knob)") : String (Pr::riseName (i)), icoDot, true, rs == i);
            if (i == 0) ri.addSeparator();
        }
        m.addSubMenu ("Rise Timing", ri); m.addSubMenu ("Speed Sweep Timing", sp);
        PopupMenu su; const int now = roundToInt (proc.plain (Pr::pSub) * 100.0f);
        for (int i = 0; i <= 4; ++i) NineHandsMenu::addItem (su, 430 + i, i == 0 ? String ("Off") : String (i * 25) + " %", icoDot, true, now == i * 25);
        m.addSubMenu ("Sub Octave (-1)", su);
        PopupMenu fl, fr; addFootItems (fl, 0, false); addFootItems (fr, 1, false); m.addSubMenu ("Left Footswitch", fl); m.addSubMenu ("Right Footswitch", fr);
        PopupMenu bo; const bool both = proc.isBoth();
        NineHandsMenu::addItem (bo, 440, "+2 Wins", icoSwitch, true, ! both); NineHandsMenu::addItem (bo, 441, "Mix +1 And +2", icoSwitch, true, both);
        m.addSubMenu ("Both Footswitches On", bo, ! proc.feetSplit());
        PopupMenu ch; const bool st = proc.plain (Pr::pChannels) > 0.5f;
        NineHandsMenu::addItem (ch, 450, "Stereo", icoDot, true, st); NineHandsMenu::addItem (ch, 451, "Mono  (Left + Right Mixed)", icoDot, true, ! st);
        m.addSubMenu ("Channels", ch);
    }
    m.addSeparator();
    PopupMenu midi; midi.addSectionHeader ("MIDI Learn");
    for (int i = 0; i < Pr::numLearn; ++i) NineHandsMenu::addItem (midi, 1000 + i, "Learn: " + String (Pr::label (Pr::learnParam (i))) + "  (" + cc (i) + ")", i < Pr::numKnobs ? icoMidi : icoSwitch, true, lt == i);
    midi.addSeparator();
    midi.addItem (1200, "Cancel MIDI Learn", lt >= 0);
    midi.addItem (1201, "Clear All MIDI Assignments");
    midi.addSeparator();
    NineHandsWindow::addMidiFootswitchMode (midi, proc.plain (Pr::pMidiFs) < 0.5f);
    midi.addSeparator();
    NineHandsWindow::addProgramChangeInfo (midi);
    m.addSubMenu ("MIDI", midi);
    m.addSeparator();
    static const char* const names[numSizes] { "60 %", "75 %", "100 %" };
    const int hs[numSizes] { sizeHeight (0), sizeHeight (1), sizeHeight (2) };
    m.addSubMenu ("Plugin Size", NineHandsWindow::sizeMenu ("Noize", numSizes, names, hs, getHeight()));
    m.addSubMenu ("Glow Intensity", NineHandsWindow::glowMenu (glowPc));
    return m;
}
void NoizeEditor::showContextMenu (int li)
{
    buildContextMenu (li).showMenuAsync (PopupMenu::Options().withMousePosition(), [s = Component::SafePointer<NoizeEditor> (this)] (int r) { if (s != nullptr) s->handleMenu (r); });
}
void NoizeEditor::handleMenu (int r)
{
    using Pr = NoizeProcessor;
    if (r <= 0) return;
    if (r >= idFootUser)                                                    // preset du dossier donne a un footswitch
    {
        const int f = (r - idFootUser) / 50000;
        if (const auto* u = userPresets.shownEntry ((r - idFootUser) % 50000))
            say ((f == 0 ? "Left :  " : "Right :  ") + (proc.assignUser (f, *u) ? u->name : String ("could not load this preset")));
        return;
    }
    if (userPresets.handle (r)) return;
    int inst = proc.uiSizeIdx.load();
    if (const int sz = NineHandsWindow::handleSize (r, "Noize", numSizes, inst); sz >= 0) { proc.uiSizeIdx = inst; setWindowHeight (sizeHeight (sz)); return; }
    if (const int pc = NineHandsWindow::handleGlow (r, "Noize")) { glowPc = pc; flash ("Glow  " + String (pc) + " %"); repaint(); return; }
    if (r >= 100 && r < 200) { proc.setCurrentProgram (r - 100); proc.updateHostDisplay (AudioProcessor::ChangeDetails().withProgramChanged (true)); }
    else if (r == 400 || r == 401) proc.setPlain (Pr::pSound, (float) (r - 400));
    else if (r >= 490 && r < 490 + Pr::numRise) proc.setRiseTiming (r - 490);
    else if (r == 460 || r == 461) proc.setPlain (Pr::pArp, (float) (r - 460));
    else if (r == 476) openArpEditor (true);
    else if (r >= 600 && r < 700) { if (const auto n = proc.arpNames(); r - 600 < n.size() && proc.loadArp (n[r - 600])) { proc.setPlain (Pr::pArpPattern, (float) noize::arpCustom); proc.setPlain (Pr::pArp, 1.0f); flash ("Arp  " + n[r - 600]); } }
    else if (r >= 700 && r < 800) { if (const auto n = proc.arpNames(); r - 700 < n.size() && proc.deleteArp (n[r - 700])) flash ("Deleted  " + n[r - 700]); }
    else if (r >= 470 && (r <= 475 || r == 477)) { proc.setPlain (Pr::pArpPattern, (float) (r == 477 ? noize::arpRandom : r - 470)); if (proc.plain (Pr::pArp) < 0.5f) proc.setPlain (Pr::pArp, 1.0f); }
    else if (r >= 480 && r < 480 + Pr::numArpRates) proc.setPlain (Pr::pArpRate, (float) (r - 480));
    else if (r == 450 || r == 451) proc.setPlain (Pr::pChannels, r == 450 ? 1.0f : 0.0f);
    else if (r >= 420 && r < 420 + Pr::numSync) proc.setPlain (Pr::pSpeedSync, (float) (r - 420));
    else if (r >= 430 && r <= 434) proc.setPlain (Pr::pSub, 0.25f * (float) (r - 430));
    else if (r == 440 || r == 441)
    {
        proc.setPlain (Pr::pBoth, (float) (r - 440));
        if (r == 440 && proc.isLatch() && proc.plain (Pr::pOct1) > 0.5f && proc.plain (Pr::pOct2) > 0.5f) proc.setPlain (Pr::pOct1, 0.0f);     // pas de +1 cache derriere +2
    }
    else if (r >= 2000 && r < 2400)
    {
        const int f = (r - 2000) / 200, q = (r - 2000) % 200; const String side (f == 0 ? "Left :  " : "Right :  ");
        if (q <= 1) { proc.setFootOctave (f, q + 1); flash (side + (q == 0 ? "+1 octave" : "+2 octaves")); }
        else if (q == 2) { proc.copyFoot (1 - f, f); flash (side + "copied"); }
        else if (q == 3) { proc.resetFeet(); flash ("Footswitches :  +1 / +2"); }
        else if (proc.assignPreset (f, q - 10)) flash (side + proc.footName (f));
        serial = proc.presetSerial.load(); for (int i = 0; i < Pr::numParams; ++i) last[i] = proc.plain (i);
    }
    else if (r == NineHandsWindow::idLatch || r == NineHandsWindow::idMomentary) proc.setPlain (Pr::pMidiFs, r == NineHandsWindow::idMomentary ? 1.0f : 0.0f);
    else if (r >= 1000 && r < 1000 + Pr::numLearn) proc.learnTarget = proc.learnTarget.load() == r - 1000 ? -1 : r - 1000;
    else if (r >= 1100 && r < 1100 + Pr::numLearn) { proc.ccMap[r - 1100] = -1; flash (String (Pr::label (Pr::learnParam (r - 1100))) + "  MIDI cleared"); }
    else if (r == 1200) proc.learnTarget = -1;
    else if (r == 1201) { proc.learnTarget = -1; proc.clearMidi(); flash ("All MIDI cleared"); }
}
