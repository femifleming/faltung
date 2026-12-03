#pragma once
#include "Products.h"
#include "dsp/Sequencer.h"
#include "dsp/Bass.h"
#include "dsp/Master.h"
#include "dsp/AutoMaster.h"
#include "Ui.h"
#include <unordered_map>

namespace fal
{
/** A sliceable sample for kt2 loop */
struct LoopSample
{
    juce::AudioBuffer<float> buf;   // stereo
    double rate = 48000.0;
    juce::String name;
    std::vector<int> onsets;        // detected hit positions
};

class Processor : public juce::AudioProcessor, public ui::ProgramLoader
{
public:
    /** deep: a fixed flavour, the faltung deep one (names, kit, presets, dark look) - sndstudio picks it per device.
        switchable: the plug-ins (1.5.0): both flavours, the DEEP switch (parameter "deep") chooses at run time, and
        the deep flavour has its own twin of every parameter ("deep_…"); ignored for ms0, which has no deep flavour */
    explicit Processor (Pid product, bool deep = false, bool switchable = false);
    ~Processor() override;

    const Pid pid;
    /** true when this instance carries both flavours and the DEEP switch */
    const bool switchable;
    juce::AudioProcessorValueTreeState apvts;
    /** the flavour playing and drawn now */
    bool isDeep() const { return switchable ? deepSwitch->load() > 0.5f : fixedDeep; }
    /** the product as the current flavour names and colours it */
    const ProductInfo& pinfo() const { return info (pid, isDeep()); }
    /** turn the deep mode on or off (switchable plug-ins; a host gesture, like a click on the DEEP button) */
    void setDeep (bool on);
    /** a parameter of the current flavour by its faltung id ("cutoff" is "deep_cutoff" in deep mode) */
    juce::RangedAudioParameter* par (const juce::String& id) const { return parFor (id, isDeep()); }
    juce::RangedAudioParameter* parFor (const juce::String& id, bool deep) const;
    /** the parameters of one flavour, in the faltung order, with their faltung ids (the DEEP switch not among them) */
    std::vector<std::pair<juce::String, juce::RangedAudioParameter*>> flavourParams (bool deep) const;

    // --- AudioProcessor ---------------------------------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { const auto& i = info (pid, fixedDeep); return juce::String (i.code) + " " + i.name; }   // (a host's name for it does not change with DEEP)
    bool acceptsMidi() const override { return pinfo().kind != Kind::Effect; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    /** switchable: the faltung presets, then the deep ones ("deep: …"); choosing one switches to its flavour */
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;      // from the host: re-selecting the current program is a no-op
    void loadProgram (int) override;            // from the plug-in's own window: always applies the preset
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- editor-facing ----------------------------------------------------------------------------
    /** audition from the UI (thread-safe): voice/track index, velocity */
    void uiTrigger (int index, float velocity = 0.85f);
    std::array<std::atomic<int>, 16> hitCount {};     // increments on each hit per voice/track
    std::atomic<float> playPpq { -1.0 };               // < 0 when stopped
    std::atomic<float> outLevel { 0.0f };

    // sequencer data (kt1: 8 tracks; kt2: 1 track), one bank per flavour (the deep presets bring their own grooves)
    juce::SpinLock bankLock;
    std::array<Bank<8>, 2> kitBanks;
    std::array<Bank<1>, 2> loopBanks;
    Bank<8>& kitBank() { return kitBanks[isDeep() ? 1 : 0]; }
    Bank<1>& loopBank() { return loopBanks[isDeep() ? 1 : 0]; }
    int currentPattern() const;
    void applyPatternText (const juce::String& text, int patternIndex);
    juce::String patternLengthsText() const;

    // kt2 sample
    bool loadSample (const juce::File&);
    void setSample (std::shared_ptr<const LoopSample>);
    std::shared_ptr<const LoopSample> getSample() const;
    std::vector<std::pair<int, int>> currentSlices (const LoopSample&) const; // start, end in samples

    // effects, read by the editor
    DubDelay* dub() { return dubFx.get(); }
    Room* room() { return roomFx.get(); }
    Isolator* filter() { return filterFx.get(); }
    Glue* glue() { return glueFx.get(); }
    Micro* micro() { return microFx.get(); }
    Swing* swing() { return swingFx.get(); }
    BassSynth* bass() { return bassFx.get(); }
    MasterChain* master() { return masterFx.get(); }
    MasterParams readMaster() const;
    /** ms0 limiter meter: the level a sine has at 0 VU, dBFS (kept with the session; not a parameter) */
    int vuRef = -18;
    // A / B comparison of complete settings (ms0)
    int abCurrent = 0;
    void abSwitch (int slot);
    void abCopy();
    /** raise / lower limiter gain so the integrated loudness meets the target */
    bool goToTarget();
    /** auto: listen to the track for `seconds` of sound, then set the master once (applyAuto) */
    void autoStart (double seconds = 20.0) { if (autoListen) autoListen->start (seconds); }
    void autoStop() { if (autoListen) autoListen->stop(); }          // early: uses what it heard (4 s at least)
    void autoCancel() { if (autoListen) autoListen->cancel(); }
    bool autoListening() const { return autoListen && autoListen->listening(); }
    bool autoReady() const { return autoListen && autoListen->ready(); }
    float autoProgress() const { return autoListen ? autoListen->progress() : 0.0f; }
    double autoHeard() const { return autoListen ? autoListen->heardSeconds() : 0.0; }
    /** message thread, once autoReady(): reset the master to its defaults, apply the decision */
    juce::String applyAuto();
    juce::String autoSummary;
    static float targetLufs (int index);
    /** synth keyboard in the editor: velocity 0 = note off */
    void uiNote (int note, float velocity) { uiTrigger (note, velocity); }
    void swingLearn (bool start);

    /** a parameter's value (plain) in the current flavour, by its faltung id */
    float param (const juce::String& id) const
    {
        if (switchable && isDeep())
            if (auto it = deepRaw.find (id); it != deepRaw.end()) return it->second->load();
        auto* p = apvts.getRawParameterValue (id);
        return p ? p->load() : 0.0f;
    }
    void setParam (const juce::String& id, float plain);
    // ProgramLoader: what the window's preset bar steps through (the current flavour's presets)
    void programRange (int& first, int& count) override;
    juce::String programLabel (int) override;

private:
    double sr = 48000.0;
    int blockSize = 512;
    float lastBpm = 120.0f;
    juce::String samplePath;
    const bool fixedDeep;
    std::atomic<float>* deepSwitch = nullptr;
    std::unordered_map<juce::String, std::atomic<float>*> deepRaw;         // faltung id -> its deep twin's value
    std::unordered_map<juce::String, juce::RangedAudioParameter*> deepPar;  // faltung id -> its deep twin
    std::array<std::map<juce::String, float>, 2> resetTo;                 // what a preset sets the rest of a flavour to
    std::array<int, 2> programOf { 0, 0 };                                 // the last preset of each flavour
    int numPresets (bool deep) const { return (int) presets (pid, deep).size(); }
    Rng rng;

    // modules + kit voices
    std::array<std::array<Voice, 2>, kKitVoices> kitVoices;
    std::array<int, kKitVoices> kitNext {};
    std::array<Voice, 6> modVoices;
    int modNext = 0;
    Sequencer<8> kitSeq;
    Sequencer<1> loopSeq;
    juce::AbstractFifo uiFifo { 64 };
    std::array<std::pair<int, float>, 64> uiQueue {};

    // kt2
    struct SliceVoice
    {
        bool on = false; double pos = 0, rate = 1, start = 0, end = 0; int age = 0, gateLen = 1;
        float env = 0, gl = 1, gr = 1, vel = 1; bool rev = false; bool releasing = false; float relK = 0.99f;
        Svf fl, fr;
    };
    std::array<SliceVoice, 6> slicers;
    int sliceNext = 0;
    std::shared_ptr<const LoopSample> sample;
    mutable juce::SpinLock sampleLock;

    std::unique_ptr<DubDelay> dubFx;
    std::unique_ptr<Room> roomFx;
    std::unique_ptr<Isolator> filterFx;
    std::unique_ptr<Glue> glueFx;
    std::unique_ptr<Micro> microFx;
    std::unique_ptr<Swing> swingFx;
    std::unique_ptr<BassSynth> bassFx;
    std::unique_ptr<MasterChain> masterFx;
    std::unique_ptr<AutoListen> autoListen;
    /** redesigns the linear-phase FIRs when eq / crossover parameters move (ms0) */
    struct Designer : juce::Thread
    {
        Processor& p; explicit Designer (Processor& pr) : juce::Thread ("faltung fir"), p (pr) {}
        void run() override
        {
            while (! threadShouldExit())
            {
                wait (25);
                const juce::ScopedLock sl (p.designLock);
                if (p.masterReady && ! p.isNonRealtime()) p.masterFx->design (p.readMaster(), false);   // (a bounce designs in its own callback)
            }
        }
    };
    std::array<juce::ValueTree, 2> abState;
    juce::CriticalSection designLock;
    bool masterReady = false;
    std::unique_ptr<Designer> designer;
    BassParams readBass() const;
    void processSynth (juce::AudioBuffer<float>&, juce::MidiBuffer&, const Transport&);
    Smooth masterSm;

    static BusesProperties busesFor (Pid, bool deep);
    Transport readTransport();
    VoiceParams readVoice (const juce::String& pre, VType t) const;
    void triggerKit (int v, float vel);
    void triggerModule (int note, float vel);
    void triggerSlice (int slice, float vel, bool rev, float stepSemis = 0.0f);
    void renderSlices (float* L, float* R, int n);
    void processKit (juce::AudioBuffer<float>&, juce::MidiBuffer&, const Transport&);
    void processModule (juce::AudioBuffer<float>&, juce::MidiBuffer&);
    void processLoop (juce::AudioBuffer<float>&, juce::MidiBuffer&, const Transport&);
    void processEffect (juce::AudioBuffer<float>&, const Transport&);
    std::shared_ptr<LoopSample> renderDefaultLoop (bool deep);
    static constexpr const char* kDefaultLoopName = "faltung break (kt1 a3)";
    std::array<std::shared_ptr<const LoopSample>, 2> defaultLoop;   // the built-in break of each flavour (sample: a loaded one)
    const LoopSample* playingSample() const;
    static void detectOnsets (LoopSample&);
    juce::String sampleToBase64 (const LoopSample&) const;
    std::shared_ptr<LoopSample> sampleFromBase64 (const juce::String&, const juce::String& name) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace fal
