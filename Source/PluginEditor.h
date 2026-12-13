#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace ui
{
// ---- palette
const juce::Colour bodyLight   { 0xffdde1e5 };
const juce::Colour card        { 0xffeaedf0 };
const juce::Colour cardEdge    { 0xffc5cbd2 };
const juce::Colour ink         { 0xff22252a };
const juce::Colour inkDim      { 0xff6a717c };
const juce::Colour darkPanel   { 0xff1a1d22 };
const juce::Colour darkEdge    { 0xff32363e };
const juce::Colour topBar      { 0xff23262c };
const juce::Colour topButton   { 0xff30343b };
const juce::Colour lightText   { 0xffe6e7ea };
const juce::Colour screenCyan  { 0xff7fe6ff };
const juce::Colour moduleColours[4] = { juce::Colour (0xffe8457d), juce::Colour (0xfff2a33a),
                                        juce::Colour (0xff2fc4b2), juce::Colour (0xff8b6cf0) };
const juce::Colour neutralCap  { 0xffd8d4cc };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (13.0f)); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::Font (juce::FontOptions (13.0f)); }
    juce::Font getPopupMenuFont() override { return juce::Font (juce::FontOptions (13.0f)); }
};

// Knob with a main caption and an optional sub caption.
class Knob : public juce::Component
{
public:
    enum Style { Cap, Dark, Mini };
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& caption,
          const juce::String& subCaption, juce::Colour, Style, bool darkBackground = false);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String caption, sub;
    Style style;
    bool onDark;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    int captionHeight() const;
};

class Led : public juce::ToggleButton
{
public:
    explicit Led (juce::Colour c) : colour (c) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour colour;
};

class Footswitch : public juce::ToggleButton
{
public:
    Footswitch() = default;
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class EffectList : public juce::Component
{
public:
    EffectList (juce::RangedAudioParameter&, const juce::StringArray& names, juce::Colour);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::RangedAudioParameter& param;
    juce::StringArray names;
    juce::Colour colour;
    int selected = 0;
    juce::ParameterAttachment attachment;
};

class Visualiser : public juce::Component
{
public:
    Visualiser (PrismRackProcessor&, int module);
    void paint (juce::Graphics&) override;
    void tick();
private:
    PrismRackProcessor& proc;
    int module;
    float phase = 0.0f, reel = 0.0f;
    std::array<float, ScopeRing::size> scope {};
};

class ModuleColumn : public juce::Component
{
public:
    ModuleColumn (PrismRackProcessor&, int moduleIndex);
    void resized() override;
    void paint (juce::Graphics&) override;
    void tick() { vis.tick(); }
    std::function<void (int)> onArrow; // -1 / +1
private:
    int index;
    juce::Colour colour;
    std::unique_ptr<Knob> topBig, topSmall, amount, vol;
    Led led;
    EffectList list;
    Visualiser vis;
    Footswitch footswitch;
    juce::ArrowButton prevArrow { "prev", 0.25f, juce::Colour (0xffd9363e) }, nextArrow { "next", 0.75f, juce::Colour (0xffd9363e) };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ledAtt, footAtt;
};

class SegmentMeter : public juce::Component
{
public:
    SegmentMeter (bool isVertical, int numSegments) : vertical (isVertical), segments (numSegments) {}
    void setLevels (float l, float r);
    void paint (juce::Graphics&) override;
private:
    bool vertical;
    int segments;
    float level[2] {};
};

class ModulesPanel : public juce::Component
{
public:
    explicit ModulesPanel (PrismRackProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();
private:
    juce::Rectangle<int> slotBounds (int slot) const;
    PrismRackProcessor& proc;
    std::array<int, 4> perm { 0, 1, 2, 3 };
    juce::Slider wet[4];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> wetAtt[4];
    juce::TextButton reorderBtn { "REORDER" };
    int dragSlot = -1, hoverSlot = -1;
    juce::Point<int> dragPos;
};

class GesturePanel : public juce::Component
{
public:
    explicit GesturePanel (PrismRackProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
private:
    PrismRackProcessor& proc;
    juce::ComboBox target;
    juce::TextButton rec { "REC" }, clear { "CLR" }, tap { "TAP TEMPO" }, mode { "RATE / BPM" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> targetAtt;
    std::array<float, ScopeRing::size> scope {};
    juce::Rectangle<int> screen;
};

// Light hardware-style button with an LED (TAP/CAPTURE and BYPASS/PRESETS)
class PanelButton : public juce::Button
{
public:
    PanelButton (const juce::String& line1, const juce::String& line2) : juce::Button (line1), l1 (line1), l2 (line2) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    juce::Colour led = juce::Colours::transparentBlack;
private:
    juce::String l1, l2;
};

class LogoPanel : public juce::Component
{
public:
    explicit LogoPanel (PrismRackProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    PrismRackProcessor& proc;
};
} // namespace ui

//==============================================================================
class PrismRackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int baseW = 1280, baseH = 640;
    explicit PrismRackEditor (PrismRackProcessor&);
    ~PrismRackEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void tickNow() { timerCallback(); } // used by the offline test to render a snapshot

private:
    class Content : public juce::Component
    {
    public:
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        juce::Array<juce::Rectangle<int>> wearRects;   // panels whose edges get worn
        juce::Array<bool> wearIsDark;
        juce::Array<juce::Rectangle<int>> screenRects; // kept clean (displays)
        juce::Image grime;                             // generated once, 2x resolution
    private:
        void makeGrime();
    };

    void timerCallback() override;
    void rebuildPresetList();
    void stepPreset (int delta);
    void choosePreset (int itemId);

    PrismRackProcessor& proc;
    ui::LookAndFeel lnf;
    Content content;

    // top bar
    juce::ComboBox presetBox, categoryBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "Save" }, loadBtn { "Load" },
                     aBtn { "A" }, bBtn { "B" }, undoBtn { "Undo" }, redoBtn { "Redo" },
                     os2Btn { "2x" }, os4Btn { "4x" }, limiterBtn { "Output Limiter" }, bypassTopBtn { "Bypass" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterAtt, bypassTopAtt, bypassPanelAtt;
    juce::Array<juce::File> userPresetFiles;
    std::unique_ptr<juce::FileChooser> chooser;

    // left
    std::unique_ptr<ui::Knob> inputKnob, lowCutKnob, highCutKnob;
    ui::SegmentMeter inputMeter { false, 22 };
    ui::ModulesPanel modulesPanel;

    // centre
    std::unique_ptr<ui::ModuleColumn> columns[4];

    // right
    ui::GesturePanel gesturePanel;
    ui::PanelButton tapCapture { "TAP", "HOLD: CAPTURE" }, bypassPresets { "BYPASS", "PRESETS" };
    juce::TextButton capPosBtn, trailsBtn { "TRAILS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> trailsAtt;
    std::unique_ptr<ui::Knob> masterKnob, loopKnob, widthKnob, tempoKnob;
    ui::SegmentMeter outputMeter { true, 24 };
    ui::LogoPanel logo;

    double tapDownMs = -1.0;
    bool captureFired = false;
    float meterIn[2] {}, meterOut[2] {};
    int tapFlash = 0;
    float blink = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PrismRackEditor)
};
