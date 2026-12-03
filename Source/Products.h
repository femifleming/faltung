#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "dsp/Voice.h"
#include "dsp/Fx.h"
#include <map>

namespace fal
{
enum class Pid { kt1, kt2, bd1, sd2, rm3, hh4, cp6, pc7, cl8, tm9, mc3, dl4, rv5, sw6, fl7, gl8, wb1, ms0 };
constexpr int kNumProducts = 18;

enum class Kind { Machine, Module, Effect, Synth };
enum class Style { Snd, Fell, Oval, Stdio };

/** "deep": the faltung deep flavour of a product (deep house names, kit, presets, drawn as faltung's dark mode).
    Since 1.5.0 every plug-in carries both flavours and switches at run time with its DEEP button (the "deep" parameter);
    sndstudio picks the flavour per device. ms0 has no deep flavour. */
inline bool hasDeep (Pid p) { return p != Pid::ms0; }
/** the plug-ins' DEEP switch (a host parameter, after the faltung parameters) */
inline const char* deepSwitchId() { return "deep"; }
/** the id of a parameter's deep twin in a switchable plug-in: "cutoff" -> "deep_cutoff" */
inline juce::String deepTwinId (const juce::String& id) { return "deep_" + id; }

struct ProductInfo
{
    Pid id;
    const char* code;    // "kt1"
    const char* name;    // "kit"
    const char* blurb;   // one line
    Kind kind;
    Style style;
    juce::uint32 ground; // colour field
    juce::uint32 accent; // second colour (strips / lines)
    VType vtype;         // modules
    int w, h;
};

/** deep: the faltung deep flavour of the product (its names, kit, presets and dark colours) */
const ProductInfo& info (Pid p, bool deep = false);
inline const ProductInfo& info (int i, bool deep = false) { return info ((Pid) i, deep); }

// kit voices --------------------------------------------------------------------------------------
constexpr int kKitVoices = 8;
struct KitVoiceInfo { const char* id; VType type; juce::uint32 colour; int defaultNote; };
const KitVoiceInfo& kitVoice (int v, bool deep = false);
/** what a kit voice is called, e.g. "kick", "closed hat" */
const char* kitVoiceName (int v, bool deep = false);
/** the starting sound of a kit voice (differs per voice in the deep kit, where three voices share the hat engine) */
VoiceParams kitDefaultVoice (int v, bool deep = false);

/** parameter layout for a product in one flavour (sndstudio's devices, which pick theirs per device) */
juce::AudioProcessorValueTreeState::ParameterLayout makeLayout (Pid p, bool deep = false);
/** the plug-ins' layout (1.5.0): the faltung parameters (ids, order and defaults as before), then the DEEP switch, then
    the deep flavour's own set of every parameter (ids "deep_…", names "deep …", defaults = its first deep preset), so
    each flavour keeps its own sound and switching is instant, automatable and saved with the session */
juce::AudioProcessorValueTreeState::ParameterLayout makeSwitchableLayout (Pid p);
/** a flavour's parameter defaults as its layout has them (plain values, by id): what a preset resets the rest to */
std::map<juce::String, float> layoutDefaults (Pid p, bool deep);
/** the parameters both flavours share in a switchable plug-in (routing, not sound): no deep twin */
bool sharedBetweenFlavours (const juce::String& id);

/** text for a voice slot value, e.g. "412 hz" */
juce::String slotText (VType t, int slot, float v);

/** factory presets: name + (param id → plain value) */
struct Preset { juce::String name; std::vector<std::pair<juce::String, float>> values; juce::String pattern; };
const std::vector<Preset>& presets (Pid p, bool deep = false);

/** default slot values for each type (the "init" sound) */
const VoiceParams& defaultVoice (VType t);

juce::String kitPrefix (int v);  // "v1_"

/** sndstudio, the daw (Source/daw): registered here so its name and colours live with the other products */
struct StudioInfo { const char* code; const char* name; const char* blurb; juce::uint32 ground, accent; int w, h; };
const StudioInfo& studioInfo();
} // namespace fal
