#pragma once
#include "Art.h"

namespace fal
{
/** the colours and the style of a product's window, from its entry in the product table: the one place the suite's
    palette is turned into a theme (sndstudio takes its own from here too) */
ui::Theme themeFor (const ProductInfo&);

/** base for the three page types */
class View : public juce::Component
{
public:
    virtual void tick() {}
    virtual void setPage (int) {}
    /** where the DEEP button sits in this window (nominal size); empty: none */
    virtual juce::Rectangle<int> deepButtonArea() const { return {}; }
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    /** advance the displays once (offline screenshots) */
    void tickForTest() { timerCallback(); }
    void pageForTest (int pg) { if (view) view->setPage (pg); }

    /** the DEEP button (switchable plug-ins), for tests */
    juce::Component* deepButtonForTest() { return deep.get(); }

private:
    void timerCallback() override;
    /** (re)makes the window for the processor's current flavour: the deep mode is drawn as faltung's dark mode */
    void buildView();
    Processor& proc;
    std::unique_ptr<View> view;
    std::unique_ptr<juce::Component> deep;
    bool shownDeep = false;
    juce::TooltipWindow tips { this, 600 };
    int nominalW = 760, nominalH = 480;
};
} // namespace fal
