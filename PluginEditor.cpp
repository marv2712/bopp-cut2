#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

#if BOPP_HAS_FONT
 #include <BinaryData.h>
#endif

using namespace bopp;

namespace
{
    const juce::Point<float> eyeCentres[2] = { { 285.f, 182.f }, { 495.f, 182.f } };
    constexpr float eyeR = 42.f;
    constexpr float socketR = 49.f;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    void drawNeonGlow (juce::Graphics& g, const juce::Path& p, juce::Colour c)
    {
        for (int i = 6; i >= 1; --i)
        {
            g.setColour (c.withAlpha (0.035f * (float) (7 - i)));
            g.strokePath (p, juce::PathStrokeType ((float) i * 7.f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }
    }

    // Weicher Fleck aus gestapelten Ellipsen (Schatten, Glanzlichter)
    void softBlob (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, int layers = 7)
    {
        for (int i = 0; i < layers; ++i)
        {
            const float k = (float) i / (float) layers;
            auto rr = r.reduced (r.getWidth() * 0.45f * k, r.getHeight() * 0.45f * k);
            g.setColour (c.withMultipliedAlpha (1.4f / (float) layers));
            g.fillEllipse (rr);
        }
    }
}

//==============================================================================
juce::Font bopp::boldFont (float height)
{
#if BOPP_HAS_FONT
    static const juce::Typeface::Ptr custom =
        juce::Typeface::createSystemTypefaceFor (BinaryData::BoppFont_ttf, (size_t) BinaryData::BoppFont_ttfSize);
    if (custom != nullptr)
        return juce::Font (juce::FontOptions (custom).withHeight (height));
#endif

    static const juce::String chosen = []() -> juce::String
    {
        auto names = juce::Font::findAllTypefaceNames();
        for (auto* wanted : { "Montserrat Black", "Montserrat ExtraBold", "Poppins Black", "Poppins ExtraBold",
                              "Archivo Black", "Anton", "Montserrat", "Impact", "Arial Black",
                              "Helvetica Neue", "Arial" })
            if (names.contains (wanted, true))
                return juce::String (wanted);

        return juce::Font::getDefaultSansSerifFontName();
    }();

    return juce::Font (juce::FontOptions (chosen, height, juce::Font::bold));
}

void bopp::drawOutlinedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                             float fontHeight, juce::Colour fill, float outlineWidth,
                             juce::Justification justification, juce::Colour glow, float glowWidth)
{
    juce::GlyphArrangement ga;
    ga.addFittedText (boldFont (fontHeight), text, area.getX(), area.getY(), area.getWidth(), area.getHeight(),
                      justification, 1);
    juce::Path p;
    ga.createPath (p);

    const float extraBold = fontHeight * 0.05f; // macht jede Schrift sichtbar fetter
    const auto joint = juce::PathStrokeType::curved;
    const auto cap = juce::PathStrokeType::rounded;

    if (glowWidth > 0.f && glow.getAlpha() > 0)
    {
        g.setColour (glow);
        g.strokePath (p, juce::PathStrokeType (glowWidth, joint, cap));
    }

    g.setColour (juce::Colours::black);
    g.strokePath (p, juce::PathStrokeType (outlineWidth + extraBold, joint, cap));

    g.setColour (fill);
    g.fillPath (p);
    g.strokePath (p, juce::PathStrokeType (extraBold, joint, cap));
}

//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, white);
    setColour (juce::ComboBox::arrowColourId, white);

    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff111115));
    setColour (juce::PopupMenu::textColourId, white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pink);
    setColour (juce::PopupMenu::highlightedTextColourId, white);

    setColour (juce::Slider::textBoxTextColourId, white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
}

void NeonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float pos, float start, float end, juce::Slider&)
{
    const auto black = juce::Colours::black;
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = start + pos * (end - start);
    const float R = r * 0.72f;      // Knopfradius
    const float lightA = -0.8f;     // Licht von links oben (Winkel ab 12 Uhr, im Uhrzeigersinn)

    // Skala
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * (float) i / 10.f;
        const float s = std::sin (a), co = std::cos (a);
        const bool major = (i % 5 == 0);
        const float r0 = r * 0.95f, r1 = r * (major ? 1.14f : 1.05f);
        g.setColour (black.withAlpha (0.85f));
        g.drawLine (c.x + s * r0, c.y - co * r0, c.x + s * r1, c.y - co * r1, major ? 5.f : 3.6f);
        g.setColour (white);
        g.drawLine (c.x + s * r0, c.y - co * r0, c.x + s * r1, c.y - co * r1, major ? 3.2f : 2.2f);
    }

    // Wert als feiner weißer Leuchtring
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r * 0.87f, r * 0.87f, 0.f, start, angle, true);
    g.setColour (white.withAlpha (0.16f));
    g.strokePath (arc, juce::PathStrokeType (6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (white.withAlpha (0.92f));
    g.strokePath (arc, juce::PathStrokeType (3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Weicher Schlagschatten
    for (int k = 0; k < 6; ++k)
    {
        const float e = (float) k * 1.6f;
        g.setColour (black.withAlpha (0.07f));
        g.fillEllipse (c.x - R - e, c.y - R - e + 5.f, (R + e) * 2.f, (R + e) * 2.f);
    }

    // Gerändelter Rand
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff45454C), c.x - R * 0.4f, c.y - R * 0.5f,
                                             juce::Colour (0xff07070A), c.x + R, c.y + R, true));
    g.fillEllipse (c.x - R, c.y - R, R * 2.f, R * 2.f);

    for (int i = 0; i < 54; ++i)
    {
        const float a = twoPi * (float) i / 54.f;
        const float lit = 0.5f + 0.5f * std::cos (a - lightA);
        const float s = std::sin (a), co = std::cos (a);
        g.setColour (white.withAlpha (0.05f + 0.32f * lit));
        g.drawLine (c.x + s * R * 0.9f, c.y - co * R * 0.9f, c.x + s * R * 0.99f, c.y - co * R * 0.99f, 1.5f);

        const float a2 = a + twoPi / 108.f;
        g.setColour (black.withAlpha (0.4f));
        g.drawLine (c.x + std::sin (a2) * R * 0.9f, c.y - std::cos (a2) * R * 0.9f,
                    c.x + std::sin (a2) * R * 0.99f, c.y - std::cos (a2) * R * 0.99f, 1.f);
    }

    // Abgeschrägte Kante
    const float Rb = R * 0.89f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffF4F4F8), c.x - Rb, c.y - Rb,
                                             juce::Colour (0xff202026), c.x + Rb, c.y + Rb, false));
    g.fillEllipse (c.x - Rb, c.y - Rb, Rb * 2.f, Rb * 2.f);

    // Gebürstete Alu-Kappe mit zwei Lichtkeulen
    const float Rc = R * 0.82f;
    const int wedges = 90;
    for (int i = 0; i < wedges; ++i)
    {
        const float a0 = twoPi * (float) i / (float) wedges;
        const float a1 = a0 + twoPi / (float) wedges + 0.02f;
        const float mid = 0.5f * (a0 + a1);
        const float v = 0.12f + 0.42f * std::pow (std::abs (std::cos (2.f * (mid - lightA))), 4.f);
        g.setColour (juce::Colour::fromFloatRGBA (v, v, juce::jmin (1.f, v * 1.04f), 1.f));
        juce::Path pie;
        pie.addPieSegment (c.x - Rc, c.y - Rc, Rc * 2.f, Rc * 2.f, a0, a1, 0.f);
        g.fillPath (pie);
    }

    for (int k = 1; k <= 12; ++k)
    {
        const float rr = Rc * (float) k / 12.f;
        g.setColour ((k % 2 == 0 ? black : white).withAlpha (0.04f));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.f, rr * 2.f, 0.8f);
    }

    g.setGradientFill (juce::ColourGradient (white.withAlpha (0.2f), c.x - Rc * 0.35f, c.y - Rc * 0.45f,
                                             juce::Colours::transparentBlack, c.x + Rc * 0.25f, c.y + Rc * 0.25f, true));
    g.fillEllipse (c.x - Rc, c.y - Rc, Rc * 2.f, Rc * 2.f);

    g.setColour (black.withAlpha (0.55f));
    g.drawEllipse (c.x - Rc, c.y - Rc, Rc * 2.f, Rc * 2.f, 1.2f);

    // Eingravierter Zeiger
    const float s = std::sin (angle), co = std::cos (angle);
    juce::Path pointer;
    pointer.startNewSubPath (c.x + s * Rc * 0.25f, c.y - co * Rc * 0.25f);
    pointer.lineTo (c.x + s * Rc * 0.96f, c.y - co * Rc * 0.96f);
    g.setColour (black.withAlpha (0.9f));
    g.strokePath (pointer, juce::PathStrokeType (6.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (white);
    g.strokePath (pointer, juce::PathStrokeType (3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void NeonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool over, bool down)
{
    const auto black = juce::Colours::black;
    auto r = b.getLocalBounds().toFloat().reduced (2.f);

    g.setColour (black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.f, down ? 1.f : 3.f), 6.f);

    // Chrom-Rahmen
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffEDEDF2), 0.f, r.getY(),
                                             juce::Colour (0xff4C4C55), 0.f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.f);

    // Gummi-Taste
    auto k = r.reduced (3.f);
    if (down)
        k = k.translated (0.f, 1.f);

    g.setGradientFill (juce::ColourGradient (down ? juce::Colour (0xff0D0D11) : juce::Colour (0xff3B3B44), 0.f, k.getY(),
                                             juce::Colour (0xff0A0A0D), 0.f, k.getBottom(), false));
    g.fillRoundedRectangle (k, 4.f);
    g.setColour (white.withAlpha (down ? 0.05f : 0.2f));
    g.drawLine (k.getX() + 4.f, k.getY() + 1.5f, k.getRight() - 4.f, k.getY() + 1.5f, 1.2f);
    g.setColour (black.withAlpha (0.8f));
    g.drawRoundedRectangle (k, 4.f, 1.f);

    if (over)
    {
        g.setColour (white.withAlpha (0.06f));
        g.fillRoundedRectangle (k, 4.f);
    }
}

void NeonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    auto r = b.getLocalBounds().toFloat();
    r = r.translated (0.f, down ? 1.5f : 0.f);
    drawOutlinedText (g, b.getButtonText(), r, 16.f, white, 4.f);
}

void NeonLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto black = juce::Colours::black;
    auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);

    g.setColour (black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0.f, 2.f), 7.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffEDEDF2), 0.f, r.getY(),
                                             juce::Colour (0xff4C4C55), 0.f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 7.f);

    auto d = r.reduced (3.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff030305), 0.f, d.getY(),
                                             juce::Colour (0xff17171E), 0.f, d.getBottom(), false));
    g.fillRoundedRectangle (d, 5.f);

    g.setColour (white.withAlpha (0.07f));
    g.fillRoundedRectangle (d.withHeight (d.getHeight() * 0.45f).reduced (1.f, 0.f), 5.f);
    g.setColour (black.withAlpha (0.7f));
    g.drawRoundedRectangle (d, 5.f, 1.5f);

    juce::Path arrow;
    const float ax = (float) w - 20.f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 6.f, ay - 3.f, ax + 6.f, ay - 3.f, ax, ay + 5.f);
    g.setColour (white.withAlpha (0.9f));
    g.fillPath (arrow);
}

juce::Font NeonLookAndFeel::getComboBoxFont (juce::ComboBox&)          { return boldFont (16.f); }
juce::Font NeonLookAndFeel::getTextButtonFont (juce::TextButton&, int) { return boldFont (16.f); }
juce::Font NeonLookAndFeel::getLabelFont (juce::Label&)                { return boldFont (14.f); }
juce::Font NeonLookAndFeel::getPopupMenuFont()                         { return boldFont (16.f); }

//==============================================================================
MouthComponent::MouthComponent (BoppCutAudioProcessor& p) : proc (p), pts (p.getCurve())
{
    seenVersion = proc.getCurveVersion();
}

void MouthComponent::syncFromProcessor()
{
    if (drag != Drag::none)
        return;

    const int v = proc.getCurveVersion();
    if (v != seenVersion)
    {
        pts = proc.getCurve();
        seenVersion = v;
        repaint();
    }
}

void MouthComponent::setPoints (std::vector<CurvePoint> newPoints)
{
    proc.setCurve (std::move (newPoints));
    pts = proc.getCurve();
    seenVersion = proc.getCurveVersion();
    repaint();
}

void MouthComponent::commit()
{
    proc.setCurve (pts);
    seenVersion = proc.getCurveVersion();
    repaint();
}

juce::Rectangle<float> MouthComponent::plotArea() const
{
    return getLocalBounds().toFloat().reduced (34.f, 34.f);
}

juce::Point<float> MouthComponent::toScreen (float x, float y) const
{
    auto pa = plotArea();
    return { pa.getX() + x * pa.getWidth(), pa.getBottom() - y * pa.getHeight() };
}

juce::Point<float> MouthComponent::toNorm (juce::Point<float> p) const
{
    auto pa = plotArea();
    return { (p.x - pa.getX()) / pa.getWidth(), (pa.getBottom() - p.y) / pa.getHeight() };
}

bool MouthComponent::segmentHasHandle (int s) const
{
    return s >= 0 && s + 1 < (int) pts.size() && (pts[(size_t) s + 1].x - pts[(size_t) s].x) > 0.04f;
}

juce::Point<float> MouthComponent::bendHandlePos (int s) const
{
    const float xm = 0.5f * (pts[(size_t) s].x + pts[(size_t) s + 1].x);
    return toScreen (xm, BoppCutAudioProcessor::evaluate (pts, xm));
}

int MouthComponent::hitPoint (juce::Point<float> p) const
{
    for (int i = 0; i < (int) pts.size(); ++i)
        if (toScreen (pts[(size_t) i].x, pts[(size_t) i].y).getDistanceFrom (p) <= 11.f)
            return i;
    return -1;
}

int MouthComponent::hitBend (juce::Point<float> p) const
{
    for (int s = 0; s + 1 < (int) pts.size(); ++s)
        if (segmentHasHandle (s) && bendHandlePos (s).getDistanceFrom (p) <= 10.f)
            return s;
    return -1;
}

void MouthComponent::paint (juce::Graphics& g)
{
    const auto black = juce::Colours::black;
    auto b = getLocalBounds().toFloat().reduced (8.f);
    juce::Path mouth;
    mouth.addRoundedRectangle (b, 44.f);
    const auto pa = plotArea();

    // Dunkler Rachenraum
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff060008), 0.f, b.getY(),
                                             juce::Colour (0xff2A0A2E), 0.f, b.getBottom(), false));
    g.fillPath (mouth);

    g.saveState();
    g.reduceClipRegion (mouth);

    g.setColour (pink.withAlpha (0.10f));
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine ((int) (pa.getY() + pa.getHeight() * (float) i / 4.f), pa.getX(), pa.getRight());

    // Zahnfleisch: feucht, rosa-rot
    const juce::Rectangle<float> gumTop (b.getX(), b.getY(), b.getWidth(), pa.getY() - b.getY());
    const juce::Rectangle<float> gumBottom (b.getX(), pa.getBottom(), b.getWidth(), b.getBottom() - pa.getBottom());
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffD2386F), 0.f, gumTop.getY(),
                                             juce::Colour (0xff7E1038), 0.f, gumTop.getBottom(), false));
    g.fillRect (gumTop);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffD2386F), 0.f, gumBottom.getBottom(),
                                             juce::Colour (0xff7E1038), 0.f, gumBottom.getY(), false));
    g.fillRect (gumBottom);
    g.setColour (white.withAlpha (0.22f));
    g.drawHorizontalLine ((int) gumTop.getY() + 8, b.getX() + 20.f, b.getRight() - 20.f);
    g.drawHorizontalLine ((int) gumBottom.getBottom() - 8, b.getX() + 20.f, b.getRight() - 20.f);
    g.setColour (black.withAlpha (0.55f));
    g.drawHorizontalLine ((int) pa.getY() - 1, b.getX(), b.getRight());
    g.drawHorizontalLine ((int) pa.getBottom(), b.getX(), b.getRight());

    // Zähne = Cut-Muster
    const int numTeeth = 24;
    const float tw = pa.getWidth() / (float) numTeeth;
    const float gap = 1.5f;

    // Obere Zähne (blass): so viel wird weggeschnitten
    for (int i = 1; i < numTeeth; ++i)
    {
        const float xc = pa.getX() + tw * (float) i;
        const float v = BoppCutAudioProcessor::evaluate (pts, (float) i / (float) numTeeth);
        const float yTop = pa.getY();
        const float yTip = toScreen (0.f, v).y;
        const float len = yTip - yTop;
        if (len < 2.f)
            continue;

        const float tip = std::min (tw, len);
        juce::Path t;
        t.startNewSubPath (xc - tw * 0.5f + gap, yTop);
        t.lineTo (xc - tw * 0.5f + gap, yTip - tip);
        t.lineTo (xc, yTip);
        t.lineTo (xc + tw * 0.5f - gap, yTip - tip);
        t.lineTo (xc + tw * 0.5f - gap, yTop);
        t.closeSubPath();

        g.setColour (juce::Colour (0xffF3EAD3).withAlpha (0.26f));
        g.fillPath (t);
        g.setColour (juce::Colour (0xffFFD6F0).withAlpha (0.55f));
        g.strokePath (t, juce::PathStrokeType (1.1f));
    }

    // Untere Zähne (Elfenbein): so viel Signal kommt durch
    for (int i = 0; i < numTeeth; ++i)
    {
        const float x0 = pa.getX() + tw * (float) i + gap;
        const float x1 = pa.getX() + tw * (float) (i + 1) - gap;
        const float xc = 0.5f * (x0 + x1);
        const float v = BoppCutAudioProcessor::evaluate (pts, ((float) i + 0.5f) / (float) numTeeth);
        const float yBase = pa.getBottom();
        const float height = std::max (3.f, v * pa.getHeight());
        const float yTip = yBase - height;
        const float tip = std::min (tw, height);

        juce::Path t;
        t.startNewSubPath (x0, yBase);
        t.lineTo (x0, yTip + tip);
        t.lineTo (xc, yTip);
        t.lineTo (x1, yTip + tip);
        t.lineTo (x1, yBase);
        t.closeSubPath();

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffFBF7EC), 0.f, yTip,
                                                 juce::Colour (0xffCDB993), 0.f, yBase, false));
        g.fillPath (t);

        juce::Path shade;
        shade.startNewSubPath (xc, yTip);
        shade.lineTo (x1, yTip + tip);
        shade.lineTo (x1, yBase);
        shade.lineTo (xc, yBase);
        shade.closeSubPath();
        g.setColour (juce::Colour (0xff4A2A30).withAlpha (0.18f));
        g.fillPath (shade);

        g.setColour (black.withAlpha (0.28f));
        g.fillRect (x0, yBase - 6.f, x1 - x0, 6.f);
        g.setColour (white.withAlpha (0.6f));
        g.drawLine (x0 + 2.f, yTip + tip, x0 + 2.f, yBase - 7.f, 1.2f);
        g.setColour (juce::Colour (0xff3A2228).withAlpha (0.8f));
        g.strokePath (t, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Kurvenlinie über den Zahnspitzen
    juce::Path line;
    const int steps = 240;
    for (int i = 0; i <= steps; ++i)
    {
        const float x = (float) i / (float) steps;
        const auto p = toScreen (x, BoppCutAudioProcessor::evaluate (pts, x));
        if (i == 0) line.startNewSubPath (p);
        else        line.lineTo (p);
    }

    const auto round = juce::PathStrokeType::rounded;
    g.setColour (cyan.withAlpha (0.10f));
    g.strokePath (line, juce::PathStrokeType (10.f, juce::PathStrokeType::curved, round));
    g.setColour (cyan.withAlpha (0.25f));
    g.strokePath (line, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, round));
    g.setColour (cyan);
    g.strokePath (line, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, round));

    // Playhead
    const float ph = proc.getCurrentPhase();
    const auto top = toScreen (ph, 1.f), bot = toScreen (ph, 0.f);
    g.setColour (white.withAlpha (0.16f));
    g.drawLine (top.x, top.y, bot.x, bot.y, 7.f);
    g.setColour (white.withAlpha (0.9f));
    g.drawLine (top.x, top.y, bot.x, bot.y, 1.5f);
    const auto dot = toScreen (ph, BoppCutAudioProcessor::evaluate (pts, ph));
    g.setColour (white);
    g.fillEllipse (dot.x - 4.5f, dot.y - 4.5f, 9.f, 9.f);

    // Krümmungs-Griffe und Punkte (Chrom-Perlen)
    for (int s = 0; s + 1 < (int) pts.size(); ++s)
    {
        if (! segmentHasHandle (s)) continue;
        const auto h = bendHandlePos (s);
        g.setColour (cyan.withAlpha (s == hoverBend ? 1.f : 0.6f));
        g.drawEllipse (h.x - 5.f, h.y - 5.f, 10.f, 10.f, 2.f);
    }

    for (int i = 0; i < (int) pts.size(); ++i)
    {
        const auto p = toScreen (pts[(size_t) i].x, pts[(size_t) i].y);
        const float r = (i == hoverPoint) ? 8.f : 6.f;
        g.setColour (black.withAlpha (0.5f));
        g.fillEllipse (p.x - r + 1.f, p.y - r + 3.f, r * 2.f, r * 2.f);
        g.setGradientFill (juce::ColourGradient (white, p.x - r * 0.4f, p.y - r * 0.5f,
                                                 juce::Colour (0xff5A5A64), p.x + r, p.y + r, true));
        g.fillEllipse (p.x - r, p.y - r, r * 2.f, r * 2.f);
        g.setColour (black.withAlpha (0.8f));
        g.drawEllipse (p.x - r, p.y - r, r * 2.f, r * 2.f, 1.2f);
    }

    // Innenschatten
    g.setGradientFill (juce::ColourGradient (black.withAlpha (0.6f), 0.f, b.getY(),
                                             juce::Colours::transparentBlack, 0.f, b.getY() + 34.f, false));
    g.fillRect (b);
    g.setGradientFill (juce::ColourGradient (black.withAlpha (0.45f), b.getX(), 0.f,
                                             juce::Colours::transparentBlack, b.getX() + 30.f, 0.f, false));
    g.fillRect (b);
    g.setGradientFill (juce::ColourGradient (black.withAlpha (0.45f), b.getRight(), 0.f,
                                             juce::Colours::transparentBlack, b.getRight() - 30.f, 0.f, false));
    g.fillRect (b);

    g.restoreState();

    // Lippen: Ambient Occlusion, Fleisch, nasser Glanz
    g.setColour (black.withAlpha (0.3f));
    g.strokePath (mouth, juce::PathStrokeType (20.f));
    g.setColour (juce::Colour (0xff8F0F5E));
    g.strokePath (mouth, juce::PathStrokeType (14.f));
    g.setColour (juce::Colour (0xffD8208F));
    g.strokePath (mouth, juce::PathStrokeType (10.f));
    g.setColour (juce::Colour (0xffFF8AD0).withAlpha (0.55f));
    g.strokePath (mouth, juce::PathStrokeType (4.f), juce::AffineTransform::translation (0.f, -2.5f));
    g.setColour (white.withAlpha (0.35f));
    g.strokePath (mouth, juce::PathStrokeType (1.5f), juce::AffineTransform::translation (0.f, -3.5f));
    g.setColour (black.withAlpha (0.75f));
    g.strokePath (mouth, juce::PathStrokeType (2.f));
}

void MouthComponent::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::none;
    dragIndex = -1;
    const auto pos = e.position;

    if (e.mods.isPopupMenu())
    {
        const int i = hitPoint (pos);
        if (i > 0 && i < (int) pts.size() - 1)
        {
            pts.erase (pts.begin() + i);
            commit();
        }
        return;
    }

    if (const int i = hitPoint (pos); i >= 0)
    {
        drag = Drag::point;
        dragIndex = i;
        return;
    }

    if (const int s = hitBend (pos); s >= 0)
    {
        drag = Drag::bend;
        dragIndex = s;
        startBend = pts[(size_t) s].bend;
    }
}

void MouthComponent::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::point && dragIndex >= 0)
    {
        auto n = toNorm (e.position);
        if (e.mods.isShiftDown())
        {
            n.x = std::round (n.x * 16.f) / 16.f;
            n.y = std::round (n.y * 8.f) / 8.f;
        }

        const int last = (int) pts.size() - 1;
        auto& p = pts[(size_t) dragIndex];
        if (dragIndex > 0 && dragIndex < last)
            p.x = juce::jlimit (pts[(size_t) dragIndex - 1].x + 0.004f,
                                pts[(size_t) dragIndex + 1].x - 0.004f, n.x);
        p.y = juce::jlimit (0.f, 1.f, n.y);
        commit();
    }
    else if (drag == Drag::bend && dragIndex >= 0)
    {
        const auto& a = pts[(size_t) dragIndex];
        const auto& b = pts[(size_t) dragIndex + 1];
        const float sign = (b.y > a.y) ? -1.f : 1.f;
        const float above = -(float) e.getDistanceFromDragStartY() / 80.f; // hoch ziehen = Kurve nach oben
        pts[(size_t) dragIndex].bend = juce::jlimit (-1.f, 1.f, startBend + sign * above);
        commit();
    }
}

void MouthComponent::mouseUp (const juce::MouseEvent&)
{
    drag = Drag::none;
    dragIndex = -1;
}

void MouthComponent::mouseMove (const juce::MouseEvent& e)
{
    const int hp = hitPoint (e.position);
    const int hb = hp < 0 ? hitBend (e.position) : -1;

    if (hp != hoverPoint || hb != hoverBend)
    {
        hoverPoint = hp;
        hoverBend = hb;
        repaint();
    }

    setMouseCursor (hp >= 0 ? juce::MouseCursor::PointingHandCursor
                            : hb >= 0 ? juce::MouseCursor::UpDownResizeCursor
                                      : juce::MouseCursor::NormalCursor);
}

void MouthComponent::mouseExit (const juce::MouseEvent&)
{
    hoverPoint = hoverBend = -1;
    repaint();
}

void MouthComponent::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto pos = e.position;

    const int i = hitPoint (pos);
    if (i > 0 && i < (int) pts.size() - 1)
    {
        pts.erase (pts.begin() + i);
        commit();
        return;
    }
    if (i >= 0)
        return;

    if (const int s = hitBend (pos); s >= 0)
    {
        pts[(size_t) s].bend = 0.f;
        commit();
        return;
    }

    const auto n = toNorm (pos);
    if (n.x <= 0.01f || n.x >= 0.99f)
        return;

    CurvePoint np { n.x, juce::jlimit (0.f, 1.f, n.y), 0.f };
    auto it = std::find_if (pts.begin(), pts.end(), [&] (const CurvePoint& p) { return p.x > np.x; });
    pts.insert (it, np);
    commit();
}

//==============================================================================
BoppCutAudioProcessorEditor::BoppCutAudioProcessorEditor (BoppCutAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), mouth (p)
{
    setLookAndFeel (&laf);
    setSize (780, 640);
    buildBackdrop();

    addAndMakeVisible (mouth);

    auto setupKnob = [this] (juce::Slider& s)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
        addAndMakeVisible (s);
    };
    setupKnob (depthSlider);
    setupKnob (phaseSlider);
    setupKnob (smoothSlider);

    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("rate")))
        rateBox.addItemList (cp->choices, 1);
    addAndMakeVisible (rateBox);

    depthA  = std::make_unique<SliderAttachment> (proc.apvts, "depth", depthSlider);
    phaseA  = std::make_unique<SliderAttachment> (proc.apvts, "phase", phaseSlider);
    smoothA = std::make_unique<SliderAttachment> (proc.apvts, "smooth", smoothSlider);
    rateA   = std::make_unique<ComboAttachment>  (proc.apvts, "rate", rateBox);

    for (int i = 0; i < BoppCutAudioProcessor::getNumPresets(); ++i)
        presetBox.addItem (BoppCutAudioProcessor::getPreset (i).name, i + 1);
    presetBox.setSelectedItemIndex (0, juce::dontSendNotification);
    presetBox.onChange = [this] { applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    startTimerHz (30);
}

BoppCutAudioProcessorEditor::~BoppCutAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BoppCutAudioProcessorEditor::applyPreset (int index)
{
    if (index < 0)
        return;

    const auto preset = BoppCutAudioProcessor::getPreset (index);
    mouth.setPoints (preset.points);
    if (preset.rate >= 0)
        rateBox.setSelectedItemIndex (preset.rate, juce::sendNotificationSync);
}

void BoppCutAudioProcessorEditor::stepPreset (int delta)
{
    const int n = BoppCutAudioProcessor::getNumPresets();
    const int cur = presetBox.getSelectedItemIndex();
    const int next = ((cur < 0 ? 0 : cur) + delta + n) % n;
    presetBox.setSelectedItemIndex (next, juce::sendNotificationSync);
}

void BoppCutAudioProcessorEditor::resized()
{
    mouth.setBounds (110, 245, 560, 200);

    rateBox.setBounds (30, 540, 130, 38);
    depthSlider.setBounds (190, 518, 90, 100);
    phaseSlider.setBounds (290, 518, 90, 100);
    smoothSlider.setBounds (390, 518, 90, 100);

    presetBox.setBounds (540, 540, 210, 38);
    prevButton.setBounds (540, 588, 100, 34);
    nextButton.setBounds (650, 588, 100, 34);
}

void BoppCutAudioProcessorEditor::timerCallback()
{
    const auto mp = getLocalPoint (nullptr, juce::Desktop::getInstance().getMainMouseSource().getScreenPosition());

    for (int i = 0; i < 2; ++i)
    {
        const auto d = mp - eyeCentres[i];
        const float len = d.getDistanceFromOrigin();
        juce::Point<float> target;
        if (len > 0.001f)
            target = d / len * std::min (len * 0.18f, 15.f);

        pupilOff[i] += (target - pupilOff[i]) * 0.3f;
    }

    if (blinkDir == 0)
    {
        if (--framesToBlink <= 0)
            blinkDir = 1;
    }
    else
    {
        blink += (float) blinkDir * 0.25f;
        if (blink >= 1.f)      { blink = 1.f; blinkDir = -1; }
        else if (blink <= 0.f) { blink = 0.f; blinkDir = 0; framesToBlink = rng.nextInt ({ 60, 200 }); }
    }

    mouth.syncFromProcessor();
    repaint (200, 90, 400, 170);
    mouth.repaint();
}

//==============================================================================
// Einmal gerendert: Hintergrund, Monsterkopf mit Haut, Hörner, Brauenwülste, Bedienplatte
void BoppCutAudioProcessorEditor::buildBackdrop()
{
    constexpr float scale = 2.f;
    backdrop = juce::Image (juce::Image::ARGB, (int) (780 * scale), (int) (640 * scale), true);
    juce::Graphics g (backdrop);
    g.addTransform (juce::AffineTransform::scale (scale));

    const auto black = juce::Colours::black;
    using juce::Colour;
    using juce::ColourGradient;
    using juce::PathStrokeType;

    // Hintergrund
    g.setGradientFill (ColourGradient (Colour (0xff0B0218), 0.f, 0.f, Colour (0xff1E0638), 0.f, 640.f, false));
    g.fillRect (0.f, 0.f, 780.f, 640.f);
    g.setGradientFill (ColourGradient (pink.withAlpha (0.34f), 390.f, 290.f, pink.withAlpha (0.f), 820.f, 290.f, true));
    g.fillRect (0.f, 0.f, 780.f, 640.f);

    // Organische Kopfform
    juce::Path body;
    body.startNewSubPath (390.f, 98.f);
    body.cubicTo (520.f, 90.f, 690.f, 110.f, 718.f, 230.f);
    body.cubicTo (740.f, 330.f, 716.f, 430.f, 630.f, 462.f);
    body.cubicTo (540.f, 488.f, 240.f, 488.f, 150.f, 462.f);
    body.cubicTo (64.f, 430.f, 40.f, 330.f, 62.f, 230.f);
    body.cubicTo (90.f, 110.f, 260.f, 90.f, 390.f, 98.f);
    body.closeSubPath();

    drawNeonGlow (g, body, pink);

    g.setColour (black.withAlpha (0.35f));
    g.fillEllipse (80.f, 450.f, 620.f, 56.f);

    // Hörner aus Keratin
    auto drawHorn = [&] (bool mirror)
    {
        juce::Path horn;
        horn.startNewSubPath (150.f, 140.f);
        horn.quadraticTo (112.f, 96.f, 132.f, 48.f);
        horn.quadraticTo (190.f, 84.f, 255.f, 116.f);
        horn.closeSubPath();

        const auto tf = mirror ? juce::AffineTransform (-1.f, 0.f, 780.f, 0.f, 1.f, 0.f) : juce::AffineTransform();
        horn.applyTransform (tf);
        const auto tip = juce::Point<float> (132.f, 48.f).transformedBy (tf);
        const auto root = juce::Point<float> (190.f, 124.f).transformedBy (tf);

        drawNeonGlow (g, horn, pink);
        g.setGradientFill (ColourGradient (Colour (0xffEBD9C8), tip.x, tip.y, Colour (0xffB52C80), root.x, root.y, false));
        g.fillPath (horn);

        const auto d = root - tip;
        const float len = d.getDistanceFromOrigin();
        const juce::Point<float> perp (-d.y / len, d.x / len);

        for (int k = 1; k <= 6; ++k)
        {
            const float f = (float) k / 7.f;
            const auto cpt = tip + d * f;
            const float wd = 30.f * f;
            g.setColour (black.withAlpha (0.2f));
            g.drawLine (cpt.x - perp.x * wd * 0.5f, cpt.y - perp.y * wd * 0.5f,
                        cpt.x + perp.x * wd * 0.5f, cpt.y + perp.y * wd * 0.5f, 1.4f);
        }

        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawLine (tip.x + d.x * 0.08f - perp.x * 5.f, tip.y + d.y * 0.08f - perp.y * 5.f,
                    tip.x + d.x * 0.7f - perp.x * 9.f, tip.y + d.y * 0.7f - perp.y * 9.f, 1.6f);
        g.setColour (black.withAlpha (0.5f));
        g.strokePath (horn, PathStrokeType (1.4f));
    };
    drawHorn (false);
    drawHorn (true);

    // Haut: Beleuchtung von links oben
    ColourGradient skin (Colour (0xffFF86E4), 250.f, 150.f, Colour (0xff960660), 780.f, 580.f, true);
    skin.addColour (0.18, Colour (0xffFF3CC8));
    skin.addColour (0.45, Colour (0xffF0189F));
    skin.addColour (0.75, Colour (0xffC80E80));
    g.setGradientFill (skin);
    g.fillPath (body);

    g.saveState();
    g.reduceClipRegion (body);

    // Ambient Occlusion an der Silhouette
    g.setColour (Colour (0xff3A0028).withAlpha (0.18f));
    g.strokePath (body, PathStrokeType (46.f));
    g.setColour (Colour (0xff3A0028).withAlpha (0.07f));
    g.strokePath (body, PathStrokeType (90.f));

    // Neon-Randlicht: Cyan unten rechts, Rosa oben links
    g.setGradientFill (ColourGradient (bopp::cyan.withAlpha (0.f), 380.f, 250.f, bopp::cyan.withAlpha (0.65f), 730.f, 470.f, false));
    g.strokePath (body, PathStrokeType (7.f));
    g.setGradientFill (ColourGradient (pinkLight.withAlpha (0.7f), 80.f, 120.f, pinkLight.withAlpha (0.f), 300.f, 250.f, false));
    g.strokePath (body, PathStrokeType (5.f));

    // Poren
    juce::Random rnd (7);
    for (int i = 0; i < 3200; ++i)
    {
        const float px = 50.f + rnd.nextFloat() * 680.f, py = 90.f + rnd.nextFloat() * 400.f;
        const float pr = 0.5f + rnd.nextFloat() * 1.3f;
        g.setColour (Colour (0xff4A0034).withAlpha (0.10f + rnd.nextFloat() * 0.12f));
        g.fillEllipse (px, py, pr * 2.f, pr * 2.f);
        g.setColour (white.withAlpha (0.05f + rnd.nextFloat() * 0.06f));
        g.fillEllipse (px - 0.8f, py - 0.8f, pr * 1.2f, pr * 1.2f);
    }

    // Hautknötchen
    for (int i = 0; i < 70; ++i)
    {
        const float px = 70.f + rnd.nextFloat() * 640.f, py = 110.f + rnd.nextFloat() * 360.f;
        const float pr = 3.f + rnd.nextFloat() * 6.f;
        g.setColour (Colour (0xff5A0040).withAlpha (0.16f));
        g.fillEllipse (px - pr, py - pr + 1.f, pr * 2.f, pr * 2.f);
        g.setColour (white.withAlpha (0.10f));
        g.fillEllipse (px - pr * 0.6f, py - pr * 0.8f, pr * 0.9f, pr * 0.6f);
    }

    // Stirnfalten
    for (int i = 0; i < 3; ++i)
    {
        const float yy = 116.f + (float) i * 9.f;
        juce::Path w;
        w.startNewSubPath (215.f, yy + 6.f);
        w.cubicTo (300.f, yy - 8.f, 480.f, yy - 8.f, 565.f, yy + 6.f);
        g.setColour (Colour (0xff4A0034).withAlpha (0.18f));
        g.strokePath (w, PathStrokeType (2.2f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (white.withAlpha (0.10f));
        g.strokePath (w, PathStrokeType (1.4f), juce::AffineTransform::translation (0.f, 2.f));
    }

    // Nasse Glanzlichter
    softBlob (g, { 200.f, 104.f, 230.f, 46.f }, white.withAlpha (0.35f));
    softBlob (g, { 470.f, 108.f, 120.f, 30.f }, white.withAlpha (0.25f));
    softBlob (g, { 78.f, 290.f, 46.f, 100.f }, white.withAlpha (0.22f));
    softBlob (g, { 656.f, 290.f, 40.f, 90.f }, bopp::cyan.withAlpha (0.18f));

    // Verschattung um Augen und Mund
    for (int i = 5; i >= 1; --i)
    {
        g.setColour (black.withAlpha (0.03f));
        g.fillRoundedRectangle (juce::Rectangle<float> (110.f, 245.f, 560.f, 200.f).expanded ((float) i * 7.f), 44.f + (float) i * 7.f);
    }
    for (auto c : eyeCentres)
        softBlob (g, { c.x - 80.f, c.y - 72.f, 160.f, 150.f }, Colour (0xff2A0020).withAlpha (0.3f), 8);

    g.restoreState();

    // Brauenwülste
    for (auto c : eyeCentres)
    {
        juce::Path ridge;
        ridge.startNewSubPath (c.x - 66.f, c.y - 28.f);
        ridge.quadraticTo (c.x, c.y - 92.f, c.x + 66.f, c.y - 28.f);

        for (int k = 0; k < 4; ++k)
        {
            g.setColour (black.withAlpha (0.18f));
            g.strokePath (ridge, PathStrokeType (30.f - (float) k * 6.f), juce::AffineTransform::translation (0.f, 10.f));
        }
        g.setGradientFill (ColourGradient (Colour (0xffFF9BE8).withAlpha (0.8f), 0.f, c.y - 80.f,
                                           Colour (0xffD91C93).withAlpha (0.f), 0.f, c.y - 34.f, false));
        g.strokePath (ridge, PathStrokeType (26.f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colour (0xff3A0028).withAlpha (0.45f));
        g.strokePath (ridge, PathStrokeType (2.f), juce::AffineTransform::translation (0.f, 12.f));
    }

    // Nasenlöcher
    for (float nx : { 372.f, 408.f })
    {
        g.setColour (Colour (0xff3A0030));
        g.fillEllipse (nx - 5.f, 218.f, 10.f, 6.f);
        g.setColour (white.withAlpha (0.28f));
        g.fillEllipse (nx - 4.f, 224.f, 8.f, 2.5f);
    }

    // Bedienplatte aus gebürstetem Metall
    const juce::Rectangle<float> plate (14.f, 496.f, 752.f, 136.f);
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (black.withAlpha (0.07f));
        g.fillRoundedRectangle (plate.expanded ((float) i * 1.5f).translated (0.f, 4.f), 16.f + (float) i);
    }
    g.setGradientFill (ColourGradient (Colour (0xff3A3A42), 0.f, plate.getY(), Colour (0xff15151A), 0.f, plate.getBottom(), false));
    g.fillRoundedRectangle (plate, 14.f);

    g.saveState();
    juce::Path platePath;
    platePath.addRoundedRectangle (plate, 14.f);
    g.reduceClipRegion (platePath);
    juce::Random brush (11);
    for (float yy = plate.getY(); yy < plate.getBottom(); yy += 1.f)
    {
        g.setColour (brush.nextBool() ? white.withAlpha (0.02f + brush.nextFloat() * 0.03f)
                                      : black.withAlpha (0.03f + brush.nextFloat() * 0.05f));
        g.drawHorizontalLine ((int) yy, plate.getX(), plate.getRight());
    }
    g.restoreState();

    g.setColour (white.withAlpha (0.28f));
    g.drawRoundedRectangle (plate.reduced (0.5f), 14.f, 1.f);
    g.setColour (black.withAlpha (0.8f));
    g.drawRoundedRectangle (plate.expanded (0.5f), 14.f, 1.5f);
    g.setColour (white.withAlpha (0.2f));
    g.drawLine (plate.getX() + 14.f, plate.getY() + 1.5f, plate.getRight() - 14.f, plate.getY() + 1.5f, 1.f);

    auto screw = [&] (float sx, float sy, float rot)
    {
        g.setColour (black.withAlpha (0.45f));
        g.fillEllipse (sx - 7.f, sy - 5.f, 14.f, 14.f);
        g.setGradientFill (ColourGradient (Colour (0xffF2F2F6), sx - 3.f, sy - 4.f, Colour (0xff5A5A62), sx + 6.f, sy + 6.f, true));
        g.fillEllipse (sx - 7.f, sy - 7.f, 14.f, 14.f);
        g.setColour (black.withAlpha (0.6f));
        g.drawEllipse (sx - 7.f, sy - 7.f, 14.f, 14.f, 1.f);
        juce::Path slot;
        slot.addRectangle (-5.f, -1.1f, 10.f, 2.2f);
        slot.addRectangle (-1.1f, -5.f, 2.2f, 10.f);
        g.setColour (Colour (0xff202024));
        g.fillPath (slot, juce::AffineTransform::rotation (rot).translated (sx, sy));
    };
    screw (34.f, 514.f, 0.4f);
    screw (746.f, 514.f, 1.1f);
    screw (34.f, 614.f, 0.9f);
    screw (746.f, 614.f, 0.2f);
}

//==============================================================================
void BoppCutAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto black = juce::Colours::black;
    using juce::Colour;
    using juce::ColourGradient;
    using juce::PathStrokeType;

    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (backdrop, getLocalBounds().toFloat());

    const float value = proc.getCurrentValue();
    const float tilt = (1.f - value) * 16.f;

    // Augen: Augapfel mit Äderchen, Iris mit Fasern, Schlitzpupille, Lider
    for (int i = 0; i < 2; ++i)
    {
        const auto c = eyeCentres[i];
        const bool leftEye = (i == 0);

        g.setGradientFill (ColourGradient (Colour (0xff1A0014), c.x, c.y - socketR, Colour (0xff4A0536), c.x, c.y + socketR, false));
        g.fillEllipse (c.x - socketR, c.y - socketR, socketR * 2.f, socketR * 2.f);

        g.setGradientFill (ColourGradient (Colour (0xffFBEFF3), c.x - 10.f, c.y - 14.f, Colour (0xffA45872), c.x + 30.f, c.y + 34.f, true));
        g.fillEllipse (c.x - eyeR, c.y - eyeR, eyeR * 2.f, eyeR * 2.f);

        for (int v = 0; v < 12; ++v)
        {
            const float a = 0.52f * (float) v + 0.3f * std::sin ((float) v * 2.1f + (float) i);
            const float lenF = 0.62f + 0.15f * std::sin ((float) v * 3.3f);
            const juce::Point<float> dir (std::sin (a), -std::cos (a));
            const auto p0 = c + dir * (eyeR * 0.97f);
            const auto p1 = c + dir * (eyeR * lenF);
            const juce::Point<float> perp (-dir.y, dir.x);
            juce::Path vein;
            vein.startNewSubPath (p0);
            vein.quadraticTo ((p0 + p1) * 0.5f + perp * 4.f, p1);
            g.setColour (Colour (0xffC03050).withAlpha (0.4f));
            g.strokePath (vein, PathStrokeType (0.9f));
        }

        const auto pc = c + pupilOff[i];
        const float ir = 22.f;
        g.setGradientFill (ColourGradient (Colour (0xff00D8E8), pc.x, pc.y, Colour (0xff003C52), pc.x + ir, pc.y, true));
        g.fillEllipse (pc.x - ir, pc.y - ir, ir * 2.f, ir * 2.f);
        for (int k = 0; k < 40; ++k)
        {
            const float a = twoPi * (float) k / 40.f;
            const float s = std::sin (a), co = std::cos (a);
            g.setColour (k % 2 ? Colour (0xff9AFBFF).withAlpha (0.3f) : black.withAlpha (0.25f));
            g.drawLine (pc.x + s * ir * 0.35f, pc.y - co * ir * 0.35f, pc.x + s * ir * 0.97f, pc.y - co * ir * 0.97f, 0.9f);
        }
        g.setColour (black.withAlpha (0.65f));
        g.drawEllipse (pc.x - ir, pc.y - ir, ir * 2.f, ir * 2.f, 2.5f);

        const float pw = 3.f + 7.f * value;
        g.setColour (black);
        g.fillEllipse (pc.x - pw, pc.y - ir * 0.92f, pw * 2.f, ir * 1.84f);

        g.setColour (white.withAlpha (0.16f));
        g.fillEllipse (c.x - eyeR * 0.7f, c.y - eyeR * 0.85f, eyeR, eyeR * 0.5f);
        g.setColour (white.withAlpha (0.92f));
        g.fillRoundedRectangle (c.x - 20.f, c.y - 24.f, 15.f, 9.f, 3.f);
        g.setColour (white.withAlpha (0.6f));
        g.fillEllipse (c.x + 10.f, c.y + 14.f, 4.5f, 4.5f);

        // Lider (Blinzeln + wütender Blick, wenn die Kurve absenkt)
        juce::Path socket;
        socket.addEllipse (c.x - socketR, c.y - socketR, socketR * 2.f, socketR * 2.f);
        g.saveState();
        g.reduceClipRegion (socket);

        const float top = c.y - socketR - 2.f;
        const float cover = blink * (socketR * 2.f + 8.f);
        const float outerY = top + 6.f + cover;
        const float innerY = top + 10.f + tilt + cover;
        const float xL = c.x - socketR - 2.f, xR = c.x + socketR + 2.f;
        const float yLeft = leftEye ? outerY : innerY;
        const float yRight = leftEye ? innerY : outerY;

        juce::Path lid;
        lid.startNewSubPath (xL, top - 6.f);
        lid.lineTo (xR, top - 6.f);
        lid.lineTo (xR, yRight);
        lid.quadraticTo (c.x, (yLeft + yRight) * 0.5f + 8.f, xL, yLeft);
        lid.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xffFF6EC8), 0.f, top, Colour (0xffC21A85), 0.f, juce::jmax (yLeft, yRight), false));
        g.fillPath (lid);

        juce::Path edge;
        edge.startNewSubPath (xR, yRight);
        edge.quadraticTo (c.x, (yLeft + yRight) * 0.5f + 8.f, xL, yLeft);
        for (int k = 1; k <= 4; ++k)
        {
            g.setColour (black.withAlpha (0.12f));
            g.strokePath (edge, PathStrokeType ((float) k * 4.f), juce::AffineTransform::translation (0.f, (float) k * 1.5f));
        }
        g.setColour (Colour (0xffFFC2EE).withAlpha (0.8f));
        g.strokePath (edge, PathStrokeType (2.f));
        g.setColour (Colour (0xff3A0028).withAlpha (0.7f));
        g.strokePath (edge, PathStrokeType (1.4f), juce::AffineTransform::translation (0.f, 1.5f));

        // Unterlid
        const float lowY = c.y + socketR * 0.74f - blink * 8.f;
        juce::Path lower;
        lower.startNewSubPath (xL, c.y + socketR + 6.f);
        lower.lineTo (xL, lowY + 8.f);
        lower.quadraticTo (c.x, lowY - 6.f, xR, lowY + 8.f);
        lower.lineTo (xR, c.y + socketR + 6.f);
        lower.closeSubPath();
        g.setGradientFill (ColourGradient (Colour (0xffE0289A), 0.f, lowY, Colour (0xff9A1068), 0.f, c.y + socketR, false));
        g.fillPath (lower);
        juce::Path lowerEdge;
        lowerEdge.startNewSubPath (xL, lowY + 8.f);
        lowerEdge.quadraticTo (c.x, lowY - 6.f, xR, lowY + 8.f);
        g.setColour (Colour (0xffFFC2EE).withAlpha (0.55f));
        g.strokePath (lowerEdge, PathStrokeType (1.6f));

        g.restoreState();
    }

    // Titel: weiß, extra fett, schwarze Umrandung, rosa Glow
    drawOutlinedText (g, "BOPP-CUT", { 0.f, 4.f, (float) getWidth(), 72.f }, 58.f, white, 11.f,
                      juce::Justification::centred, pink.withAlpha (0.4f), 20.f);

    // Beschriftung der Bedienelemente
    auto label = [&] (const juce::Component& c, const juce::String& text)
    {
        drawOutlinedText (g, text, { (float) c.getX(), 500.f, (float) c.getWidth(), 20.f }, 17.f, white, 5.f);
    };
    label (rateBox, "RATE");
    label (depthSlider, "DEPTH");
    label (phaseSlider, "PHASE");
    label (smoothSlider, "SMOOTH");
    label (presetBox, "PRESET");
}
