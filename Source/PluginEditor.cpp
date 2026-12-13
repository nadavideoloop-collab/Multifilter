#include "PluginEditor.h"

using namespace juce;

namespace ui
{
static void drawScreen (Graphics& g, Rectangle<float> r, Colour tint)
{
    g.setColour (Colour (0xff0c0e11));
    g.fillRoundedRectangle (r, 6.0f);
    ColourGradient glow (tint.withAlpha (0.10f), r.getCentreX(), r.getCentreY(), Colours::transparentBlack, r.getX(), r.getY(), true);
    g.setGradientFill (glow);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (tint.withAlpha (0.07f));
    for (float x = r.getX() + 12.0f; x < r.getRight(); x += 12.0f) g.drawVerticalLine ((int) x, r.getY() + 2.0f, r.getBottom() - 2.0f);
    for (float y = r.getY() + 10.0f; y < r.getBottom(); y += 10.0f) g.drawHorizontalLine ((int) y, r.getX() + 2.0f, r.getRight() - 2.0f);
    g.setColour (Colour (0xff3a3f48));
    g.drawRoundedRectangle (r, 6.0f, 1.5f);
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (ComboBox::backgroundColourId, Colour (0xff17191d));
    setColour (ComboBox::outlineColourId, Colour (0xff3b3f47));
    setColour (ComboBox::textColourId, lightText);
    setColour (ComboBox::arrowColourId, lightText.withAlpha (0.7f));
    setColour (PopupMenu::backgroundColourId, Colour (0xff1f2227));
    setColour (PopupMenu::textColourId, lightText);
    setColour (PopupMenu::headerTextColourId, inkDim);
    setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff3a3f4a));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, topButton);
    setColour (TextButton::buttonOnColourId, Colour (0xff5a606c));
    setColour (TextButton::textColourOffId, lightText);
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (BubbleComponent::backgroundColourId, Colour (0xf0101216));
    setColour (BubbleComponent::outlineColourId, darkEdge);
    setColour (TooltipWindow::textColourId, lightText);
    setColour (Label::textColourId, lightText);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const auto accent = s.findColour (Slider::rotarySliderFillColourId);
    const int style = (int) s.getProperties().getWithDefault ("style", 1);
    const bool onDark = (bool) s.getProperties().getWithDefault ("onDark", false);
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);
    const auto c = bounds.getCentre();
    const float r = size * 0.5f;
    const float angle = start + pos * (end - start);
    const float ringW = style == 2 ? 3.0f : (style == 0 ? 6.0f : 3.5f);
    const float arcR = r - ringW * 0.5f - 1.0f;

    // ticks for dark knobs
    if (style == 1)
    {
        g.setColour ((onDark ? lightText : ink).withAlpha (0.35f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = start + (end - start) * (float) i / 10.0f;
            g.drawLine ({ c.getPointOnCircumference (r, a), c.getPointOnCircumference (r - 3.0f, a) }, 1.0f);
        }
    }

    // ring track + value
    Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (style == 0 ? accent.withAlpha (0.18f) : (onDark ? Colour (0xff0b0c0f) : Colour (0xffc3c8cf)));
    g.strokePath (track, PathStrokeType (ringW, PathStrokeType::curved, PathStrokeType::rounded));
    Path val; val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, start, angle, true);
    g.setColour (accent);
    g.strokePath (val, PathStrokeType (ringW, PathStrokeType::curved, PathStrokeType::rounded));

    // skirt
    const float skirtR = arcR - ringW * 0.5f - (style == 0 ? 4.0f : 3.0f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (c.x - skirtR, c.y - skirtR + 3.0f, skirtR * 2.0f, skirtR * 2.0f);
    ColourGradient skirt (Colour (0xff3c4048), c.x, c.y - skirtR, Colour (0xff121417), c.x, c.y + skirtR, false);
    g.setGradientFill (skirt);
    g.fillEllipse (c.x - skirtR, c.y - skirtR, skirtR * 2.0f, skirtR * 2.0f);
    // knurling
    g.setColour (Colours::white.withAlpha (0.06f));
    for (int i = 0; i < 36; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 36.0f;
        g.drawLine ({ c.getPointOnCircumference (skirtR * 0.82f, a), c.getPointOnCircumference (skirtR - 0.5f, a) }, 1.0f);
    }

    if (style == 0)
    {
        // coloured cap
        const float capR = skirtR * 0.66f;
        ColourGradient cap (accent.brighter (0.45f), c.x - capR * 0.4f, c.y - capR * 0.6f, accent.darker (0.35f), c.x + capR * 0.5f, c.y + capR, true);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (Colours::white.withAlpha (0.25f));
        g.drawEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // ---- wear: scratches and chipped paint on the cap, faded spots on the ring
        Random rng ((int64) (int) s.getProperties().getWithDefault ("seed", 7));
        {
            Graphics::ScopedSaveState ss (g);
            Path capClip; capClip.addEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
            g.reduceClipRegion (capClip);
            for (int k = 0; k < 9; ++k)
            {
                const float a = rng.nextFloat() * MathConstants<float>::twoPi;
                const auto p0 = c.getPointOnCircumference (rng.nextFloat() * capR, rng.nextFloat() * MathConstants<float>::twoPi);
                const float len = capR * (0.2f + rng.nextFloat() * 0.6f);
                g.setColour ((k % 3 == 0 ? Colours::black : Colours::white).withAlpha (0.12f + rng.nextFloat() * 0.18f));
                g.drawLine (p0.x, p0.y, p0.x + std::cos (a) * len, p0.y + std::sin (a) * len, 0.6f + rng.nextFloat() * 0.6f);
            }
            // chips: dark blotches where the paint came off, usually at the rim
            const int chips = 1 + rng.nextInt (3);
            for (int k = 0; k < chips; ++k)
            {
                const auto pc = c.getPointOnCircumference (capR * (0.7f + rng.nextFloat() * 0.35f), rng.nextFloat() * MathConstants<float>::twoPi);
                Path chip;
                const float cr = capR * (0.08f + rng.nextFloat() * 0.14f);
                for (int v = 0; v < 7; ++v)
                {
                    const auto pv = pc.getPointOnCircumference (cr * (0.6f + rng.nextFloat() * 0.6f), MathConstants<float>::twoPi * (float) v / 7.0f);
                    if (v == 0) chip.startNewSubPath (pv); else chip.lineTo (pv);
                }
                chip.closeSubPath();
                g.setColour (Colour (0xff2a2622).withAlpha (0.75f));
                g.fillPath (chip);
                g.setColour (Colour (0xffbfb8aa).withAlpha (0.35f));
                g.strokePath (chip, PathStrokeType (0.6f));
            }
            // grime in the lower half of the cap
            ColourGradient dirt (Colours::transparentBlack, c.x, c.y - capR * 0.2f, Colour (0x30302010), c.x, c.y + capR, false);
            g.setGradientFill (dirt);
            g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
        }
        for (int k = 0; k < 4; ++k)
        {
            const float a = start + rng.nextFloat() * (end - start);
            Path worn; worn.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a, a + 0.06f + rng.nextFloat() * 0.18f, true);
            g.setColour (bodyLight.withAlpha (0.55f + rng.nextFloat() * 0.3f));
            g.strokePath (worn, PathStrokeType (ringW * (0.5f + rng.nextFloat() * 0.6f)));
        }
        g.setColour (Colours::white.withAlpha (0.9f));
        g.drawLine ({ c.getPointOnCircumference (capR * 0.95f, angle), c.getPointOnCircumference (skirtR - 1.0f, angle) }, 2.5f);
    }
    else
    {
        g.setColour (Colours::white.withAlpha (0.85f));
        g.drawLine ({ c.getPointOnCircumference (skirtR * 0.3f, angle), c.getPointOnCircumference (skirtR * 0.9f, angle) }, style == 2 ? 2.0f : 2.5f);
    }
}

void LookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s)
{
    const auto accent = s.findColour (Slider::trackColourId);
    auto track = Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 4.0f, (float) w, 8.0f);
    g.setColour (Colour (0xff0d0f12));
    g.fillRoundedRectangle (track, 4.0f);
    g.setColour (Colour (0xff3a3f48));
    g.drawRoundedRectangle (track, 4.0f, 1.0f);
    g.setColour (accent);
    g.fillRoundedRectangle (track.withRight (pos).reduced (1.5f), 3.0f);
    auto thumb = Rectangle<float> (pos - 5.0f, (float) y + (float) h * 0.5f - 10.0f, 10.0f, 20.0f);
    ColourGradient tg (Colour (0xfff4f5f7), thumb.getX(), thumb.getY(), Colour (0xffa9aeb6), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 2.5f);
    g.setColour (Colour (0xff555a63));
    g.drawLine (pos, thumb.getY() + 5.0f, pos, thumb.getBottom() - 5.0f, 1.0f);
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.findColour (ComboBox::backgroundColourId));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (box.findColour (ComboBox::outlineColourId));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4.5f, ay - 2.0f); arrow.lineTo (ax, ay + 2.5f); arrow.lineTo (ax + 4.5f, ay - 2.0f);
    g.setColour (box.findColour (ComboBox::arrowColourId));
    g.strokePath (arrow, PathStrokeType (1.5f));
}

void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (6, 1, box.getWidth() - 26, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour& bg, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto c = b.getToggleState() ? b.findColour (TextButton::buttonOnColourId) : bg;
    if (! b.isEnabled()) c = c.withMultipliedAlpha (0.5f);
    if (over) c = c.brighter (0.08f);
    if (down) c = c.darker (0.15f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colour (0xff474c56));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& cap, const String& subCap, Colour colour, Style st, bool darkBg)
    : caption (cap), sub (subCap), style (st), onDark (darkBg)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setColour (Slider::rotarySliderFillColourId, colour);
    slider.getProperties().set ("style", (int) style);
    slider.getProperties().set ("onDark", onDark);
    slider.getProperties().set ("seed", (int) (paramId.hashCode() & 0x7fffffff));
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setMouseDragSensitivity (style == Mini ? 160 : 220);
    addAndMakeVisible (slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    if (auto* prm = state.getParameter (paramId))
    {
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
        slider.setTooltip (prm->getName (64));
    }
}

int Knob::captionHeight() const
{
    if (caption.isEmpty()) return 0;
    return style == Mini ? 13 : (sub.isNotEmpty() ? 30 : 17);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedBottom (captionHeight()));
}

void Knob::paint (Graphics& g)
{
    if (caption.isEmpty()) return;
    auto r = getLocalBounds().removeFromBottom (captionHeight());
    const auto main = onDark ? lightText : ink;
    if (style == Mini)
    {
        g.setColour (onDark ? lightText.withAlpha (0.7f) : inkDim);
        g.setFont (FontOptions (9.5f, Font::bold));
        g.drawFittedText (caption.toUpperCase(), r, Justification::centredTop, 1, 0.7f);
        return;
    }
    g.setColour (main);
    g.setFont (FontOptions (style == Cap ? 15.0f : 12.5f, Font::bold));
    g.drawFittedText (caption.toUpperCase(), r.removeFromTop (17), Justification::centred, 1, 0.8f);
    if (sub.isNotEmpty())
    {
        g.setColour (onDark ? lightText.withAlpha (0.6f) : inkDim);
        g.setFont (FontOptions (10.5f));
        g.drawFittedText (sub.toUpperCase(), r, Justification::centredTop, 1, 0.8f);
    }
}

//==============================================================================
void Led::paintButton (Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    const bool on = getToggleState();
    if (on)
    {
        ColourGradient halo (colour.withAlpha (0.45f), r.getCentreX(), r.getCentreY(), colour.withAlpha (0.0f), r.getCentreX() + r.getWidth(), r.getCentreY(), true);
        g.setGradientFill (halo);
        g.fillEllipse (r.expanded (4.0f));
    }
    g.setColour (Colour (0xff9aa0a8));
    g.fillEllipse (r);
    ColourGradient grad (on ? colour.brighter (0.8f) : colour.withMultipliedBrightness (0.35f).withMultipliedSaturation (0.5f),
                         r.getCentreX() - 2.0f, r.getCentreY() - 3.0f,
                         on ? colour : colour.withMultipliedBrightness (0.25f).withMultipliedSaturation (0.5f), r.getRight(), r.getBottom(), true);
    g.setGradientFill (grad);
    g.fillEllipse (r.reduced (2.0f));
    if (over) { g.setColour (Colours::white.withAlpha (0.25f)); g.drawEllipse (r, 1.0f); }
}

void Footswitch::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat();
    const float d = jmin (r.getWidth(), r.getHeight()) - 6.0f;
    auto sw = r.withSizeKeepingCentre (d, d);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.fillEllipse (sw.translated (0.0f, 4.0f));
    // hex nut
    Path nut;
    for (int i = 0; i < 6; ++i)
    {
        const auto pt = sw.getCentre().getPointOnCircumference (d * 0.5f, MathConstants<float>::twoPi * (float) i / 6.0f);
        if (i == 0) nut.startNewSubPath (pt); else nut.lineTo (pt);
    }
    nut.closeSubPath();
    ColourGradient ng (Colour (0xffe3e5e8), sw.getX(), sw.getY(), Colour (0xff6d727b), sw.getRight(), sw.getBottom(), false);
    g.setGradientFill (ng);
    g.fillPath (nut);
    auto dome = sw.reduced (d * (down ? 0.2f : 0.17f));
    ColourGradient dg (Colour (0xfff6f7f8), dome.getX() + dome.getWidth() * 0.3f, dome.getY() + dome.getHeight() * 0.25f,
                       Colour (0xff5f646d), dome.getRight(), dome.getBottom(), true);
    g.setGradientFill (dg);
    g.fillEllipse (dome);
    g.setColour (Colour (0xff4a4f57));
    g.drawEllipse (dome, 1.0f);
    if (over) { g.setColour (Colours::white.withAlpha (0.12f)); g.fillEllipse (dome); }
}

//==============================================================================
EffectList::EffectList (RangedAudioParameter& p, const StringArray& n, Colour c)
    : param (p), names (n), colour (c),
      attachment (p, [this] (float v) { selected = jlimit (0, names.size() - 1, roundToInt (v)); repaint(); })
{
    attachment.sendInitialUpdate();
    setMouseCursor (MouseCursor::PointingHandCursor);
}

void EffectList::paint (Graphics& g)
{
    // each effect gets its own swatch, shaded from the module colour
    const float rowH = (float) getHeight() / (float) names.size();
    for (int i = 0; i < names.size(); ++i)
    {
        auto row = Rectangle<float> (0.0f, rowH * (float) i, (float) getWidth(), rowH);
        const bool sel = i == selected;
        if (sel)
        {
            g.setColour (colour.withAlpha (0.16f));
            g.fillRoundedRectangle (row.reduced (0.0f, 0.5f), 3.0f);
        }
        const auto sw = colour.withRotatedHue (-0.06f + 0.03f * (float) i).withMultipliedBrightness (0.85f + 0.05f * (float) i);
        auto chip = Rectangle<float> (8.0f, row.getCentreY() - 5.0f, 14.0f, 10.0f);
        g.setColour (sel ? sw : sw.withAlpha (0.45f));
        g.fillRoundedRectangle (chip, 2.0f);
        g.setColour (sel ? ink : ink.withAlpha (0.7f));
        g.setFont (FontOptions (13.0f, sel ? Font::bold : Font::plain));
        g.drawText (names[i].toUpperCase(), row.withTrimmedLeft (30.0f), Justification::centredLeft);
    }
}

void EffectList::mouseDown (const MouseEvent& e)
{
    const int idx = jlimit (0, names.size() - 1, (int) ((float) e.y / ((float) getHeight() / (float) names.size())));
    attachment.setValueAsCompleteGesture ((float) idx);
}

//==============================================================================
Visualiser::Visualiser (PrismRackProcessor& p, int m) : proc (p), module (m) {}

void Visualiser::tick()
{
    proc.moduleScope[module].copyTo (scope.data());
    const float rate = proc.lfoRateHz.load();
    phase += rate / 30.0f;
    phase -= std::floor (phase);
    reel += 0.12f + proc.moduleLevel[module].load() * 0.3f;
    repaint();
}

void Visualiser::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto colour = moduleColours[module];
    drawScreen (g, r, colour);
    const auto id = PrismRackProcessor::moduleIds()[module];
    const bool on = proc.apvts.getRawParameterValue (id + "_on")->load() > 0.5f;
    const float amt = proc.apvts.getRawParameterValue (id + "_amt")->load();
    auto inner = r.reduced (8.0f, 7.0f);
    g.setColour (on ? colour : colour.withAlpha (0.3f));

    if (module == 0)            // waveform of the module output
    {
        Path p;
        float peak = 0.02f;
        for (auto v : scope) peak = jmax (peak, std::abs (v));
        const float scale = 0.48f * inner.getHeight() / jmax (0.15f, peak);
        const int n = (int) scope.size();
        for (int i = 0; i < n; i += 2)
        {
            const float x = inner.getX() + inner.getWidth() * (float) i / (float) (n - 1);
            const float y = inner.getCentreY() - jlimit (-0.5f * inner.getHeight(), 0.5f * inner.getHeight(), scope[(size_t) i] * scale);
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.strokePath (p, PathStrokeType (1.4f));
    }
    else if (module == 1)       // the LFO
    {
        const float rate = proc.lfoRateHz.load();
        const float cycles = jlimit (0.75f, 6.0f, 0.6f + rate * 0.5f);
        const float depth = 0.15f + 0.85f * amt;
        const int type = (int) proc.apvts.getRawParameterValue ("mov_type")->load();
        Path p;
        for (int i = 0; i <= 120; ++i)
        {
            const float t = (float) i / 120.0f;
            float v = std::sin (MathConstants<float>::twoPi * (t * cycles + phase));
            if (type == 3 && amt > 0.5f) v = std::tanh (v * (1.0f + (amt - 0.5f) * 20.0f));
            const float x = inner.getX() + inner.getWidth() * t;
            const float y = inner.getCentreY() - v * depth * inner.getHeight() * 0.45f;
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    else if (module == 2)       // echo / decay bars
    {
        const float time = proc.delayTimeSec.load();
        const float fb = amt < 0.5f ? 0.15f + amt * 0.8f : 0.55f + (amt - 0.5f) * 1.0f;
        const float spacing = jlimit (2.0f, 30.0f, time * 40.0f);
        const float level = jlimit (0.25f, 1.0f, proc.moduleLevel[module].load() * 3.0f + 0.25f);
        float h = 1.0f;
        for (float x = inner.getX(); x < inner.getRight(); x += spacing)
        {
            const float bh = inner.getHeight() * h * level;
            g.fillRect (x, inner.getBottom() - bh, jmax (1.5f, spacing * 0.35f), bh);
            h *= jmin (0.97f, fb);
            if (h < 0.02f) break;
        }
        g.drawHorizontalLine ((int) inner.getBottom(), inner.getX(), inner.getRight());
    }
    else                        // tape reels + activity
    {
        const float rr = inner.getHeight() * 0.34f;
        for (int k = 0; k < 2; ++k)
        {
            const Point<float> c (inner.getCentreX() + (k == 0 ? -1.0f : 1.0f) * inner.getWidth() * 0.2f, inner.getY() + rr + 2.0f);
            g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 2.0f);
            g.drawEllipse (c.x - rr * 0.35f, c.y - rr * 0.35f, rr * 0.7f, rr * 0.7f, 1.5f);
            for (int s = 0; s < 3; ++s)
            {
                const float a = reel * (on ? 1.0f : 0.0f) + MathConstants<float>::twoPi * (float) s / 3.0f;
                g.drawLine ({ c.getPointOnCircumference (rr * 0.4f, a), c.getPointOnCircumference (rr * 0.85f, a) }, 1.5f);
            }
        }
        const int bars = 40;
        for (int b = 0; b < bars; ++b)
        {
            float pk = 0.0f;
            for (int i = 0; i < (int) scope.size() / bars; ++i) pk = jmax (pk, std::abs (scope[(size_t) (b * ((int) scope.size() / bars) + i)]));
            const float bh = jlimit (1.0f, inner.getHeight() * 0.28f, pk * inner.getHeight() * 0.8f);
            g.fillRect (inner.getX() + inner.getWidth() * (float) b / (float) bars, inner.getBottom() - bh, 1.6f, bh);
        }
    }
}

//==============================================================================
ModuleColumn::ModuleColumn (PrismRackProcessor& proc, int i)
    : index (i), colour (moduleColours[i]),
      led (moduleColours[i]),
      list (*proc.apvts.getParameter (PrismRackProcessor::moduleIds()[i] + "_type"), PrismRackProcessor::effectNames (i), moduleColours[i]),
      vis (proc, i)
{
    auto& st = proc.apvts;
    const auto id = PrismRackProcessor::moduleIds()[i];
    const char* pri[] = { "Tilt", "Rate", "Time", "Mix" };
    const char* sec[] = { "Sensitivity", "Drift", "Drift", "Variation" };

    if (i < 3) topBig = std::make_unique<Knob> (st, id + "_pri", pri[i], sec[i], colour, Knob::Cap);
    else       topBig = std::make_unique<Knob> (st, "mix", "Mix", "Variation", neutralCap, Knob::Cap);
    topSmall = std::make_unique<Knob> (st, id + "_sec", String(), String(), colour, Knob::Mini);
    amount = std::make_unique<Knob> (st, id + "_amt", "Amount", "Effect Vol", colour, Knob::Cap);
    vol = std::make_unique<Knob> (st, id + "_vol", String(), String(), colour, Knob::Mini);

    for (auto* k : { topBig.get(), topSmall.get(), amount.get(), vol.get() }) addAndMakeVisible (*k);
    addAndMakeVisible (led);
    addAndMakeVisible (list);
    addAndMakeVisible (vis);
    addAndMakeVisible (footswitch);
    led.setTooltip ("Module on / off");
    footswitch.setTooltip ("Module on / off");
    ledAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, id + "_on", led);
    footAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, id + "_on", footswitch);

    if (i == 0) { addAndMakeVisible (prevArrow); prevArrow.setTooltip ("Previous preset"); prevArrow.onClick = [this] { if (onArrow) onArrow (-1); }; }
    if (i == 3) { addAndMakeVisible (nextArrow); nextArrow.setTooltip ("Next preset"); nextArrow.onClick = [this] { if (onArrow) onArrow (1); }; }
}

void ModuleColumn::resized()
{
    const int w = getWidth();
    topBig->setBounds (w / 2 - 50, 10, 100, 128);
    topSmall->setBounds (w - 48, 86, 44, 44);
    amount->setBounds (w / 2 - 50, 146, 100, 128);
    vol->setBounds (w - 48, 222, 44, 44);
    led.setBounds (w / 2 - 15, 282, 30, 30);
    list.setBounds (12, 342, w - 20, 100);
    vis.setBounds (10, 450, w - 20, 58);
    footswitch.setBounds (w / 2 - 30, 512, 60, 56);
    prevArrow.setBounds (12, 531, 18, 18);
    nextArrow.setBounds (w - 30, 531, 18, 18);
}

void ModuleColumn::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    // upper card (controls)
    auto upper = r.withHeight (296.0f);
    g.setColour (card);
    g.fillRoundedRectangle (upper, 9.0f);
    g.setColour (cardEdge);
    g.drawRoundedRectangle (upper, 9.0f, 1.0f);
    // lower card (selection, screen, switch)
    auto lower = r.withTrimmedTop (300.0f);
    g.setColour (card);
    g.fillRoundedRectangle (lower, 9.0f);
    g.setColour (cardEdge);
    g.drawRoundedRectangle (lower, 9.0f, 1.0f);

    g.setColour (ink);
    g.setFont (FontOptions (17.0f, Font::bold));
    g.drawText (PrismRackProcessor::moduleNames()[index], Rectangle<float> (0.0f, 312.0f, r.getWidth(), 22.0f), Justification::centred);
    g.setColour (cardEdge);
    g.drawHorizontalLine (337, 14.0f, r.getWidth() - 14.0f);
}

//==============================================================================
void SegmentMeter::setLevels (float l, float r)
{
    level[0] = l; level[1] = r;
    repaint();
}

void SegmentMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    for (int ch = 0; ch < 2; ++ch)
    {
        auto lane = vertical ? r.withWidth (r.getWidth() * 0.5f).translated (r.getWidth() * 0.5f * (float) ch, 0.0f).reduced (2.0f, 0.0f)
                             : r.withHeight (r.getHeight() * 0.5f).translated (0.0f, r.getHeight() * 0.5f * (float) ch).reduced (0.0f, 2.0f);
        const float db = Decibels::gainToDecibels (level[ch], -60.0f);
        const float norm = jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f);
        for (int s = 0; s < segments; ++s)
        {
            const float t = (float) s / (float) (segments - 1);
            Colour c = t < 0.65f ? Colour (0xff35c46a) : (t < 0.86f ? Colour (0xffe8b83a) : Colour (0xffe5484d));
            const bool lit = (float) s / (float) segments < norm;
            Rectangle<float> seg;
            if (vertical)
            {
                const float h = lane.getHeight() / (float) segments;
                seg = { lane.getX(), lane.getBottom() - h * (float) (s + 1), lane.getWidth(), h };
                seg = seg.reduced (0.0f, 1.0f);
            }
            else
            {
                const float w = lane.getWidth() / (float) segments;
                seg = { lane.getX() + w * (float) s, lane.getY(), w, lane.getHeight() };
                seg = seg.reduced (1.0f, 0.0f);
            }
            g.setColour (lit ? c : c.withAlpha (0.22f));
            g.fillRoundedRectangle (seg, 1.5f);
        }
    }
}

//==============================================================================
ModulesPanel::ModulesPanel (PrismRackProcessor& p) : proc (p)
{
    for (int m = 0; m < 4; ++m)
    {
        wet[m].setSliderStyle (Slider::LinearHorizontal);
        wet[m].setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        wet[m].setColour (Slider::trackColourId, moduleColours[m]);
        wet[m].setPopupDisplayEnabled (true, true, nullptr);
        addAndMakeVisible (wet[m]);
        wetAtt[m] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, PrismRackProcessor::moduleIds()[m] + "_mix", wet[m]);
        wet[m].setDoubleClickReturnValue (true, 1.0);
    }
    reorderBtn.setTooltip ("Pick a module order, or drag the blocks");
    reorderBtn.onClick = [this]
    {
        PopupMenu menu;
        const int current = (int) proc.apvts.getRawParameterValue ("order")->load();
        for (int i = 0; i < PrismRackProcessor::orderNames().size(); ++i)
            menu.addItem (i + 1, PrismRackProcessor::orderNames()[i], true, i == current);
        menu.showMenuAsync (PopupMenu::Options().withTargetComponent (reorderBtn), [this] (int r)
        {
            if (r > 0)
                if (auto* prm = proc.apvts.getParameter ("order"))
                {
                    proc.undoManager.beginNewTransaction();
                    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (r - 1)));
                }
        });
    };
    addAndMakeVisible (reorderBtn);
    setMouseCursor (MouseCursor::DraggingHandCursor);
}

Rectangle<int> ModulesPanel::slotBounds (int slot) const
{
    return { 16, 56 + slot * 86, 124, 46 };
}

void ModulesPanel::resized()
{
    reorderBtn.setBounds (getWidth() - 96, 12, 82, 24);
    refresh();
}

void ModulesPanel::refresh()
{
    perm = PrismRackProcessor::orderPermutation ((int) proc.apvts.getRawParameterValue ("order")->load());
    for (int slot = 0; slot < 4; ++slot)
    {
        const int m = perm[(size_t) slot];
        auto b = slotBounds (slot);
        wet[m].setBounds (b.getRight() + 14, b.getY() + 2, getWidth() - b.getRight() - 30, 26);
    }
    repaint();
}

void ModulesPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (darkPanel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (darkEdge);
    g.drawRoundedRectangle (r, 10.0f, 1.5f);
    g.setColour (lightText);
    g.setFont (FontOptions (15.0f, Font::bold));
    g.drawText ("MODULES", 16, 12, 120, 24, Justification::centredLeft);
    g.setColour (darkEdge);
    g.drawHorizontalLine (44, 14.0f, r.getRight() - 14.0f);

    for (int slot = 0; slot < 4; ++slot)
    {
        const int m = perm[(size_t) slot];
        auto b = slotBounds (slot).toFloat();
        if (slot == dragSlot) b = b.withCentre (b.getCentre().withY ((float) dragPos.y));
        const auto c = moduleColours[m];
        const bool on = proc.apvts.getRawParameterValue (PrismRackProcessor::moduleIds()[m] + "_on")->load() > 0.5f;
        g.setColour (c.withAlpha (on ? 0.16f : 0.06f));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (slot == hoverSlot && dragSlot >= 0 && hoverSlot != dragSlot ? Colours::white : c.withAlpha (on ? 1.0f : 0.4f));
        g.drawRoundedRectangle (b, 5.0f, 2.0f);
        g.setColour (c.withAlpha (on ? 1.0f : 0.45f));
        g.setFont (FontOptions (15.0f, Font::bold));
        g.drawText (PrismRackProcessor::moduleNames()[m], b, Justification::centred);

        // wet / dry labels
        auto sl = slotBounds (slot);
        g.setColour (lightText.withAlpha (0.65f));
        g.setFont (FontOptions (10.5f, Font::bold));
        g.drawText ("DRY", sl.getRight() + 14, sl.getY() + 30, 40, 14, Justification::centredLeft);
        g.drawText ("WET", getWidth() - 56, sl.getY() + 30, 40, 14, Justification::centredRight);

        if (slot < 3)
        {
            const float x = (float) sl.getCentreX(), y0 = (float) sl.getBottom() + 4.0f, y1 = (float) slotBounds (slot + 1).getY() - 4.0f;
            g.setColour (c);
            g.drawArrow ({ x, y0, x, y1 }, 2.0f, 9.0f, 8.0f);
        }
    }
}

void ModulesPanel::mouseDown (const MouseEvent& e)
{
    dragSlot = -1;
    for (int s = 0; s < 4; ++s)
        if (slotBounds (s).contains (e.getPosition())) dragSlot = s;
    dragPos = e.getPosition();
}

void ModulesPanel::mouseDrag (const MouseEvent& e)
{
    if (dragSlot < 0) return;
    dragPos = e.getPosition();
    hoverSlot = -1;
    for (int s = 0; s < 4; ++s)
        if (slotBounds (s).withX (0).withWidth (getWidth()).expanded (0, 20).contains (dragPos)) hoverSlot = s;
    repaint();
}

void ModulesPanel::mouseUp (const MouseEvent&)
{
    if (dragSlot >= 0 && hoverSlot >= 0 && hoverSlot != dragSlot)
    {
        auto newPerm = perm;
        std::swap (newPerm[(size_t) dragSlot], newPerm[(size_t) hoverSlot]);
        if (auto* prm = proc.apvts.getParameter ("order"))
        {
            proc.undoManager.beginNewTransaction();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) PrismRackProcessor::orderIndexFor (newPerm)));
        }
    }
    dragSlot = hoverSlot = -1;
    refresh();
}

//==============================================================================
GesturePanel::GesturePanel (PrismRackProcessor& p) : proc (p)
{
    target.addItemList (PrismRackProcessor::gestureTargetNames(), 1);
    targetAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "gest_target", target);
    target.setTooltip ("Knob the gesture records and plays back");
    rec.setTooltip ("Press: record the target knob's motion. Press again: loop it. Again: stop");
    rec.onClick = [this] { proc.gestureButton(); };
    clear.onClick = [this] { proc.gestureClear(); };
    tap.onClick = [this] { proc.tapTempo(); };
    mode.setTooltip ("Rate/Time: Free (Hz/ms), Tap tempo, or Host sync");
    mode.onClick = [this]
    {
        if (auto* prm = proc.apvts.getParameter ("sync"))
        {
            const int cur = roundToInt (prm->convertFrom0to1 (prm->getValue()));
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) ((cur + 1) % 3)));
        }
    };
    for (auto* c : std::initializer_list<Component*> { &target, &rec, &clear, &tap, &mode }) addAndMakeVisible (c);
}

void GesturePanel::resized()
{
    target.setBounds (14, 38, 126, 24);
    rec.setBounds (146, 38, 62, 24);
    clear.setBounds (212, 38, getWidth() - 226, 24);
    screen = { 14, 68, getWidth() - 28, 84 };
    tap.setBounds (14, getHeight() - 36, 120, 26);
    mode.setBounds (140, getHeight() - 36, getWidth() - 154, 26);
}

void GesturePanel::tick()
{
    proc.outputScope.copyTo (scope.data());
    const int gs = proc.getGestureState();
    rec.setButtonText (gs == 0 ? "REC" : (gs == 1 ? "STOP" : "PLAY"));
    rec.setToggleState (gs != 0, dontSendNotification);
    const int sync = (int) proc.apvts.getRawParameterValue ("sync")->load();
    const String modes[] = { "RATE  (FREE)", "BPM  " + String (proc.getCurrentBpm(), 1), "HOST  " + String (proc.getCurrentBpm(), 1) };
    mode.setButtonText (modes[jlimit (0, 2, sync)]);
    mode.setToggleState (sync != 0, dontSendNotification);
    repaint (screen);
}

void GesturePanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (darkPanel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (darkEdge);
    g.drawRoundedRectangle (r, 10.0f, 1.5f);
    g.setFont (FontOptions (14.0f, Font::bold));
    g.setColour (lightText);
    g.drawText ("GESTURE", 14, 10, 80, 20, Justification::centredLeft);
    g.setColour (lightText.withAlpha (0.55f));
    g.drawText ("/ MOTION CAPTURE", 88, 10, 160, 20, Justification::centredLeft);

    auto sc = screen.toFloat();
    drawScreen (g, sc, screenCyan);
    auto inner = sc.reduced (6.0f, 6.0f);

    // output envelope, mirrored
    const int n = (int) scope.size();
    float peak = 0.05f;
    for (auto v : scope) peak = jmax (peak, v);
    g.setColour (screenCyan.withAlpha (0.85f));
    const int step = 2;
    for (int i = 0; i < n; i += step)
    {
        const float x = inner.getX() + inner.getWidth() * (float) i / (float) n;
        const float h = jmin (1.0f, scope[(size_t) i] / peak) * inner.getHeight() * 0.48f;
        g.drawVerticalLine ((int) x, inner.getCentreY() - h, inner.getCentreY() + h + 1.0f);
    }

    // recorded gesture curve + playhead
    const int len = proc.getGestureLength();
    const int gs = proc.getGestureState();
    if (len > 2 && gs != 0)
    {
        Path p;
        const int pts = jmin (len, 300);
        for (int k = 0; k < pts; ++k)
        {
            const int idx = (int) ((float) k / (float) (pts - 1) * (float) (len - 1));
            const float x = inner.getX() + inner.getWidth() * (float) k / (float) (pts - 1);
            const float y = inner.getBottom() - proc.getGesturePoint (idx) * inner.getHeight();
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        g.setColour (Colours::white.withAlpha (0.9f));
        g.strokePath (p, PathStrokeType (1.6f));
        if (gs == 2)
        {
            const float x = inner.getX() + inner.getWidth() * (float) proc.getGesturePlayhead() / (float) jmax (1, len - 1);
            g.setColour (Colours::white);
            g.drawLine (x, inner.getY(), x, inner.getBottom(), 1.5f);
        }
    }
    if (gs == 1)
    {
        g.setColour (Colour (0xffff5a5f));
        g.fillEllipse (inner.getRight() - 10.0f, inner.getY() + 2.0f, 8.0f, 8.0f);
    }
}

//==============================================================================
void PanelButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 9.0f);
    ColourGradient bg (Colour (0xfff4f5f7), r.getX(), r.getY(), Colour (0xffd2d6db), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (down ? r.reduced (1.0f) : r, 9.0f);
    g.setColour (over ? Colour (0xff8c939d) : cardEdge.darker (0.1f));
    g.drawRoundedRectangle (r, 9.0f, 1.5f);

    auto ledR = Rectangle<float> (r.getRight() - 24.0f, r.getCentreY() - 6.0f, 12.0f, 12.0f);
    g.setColour (Colour (0xff9aa0a8));
    g.fillEllipse (ledR);
    if (! led.isTransparent())
    {
        g.setColour (led.withAlpha (0.35f)); g.fillEllipse (ledR.expanded (4.0f));
        g.setColour (led); g.fillEllipse (ledR.reduced (1.5f));
    }
    g.setColour (ink);
    g.setFont (FontOptions (15.0f, Font::bold));
    g.drawText (l1, r.withTrimmedLeft (16.0f).withHeight (r.getHeight() * 0.55f).withTrimmedTop (6.0f), Justification::bottomLeft);
    g.setColour (inkDim);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText (l2, r.withTrimmedLeft (16.0f).withTrimmedTop (r.getHeight() * 0.55f).withTrimmedBottom (4.0f), Justification::topLeft);
}

//==============================================================================
void LogoPanel::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (darkPanel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (darkEdge);
    g.drawRoundedRectangle (r, 10.0f, 1.5f);

    // prism glyph: white ray in, triangle, four coloured rays out
    const float cx = r.getX() + 56.0f, cy = r.getCentreY();
    g.setColour (Colours::white.withAlpha (0.85f));
    g.drawLine (r.getX() + 12.0f, cy + 8.0f, cx - 8.0f, cy, 2.0f);
    for (int i = 0; i < 4; ++i)
    {
        g.setColour (moduleColours[i]);
        g.drawLine (cx + 6.0f, cy, cx + 40.0f, cy - 15.0f + 10.0f * (float) i, 2.5f);
    }
    Path tri;
    tri.addTriangle (cx, cy - 22.0f, cx - 18.0f, cy + 14.0f, cx + 18.0f, cy + 14.0f);
    g.setColour (Colour (0xff2a2e35));
    g.fillPath (tri);
    g.setColour (Colours::white);
    g.strokePath (tri, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (lightText);
    g.setFont (FontOptions (22.0f, Font::bold));
    g.drawText ("PRISM RACK", Rectangle<float> (r.getX() + 104.0f, r.getY() + 14.0f, 170.0f, 26.0f), Justification::centredLeft);

    // module activity strip
    const char* tags[] = { "C", "M", "D", "T" };
    for (int i = 0; i < 4; ++i)
    {
        auto bar = Rectangle<float> (r.getX() + 104.0f + 42.0f * (float) i, r.getY() + 52.0f, 36.0f, 10.0f);
        const float lvl = jlimit (0.0f, 1.0f, proc.moduleLevel[i].load() * 2.5f);
        const bool on = proc.apvts.getRawParameterValue (PrismRackProcessor::moduleIds()[i] + "_on")->load() > 0.5f;
        g.setColour (moduleColours[i].withAlpha (0.18f));
        g.fillRoundedRectangle (bar, 3.0f);
        if (on)
        {
            g.setColour (moduleColours[i].withAlpha (0.4f + 0.6f * lvl));
            g.fillRoundedRectangle (bar.withWidth (jmax (6.0f, bar.getWidth() * (0.25f + 0.75f * lvl))), 3.0f);
        }
        g.setColour (lightText.withAlpha (0.5f));
        g.setFont (FontOptions (9.0f, Font::bold));
        g.drawText (tags[i], bar.translated (0.0f, 11.0f), Justification::centred);
    }
}
} // namespace ui

//==============================================================================
void PrismRackEditor::Content::paint (Graphics& g)
{
    const float W = (float) PrismRackEditor::baseW, H = (float) PrismRackEditor::baseH;
    // top bar
    g.setColour (ui::topBar);
    g.fillRect (0.0f, 0.0f, W, 46.0f);
    g.setColour (Colour (0xff111316));
    g.drawHorizontalLine (46, 0.0f, W);
    g.setColour (ui::lightText.withAlpha (0.6f));
    g.setFont (FontOptions (13.0f));
    g.drawText ("Preset:", 10, 12, 52, 22, Justification::centredRight);
    g.drawText ("Category:", 352, 12, 70, 22, Justification::centredRight);
    g.drawText ("Oversampling", 912, 12, 92, 22, Justification::centredRight);

    // body with walnut cheeks
    auto body = Rectangle<float> (0.0f, 47.0f, W, H - 47.0f);
    ColourGradient wood (Colour (0xff6e4024), 0.0f, body.getY(), Colour (0xff3f2413), 0.0f, body.getBottom(), false);
    g.setGradientFill (wood);
    g.fillRect (body);
    {
        // vertical wood grain on the side cheeks
        Random rng (99);
        for (int side = 0; side < 2; ++side)
        {
            const float x0 = side == 0 ? 0.0f : W - 12.0f;
            for (int i = 0; i < 26; ++i)
            {
                const float x = x0 + rng.nextFloat() * 12.0f;
                Path grain;
                grain.startNewSubPath (x, body.getY());
                for (float y = body.getY(); y < body.getBottom(); y += 20.0f)
                    grain.lineTo (x + std::sin (y * 0.013f + (float) i) * 1.4f, y);
                g.setColour ((rng.nextBool() ? Colours::black : Colour (0xffc89a6a)).withAlpha (0.08f + rng.nextFloat() * 0.12f));
                g.strokePath (grain, PathStrokeType (0.6f + rng.nextFloat()));
            }
            // worn, lighter outer edge
            g.setColour (Colour (0xffb98a5c).withAlpha (0.35f));
            g.fillRect (side == 0 ? 0.0f : W - 2.0f, body.getY(), 2.0f, body.getHeight());
        }
    }
    auto plate = body.reduced (12.0f, 0.0f);
    g.setColour (ui::bodyLight);
    g.fillRect (plate);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawVerticalLine (12, plate.getY(), plate.getBottom());
    g.drawVerticalLine ((int) W - 13, plate.getY(), plate.getBottom());
    // section dividers
    g.setColour (ui::cardEdge);
    g.drawVerticalLine (300, 56.0f, H - 10.0f);
    g.drawVerticalLine (978, 56.0f, H - 10.0f);

    // input section labels
    g.setColour (ui::ink);
    g.setFont (FontOptions (12.5f, Font::bold));
    g.drawText ("INPUT METER", 122, 60, 166, 16, Justification::centred);
    g.drawText ("OUTPUT", 1166, 518, 88, 16, Justification::centred);
}

void PrismRackEditor::Content::makeGrime()
{
    const int S = 2; // supersampling so it stays sharp when the window is enlarged
    const int W = PrismRackEditor::baseW, H = PrismRackEditor::baseH;
    grime = Image (Image::ARGB, W * S, H * S, true);
    Graphics g (grime);
    g.addTransform (AffineTransform::scale ((float) S));
    Random rng (20261214);

    // 0) overall age: a faint warm yellowing of the light faceplate
    g.setColour (Colour (0xffc7a055).withAlpha (0.10f));
    g.fillRect (12.0f, 47.0f, (float) W - 24.0f, (float) H - 47.0f);

    // 1) soft stains: low-res value noise, upscaled smoothly
    {
        const int lw = 256, lh = 128;
        auto hash = [] (int x, int y, int o) { uint32_t h = (uint32_t) (x * 374761393 + y * 668265263 + o * 2147483647); h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffff) / 65535.0f; };
        auto noise = [&] (float x, float y, int o)
        {
            const int xi = (int) std::floor (x), yi = (int) std::floor (y);
            float fx = x - (float) xi, fy = y - (float) yi;
            fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
            const float a = hash (xi, yi, o), b = hash (xi + 1, yi, o), c = hash (xi, yi + 1, o), d = hash (xi + 1, yi + 1, o);
            return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
        };
        Image low (Image::ARGB, lw, lh, true);
        for (int y = 0; y < lh; ++y)
            for (int x = 0; x < lw; ++x)
            {
                float n = 0.0f, amp = 0.5f, f = 0.025f;
                for (int o = 0; o < 5; ++o) { n += amp * noise ((float) x * f * 4.0f, (float) y * f * 4.0f, o); amp *= 0.5f; f *= 2.0f; }
                const float stain = jlimit (0.0f, 1.0f, (n - 0.52f) * 3.5f);
                const float base = 0.05f + 0.05f * n;
                low.setPixelAt (x, y, Colour (0xff6b4f26).withAlpha (jlimit (0.0f, 0.32f, base * 0.8f + stain * 0.18f)));
            }
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (low, Rectangle<float> (0.0f, 0.0f, (float) W, (float) H));
    }

    // 2) a few darker drip / ring marks
    for (int i = 0; i < 7; ++i)
    {
        const float cx = rng.nextFloat() * (float) W, cy = 60.0f + rng.nextFloat() * (float) (H - 70);
        const float r = 10.0f + rng.nextFloat() * 26.0f;
        g.setColour (Colour (0xff4a3418).withAlpha (0.10f + rng.nextFloat() * 0.08f));
        g.drawEllipse (cx - r, cy - r * 0.9f, r * 2.0f, r * 1.8f, 1.0f + rng.nextFloat() * 1.5f);
    }

    // 3) fine speckle
    for (int i = 0; i < 9000; ++i)
    {
        const float x = rng.nextFloat() * (float) W, y = 47.0f + rng.nextFloat() * (float) (H - 47);
        const bool dark = rng.nextFloat() < 0.7f;
        g.setColour ((dark ? Colour (0xff2e2418) : Colours::white).withAlpha (0.06f + rng.nextFloat() * 0.14f));
        const float sz = 0.4f + rng.nextFloat() * 1.1f;
        g.fillEllipse (x, y, sz, sz);
    }

    // 4) scratches
    for (int i = 0; i < 260; ++i)
    {
        const float x = rng.nextFloat() * (float) W, y = 47.0f + rng.nextFloat() * (float) (H - 47);
        const float a = rng.nextFloat() * MathConstants<float>::twoPi, len = 4.0f + rng.nextFloat() * rng.nextFloat() * 70.0f;
        const bool light = rng.nextFloat() < 0.55f;
        g.setColour ((light ? Colours::white : Colour (0xff2a2116)).withAlpha (0.05f + rng.nextFloat() * 0.13f));
        g.drawLine (x, y, x + std::cos (a) * len, y + std::sin (a) * len, 0.4f + rng.nextFloat() * 0.6f);
    }

    // 5) worn panel edges: grime along the border plus chips of bare material
    for (int ri = 0; ri < wearRects.size(); ++ri)
    {
        const auto r = wearRects[ri].toFloat();
        for (int k = 0; k < 3; ++k)
        {
            g.setColour (Colour (0xff3a2c1a).withAlpha (0.045f));
            g.drawRoundedRectangle (r.reduced ((float) k * 2.0f + 1.0f), 9.0f, 3.0f);
        }
        const bool dark = wearIsDark[ri];
        const int chips = dark ? 3 + rng.nextInt (4) : 5 + rng.nextInt (6);
        for (int k = 0; k < chips; ++k)
        {
            const float t = rng.nextFloat();
            Point<float> pt;
            switch (rng.nextInt (4))
            {
                case 0:  pt = { r.getX() + t * r.getWidth(), r.getY() + 1.0f }; break;
                case 1:  pt = { r.getX() + t * r.getWidth(), r.getBottom() - 1.0f }; break;
                case 2:  pt = { r.getX() + 1.0f, r.getY() + t * r.getHeight() }; break;
                default: pt = { r.getRight() - 1.0f, r.getY() + t * r.getHeight() }; break;
            }
            Path chip;
            const float cr = 1.0f + rng.nextFloat() * (dark ? 1.8f : 2.8f);
            for (int v = 0; v < 6; ++v)
            {
                const auto pv = pt.getPointOnCircumference (cr * (0.5f + rng.nextFloat() * 0.7f), MathConstants<float>::twoPi * (float) v / 6.0f);
                if (v == 0) chip.startNewSubPath (pv); else chip.lineTo (pv);
            }
            chip.closeSubPath();
            g.setColour (dark ? Colour (0xff8d9098).withAlpha (0.35f) : Colour (0xfff3efe6).withAlpha (0.45f));
            g.fillPath (chip);
            g.setColour (Colour (0xff3a2c1a).withAlpha (0.25f));
            g.strokePath (chip, PathStrokeType (0.5f));
        }
    }

    // 6) darker vignette towards the outer edges of the faceplate
    ColourGradient vig (Colours::transparentBlack, (float) W * 0.5f, (float) H * 0.55f, Colour (0x38281a0c), 0.0f, (float) H, true);
    g.setGradientFill (vig);
    g.fillRect (0.0f, 47.0f, (float) W, (float) H - 47.0f);
}

void PrismRackEditor::Content::paintOverChildren (Graphics& g)
{
    if (grime.isNull()) makeGrime();
    Graphics::ScopedSaveState ss (g);
    g.excludeClipRegion ({ 0, 0, PrismRackEditor::baseW, 47 });
    for (auto& r : screenRects) g.excludeClipRegion (r);
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality);
    g.drawImage (grime, Rectangle<float> (0.0f, 0.0f, (float) PrismRackEditor::baseW, (float) PrismRackEditor::baseH));
}

//==============================================================================
PrismRackEditor::PrismRackEditor (PrismRackProcessor& p)
    : AudioProcessorEditor (p), proc (p), modulesPanel (p), gesturePanel (p), logo (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    auto& st = proc.apvts;

    // ---- top bar
    for (auto* c : std::initializer_list<Component*> { &presetBox, &categoryBox, &prevBtn, &nextBtn, &saveBtn, &loadBtn, &aBtn, &bBtn,
                                                       &undoBtn, &redoBtn, &os2Btn, &os4Btn, &limiterBtn, &bypassTopBtn })
        content.addAndMakeVisible (c);

    categoryBox.addItem ("All Categories", 1);
    for (int i = 0; i < PrismRackProcessor::presetCategories().size(); ++i) categoryBox.addItem (PrismRackProcessor::presetCategories()[i], i + 2);
    categoryBox.addItem ("User", 100);
    categoryBox.setSelectedId (1, dontSendNotification);
    categoryBox.onChange = [this] { rebuildPresetList(); };
    presetBox.onChange = [this] { choosePreset (presetBox.getSelectedId()); };
    presetBox.setTextWhenNothingSelected (proc.currentPresetName);
    rebuildPresetList();

    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };

    saveBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Save preset", PrismRackProcessor::getUserPresetFolder().getChildFile (proc.currentPresetName + ".prsm"), "*.prsm");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
            [this] (const FileChooser& fc)
            {
                auto f = fc.getResult();
                if (f == File()) return;
                if (! f.hasFileExtension ("prsm")) f = f.withFileExtension ("prsm");
                if (proc.saveUserPreset (f)) rebuildPresetList();
            });
    };
    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<FileChooser> ("Load preset", PrismRackProcessor::getUserPresetFolder(), "*.prsm");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
        {
            const auto f = fc.getResult();
            if (f.existsAsFile() && proc.loadUserPreset (f)) rebuildPresetList();
        });
    };

    aBtn.setClickingTogglesState (false);
    bBtn.setClickingTogglesState (false);
    aBtn.setTooltip ("Compare: settings A");
    bBtn.setTooltip ("Compare: settings B");
    aBtn.onClick = [this] { proc.selectAB (0); };
    bBtn.onClick = [this] { proc.selectAB (1); };
    undoBtn.onClick = [this] { proc.undoManager.undo(); };
    redoBtn.onClick = [this] { proc.undoManager.redo(); };

    auto setOs = [this] (int choice)
    {
        if (auto* prm = proc.apvts.getParameter ("os"))
        {
            const int cur = roundToInt (prm->convertFrom0to1 (prm->getValue()));
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) (cur == choice ? 0 : choice)));
        }
    };
    os2Btn.onClick = [setOs] { setOs (1); };
    os4Btn.onClick = [setOs] { setOs (2); };
    os2Btn.setTooltip ("2x oversampling (cleaner drive and fuzz, more CPU)");
    os4Btn.setTooltip ("4x oversampling");

    limiterBtn.setClickingTogglesState (true);
    bypassTopBtn.setClickingTogglesState (true);
    limiterAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "limiter", limiterBtn);
    bypassTopAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "bypass", bypassTopBtn);

    // ---- left
    inputKnob = std::make_unique<ui::Knob> (st, "in_gain", "Input Level", String(), Colour (0xff59606b), ui::Knob::Dark);
    lowCutKnob = std::make_unique<ui::Knob> (st, "lowcut", "Low Cut", String(), Colour (0xff59606b), ui::Knob::Dark);
    highCutKnob = std::make_unique<ui::Knob> (st, "highcut", "High Cut", String(), Colour (0xff59606b), ui::Knob::Dark);
    for (auto* k : { inputKnob.get(), lowCutKnob.get(), highCutKnob.get() }) content.addAndMakeVisible (*k);
    content.addAndMakeVisible (inputMeter);
    content.addAndMakeVisible (modulesPanel);

    // ---- centre
    for (int i = 0; i < 4; ++i)
    {
        columns[i] = std::make_unique<ui::ModuleColumn> (proc, i);
        columns[i]->onArrow = [this] (int d) { stepPreset (d); };
        content.addAndMakeVisible (*columns[i]);
    }

    // ---- right
    content.addAndMakeVisible (gesturePanel);
    content.addAndMakeVisible (tapCapture);
    content.addAndMakeVisible (bypassPresets);
    tapCapture.setTooltip ("Click: tap tempo. Hold: capture (record, then loop; hold again to stop)");
    tapCapture.onStateChange = [this]
    {
        if (tapCapture.getState() == Button::buttonDown && tapDownMs < 0.0)
        {
            tapDownMs = Time::getMillisecondCounterHiRes();
            captureFired = false;
        }
    };
    tapCapture.onClick = [this]
    {
        if (! captureFired) { proc.tapTempo(); tapFlash = 4; }
        tapDownMs = -1.0;
    };
    bypassPresets.setClickingTogglesState (true);
    bypassPresets.setTooltip ("Bypass the modules (each module's 'In Bypass' setting decides which)");
    bypassPanelAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "bypass", bypassPresets);

    capPosBtn.setTooltip ("Capture records before or after the effects");
    capPosBtn.onClick = [this]
    {
        if (auto* prm = proc.apvts.getParameter ("cap_pos"))
            prm->setValueNotifyingHost (prm->getValue() > 0.5f ? 0.0f : 1.0f);
    };
    trailsBtn.setClickingTogglesState (true);
    trailsBtn.setTooltip ("Delay / reverb tails ring out when bypassed");
    trailsAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (st, "trails", trailsBtn);
    content.addAndMakeVisible (capPosBtn);
    content.addAndMakeVisible (trailsBtn);

    masterKnob = std::make_unique<ui::Knob> (st, "out", "Master", String(), Colour (0xff59606b), ui::Knob::Dark);
    loopKnob = std::make_unique<ui::Knob> (st, "cap_lvl", "Loop Level", String(), Colour (0xff59606b), ui::Knob::Dark);
    widthKnob = std::make_unique<ui::Knob> (st, "width", "Stereo Width", String(), Colour (0xff59606b), ui::Knob::Dark);
    tempoKnob = std::make_unique<ui::Knob> (st, "tempo", "Tempo", String(), Colour (0xff59606b), ui::Knob::Dark);
    for (auto* k : { masterKnob.get(), loopKnob.get(), widthKnob.get(), tempoKnob.get() }) content.addAndMakeVisible (*k);
    content.addAndMakeVisible (outputMeter);
    content.addAndMakeVisible (logo);

    setResizable (true, true);
    setResizeLimits (baseW * 3 / 4, baseH * 3 / 4, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}

PrismRackEditor::~PrismRackEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PrismRackEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (AffineTransform::scale (scale));

    // top bar
    presetBox.setBounds (66, 10, 214, 26);
    prevBtn.setBounds (284, 10, 30, 26);
    nextBtn.setBounds (316, 10, 30, 26);
    categoryBox.setBounds (426, 10, 170, 26);
    saveBtn.setBounds (606, 10, 54, 26);
    loadBtn.setBounds (664, 10, 54, 26);
    aBtn.setBounds (730, 10, 30, 26);
    bBtn.setBounds (762, 10, 30, 26);
    undoBtn.setBounds (802, 10, 52, 26);
    redoBtn.setBounds (856, 10, 52, 26);
    os2Btn.setBounds (1008, 10, 34, 26);
    os4Btn.setBounds (1044, 10, 34, 26);
    limiterBtn.setBounds (1088, 10, 110, 26);
    bypassTopBtn.setBounds (1204, 10, 64, 26);

    // left
    inputKnob->setBounds (26, 58, 84, 104);
    inputMeter.setBounds (124, 80, 162, 34);
    lowCutKnob->setBounds (130, 124, 72, 88);
    highCutKnob->setBounds (212, 124, 72, 88);
    modulesPanel.setBounds (22, 224, 268, 404);

    // centre
    const int colW = 162, gap = 7, x0 = 308;
    for (int i = 0; i < 4; ++i) columns[i]->setBounds (x0 + i * (colW + gap), 56, colW, 572);

    // right
    gesturePanel.setBounds (988, 56, 270, 196);
    tapCapture.setBounds (988, 262, 130, 56);
    bypassPresets.setBounds (1128, 262, 130, 56);
    capPosBtn.setBounds (988, 324, 130, 22);
    trailsBtn.setBounds (1128, 324, 130, 22);
    masterKnob->setBounds (990, 354, 78, 88);
    loopKnob->setBounds (1072, 354, 78, 88);
    widthKnob->setBounds (990, 444, 78, 88);
    tempoKnob->setBounds (1072, 444, 78, 88);
    outputMeter.setBounds (1170, 360, 80, 156);
    logo.setBounds (988, 548, 270, 80);

    if (content.wearRects.isEmpty())
    {
        for (int i = 0; i < 4; ++i)
        {
            const auto b = columns[i]->getBounds();
            content.wearRects.add (b.withHeight (297));      content.wearIsDark.add (false);
            content.wearRects.add (b.withTrimmedTop (300)); content.wearIsDark.add (false);
            content.screenRects.add (Rectangle<int> (b.getX() + 10, b.getY() + 450, b.getWidth() - 20, 58));
        }
        for (auto* c : std::initializer_list<Component*> { &modulesPanel, &gesturePanel, &logo })
        {
            content.wearRects.add (c->getBounds()); content.wearIsDark.add (true);
        }
        for (auto* c : std::initializer_list<Component*> { &tapCapture, &bypassPresets })
        {
            content.wearRects.add (c->getBounds()); content.wearIsDark.add (false);
        }
        content.wearRects.add ({ 12, 47, baseW - 24, baseH - 47 }); content.wearIsDark.add (false);
        content.screenRects.add (Rectangle<int> (gesturePanel.getX() + 14, gesturePanel.getY() + 68, gesturePanel.getWidth() - 28, 84));
        content.grime = Image(); // regenerate with the rects
    }
}

void PrismRackEditor::rebuildPresetList()
{
    presetBox.clear (dontSendNotification);
    const int cat = categoryBox.getSelectedId();
    if (cat != 100)
    {
        for (int i = 0; i < proc.getNumPrograms(); ++i)
            if (cat == 1 || proc.getProgramCategory (i) == PrismRackProcessor::presetCategories()[cat - 2])
                presetBox.addItem (String (i + 1).paddedLeft ('0', 2) + " - " + proc.getProgramName (i), i + 1);
    }
    userPresetFiles = PrismRackProcessor::getUserPresetFolder().findChildFiles (File::findFiles, false, "*.prsm");
    userPresetFiles.sort();
    if (cat == 1 || cat == 100)
    {
        if (cat == 1 && ! userPresetFiles.isEmpty()) presetBox.addSectionHeading ("User");
        for (int i = 0; i < userPresetFiles.size(); ++i) presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), 1000 + i);
    }
    presetBox.setText (proc.currentPresetName, dontSendNotification);
}

void PrismRackEditor::choosePreset (int itemId)
{
    if (itemId <= 0) return;
    if (itemId >= 1000)
    {
        const int idx = itemId - 1000;
        if (isPositiveAndBelow (idx, userPresetFiles.size())) proc.loadUserPreset (userPresetFiles[idx]);
    }
    else
        proc.setCurrentProgram (itemId - 1);
    presetBox.setText (proc.currentPresetName, dontSendNotification);
}

void PrismRackEditor::stepPreset (int delta)
{
    const int n = presetBox.getNumItems();
    if (n == 0) return;
    int idx = -1;
    for (int i = 0; i < n; ++i)
        if (presetBox.getItemText (i).endsWith (proc.currentPresetName)) idx = i;
    idx = (idx + delta + n) % n;
    choosePreset (presetBox.getItemId (idx));
}

void PrismRackEditor::timerCallback()
{
    // undo grouping: one transaction per mouse gesture
    if (! ModifierKeys::currentModifiers.isAnyMouseButtonDown()) proc.undoManager.beginNewTransaction();
    undoBtn.setEnabled (proc.undoManager.canUndo());
    redoBtn.setEnabled (proc.undoManager.canRedo());

    // hold TAP for capture
    if (tapDownMs > 0.0 && ! captureFired && tapCapture.isDown() && Time::getMillisecondCounterHiRes() - tapDownMs > 450.0)
    {
        proc.captureButton();
        captureFired = true;
    }

    const int osChoice = (int) proc.apvts.getRawParameterValue ("os")->load();
    os2Btn.setToggleState (osChoice == 1, dontSendNotification);
    os4Btn.setToggleState (osChoice == 2, dontSendNotification);
    aBtn.setToggleState (proc.getABSlot() == 0, dontSendNotification);
    bBtn.setToggleState (proc.getABSlot() == 1, dontSendNotification);
    capPosBtn.setButtonText (proc.apvts.getRawParameterValue ("cap_pos")->load() > 0.5f ? "CAPTURE: POST FX" : "CAPTURE: PRE FX");

    blink += 1.0f;
    const bool blinkOn = std::fmod (blink, 16.0f) < 8.0f;
    const int cs = proc.getCaptureState();
    const double beat = std::fmod (Time::getMillisecondCounterHiRes() / 1000.0 * proc.getCurrentBpm() / 60.0, 1.0);
    if (cs == 1)      tapCapture.led = blinkOn ? Colour (0xffff4d55) : Colours::transparentBlack;
    else if (cs == 2) tapCapture.led = Colour (0xff3fe08a);
    else              tapCapture.led = (tapFlash > 0 || beat < 0.12) ? Colour (0xff4db8ff) : Colours::transparentBlack;
    if (tapFlash > 0) --tapFlash;
    bypassPresets.led = proc.apvts.getRawParameterValue ("bypass")->load() > 0.5f ? Colours::transparentBlack : Colour (0xff3fe08a);
    tapCapture.repaint();
    bypassPresets.repaint();

    // meters with decay
    for (int c = 0; c < 2; ++c)
    {
        meterIn[c] = jmax (proc.inPeak[c].exchange (0.0f), meterIn[c] * 0.82f);
        meterOut[c] = jmax (proc.outPeak[c].exchange (0.0f), meterOut[c] * 0.82f);
        proc.moduleLevel[c].store (proc.moduleLevel[c].load() * 0.9f);
        proc.moduleLevel[c + 2].store (proc.moduleLevel[c + 2].load() * 0.9f);
    }
    inputMeter.setLevels (meterIn[0], meterIn[1]);
    outputMeter.setLevels (meterOut[0], meterOut[1]);

    for (auto& c : columns) c->tick();
    gesturePanel.tick();
    modulesPanel.refresh();
    logo.repaint();

    if (! presetBox.isPopupActive() && presetBox.getText() != proc.currentPresetName)
        presetBox.setText (proc.currentPresetName, dontSendNotification);
}
