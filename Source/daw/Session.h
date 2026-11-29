#pragma once
#include <map>
#include "Loudness.h"
// faltung sndstudio — the session: tracks, returns, master, routes, arrangement, automation, modulators, clips,
// and the audio engine that plays it (driven by the standalone application's audio callback).
// Threads: the message thread edits the structure under `lock`; the audio thread takes the lock with
// tryEnter for the whole block (silence if it cannot) and reads everything directly. Pattern, lane, clip,
// modulator and arrangement edits replace immutable snapshots (shared_ptr) under the same lock.
#include "Device.h"
#include "Tuning.h"
#include "Timeline.h"
#include "../dsp/Core.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace fal::daw
{
/** running state of one modulator (one per entry of Track::mods) */
struct ModState
{
    double cycle = -1; float ph = 0, sh = 0, shPrev = 0, out = 0, gate = 0, env = 0, follow = 0, chaos = 0.37f, walk = 0.5f; double envT = -1; bool init = false;
    // fourses: four ramps stacked on top of each other, each turning round where it meets its neighbours
    std::array<float, 4> four { 0.12f, 0.37f, 0.61f, 0.88f }; std::array<float, 4> fourDir { 1.0f, -1.0f, 1.0f, -1.0f };
};
/** running state of one audio clip (the stretcher's grains) */
constexpr int kGrain = 2048, kHop = 1024;                 // the stretcher's grains
constexpr float kUnknown = -1.0e9f;
struct ClipState { int id = -1; int tempoVer = 0; std::vector<float> off; };
/** the tempo lane as a table: the seconds at every quarter beat (beyond its end the last tempo holds) */
struct TempoTable { std::vector<double> secs; double tailBpm = 120; static constexpr double step = 0.25; };   // per grain: the source shift found by the stretcher
/** a route's delay (latency compensation between tracks) */
struct RouteRun { std::vector<DelayLine> delay; int samples = 0; };
/** the file the browser is auditioning */
struct Preview { SamplePtr sample; double pos = 0; float gain = 0.7f; };

struct Track
{
    int uid = 0;                      // > 0 tracks, < 0 returns, 0 master
    juce::String name;
    juce::uint32 colour = 0xff8ec3e6;
    TrackKind kind = TrackKind::Instrument;
    std::unique_ptr<Device> mixer;    // device uid 0: level, pan, mute, sends
    std::unique_ptr<Device> instrument;
    std::vector<std::unique_ptr<Device>> inserts;
    std::array<PatternPtr, kPatterns> patterns;      // null = empty
    std::shared_ptr<const std::vector<Clip>> clips;  // arrangement (patterns)
    std::shared_ptr<const std::vector<int>> chain;   // pattern chain (session mode)
    std::shared_ptr<const std::vector<Modulator>> mods;
    std::vector<ModState> modState;                  // same size as *mods (resized under the lock)
    std::shared_ptr<const std::vector<Route>> routes;
    std::vector<std::unique_ptr<RouteRun>> routeRun;  // same size as *routes
    ClipsPtr aclips;                                 // audio clips (audio tracks)
    std::vector<std::unique_ptr<ClipState>> clipState;

    // sequencer settings
    std::atomic<int> pattern { 0 };          // session mode: the pattern playing (or about to)
    std::atomic<int> pendingPattern { -1 };
    std::atomic<double> pendingAt { -1.0 };  // ppq where the pending pattern starts
    std::atomic<int> speed { 3 };            // index into speedMul
    std::atomic<int> rootNote { 60 };
    std::atomic<float> swingOffset { 0.0f }; // added to the global swing (-0.25 … 0.25)
    std::atomic<float> shiftMs { 0.0f };
    std::atomic<float> probMul { 1.0f };
    std::atomic<bool> freeClock { false };   // steps in ms instead of the beat grid
    std::atomic<float> stepMs { 125.0f };
    std::atomic<bool> solo { false }, armed { false }, chainOn { false };
    std::atomic<float> evolve { 0.0f };      // 0 … 1: how readily the pattern drifts from what is written, a little on every pass
    std::atomic<int> chokeGroup { 0 };
    // the groove it plays with (any steps' timing and weight pushed by it, how much), what each pattern does after it played,
    // and the midi effects in front of its instrument
    GroovePtr groove; std::atomic<float> grooveAmount { 1.0f };
    std::shared_ptr<const std::array<FollowAction, kPatterns>> follow = std::make_shared<const std::array<FollowAction, kPatterns>>();
    std::shared_ptr<const std::vector<MidiFx>> midiFx = std::make_shared<const std::vector<MidiFx>>();
    struct MfxState
    {
        std::array<int, 32> held {}; int nHeld = 0; std::array<int, 32> heldOrder {}; int orderN = 0;
        long long lastSlot = -1; int arpIndex = 0, arpDir = 1;
        struct Off { int note; int left; }; std::array<Off, 64> offs {}; int nOffs = 0;
        Rng rng;
    };
    std::array<MfxState, kMidiFx> mfx;
    TuningPtr scale;                         // the pitch lane's scale: steps' pitches are its degrees (null: semitones)
    std::atomic<float> phaseRate { 1.0f };
    float sentBend = 0.0f;                   // (audio thread) the pitch bend the instrument last got from the pitch lane   // this part a little faster or slower than the others: it drifts out of phase (and back)       // 0 none, 1 … 8: a hit on one track of a group cuts the others of that group
    // routing
    std::atomic<int> width { 2 };            // the chain / output width, 1 … 64
    std::atomic<bool> toMaster { true };
    std::atomic<int> outChannel { 0 };       // multi-out: first device channel (1 … 128), 0 = none
    std::atomic<int> keyTrack { 0 };         // sidechain source for keyed devices (track uid; 0 = master)
    std::array<std::atomic<bool>, kReturns> sendPre;
    // audio input
    std::atomic<int> inputSource { -2 };     // -2 device input, 0 master (resample), uid = another track
    std::atomic<int> inputChannel { 1 };     // first device input channel (1-based)
    std::atomic<int> inputCount { 2 };
    std::atomic<int> monitor { (int) Monitor::Auto };

    // runtime (audio thread)
    juce::AudioBuffer<float> buf, post, inst;        // chain buffer (width), output (width), the track's own sources (width, at least 2)
    std::vector<DelayLine> align;                    // width lines: the chain output lands at the same time as every other track
    std::vector<DelayLine> direct;                   // multi-out: the direct channels wait for the returns and the master too
    std::vector<DelayLine> instDelay;                // the instrument / clips wait for routed inputs
    int latency = 0, alignDelay = 0, inDelay = 0, arrival = 0, depth = 0, directExtra = 0;
    struct NoteOff { int note; int left; };
    std::array<NoteOff, 96> pending {}; int nPending = 0;
    double anchor = 0, seqAnchor = 0; long long loopOffset = 0; int activePattern = -1; bool silent = true;
    long long lastStepN = -1; bool prevFired = false; bool snapMixer = false;
    double clipFrom = -1, clipTo = -1;   // arrangement: the clip playing (beats); the steps fire only inside it
    NotesPtr noteSrc; CtrlPtr ctrlSrc; double noteAnchor = 0;   // a note clip playing (its notes and controllers, where its beat 0 is)
    std::atomic<int> group { 0 };        // the group (folder + vca) it belongs to; 0 none
    std::atomic<int> timebase { -1 };    // -1 the project's, 0 beats, 1 time
    // frozen: the chain's output rendered to a file and played instead of the instrument, clips and devices (no cpu)
    SamplePtr frozen; juce::File frozenFile; double frozenFromBeat = 0;
    juce::AudioBuffer<float>* freezeTap = nullptr;   // (while freezing: the chain's output, before the fader, is copied here)
    bool isFrozen() const { return frozen != nullptr; }
    // devices that could not be made when the project was opened (a plug-in not installed): kept as they were, saved
    // again as they were, and made when the project opens on a computer that has them
    std::vector<std::shared_ptr<juce::XmlElement>> lostDevices;
    juce::MidiBuffer seqMidi;                         // this span's notes (sequenced before any track is rendered)
    int firstHit = -1; float chokeGain = 1.0f, chokeTarget = 1.0f;
    std::array<juce::uint8, kMaxSteps> flip {}; std::array<float, kMaxSteps> drift {}; long long evoPass = -1; Rng evoRng;   // the evolving copy
    float lastVel = 0, lastRandom = 0; double lastHitPpq = -1e9; float hitEnvT = -1;
    Smooth levelSm, panSm; std::array<Smooth, kReturns> sendSm;
    Rng rng;
    std::array<std::atomic<float>, kMaxWidth> meter;
    std::atomic<int> playStep { -1 }, hits { 0 }, shownPattern { -1 };
    std::atomic<float> showFollow { 0 };
    // midi recording into the steps: the audio thread hands each played note over, already placed on its step
    struct RecNote { bool on = true; int pattern = 0, step = 0, note = 60; float vel = 0.8f, micro = 0.0f; double ppq = 0, stepBeats = 0.25; int kind = 0; float value = 0; bool free = false; };
    juce::AbstractFifo noteFifo { 1024 }; std::array<RecNote, 1024> noteBuf;
    struct Held { int note; int pattern; int step; double ppq, stepBeats; };
    std::vector<Held> held;                           // (message thread) notes down, waiting for their note off
    // recording into a note clip (the arrangement): what was played, at its beat in the song (message thread)
    std::vector<Note> recNotes; std::vector<Ctrl> recCtrl; std::map<int, std::pair<double, float>> recHeld; int recNoteClip = 0;
    // recording (set up on the message thread, written on the audio thread)
    juce::AudioFormatWriter::ThreadedWriter* recWriter = nullptr;
    std::atomic<bool> recActive { false };
    double recStartPpq = 0; juce::int64 recWritten = 0, recDropped = 0; int recChannels = 2; juce::File recFile; int recClipId = 0;
    // takes: where in the file each pass of the loop ended (written by the audio thread at the wrap), the input's latency
    std::array<juce::int64, 512> recWraps {}; std::atomic<int> recWrapCount { 0 }; double recLatency = 0;

    Track();
    bool isReturn() const { return uid < 0; }
    bool isMaster() const { return uid == 0; }
    bool isAudio() const { return kind == TrackKind::Audio; }
    Device* device (int devUid);
    const Device* device (int devUid) const { return const_cast<Track*> (this)->device (devUid); }
    int numDevices() const { return 1 + (instrument ? 1 : 0) + (int) inserts.size(); }
    /** all devices in processing order: instrument, inserts, mixer */
    template <typename F> void forEachDevice (F&& f) { if (instrument) f (*instrument); for (auto& d : inserts) f (*d); f (*mixer); }
    bool muted() const { return mixer->baseValue (MP_MUTE) > 0.5f; }
    PatternPtr patternAt (int i) const { return i >= 0 && i < kPatterns ? patterns[(size_t) i] : nullptr; }
    int outWidth() const;    // what the chain produces (the last device's output width, or the source width)
    int inWidth() const;     // what the first device reads
    int sourceWidth = 2;     // what feeds the chain: instrument / clips (2, or a wider file) and the routes into the track
};

/** what the audio callback brings besides the outputs: the device inputs */
struct HostInfo
{
    const float* const* in = nullptr; int numIn = 0;    // device inputs
    int inputLatency = 0;                                 // samples, for placing recordings
};

/** how a render is written: the file type, word length, rate, normalising and dither (applied in a second pass over a
    32-bit float render, so every option is exact), the true-peak limiter for the mix, and which tracks a stem export
    takes (empty: every track, the returns that have devices, and the master) */
struct ExportOptions
{
    int bits = 24;                 // 16, 24 or 32 (32: float in wav; aiff / flac take 24 instead)
    bool dither = true;            // tpdf dither below 32 bits
    bool limit = false; float ceilingDb = -1.0f;
    bool tail = true;              // one bar more, for the reverbs and echoes to ring out
    int format = 0;                // 0 wav, 1 aiff, 2 flac
    double sampleRate = 0;         // 0: the project's rate
    bool normalise = false; float normaliseDb = -1.0f;   // the loudest sample of each file to this level
    bool loudnessTarget = false; float targetLufs = -14.0f;
    float preGainDb = 0.0f;        // (inside: the mix turned by this before the limiter)   // the file's integrated loudness to this (gain only; with the ceiling, the peaks are limited after)
    std::vector<int> only;         // stems: just these track uids (returns: negative uids, master: 0)
    static const char* extension (int format) { return format == 1 ? ".aif" : format == 2 ? ".flac" : ".wav"; }
};

/** where the 128 output channels go this block: channel pointers (null = not available: folds into the master) */
struct Outs { std::array<float*, kOutChannels> ch {}; };

class Session : private juce::AudioPlayHead
{
public:
    Session();
    ~Session() override;

    juce::SpinLock lock;
    std::vector<std::unique_ptr<Track>> tracks;
    std::vector<std::unique_ptr<Track>> returns;    // up to kReturns
    std::unique_ptr<Track> master;
    std::vector<Track*> order;                      // processing order of tracks and returns (routes first)
    std::unique_ptr<Device> global;   // macros, tempo, swing, master level
    std::array<juce::String, kMacros> macroNames;
    std::shared_ptr<const std::vector<Scene>> scenes;
    std::shared_ptr<const std::vector<SongEntry>> song;
    std::shared_ptr<const std::vector<Marker>> markers;
    std::shared_ptr<const timeline::MeterMap> meter;   // the time signatures (4/4 until changed)
    std::shared_ptr<const std::vector<Group>> groups;   // folders / vcas
    int addGroup (const juce::String& name);
    void editGroups (const std::function<void (std::vector<Group>&)>&);
    const Group* groupOf (int id) const { for (auto& g : *groups) if (g.id == id) return &g; return nullptr; }
    void setTrackGroup (Track&, int groupId);
    /** a note clip from a midi file (its first track with notes), or empty */
    static NotesPtr notesFromMidi (const juce::File&, double& lengthBeats, CtrlPtr* ctrl = nullptr);
    /** a step of the track's patterns, in beats (its rate at this tempo) */
    double stepBeatsOf (const Track&, double bpm) const;
    /** a note clip on an instrument track (its id) */
    int addNoteClip (Track&, double startBar, double bars, std::vector<Note> notes, const juce::String& name = {});
    void setClipGainLine (ClipRef, std::vector<std::pair<double, float>> line);
    void removeGroup (int id);
    double countInFrom = 0;                            // the count-in clicks as the bars it leads into
    std::shared_ptr<const std::vector<LanePtr>> lanes;
    std::shared_ptr<const std::vector<MidiMap>> midiMaps;
    std::shared_ptr<const std::vector<KeyMap>> keyMaps;
    juce::File browseDir;                           // the browser's folder (the music folder when empty)
    juce::String projectName { "untitled" };
    juce::File projectFile;
    /** unsaved changes; every `dirty = true` also counts an edit (the undo history takes a snapshot when the count moves) */
    struct DirtyFlag
    {
        std::atomic<bool> v { false }; std::atomic<int> edits { 0 };
        DirtyFlag& operator= (bool b) { v.store (b); if (b) edits.fetch_add (1); return *this; }
        bool load() const { return v.load(); }
        void markClean() { v.store (false); }
    } dirty;
    std::atomic<int> epoch { 0 };   // counts clear() (new / open / a host's state): the editor rebuilds on a change

    std::atomic<int> mode { (int) PlayMode::Session };
    std::atomic<bool> loopOn { false }; std::atomic<double> loopStart { 0 }, loopEnd { 8 };   // bars
    std::atomic<bool> fill { false }, running { false }, autoWrite { false }, recording { false }, punch { false };
    std::atomic<bool> metronome { false };       // a click on every beat while playing (and always in a count-in)
    std::atomic<int> countInBars { 1 };          // 0, 1 or 2 bars of clicks before recording starts from a stop
    std::atomic<juce::int64> countInLeft { 0 };  // samples of count-in still to go (the transport waits)
    /** the record button: recording starts now when playing, otherwise after the count-in */
    void recordWithCountIn();
    /** the notes played into armed instrument tracks while recording, written into their steps (message thread) */
    int collectRecordedNotes();
    // ---- rules between tracks -----------------------------------------------------------------------------------------------
    std::shared_ptr<const std::vector<Rule>> rules = std::make_shared<const std::vector<Rule>>();
    /** locators: places kept to go back to (the playhead, the view, the loop) */
    struct Locator { bool set = false; juce::String name; double bar = 0, viewFrom = 0, viewTo = 16; bool loop = false; double loopA = 0, loopB = 4; };
    std::array<Locator, 9> locators;
    void setRules (std::vector<Rule>);
    struct RuleState { long long count = 0; int shift = 0; std::array<int, 128> noteShift {}; double lastSrcPpq = -1.0e9; Rng rng; };
    std::array<RuleState, 64> ruleState;
    // ---- grooves, follow actions, midi effects (message thread) ---------------------------------------------------------
    static std::vector<GroovePtr> builtinGrooves();
    static juce::File groovesDir();
    std::vector<GroovePtr> savedGrooves() const;
    bool saveGroove (const Groove&, juce::String& error) const;
    void setGroove (Track&, GroovePtr, float amount);
    /** a groove from a clip (an audio clip's hits, a note clip's notes) or the track's pattern (its micro timing), over its first bars */
    GroovePtr grooveFromClip (ClipRef, juce::String& error) const;
    GroovePtr grooveFromPattern (const Track&, int pattern) const;
    /** the groove written into the pattern's steps (micro timing, velocity), the track's groove then off */
    void commitGroove (Track&, int pattern);
    void setFollow (Track&, int pattern, FollowAction);
    void setMidiFx (Track&, std::vector<MidiFx>);
    /** a moment of a track frozen: its spectrum at the playhead held as an endless pad (a looping clip on a new audio track) */
    Track* spectralFreeze (Track& src, double atBar, double seconds, juce::String& error);
    /** what was played into the arrangement, as its note clip (made at the first note, grown as the recording goes on) */
    void writeRecordedClip (Track&);
    std::atomic<float> microMs { 12.0f };
    std::atomic<bool> multiOut { false };        // produce (everything to the master) or multi-out (tracks on their own channels)
    std::atomic<bool> masterBypass { false };    // bypass the master chain (mixing elsewhere)
    std::atomic<int> masterOut { 1 };            // first device channel of the master
    std::atomic<int> selectedTrack { 0 };        // index into tracks; < 0: -1-r for return r; -100 master
    std::atomic<int> currentScene { -1 };
    std::atomic<int> launchQuant { 1 };          // bars (0 = immediate)
    std::atomic<bool> snap { true };             // timeline edits snap to the grid
    std::atomic<int> gridIndex { 0 };            // the grid (timeline::grids(): 0 adaptive, follows the zoom)
    std::atomic<bool> follow { true };           // the arrangement scrolls with the playhead
    std::array<std::atomic<float>, 128> cc;      // last midi cc values 0..1
    std::atomic<int> lastCc { -1 };              // last cc number received (for learn)
    std::atomic<bool> learning { false };
    // controller buttons → commands (the audio thread hands them to the message thread), and mackie control
    std::shared_ptr<const std::vector<CmdMap>> cmdMaps = std::make_shared<const std::vector<CmdMap>>();
    std::atomic<int> cmdLearning { 0 };          // the command the next button pressed is mapped to (0: none)
    juce::AbstractFifo cmdFifo { 256 }; std::array<int, 256> cmdBuf {};
    std::atomic<bool> mackie { false };          // a mackie control surface: faders, v-pots, buttons and the transport
    std::atomic<int> mackieBank { 0 };           // the first track its eight channels show
    void pushCommand (int c) { int s1, n1, s2, n2; cmdFifo.prepareToWrite (1, s1, n1, s2, n2); if (n1 > 0) { cmdBuf[(size_t) s1] = c; cmdFifo.finishedWrite (1); } }
    /** the commands waiting (message thread) */
    std::vector<int> takeCommands() { std::vector<int> v; int s1, n1, s2, n2; const int r = cmdFifo.getNumReady(); cmdFifo.prepareToRead (r, s1, n1, s2, n2); for (int i = 0; i < n1; ++i) v.push_back (cmdBuf[(size_t) (s1 + i)]); for (int i = 0; i < n2; ++i) v.push_back (cmdBuf[(size_t) (s2 + i)]); cmdFifo.finishedRead (n1 + n2); return v; }
    void setCmdMaps (std::vector<CmdMap> v) { auto p = std::make_shared<const std::vector<CmdMap>> (std::move (v)); { const juce::SpinLock::ScopedLockType sl (lock); cmdMaps = p; } dirty = true; }
    /** a controller's message: a mapped button's command, a learnt one, or mackie control (audio thread) */
    void controllerMessage (const juce::MidiMessage&);
    Target learnTarget;
    std::atomic<int> keyLearning { 0 };          // 0 off, 1 toggle, 2 hold: the next key pressed is mapped to keyLearnTarget
    Target keyLearnTarget;

    // playback position (read by the UI)
    std::atomic<double> playPpq { -1.0 };       // < 0 when stopped
    std::atomic<double> internalPpq { 0.0 };
    std::atomic<float> bpmShown { 124.0f };
    // the engine's load: time spent in a block / the block's duration (smoothed), the highest since the meter was
    // last reset, and how many blocks took longer than their own duration (an overrun: the interface would drop out)
    std::atomic<float> cpu { 0 }, cpuPeak { 0 }, cpuLast { 0 };
    std::atomic<int> overruns { 0 };
    std::atomic<float> simulateLoad { 0 };      // the self-check and the tests: busy-wait this share of every block
    void resetCpuMeter() { cpuPeak.store (0.0f); overruns.store (0); }
    /** one block's measurement into the meter (the engine calls it; public so the tests can feed known loads) */
    void noteLoad (double secondsSpent, int numSamples)
    {
        const float load = (float) (secondsSpent / std::max (1.0e-9, numSamples / sr));
        cpuLast.store (load);
        cpu.store (cpu.load() * 0.9f + load * 0.1f);
        if (load > cpuPeak.load()) cpuPeak.store (load);
        if (load > 1.0f) overruns.fetch_add (1);
    }
    std::atomic<bool> rendering { false };
    std::atomic<int> inputChannels { 0 };       // what the device offers (standalone)

    // plug-in hosting
    juce::AudioPluginFormatManager formats;
    juce::KnownPluginList known;
    juce::File knownFile() const;
    juce::File knownOverride;   // (tests: a list of their own instead of the user's)
    void loadKnown();
    void saveKnown();
    /** scan for VST3 / AU plug-ins (the standard folders, or only `paths`). Every file is opened in a child process (the
        app itself with --scan-plugin), so a plug-in that crashes or hangs cannot take the studio down: it goes on the
        known list's blacklist instead and is skipped from then on. Returns how many files failed this time.
        `progress` gets the file being scanned; returning false stops the scan. */
    int scanPlugins (const juce::FileSearchPath* paths, const std::function<bool (const juce::String&)>& progress = {}, int timeoutMs = 60000);
    /** the program that scans one file (the app; the tests point it at themselves). Empty: scanned in-process */
    static juce::File& scannerExecutable() { static juce::File f; return f; }
    /** the child's side of a scan: one file of one format into an xml list of descriptions; the exit code is 0 on success */
    static int scanOneFile (const juce::String& formatName, const juce::String& fileOrId, const juce::File& out);
    juce::StringArray blacklisted() const { return known.getBlacklistedFiles(); }
    void clearBlacklist() { known.clearBlacklistedFiles(); saveKnown(); }
    static juce::File dataDir();
    juce::File projectDir() const;              // where the project's audio folder lives
    juce::File audioDir() const;

    // ---- structure (message thread) ---------------------------------------------------------------
    Track* addTrack (const juce::String& name = {}, int at = -1, TrackKind kind = TrackKind::Instrument);
    void removeTrack (int index);
    void moveTrack (int from, int to);
    Track* addReturn (const juce::String& name = {});
    void removeReturn (int index);
    Track* trackByUid (int uid);                 // tracks, returns (< 0) and master (0)
    Track* trackAt (int selection);              // the selectedTrack convention
    int indexOf (const Track*) const;
    std::unique_ptr<Device> createDevice (const juce::String& typeId, juce::String* error = nullptr);
    std::unique_ptr<Device> createHosted (const juce::PluginDescription&, juce::String* error = nullptr);
    void setInstrument (Track&, std::unique_ptr<Device>);
    Device* addInsert (Track&, std::unique_ptr<Device>, int at = -1);
    std::unique_ptr<Device> removeDevice (Track&, int devUid);   // the caller retires it (or frees it, with no editor open)
    /** devices and tracks taken out of the project are kept here until the editor has let go of them (its pages
        rebuilt, their windows closed): freeing them at once left sliders attached to freed parameters */
    void retire (std::unique_ptr<Device> d) { if (d) { retiredDevices.push_back (std::move (d)); retirements.fetch_add (1); } }
    void retire (std::unique_ptr<Track> t) { if (t) { retiredTracks.push_back (std::move (t)); retirements.fetch_add (1); } }
    void freeRetired() { retiredDevices.clear(); retiredTracks.clear(); }
    std::atomic<int> retirements { 0 };
    std::vector<std::unique_ptr<Device>> retiredDevices;
    std::vector<std::unique_ptr<Track>> retiredTracks;
    void moveInsert (Track&, int from, int to);
    void setWidth (Track&, int width);
    void negotiate (Track&);                     // device widths along the chain
    bool addRoute (Track& src, Route);           // a route that closes a loop becomes a feedback route (one buffer late, limited)
    bool wouldFeedBack (const Track& src, int dstUid) const { return wouldCycle (src, dstUid); }
    void removeRoute (Track& src, int index);
    void editRoutes (Track& src, const std::function<void (std::vector<Route>&)>&);
    void rebuildLatency();                       // also the processing order and route delays
    int totalLatency() const { return latTotal; }
    /** freeze: the track's chain (its instrument or clips and every device, before the fader) to a file it then plays
        instead, from bar 1 to the end of the project and a bar of tail; unfreeze: live again */
    bool freezeTrack (Track&, juce::String& error);
    /** every marker region (a marker to the next, the last to the end) as its own file in a folder, named by its marker; how many */
    int renderRegions (const juce::File& dir, const ExportOptions&, juce::String& error);
    // ---- range edits: the time selection (the loop region) on some tracks -------------------------------------------------
    /** the range rendered (each track's sound, through its devices) onto new audio tracks under them; the originals' clips in
        the range muted. The new tracks */
    std::vector<Track*> renderInPlace (const std::vector<Track*>&, double fromBar, double toBar, juce::String& error);
    /** the audio clips in the range reversed (cut at its edges; their order inside it mirrored, each one played backwards) */
    void reverseRange (const std::vector<Track*>&, double fromBar, double toBar);
    /** the clips in the range muted (cut at its edges) */
    void silenceRange (const std::vector<Track*>&, double fromBar, double toBar);
    /** clips joined into one: audio clips of a track rendered together (their sound only) into one clip; pattern clips that
        follow on (the same pattern, no gap) into one */
    std::vector<ClipRef> joinClips (const std::vector<ClipRef>&, juce::String& error);
    // ---- what is missing, and finding it --------------------------------------------------------------------------------
    struct Missing { juce::StringArray audio, plugins, frozen; bool empty() const { return audio.isEmpty() && plugins.isEmpty() && frozen.isEmpty(); } };
    Missing missing() const;
    /** looks for the missing audio files (by name) in a folder and every folder in it; loads what it finds. How many */
    int findMissing (const juce::File& folder);
    // ---- track templates: a track (its instrument, devices, mixer, patterns, settings) kept to use again -----------------
    static juce::File trackTemplatesDir();
    bool saveTrackTemplate (const Track&, const juce::String& name, juce::String& error);
    Track* addTrackFromTemplate (const juce::File&, juce::String& error);
    void unfreezeTrack (Track&);
    void setFrozen (Track&, SamplePtr, const juce::File&, double fromBeat);
    /** low latency (for recording and playing in): devices that delay the sound more than this are left out, and the
        compensation shrinks to what is left; off again, everything is back */
    LoudnessMeter loudness;                      // the master's, as it plays (lufs, loudness range, true peak)
    std::atomic<float> exportLufs { LoudnessMeter::kSilent }, exportTruePeak { LoudnessMeter::kSilent };   // the last export's
    std::atomic<bool> lowLatency { false }; int lowLatencyLimit = 64;
    void setLowLatency (bool on) { lowLatency.store (on); rebuildLatency(); dirty = true; }
    /** what a track's own chain delays it by, and what it waits for to line up with the others (samples) */
    int trackLatency (const Track& t) const { return t.latency; }
    int trackAlignDelay (const Track& t) const { return t.alignDelay + t.inDelay; }
    void assignOutputs();                        // multi-out: master on 1 … w, then every track and return on its own channels
    /** "fal:…" (faltung) or "deep:…" (faltung deep): the suite's own devices */
    static bool isInternalType (const juce::String& typeId);
    static juce::StringArray internalInstrumentTypes();
    static juce::StringArray internalEffectTypes();
    static juce::String typeDisplayName (const juce::String& typeId);
    /** every device type the browser offers: internal, studio, hosted (from the known list) */
    struct TypeEntry { juce::String typeId, name, category; bool instrument; };
    std::vector<TypeEntry> deviceTypes() const;

    // ---- pattern / arrangement / automation edits (copy on write) ---------------------------------
    void editPattern (Track&, int index, const std::function<void (Pattern&)>&);
    void setPattern (Track&, int index, PatternPtr);
    void editClips (Track&, const std::function<void (std::vector<Clip>&)>&);
    void setChain (Track&, std::vector<int>);
    /** the scale the pitch lane uses (null: semitones). Steps keep their numbers: they become degrees of the new scale */
    void setScale (Track&, TuningPtr);
    void editMods (Track&, const std::function<void (std::vector<Modulator>&)>&);
    Modulator* findMod (Track&, int id) const;
    int addModulator (Track&, Modulator m);      // returns its id
    void editScenes (const std::function<void (std::vector<Scene>&)>&);
    void editSong (const std::function<void (std::vector<SongEntry>&)>&);
    void editMarkers (const std::function<void (std::vector<Marker>&)>&);
    /** the time signatures: changes at bars, each one signature or a cycle of them */
    void setMeter (std::vector<timeline::MeterChange>);
    const timeline::MeterMap& meterMap() const { return *meter; }
    /** a signature (or a cycle) from a bar on (counted from 0); empty: remove the change there */
    void setMeterAt (int bar, std::vector<timeline::Sig>);
    void editMidiMaps (const std::function<void (std::vector<MidiMap>&)>&);
    void editKeyMaps (const std::function<void (std::vector<KeyMap>&)>&);
    /** a computer key went down or up (message thread): learn, or play the mapped controls. True when the key was used */
    bool keyEvent (int keyCode, bool down);
    void keyLearnStart (const Target& t, bool momentary) { keyLearnTarget = t; keyLearning.store (momentary ? 2 : 1); }
    LanePtr lane (const Target&) const;
    void editLane (const Target&, const std::function<void (AutoLane&)>&);   // creates the lane if needed
    void removeLane (const Target&);
    void recordPoint (const Target&, float v01);
    void beginGesture (const Target&); void endGesture (const Target&);
    bool inGesture (const Target&) const;

    // ---- audio clips and samples --------------------------------------------------------------------
    SamplePtr loadSample (const juce::File&, juce::String* error = nullptr);
    AudioClip* addAudioClip (Track&, const juce::File&, double startBar, juce::String* error = nullptr);
    void editAudioClips (Track&, const std::function<void (std::vector<AudioClip>&)>&);
    void splitClip (Track&, int clipId, double atBar);

    // ---- the arrangement, edited like in any daw (Arrange.cpp). Clips by track uid and id ------------------
    Track* clipTrack (const ClipRef& r) const;
    bool clipSpan (const ClipRef&, double& startBar, double& bars) const;   // false when it is gone
    bool clipMuted (const ClipRef&) const;
    std::vector<ClipRef> allClips() const;
    /** the clips that overlap the bars [from, to) on the tracks given (every track when the list is empty) */
    std::vector<ClipRef> clipsBetween (double fromBar, double toBar, const std::vector<int>& trackUids = {}) const;
    /** move clips by some bars (none before the start) */
    void moveClips (const std::vector<ClipRef>&, double deltaBars);
    /** cut clips at a bar; returns the right-hand halves */
    std::vector<ClipRef> splitClips (const std::vector<ClipRef>&, double atBar);
    /** an audio clip cut into clips: 0 at its hits, 1 every `step` bars (the grid), 2 into `n` equal parts, 3 at its warp
        markers. The pieces (in order) */
    std::vector<ClipRef> sliceClip (ClipRef, int how, double step, int n);
    /** a clip's spectral edits rendered: the original through an stft, every bin of every frame turned by the boxes it is in,
        back to a file the clip then plays (no edits: the original again) */
    bool applySpectral (ClipRef, std::vector<AudioClip::SpecEdit> edits, juce::String& error);
    /** an audio clip's file in a sampler on a new instrument track, sliced at its hits, a step a slice in order */
    Track* clipToSampler (ClipRef, juce::String& error);
    /** move a clip's start, its content staying where it is (trimming or extending from the left) */
    void trimClipStart (const ClipRef&, double newStartBar);
    void setClipLength (const ClipRef&, double bars);
    /** copies right after the clips (as a block); returns the copies */
    std::vector<ClipRef> duplicateClips (const std::vector<ClipRef>&);
    void deleteClips (const std::vector<ClipRef>&);
    void setClipsMuted (const std::vector<ClipRef>&, bool muted);
    /** a take plays: the takes of its group that overlap it go quiet (comping: split the takes, choose one a part) */
    void chooseTake (const ClipRef&);
    /** the takes stacked with a clip (its group, overlapping it), take order */
    std::vector<ClipRef> takesOf (const ClipRef&) const;
    /** clips' names and colours (0: the track's) */
    void setClipName (const ClipRef&, const juce::String&);
    void setClipColour (const std::vector<ClipRef>&, juce::uint32);
    struct ClipBoard
    {
        struct Item { int track = 0, row = 0; bool audio = false; Clip clip; AudioClip aclip; };
        double startBar = 0, endBar = 0; std::vector<Item> items;
        bool empty() const { return items.empty(); }
    };
    ClipBoard copyClips (const std::vector<ClipRef>&) const;
    /** paste with the first clip at a bar: onto the tracks they came from, or, given a track, the topmost row lands
        there and the others keep their distance below it (a clip lands only on a track of its kind) */
    std::vector<ClipRef> pasteClips (const ClipBoard&, double atBar, Track* toTrack = nullptr);
    /** empty bars at a position: clips across it are cut, everything after it (clips, automation, markers, the
        loop) moves later */
    void insertTime (double atBar, double bars);
    /** remove the bars [from, to): clips across the edges are cut, everything after moves earlier */
    void deleteTime (double fromBar, double toBar);
    /** seconds from the start to a beat and back, following the tempo lane when there is one */
    double secondsAt (double beat) const;
    double beatAt (double seconds) const;
    /** the tempo lane changed: its table again (message thread; every place that swaps `lanes` calls it) */
    void tempoChanged();
    // ---- rulers and timebases (like logic / pro tools' main and secondary rulers, reaper's timebase) ------------------
    std::atomic<int> rulerMain { 0 }, rulerSub { 1 };   // timeline::RulerFormat
    std::atomic<float> timecodeFps { 25.0f };
    std::atomic<int> timeGridIndex { 0 };              // the grid when the main ruler counts time
    std::atomic<int> timebase { 0 };                   // the project's: 0 beats, 1 time
    bool timeRuler() const { return rulerMain.load() != timeline::RULER_BARS; }
    /** what a clip is locked to: true = its seconds */
    bool clipIsTime (const Track& t, int clipTimebase) const { const int c = clipTimebase >= 0 ? clipTimebase : t.timebase.load() >= 0 ? t.timebase.load() : timebase.load(); return c == 1; }
    /** a position in the main / second ruler's format */
    juce::String formatRuler (int format, double beat) const;
    /** when the tempo map changed: everything set to time moves (in beats) so it stays at its seconds. Message thread;
        cheap when nothing changed (the editor calls it every tick) */
    void retime();
    struct TempoKey { const void* table = nullptr; double bpm = 0; double secondsAt (double beat) const; std::shared_ptr<const TempoTable> keep; };
    TempoKey lastTempo; bool inRetime = false;
    std::vector<std::vector<std::unique_ptr<ClipState>>> retiredClipStates;
    std::shared_ptr<const TempoTable> tempoTable; std::atomic<int> tempoVersion { 1 };
    /** an audio clip's source position (seconds from its offset) at an output time (samples since the clip started), and back */
    struct ClipTime
    {
        const Session* s = nullptr; const AudioClip* c = nullptr; int mode = 0; double sr = 48000, stretch = 1, ratio = 1, srcAvail = 0, beats = 4, beat0 = 0, sec0 = 0;
        double beatOf (double out) const { return s->beatAt (sec0 + out / sr) - beat0; }
        double outOf (double beat) const { return (s->secondsAt (beat0 + beat) - sec0) * sr; }
        double srcAt (double out) const;
        double outAt (double src) const;
    };
    ClipTime clipTime (const AudioClip&, double fileRate) const;
    /** a warp-marker clip: the source second at a beat of the clip, and the beat of a source second */
    static double warpSrc (const AudioClip&, double beat, double beats, double srcAvail);
    static double warpBeat (const AudioClip&, double src, double beats, double srcAvail);
    juce::File collectSample (const juce::File&);   // copy into the project's audio folder
    /** every file the project uses from outside its folder copied into its audio folder, and used from there: audio clips
        (and their originals), frozen files, the samplers', granular's and tape loops' samples. How many were copied */
    int collectAll (juce::String& error);
    /** a copy of a track (its devices, mixer, patterns, clips, settings) under it */
    Track* duplicateTrack (Track&, juce::String& error);
    // recording
    void startRecording();                           // arms the writers for armed audio tracks; recording follows play
    void stopRecording();                            // finishes the clips
    /** capture a jam: a new audio track that records the master from now until stopRecording (the take is cut up afterwards) */
    Track* captureJam();
    /** write what a track's evolving copy has drifted to into its pattern, and start the drift again from there */
    void freezeEvolution (Track&);
    bool isRecording() const { return recording.load(); }
    std::unique_ptr<juce::TimeSliceThread> writerThread;
    /** render the whole project (or the loop) offline into a new audio track: "resample project" */
    Track* renderProjectToTrack (double fromBar, double toBar, bool preMaster, juce::String& error);
    /** render one track's output offline into a new audio track */
    Track* renderTrackToTrack (Track& src, double fromBar, double toBar, juce::String& error);
    /** render one track's output offline and load it into a sampler on a new instrument track (sliced on its transients) */
    Track* renderTrackToSampler (Track& src, double fromBar, double toBar, juce::String& error);
    /** the bars a render covers when nothing else is said: the loop when it is on, otherwise the project */
    void renderRange (double& fromBar, double& toBar) const;
    /** audition a file through the main output (the browser); stopPreview ends it */
    bool preview (const juce::File&, juce::String* error = nullptr);
    void stopPreview();
    bool previewing() const { return previewOn.load(); }
    /** the suite's own plug-ins that are installed next to it (Partials, Cloudfin, ConvoSolution …): offered without a scan */
    static juce::Array<juce::File> suitePlugins();

    // ---- transport ---------------------------------------------------------------------------------
    void play(); void stop(); void togglePlay();
    void locate (double bar);
    double currentBar() const { const double p = playPpq.load(); return (p < 0 ? internalPpq.load() : p) / 4.0; }
    void launch (Track&, int p);
    void launchScene (int scene);
    void stopTrack (Track&);
    void setMacro (int i, float v) { global->setBase (GP_MACRO1 + i, v); }
    float macroValue (int i) const { return global->finalValue (GP_MACRO1 + i); }
    float tempo() const { return tempoFromNorm (global->finalValue (GP_TEMPO)); }
    void setTempo (float bpm) { global->setBase (GP_TEMPO, tempoToNorm (bpm)); if (! inRetime) { inRetime = true; retime(); inRetime = false; } }
    float swing() const { return swingFromNorm (global->finalValue (GP_SWING)); }
    double songBars() const;
    double arrangementBars() const;
    double projectBars() const;                  // by mode: song, arrangement, or the loop

    // ---- targets -----------------------------------------------------------------------------------
    Device* resolve (const Target&);
    Track* trackOf (const Target& t) { return trackByUid (t.track); }
    juce::String targetName (const Target&) const;
    Target targetFor (const Track& t, const Device& d, int param) const { return { t.uid, d.uid, param }; }
    void midiLearnStart (const Target& t) { learnTarget = t; lastCc.store (-1); learning.store (true); }
    void midiLearnCancel() { learning.store (false); }
    bool midiLearnPoll();   // message thread: true when a cc arrived and the map was made

    // ---- audio -------------------------------------------------------------------------------------
    void prepare (double sampleRate, int blockSize);
    void releaseResources();
    /** one block: live midi in, device inputs in `h`, the output channels in `outs` (already cleared), `numSamples` */
    void process (juce::MidiBuffer& midi, const HostInfo& h, const Outs& outs, int numSamples);
    double sampleRate() const { return sr; }
    int blockSize() const { return bs; }
    void panic();

    // ---- export (message thread; the engine is taken over while it runs) --------------------------
    bool renderStems (const juce::File& dir, double fromBar, double toBar, const std::function<bool (float)>& progress, juce::String& error, ExportOptions = {});
    bool renderMaster (const juce::File& file, double fromBar, double toBar, const std::function<bool (float)>& progress, juce::String& error, ExportOptions = {}, bool preMaster = false);
    bool exportMidi (const juce::File& file, double fromBar, double toBar, juce::String& error);

    // ---- state -------------------------------------------------------------------------------------
    std::unique_ptr<juce::XmlElement> save() const;
    bool load (const juce::XmlElement& e, juce::String* error = nullptr) { const bool ok = loadImpl (e, error); tempoSettled(); if (onReplaced) onReplaced(); return ok; }
    /** after load / newFromTemplate replaced every track: views that hold tracks or devices rebuild (message thread) */
    std::function<void()> onReplaced;
    void clear();
    void newFromTemplate (int which) { newFromTemplateImpl (which); tempoSettled(); if (onReplaced) onReplaced(); }
    /** the tempo map as it is now is where positions in time are counted from (after opening a project) */
    void tempoSettled() { TempoKey k; k.keep = tempoTable; k.table = tempoTable.get(); k.bpm = tempo(); lastTempo = k; }
    static juce::StringArray templateNames();
    void loadTrackXml (Track&, const juce::XmlElement&, juce::StringArray& problems);
    bool loadingDeepSuite = false;   // loading a project saved by the former faltung deep studio (its "fal:" ids were the deep devices)

private:
    bool loadImpl (const juce::XmlElement&, juce::String* error);
    void newFromTemplateImpl (int which);
    juce::Optional<juce::AudioPlayHead::PositionInfo> getPosition() const override;
    double sr = 48000; int bs = 512;
    juce::int64 countInTotal = 0; int clickAge = -1; float clickHz = 1000.0f; double clickPh = 0;
    /** the metronome: a short tone on every beat that falls inside [beat0, beat0 + n / samplesPerBeat), the bar's
        first beat higher, into the main pair */
    void clicks (const Outs&, int n, double beat0, double samplesPerBeat);
    int latTotal = 0, latTracks = 0, latReturns = 0, latMaster = 0;
    double headPpq = 0, headBpm = 124; bool headPlaying = false;
    juce::MidiBuffer scratchMidi, emptyMidi;
    std::vector<Target> gestures; mutable juce::CriticalSection gestureLock; double lastRecorded = 0;
    std::atomic<bool> panicFlag { false }, relocate { false };
    int nextUid = 1, nextClipId = 1, nextModId = 1, nextTakeGroup = 1;
    bool prepared = false, wasPlaying = false; double expectedPpq = 0;
    std::map<juce::String, std::weak_ptr<const Sample>> sampleCache;
    juce::AudioFormatManager audioFormats;
    std::vector<std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter>> recWriters;
    std::vector<std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter>> oldWriters;
    juce::AudioBuffer<float> recScratch;

    void renderSpan (int n, double ppq0, double bpm, const Outs& outs, juce::MidiBuffer& live, bool playing, const HostInfo& h);
    void resolveTrack (Track&, int index, double ppq0);
    void modulate (Track&, double ppq0, int n, double bpm);
    void sequence (Track&, double ppq0, double ppq1, double spb, double bpm, juce::MidiBuffer& out);
    void midiEffects (Track&, double ppq0, int n, double spb, juce::MidiBuffer& io, bool playing);
    void applyRules (int n, double ppq0, double spb, bool playing);
public:
    void releaseClipAutomation();
    juce::File renderTrackFile (Track& src, double fromBar, double toBar, juce::String& error, bool sourcesOnly = false);
private:
    void renderTrack (Track&, int n, double ppq0, double bpm, const float* macros, bool anySolo, const Outs& outs, juce::MidiBuffer& midi, const HostInfo& h, bool playing);
    void playClips (Track&, int n, double ppq0, double bpm, bool playing);
    void automate (double ppq);
    void applyLocks (Track&, const Pattern&, int stepIndex, double eventPpq, double stepBeats);
    void prepareTrack (Track&);
    void sizeBuffers (Track&);
    bool wouldCycle (const Track& src, int dstUid) const;
    juce::String uniqueTrackName (const juce::String& base) const;
    static juce::uint32 trackColour (int i);
    void finishRecordings();

    std::shared_ptr<Preview> previewNow, previewOld; std::atomic<bool> previewOn { false };
    void resetForOffline();
    void recomputeIds();
    double grainOffset (ClipState*, const AudioClip&, int k, const ClipTime&, double fileRate);
    JUCE_DECLARE_NON_COPYABLE (Session)
};

/** tempo-synced lfo value 0..1 for a shape, phase and the per-cycle random */
float lfoValue (int shape, float ph, float sh, float shPrev, float pw);
/** transient positions of a sample (energy rise), in samples */
std::vector<int> detectOnsets (const juce::AudioBuffer<float>& b, double rate);
} // namespace fal::daw
