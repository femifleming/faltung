#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // a host-visible parameter backed by the store
    class StoreParam : public juce::AudioProcessorParameterWithID
    {
    public:
        StoreParam (ParamStore& s, int i) : AudioProcessorParameterWithID (juce::ParameterID (s.def (i).id, 1), s.def (i).id), store (s), index (i) {}
        float getValue() const override { return store.toNorm (index, store.get (index)); }
        void setValue (float v) override { store.set (index, store.fromNorm (index, v)); }
        // the default is where a new instance starts: the factory "Default" sound (see the constructor)
        float getDefaultValue() const override { return store.toNorm (index, initial); }
        void startsAt (float v) { initial = v; }
        int storeIndex() const { return index; }
        juce::String getText (float v, int) const override { return juce::String (store.fromNorm (index, v), 3); }
        float getValueForText (const juce::String& t) const override { return store.toNorm (index, t.getFloatValue()); }
        int getNumSteps() const override { const auto& d = store.def (index); return d.inc >= 1.0f ? (int) std::lrint ((d.hi - d.lo) / d.inc) + 1 : 0x7fffffff; }
    private:
        ParamStore& store; int index; float initial = store.def (index).def;
    };
}

juce::File ObliqProcessor::resourceDir()
{
    // macOS bundles and every VST3: <bundle>/Contents/<binary folder>/<binary>, resources in Contents/Resources.
    // The Windows and Linux desktop apps and LV2: a resources folder beside the program.
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const auto inBundle = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources");
    // A bare binary may share its folder with other programs, so its resources carry the product's name:
    // "ObliqSound Resources" beside the binary (a plain "Resources" folder, as before 2.3, is still found).
    const auto named = exe.getParentDirectory().getChildFile (JucePlugin_Name " Resources");
    const auto beside = exe.getParentDirectory().getChildFile ("Resources");
    if (inBundle.getChildFile ("layout.json").existsAsFile()) return inBundle;
    if (named.getChildFile ("layout.json").existsAsFile()) return named;
    return beside.getChildFile ("layout.json").existsAsFile() ? beside : inBundle;
}

// ObliqSonic publishes 7th order Ambisonics (64 channels) everywhere but in an Audio Unit, which starts at 3rd
// (16: Logic's Ambisonic tracks stop there) and takes up to 7th if its host asks. A narrower track gets the
// highest order that fits; any order's channels are the first of the next (ACN), so nothing is ever wrong.
static juce::AudioChannelSet defaultOutput()
{
    if (! OBLIQ_SONIC) return juce::AudioChannelSet::stereo();
    return juce::AudioChannelSet::ambisonic (juce::PluginHostType::getPluginLoadedAs() == juce::AudioProcessor::wrapperType_AudioUnit ? 3 : 7);
}

static int orderForChannels (int ch) { int o = 0; while (o < 7 && (o + 2) * (o + 2) <= ch) ++o; return o; }

ObliqProcessor::ObliqProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", defaultOutput(), true))
{
    layout = juce::JSON::parse (resourceDir().getChildFile ("layout.json"));
    if (auto* ws = layout["widgets"].getArray())
        for (auto& w : *ws)
        {
            const auto ch = w["channel"].toString(); const auto type = w["type"].toString();
            if (ch.isEmpty()) continue;
            ParamDef d; d.id = ch;
            const bool pin = ch.startsWithChar ('p') && ch.containsChar ('_') && w.hasProperty ("popup");
            if (auto* r = w["range"].getArray())
            {
                d.lo = (float) (double) (*r)[0]; d.hi = (float) (double) (*r)[1]; d.def = (float) (double) (*r)[2];
                d.skew = r->size() > 3 ? (float) (double) (*r)[3] : 1.0f; d.inc = r->size() > 4 ? (float) (double) (*r)[4] : 0.0f;
                d.automatable = ! pin;
            }
            else if (type == "checkbox") { d.lo = 0; d.hi = 1; d.inc = 1; d.def = (float) (double) w["value"]; d.automatable = ! ch.startsWith ("sc"); }
            else if (type == "button") { d.lo = 0; d.hi = 1000000; d.inc = 1; d.def = 0; }
            else if (type == "combobox" && w["text"].isArray() && ! w.hasProperty ("mode")) { d.lo = 1; d.hi = (float) w["text"].size(); d.inc = 1; d.def = w.hasProperty ("value") ? (float) (double) w["value"] : 1.0f; d.automatable = true; }
            else continue;
            params.add (d);
        }
    params.finish();
    for (int i = 0; i < params.size(); ++i)
        if (params.def (i).automatable) addParameter (new StoreParam (params, i));
    if (OBLIQ_SONIC)
        addParameter (ambiOrder = new juce::AudioParameterChoice (juce::ParameterID ("ambiOrder", 1), "Ambisonic Order",
                                                                  juce::StringArray { "1st", "2nd", "3rd", "4th", "5th", "6th", "7th" }, 6));
    engine = std::make_unique<Engine> (params, OBLIQ_SONIC != 0, layout);
    factory = juce::JSON::parse (resourceDir().getChildFile ("presets.json"));
    user = juce::JSON::parse (userPresetFile());
    if (! user.isObject()) user = juce::var (new juce::DynamicObject());
    if (factory.hasProperty ("Default")) applyValues (factory["Default"]);
    for (auto* prm : getParameters())
        if (auto* sp = dynamic_cast<StoreParam*> (prm)) sp->startsAt (params.get (sp->storeIndex()));
    stereoMonitor = OBLIQ_SONIC && wrapperType == wrapperType_Standalone;
}

ObliqProcessor::~ObliqProcessor() {}

bool ObliqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    if (OBLIQ_SONIC)
    {
        for (int k = 1; k <= 7; ++k)
            if (o == juce::AudioChannelSet::ambisonic (k) || o.size() == (k + 1) * (k + 1)) return true;
        return false;
    }
    return o == juce::AudioChannelSet::stereo();
}

void ObliqProcessor::prepareToPlay (double sampleRate, int)
{
    if (preparedRate != sampleRate || ! engine->ready())
    {
        preparedRate = sampleRate;
        engine->prepare (sampleRate, resourceDir());
    }
}

void ObliqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    keyboard.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    double bpm = 120.0;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) bpm = *b;
    if (OBLIQ_SONIC)
    {
        const bool mon = stereoMonitor.load() && buffer.getNumChannels() >= 4;
        const int o = juce::jmin (ambiOrder->getIndex() + 1, orderForChannels (buffer.getNumChannels()));
        engine->setOrder (mon ? 1 : o);
        orderNow = mon ? 0 : o;
    }
    engine->process (buffer, midi, bpm);
    if (OBLIQ_SONIC && stereoMonitor.load() && buffer.getNumChannels() >= 4)
    {   // ACN / SN3D: W = 0, Y = 1, X = 3
        auto* w = buffer.getWritePointer (0); auto* y = buffer.getWritePointer (1); const auto* x = buffer.getReadPointer (3);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            const float l = 0.5f * (w[i] + 0.5f * x[i] + 0.866f * y[i]), r = 0.5f * (w[i] + 0.5f * x[i] - 0.866f * y[i]);
            w[i] = l; y[i] = r;
        }
        for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, buffer.getNumSamples());
    }
}

juce::AudioProcessorEditor* ObliqProcessor::createEditor() { return new ObliqEditor (*this); }

// ---------------------------------------------------------------- state and presets
void ObliqProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("ObliqState");
    xml.setAttribute ("preset", currentPreset);
    if (ambiOrder != nullptr) xml.setAttribute ("ambiOrder", ambiOrder->getIndex() + 1);
    for (int i = 0; i < params.size(); ++i)
        if (params.get (i) != params.def (i).def && params.def (i).id != "rndAll")
            xml.createNewChildElement ("p")->setAttribute ("id", params.def (i).id), xml.getChildElement (xml.getNumChildElements() - 1)->setAttribute ("v", (double) params.get (i));
    copyXmlToBinary (xml, dest);
}

void ObliqProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (! xml->hasTagName ("ObliqState")) return;
        const int rnd = params.find ("rndAll"); const float keep = params.get (rnd);
        params.resetAll();
        for (auto* e : xml->getChildIterator()) params.set (e->getStringAttribute ("id"), (float) e->getDoubleAttribute ("v"));
        params.set (rnd, keep);
        currentPreset = xml->getStringAttribute ("preset", "Default");
        if (ambiOrder != nullptr)   // (sessions from before 2.3 have none: 7th, and the track's width decides)
            ambiOrder->setValueNotifyingHost (ambiOrder->convertTo0to1 ((float) (juce::jlimit (1, 7, xml->getIntAttribute ("ambiOrder", 7)) - 1)));
        ++presetVersion;
    }
}

juce::File ObliqProcessor::userPresetFile() const
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               #if JUCE_MAC
                .getChildFile ("Application Support")
               #endif
                .getChildFile (JucePlugin_Name);
    d.createDirectory();
    return d.getChildFile ("presets.json");
}

juce::StringArray ObliqProcessor::presetNames() const
{
    juce::StringArray n;
    if (auto* o = factory.getDynamicObject()) for (auto& p : o->getProperties()) n.add (p.name.toString());
    if (auto* o = user.getDynamicObject()) for (auto& p : o->getProperties()) n.addIfNotAlreadyThere (p.name.toString());
    n.sortNatural();
    if (n.contains ("Default")) { n.removeString ("Default"); n.insert (0, "Default"); }
    return n;
}

void ObliqProcessor::applyValues (const juce::var& obj)
{
    if (auto* o = obj.getDynamicObject())
    {
        const int rnd = params.find ("rndAll"); const float keep = params.get (rnd);
        // tabs and the window size are not part of a sound
        std::vector<std::pair<int, float>> hold;
        for (int i = 0; i < params.size(); ++i) if (params.def (i).id.startsWithChar ('t') && params.def (i).id.length() <= 6 && params.def (i).hi == 1.0f && params.def (i).id.substring (1, 2).toUpperCase() == params.def (i).id.substring (1, 2)) hold.push_back ({ i, params.get (i) });
        params.resetAll();
        for (auto& p : o->getProperties())
            if (p.value.isDouble() || p.value.isInt() || p.value.isInt64() || p.value.isBool()) params.set (p.name.toString(), (float) (double) p.value);
        for (auto& h : hold) params.set (h.first, h.second);
        params.set (rnd, keep);
    }
}

void ObliqProcessor::loadPreset (const juce::String& name)
{
    const juce::Identifier key (name);
    if (user.hasProperty (key)) applyValues (user[key]);
    else if (factory.hasProperty (key)) applyValues (factory[key]);
    else return;
    currentPreset = name; ++presetVersion;
}

void ObliqProcessor::savePreset (const juce::String& name)
{
    auto* o = new juce::DynamicObject();
    for (int i = 0; i < params.size(); ++i) if (params.def (i).id != "rndAll") o->setProperty (params.def (i).id, (double) params.get (i));
    user.getDynamicObject()->setProperty (juce::Identifier (name), juce::var (o));
    userPresetFile().replaceWithText (juce::JSON::toString (user));
    currentPreset = name; ++presetVersion;
}

void ObliqProcessor::removePreset (const juce::String& name)
{
    if (user.hasProperty (juce::Identifier (name))) { user.getDynamicObject()->removeProperty (juce::Identifier (name)); userPresetFile().replaceWithText (juce::JSON::toString (user)); ++presetVersion; }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ObliqProcessor(); }
