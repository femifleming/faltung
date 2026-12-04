#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace fal::ui
{
/** UTF-8 literal → String (literals with "·", "–", "…") */
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

// ---- type -----------------------------------------------------------------------------------------
juce::Font sans (float size, bool medium = false);
juce::Font mono (float size, bool medium = false);
/** condensed DIN-like (Barlow Condensed) and light text (Barlow): the former faltung deep sleeve type, no longer used by the plug-ins */
juce::Font cond (float size, bool medium = false);
juce::Font light (float size);

/** text colour for a ground */
inline juce::Colour inkFor (juce::Colour ground)
{
    return ground.getPerceivedBrightness() > 0.42f ? juce::Colour (0xff1d1c15) : juce::Colour (0xfff6f6f0);
}
/** the slider "edge" mark: white on mid grounds, ink on pale grounds */
inline juce::Colour edgeFor (juce::Colour ground)
{
    return ground.getPerceivedBrightness() > 0.86f ? inkFor (ground) : juce::Colours::white;
}

struct Theme
{
    juce::Colour ground, ink, fill, edge;
    bool mirror = false;   // (unused: the former faltung deep sleeve look; the dark mode draws like faltung)
    // sndstudio's look (after Lotse): flat fields, nothing slanted, thin flat bars, one orange for "this one". The
    // plug-ins leave it off and draw as they always did.
    bool flat = false;
    juce::Colour accent { 0xfff2a71d }, onAccent { 0xff131311 };
};

// ---- light / dark ---------------------------------------------------------------------------------
// A product in its deep mode is the dark mode of its faltung self: the same layout, type and shapes, every colour
// field replaced by its dark counterpart. Colours are written once, as the light ones, and pass through
// field() / accent() / paperInk() (dark = the processor's deep mode) where they are used.
/** the dark counterpart of a colour field: the same hue, printed on dark stock */
juce::Colour darkField (juce::Colour light);
/** a strip / line / fill colour as it sits on a dark field: the same hue, a little dimmer, never glaring */
juce::Colour darkAccent (juce::Colour light);
inline juce::Colour field (juce::Colour c, bool dark = false)  { return dark ? darkField (c) : c; }
inline juce::Colour accent (juce::Colour c, bool dark = false) { return dark ? darkAccent (c) : c; }
/** the near-black of marks drawn straight on a pale field (dots, hairlines, small type): pale on the dark one */
inline juce::Colour paperInk (bool dark = false) { return dark ? juce::Colour (0xfff6f6f0) : juce::Colour (0xff1d1d1d); }
/** a whole theme from a light ground and a light accent */
Theme themeOf (juce::Colour lightGround, juce::Colour lightAccent, bool dark = false);

// ---- a parallelogram, the house shape -------------------------------------------------------------
juce::Path skewRect (juce::Rectangle<float> r, float skew = 0.55f);

// ---- parameter slider: label · thin rule · slanted fill · white edge · value ------------------------
class ParamSlider : public juce::Component, public juce::SettableTooltipClient
{
public:
    ParamSlider (juce::RangedAudioParameter& p, Theme t, juce::String label = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void setFill (juce::Colour c) { theme.fill = c; repaint(); }
    void setLabelWidth (int w) { labelW = w; resized(); repaint(); }
    void setTheme (Theme t) { theme = t; repaint(); }
    /** where modulation has moved it (0..1), drawn as a hollow tick; < 0: none */
    void setGhost (float g) { if (std::abs (g - ghost) > 0.002f) { ghost = g; repaint(); } }
    std::function<void()> onTouch;
    juce::RangedAudioParameter& param;

private:
    Theme theme;
    juce::String label;
    int labelW = 64;
    float value01 = 0, dragStart = 0, ghost = -1.0f;
    bool dragging = false;
    juce::ParameterAttachment attach;
    juce::Rectangle<float> track() const;
};

// ---- choice: "label  value" — click for a menu, drag to step ----------------------------------------
class ChoiceBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceBox (juce::RangedAudioParameter& p, Theme t, juce::String label = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::RangedAudioParameter& param;
    bool asTabs = false;   // draw every option as a row of tabs
    int labelW = 64;
    void setTheme (Theme t) { theme = t; repaint(); }

private:
    Theme theme; juce::String label;
    int index = 0, dragStartIndex = 0; bool moved = false;
    juce::ParameterAttachment attach;
    void set (int i);
    int numItems() const;
};

// ---- toggle: small parallelogram, filled when on --------------------------------------------------
class ToggleBox : public juce::Component, public juce::SettableTooltipClient
{
public:
    ToggleBox (juce::RangedAudioParameter& p, Theme t, juce::String label = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void setTheme (Theme t) { theme = t; repaint(); }
    juce::RangedAudioParameter& param;

private:
    Theme theme; juce::String label; bool on = false;
    juce::ParameterAttachment attach;
};

// ---- text button in the house style ----------------------------------------------------------------
class TextLink : public juce::Component, public juce::SettableTooltipClient
{
public:
    TextLink (juce::String t, Theme th) : text (std::move (t)), theme (th) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { over = true; if (theme.flat) repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; if (theme.flat) repaint(); }
    void setText (juce::String t) { if (theme.flat && t == text) return; text = std::move (t); repaint(); }
    void setLit (bool l) { if (theme.flat && l == lit) return; lit = l; repaint(); }
    std::function<void()> onClick;
    juce::String text; Theme theme; bool lit = false;
    // (the flat look) accent: lit is the orange block (the page that is open, what is running); warn: lit is red
    bool accent = false, warn = false, over = false, check = false; float size = 11.0f;
};

/** After a state restore in a plug-in host: a switch or a choice the host had set to an in-between value (0.47 for
    "off") keeps that raw value when the restored setting is the same (the parameter tree sees no change), and the host
    goes on showing its own number. Every such parameter is set to the exact value of what it now means. (Not in
    sndstudio or the tests, where the processor is not wrapped.) */
inline void snapRestoredValues (juce::AudioProcessor& p)
{
    if (p.wrapperType == juce::AudioProcessor::wrapperType_Undefined) return;
    for (auto* prm : p.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            const float v = r->getValue(), exact = r->convertTo0to1 (r->convertFrom0to1 (v));
            if (std::abs (v - exact) > 1.0e-6f) r->setValueNotifyingHost (exact);
        }
}

/** A processor whose presets can be loaded explicitly, even the current one again (the host's setCurrentProgram
    ignores re-selecting the current program, so that restoring a session doesn't put a preset over it) */
struct ProgramLoader
{
    virtual void loadProgram (int) = 0;
    /** the programs the window offers now (a plug-in with a deep mode offers the current flavour's) and their labels */
    virtual void programRange (int& first, int& count) = 0;
    virtual juce::String programLabel (int) = 0;
protected:
    ~ProgramLoader() = default;
};

// ---- preset bar: ‹ name › ---------------------------------------------------------------------------
class PresetBar : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    PresetBar (juce::AudioProcessor& p, Theme t);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    void timerCallback() override { if (p.getCurrentProgram() != shown) { shown = p.getCurrentProgram(); repaint(); } }
    static void load (juce::AudioProcessor& proc, int i) { if (auto* l = dynamic_cast<ProgramLoader*> (&proc)) l->loadProgram (i); else proc.setCurrentProgram (i); }
    juce::AudioProcessor& p; Theme theme; int shown = -1;
};
} // namespace fal::ui
