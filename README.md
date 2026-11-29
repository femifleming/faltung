<p align="center"><img src="docs/icon.png" width="128" alt="faltung icon"></p>

# faltung

**Install:** `brew tap femifleming/tap && brew install --cask femifleming/tap/faltung` (macOS) — or download
`faltung-macOS.zip`, `faltung-Windows.zip` or `faltung-Linux.tar.gz` from the
[releases](https://github.com/femifleming/faltung/releases). Partials alone: `brew install --cask femifleming/tap/partials`; Cloudfin alone: `brew install --cask femifleming/tap/cloudfin`; putz (the Mac cleaner): `brew install --cask femifleming/tap/putz`; umleitung (routing, recording, the system eq): `brew install --cask femifleming/tap/umleitung`.
ConvoSolution, ObliqSound and ObliqSonic come with the faltung cask and zips (their old casks and repositories are retired); ConvoSolution's full response library, `ConvoSolution-IRs.zip` (140 spaces, CC BY / CC BY-SA), is a separate download on the releases page: unpack it into `Music/ConvoSolution`.

**Manuals:** [faltung Manual.pdf](docs/manual/faltung%20Manual.pdf) (ballonwinkel and ballonpaleis included) · [sndstudio Manual.pdf](docs/manual/sndstudio%20Manual.pdf) · [ms0 master Manual.pdf](docs/manual/ms0%20master%20Manual.pdf) · [Partials Manual.pdf](partials/docs/manual/manual.pdf) · [Cloudfin Manual.pdf](cloudfin/docs/manual/Cloudfin%20Manual.pdf) · [convosolution Manual.pdf](convosolution/docs/manual/convosolution%20Manual.pdf) · [obliqsound Manual.pdf](obliqsound/docs/manual/obliqsound%20Manual.pdf) (ObliqSound and ObliqSonic) · [faltung deep Manual.pdf](docs/manual-deep/faltung%20deep%20Manual.pdf) (also in every download).

**Two suites, one repository:** *faltung* (minimal / microhouse, below) and *faltung deep* (deep house, drawn as faltung's dark mode, [further down](#faltung-deep)).
`brew install --cask femifleming/tap/faltung-deep`, or `faltung-deep-macOS.zip`, `faltung-deep-Windows.zip`, `faltung-deep-Linux.tar.gz` from the releases. They install side by side.

Drums and processes for minimal / microhouse, after the 2000–2015 sound of Perlon, [a:rpia:r],
Villalobos and the Romanian scene. Twenty-three plug-ins: two drum machines, eight single drum modules,
six effects, a bass synth, a linear-phase mastering bus, Partials, an additive synthesizer with image resynthesis, Cloudfin, a floating multi-effect,
convosolution, a dual convolution reverb, and obliqsound with its Ambisonics twin obliqsonic, a polyphonic synth and field-recording instrument.
Every drum module uses the same synthesis code as the kit, so a sound moves between them unchanged.

The look follows the sleeves of that era: Mark Fell's flat colour fields with wireframe solids, snd's
folded pastel strips, Oval's coloured lines, stdio's pale chevrons and tracklists. The pictures are
drawn from the parameters and move as you change them.

Formats: VST3, AU, VST2 and standalone on macOS; VST3, VST2 and standalone on Windows; VST3, LV2, VST2
and standalone on Linux. (ObliqSound and ObliqSonic on Windows and Linux keep an `ObliqSound Resources` / `ObliqSonic Resources` folder beside the program and the VST2: move them together.)

## The plug-ins

| | name | what it is |
|---|---|---|
| **kt1** | kit | 8 synthesized voices (bd1 sd2 rm3 hh4 oh5 cp6 pc7 cl8) with a 16-step sequencer: microtiming per step, per-track shift, probability, ratchets, per-track length (polymeter), 8 patterns, swing. 8 extra stereo outputs. |
| **kt2** | loop | loop slicer + sequencer. Drop in a break, cut it into 4–32 slices (grid or detected hits), sequence the slices, reverse, re-pitch, gate. Per step: pitch (`step 1 pitch` … `step 16 pitch`, ±24 st), microtiming, ratchet 1–4 with a curve (AERIA's: the hits crowd in or spread out), probability; pattern length 1–16 (click a step number); a clock curve over the loop (accel / decel / arch / bulge / wave / rand). Loop follows the tempo. Starts with a break made from kt1. |
| **bd1** | kick | tok, thud, 909, sine. Pitch sweep, click, sub, wooden "tok" overtone, drive. |
| **sd2** | snare | tuned modes + wires, fm crack, brush, 808. |
| **rm3** | rim | modal rim / wood / tok / metal with mallet hardness. |
| **hh4** | hats | six-square 808 metal, noise, ring (fm), tick. Closed / open with choke. |
| **cp6** | clap | burst-train clap, finger snap, room clap, tight. |
| **pc7** | perc | membranes (conga, bongo), bell, glass. |
| **cl8** | click | ticks, pops, dust, blips: the "micro" in microhouse. |
| **tm9** | tom | toms, minimal blips, fm toms, low toms. |
| **mc3** | micro | live micro-sampling of its input: stutter cuts, scattered grains, clicks made from the input, synced to the host — or free-running: the last entry of *rate* is **free**, and *free rate* (0.5–200 Hz) sets the grid on its own. |
| **dl4** | dub | tape / bbd echo with the filters and saturation inside the feedback loop, wow and flutter, ping-pong, freeze. |
| **rv5** | room | 8-line feedback delay network: room, plate, air, chamber, with a tail gate. |
| **sw6** | swing | moves the audio itself onto a groove: every 16th is read from a delay line with its own offset. Templates, 16 per-step offsets, humanize, accents, and *learn groove* from a playing loop. 70 ms latency, reported to the host. |
| **fl7** | filter | 3-band DJ isolator (Linkwitz-Riley, kills) + resonant one-knob lp/hp sweep with drive and a synced lfo. |
| **gl8** | glue | bus compressor (soft knee, sidechain hp, program-dependent auto release) + tape (bias, head bump, hf loss). |
| **ms0** | master | mastering bus for microhouse and dense experimental / electroacoustic work: linear-phase eq (8 bands + hp / lp, each stereo, mid or side), 2 linear-phase dynamic eq bands (drawn in the analyser as the bells they really have: range dashed, what they do now filled, a bar for the -3 db width with its edge frequencies; drag for frequency / range, shift for fine, alt-drag or wheel for q, read-outs to a tenth of a hertz), linear-phase 4-band split with gentle compression and per-band width (sub mono), air, 2× oversampled saturation with focus, parallel ambience, glue, true-peak limiter with its own meter (VU with the 300 ms needle against a reference level you choose, true peak with hold, gain reduction, in and out, left and right), dither; every value can be typed (`1.2k`, `2k5`, `a4`, `-4.5`); BS.1770 loudness, true peak, correlation, mid / side analyser with draggable eq points, an imager (polar sample / polar level / lissajous) and level-matched compare. ~190 ms latency (reported). 9 presets. Own manual. |
| **Partials** | partials | additive / subtractive synthesizer: 516 partials per voice, harmonizer, prism, blur, unison, two filters, phaser, image and sound resynthesis, articulation envelopes, effects. Its own manual and history live in [partials/](partials). |
| **Cloudfin** | cloudfin | floating multi-effect: spectral smear, scale-locked pitch, formant, grains, just-intonation delay, reverb and compander in any order (drag the folded strips), a feedback loop, a random drift on every control, a hydrophone recording, gravity (the clouds fall into the sea, the sea sloshes in the sound), day / dusk / night. Oval line clouds, mirrored. Its own manual and history live in [cloudfin/](cloudfin). |
| **ConvoSolution** | convosolution | dual true-stereo convolution reverb after the Tasty Chips ECR+: two convolvers (a / b) with crossfade, each with its own response, position, attack / release, pitch (±2 octaves), predelay, high-pass and width; eight built-in responses and a library folder (the 140-space pack `ConvoSolution-IRs.zip` is on the releases page); recording of your own responses; three lfos (sine, triangle, saw, square, random, drift, lorenz, rössler, boid flock) into an 11-destination matrix; zero latency. A slate-blue field with the response as a thin wireframe and the matrix as skewed chips. Its own manual and history live in [convosolution/](convosolution). |
| **ObliqSound** | obliqsound | polyphonic synthesizer and field-recording instrument (grown out of the Kia instrument): 16 voices, virtual-analogue stack, polygonal oscillator, 128-partial additive oscillator, dual morphing filter (lp > bp > hp > notch > comb), a sampler of nature scenes and 18 field recordings with drifting loop points, a Synthi-style pin matrix (22 sources × 36 destinations), boid and Lorenz swarm modulation. SuperCollider's server, embedded. A sage field with skewed sliders, folded-strip pages and a chip matrix. Its own manual and history live in [obliqsound/](obliqsound). |
| **ObliqSonic** | obliqsonic | ObliqSound as a sound source for third-order Ambisonics (16 channels, ACN / SN3D, for the IEM and SPARTA decoders): every voice, six copies of the field recording, the effects and the nature bed are points that fly on a flock, Lorenz attractors or gravity wells, with Doppler, distance and air; a space page with a thin wireframe sphere. Same manual as ObliqSound. |
| **ballonwinkel** | ballonwinkel | the faltung-series twin of Pinkie Pie's Balloon Shop (which carries on as it is, in its own repository): the same multi-effect and every one of its controls, played as balloons. Spectral smear / freeze / tilt, a scale-locked pitch shifter with feedback, a granulator (a shape you draw), a reverb, main feedback, the stutter and eleven more effects from the store in any order, a pop pump, sounds caught in balloons, helium, ten weather switches and a rainbow, and the sonic boom. A rose field; the balloons are faceted wire solids that fill with colour to their value; a sliders page. Stereo (1 > 1, 1 > 2, 2 > 1, 2 > 2). |
| **ballonpaleis** | ballonpaleis | the faltung-series twin of Pinkie Pie's Balloon Palace (which carries on as it is): ballonwinkel inside a sphere, as an Ambisonics encoder from 1st to 7th order (4 to 64 channels, ACN / SN3D): up to 16 grains fly on 20 flights (orbit, Lorenz, flock, Leitner's lines and Soundcube, Xenakis's sonotron, gas, Nomos …) with distance, doppler and a 64-line reverb; an energy map. A deep plum field with the sphere as a thin wireframe. In REAPER the VST2 carries all 64 channels and the AU 16; the VST3 opens there in stereo, as the original's does. |
| **putz** | putz | a Mac cleaner in the faltung look (an application, macOS 14+, Apple silicon; no plug-in): health, cleaning (about 80 rules: system and browser caches, developer caches, Electron apps, Ableton crash dumps and old Live preferences), uninstall with leftovers and same-name plug-ins, startup items, disk map, duplicates (SHA-256), orphaned leftovers, tune-ups. Every removal goes through one safety check; it follows the Mac's dark mode into the deep look. Source and build in [putz/](putz). |
| **umleitung** | umleitung | route, process and record the Mac's sound, in the faltung look (an application, macOS 14.2+, Apple silicon): sessions of blocks like Audio Hijack (apps, the whole Mac, input devices; volume, graphic / parametric eq, your VST3 / AU plug-ins, a channel matrix, delay, leveler, gate, limiter; any device, a recorder writing wav / aiff / flac with any number of channels, meters); virtual devices like Loopback (its own driver, 1–256 channels each); a hi-fi system eq like eqMac (exact minimum- or linear-phase filters, 10 / 31 bands, parametric to the hundredth, room-correction imports from REW / Equalizer APO / AutoEQ, speaker trim, delay and polarity); meters for everything (vu, loudness, spectrum, spectrogram, stereo field, scope). Source and build in [umleitung/](umleitung). |
| **sndstudio** | studio | the daw, a standalone application (no plug-in versions): see [sndstudio](#sndstudio) below. |
| **wb1** | wub | dubstep / neuro bass synth, after DMZ, Hench, Skream, Rusko, Noisa, Current Value, Billain. Two oscillators (sine to saw to square to "hard", up to 7-voice unison, b phase-modulates a), clean sub, noise; lp24/lp12/bp/hp/notch filter with drive; formant filter (a e i o u, the "yoy"); comb tuned to the note; 6 distortions (pre or post filter); host-synced wobble with sine, wow, yoy, ramps, square, random, routable to cutoff, vowel, fm, drive, pitch, volume, comb; mod envelope; mono / legato / glide; mod wheel to wobble depth or rate; 3-band "ott" compression; mono below 140 Hz. Runs at 2× oversampling. 10 presets (sub wob, square pump, wow, yoy, sub pressure, reese, fm growl, neuro growl, talk box, neuro stab). |

## sndstudio

A whole studio made from both suites, for producing full-length microhouse / rominimal and deep house tracks: the faltung and the
faltung deep devices side by side in one application. **A standalone application only** (no VST3 / AU / VST2 / LV2 versions): its own audio engine drives the interface you
choose, with up to **128 output channels**, so in *multi-out* every track, return and the master can also go out on its own
channels — to an interface, or through a loopback device such as BlackHole into Ableton (or any other DAW) to be mixed there.

- **tracks**: any number of instrument tracks (every faltung drum engine, wb1 / sb1, the studio's own devices, and hosted VST3 / AU
  instruments), audio tracks (drag files onto the timeline; clips with gain, fades, reverse, repitch, transient-preserving stretch,
  warp to tempo; recording from any input, resampling of the master or any track), up to eight returns, a master; per track an insert
  chain (faltung effects, studio devices, hosted plug-ins), eight sends (pre / post), pan, level, mute, solo, an output channel, a
  width of 1 … 64 channels, routes into other tracks (spatial audio and ambisonics: a stereo clip into a 16-channel encoder track,
  routed over 16 channels to a 24-channel decoder, the master at 24 channels).
- **sequencer**: 64 patterns of up to 64 steps per track; per step velocity, pitch, chance, ratchet 1–8, micro-timing, length,
  18 conditions (1:2 … 8:8, fill, first, prev), four parameter locks on any parameter with slides between them; per track length,
  speed (x1/4 … x8), a free clock in ms, swing, shift, chance, root note, pattern chains; tools: euclid, rotate, reverse, mutate,
  humanise, random, markov, rewrite, double, copy / paste.
- **arrangement**: scenes (launch quantised), song mode (scenes × bars), a timeline of pattern and audio clips, loop region,
  markers, automation lanes on any parameter (linear / curved, drawn or recorded) — sends, mutes, macros, tempo, swing included.
- **modulation**: any control, right-click → *map a modulator*: lfo (12 shapes incl. s&h, drift, pulse, mpc shuffle), random
  gates, slewed random, envelope, follower, steps, chaos, macros, velocity, midi cc; synced or free (hz), bipolar / up / down,
  slew; a modulator can drive another's rate; 8 macros; midi learn on anything.
- **mixer**: strips with multichannel meters, the output map (*produce*: everything to the stereo master; *multi-out*: every
  track on its own channels — *assign all* lays them out consecutively), the master width (2 … 64), the ms0 chain on the master
  with *bypass* (master in Ableton instead).
- **studio devices**: strip, transient, sidechain (keyed from any track, duck / pump shapes), colour, stereo, throw (dub send delay
  with throw and hold), spring (with freeze), vinyl, repeat (buffer glitch), grain, multiband, clip, noise bed, tone (precision
  generator), data (byte bursts), fm perc, sampler (one-shots, loops, slices to steps).
- **files**: `.fstudio` projects (xml), autosave, templates (microhouse / deep house starter, dub, long form, multi-out); export of
  the mix, the mix before the master chain, stems of every track or of the tracks you choose, the whole project, the loop / time
  selection or any bars, as wav / aiff / flac at 16 / 24 / 32-bit float and 44.1 – 96 khz, normalised, dithered, a true-peak limiter
  for the mix; a spatial master (16, 24 … 64 channels) as one multichannel file; midi export; resample to a new track.
- **audio and midi**: the interface, its inputs and outputs, sample rate and buffer, midi inputs and a midi clock out, in *audio → audio and midi settings*.
- **production**: undo / redo of every edit (cmd+z / cmd+shift+z), autosave every minute with crash recovery, a cpu meter in the
  corner (load, peak, overruns); recording of audio and of notes from a midi keyboard into the steps (nearest step, pitch, velocity,
  timing as micro, held length; overdub, punch, a count-in that ends on the downbeat, a metronome).
- **notes without a piano roll**: the pitch lane under the steps (click, or draw a contour that snaps to the scale), scales per track
  (13 built in, or any Scala `.scl` tuning, Colundi sets included; degrees between the keys as a pitch bend), patterns typed as text,
  additive / subtractive figures chained (1, 1 2, 1 2 3 …), parts drifting out of phase, chance / euclid / ratios / mutate, sieves
  and stochastic clouds, micro-loops in the sampler (a sliver shorter than a beat, in ms or a 16th to a 256th note).
- **your plug-ins**: VST3 / AU scanned in separate processes (one that crashes is blacklisted, sndstudio carries on), instruments and
  effects on any track, return or the master at any width, their windows, automation, modulators and locks on their parameters,
  their state in the project, their latency compensated.

The way into another program: a loopback device such as *BlackHole 128ch* as the output, *multi-out* and *assign all outputs*
in the mixer, then one audio track per channel pair there (Live, Logic, REAPER …). sndstudio is not a copy of other daws: it is built
from the techniques of the artists named in [docs/daw-research.md](docs/daw-research.md), with no piano roll and nothing for live
performance beyond what production needs.

## faltung deep

The deep house twin: the same engines, retuned and re-preset for warm, swung house — round kicks, wooden
rims, soft room claps, shakers and congas, chord stabs and sub bass. Seventeen plug-ins (no mastering bus,
no Partials): **kt1** kit (kick, rim, clap, closed / open hat, shaker, conga, tom), **kt2** loop, the eight
modules **bd1 sd2 rm3 hh4 cp6 pc7 cl8 tm9**, the six effects **mc3 dl4 rv5 sw6 fl7 gl8** and **sb1 stabs** (all of them also inside [sndstudio](#sndstudio), next to the faltung devices) — sb1 is
the bass synth with a chord section (one key plays a minor 9, minor 7, 6/9 … in close, open or drop-2 voicing)
and organ, electric piano, pad, stab and sub presets. Every plug-in is named *faltung deep …* and opens on a
deep house preset.

**faltung deep is faltung's dark mode.** Every faltung deep plug-in has the layout, the type and the shapes of its
faltung twin (folded strips, wireframe solids, coloured lines, chevrons and tracklists) on the dark counterpart of
the twin's colour field: mustard becomes a dark olive, the pale papers go near black with their tint kept, and the
strips, lines and fills keep their hues a little dimmer. (Up to 1.1.0 it had a look of its own, a mirrored tree on a
record sleeve. Sounds, parameters, presets, plug-in ids and saved sessions are unchanged.) Before and after:
[mockup/dark/index.html](mockup/dark/index.html).

ballonwinkel and ballonpaleis have dark twins built the same way, *ballonwinkel deep* and *ballonpaleis deep*: the
same plug-ins (same sounds and presets) on the dark counterparts of their colour fields, with their own names and ids so both
install side by side; they come with faltung deep.

Build: `cmake --build build --target faltung_deep_all faltungDeepTest`; `./build/faltungDeepTest_artefacts/Release/faltungDeepTest`.

## Automation

Every control is a normal host parameter with a fixed id and a readable name, so everything shows up in
Ableton's automation chooser (and Configure). In kt1 the names carry the voice: `rm3 tune`, `bd1 decay`,
`hh4 length`. All parameter moves are smoothed. The pattern (`pattern` a1–a8), mutes, track lengths,
probabilities and shifts are parameters too, so arrangement automation can switch patterns and thin
out tracks. In sw6 every step offset (`step 1` … `step 16`) is a parameter; in kt2 every step's pitch
(`step 1 pitch` … `step 16 pitch`), the `length`, the `clock curve` and `curve amount` are.

## MIDI

- kt1: C1–G1 (36–43) play bd1, sd2, rm3, hh4, oh5, cp6, pc7, cl8 (Push / Drum Rack bottom row).
- kt2: C1 and up plays slices 0, 1, 2 …
- wb1: any note; pitch bend; mod wheel (set *mod wheel* to wobble depth or rate). The on-screen keys play it too (< > shift octaves).
- modules: any note. With *key tracking* on, pitch follows the note from C3. hh4: A# notes (46, 58 …) play the open hat.
- The machines follow the host transport. In the standalone apps switch on *run* for the internal clock.

## Step grid (kt1, kt2)

click: on / off · drag up/down: velocity (kt2: slice) · drag across: paint · shift-drag or shift-scroll: microtiming ·
alt-click: probability (kt2: reverse) · right-click: ratchet 1–4 · alt-drag or alt-scroll: the ratchet's curve
(out 7 … even … in 7, after AERIA OS: the hits spread out or crowd together toward the end of the step) ·
kt2: cmd-drag or scroll: pitch per step (±24 st) · click a step number: pattern length (the loop ends there) ·
copy / paste / clear per pattern. kt2's *clock curve* (accel, decel, arch, bulge, wave, rand) and *curve amount*
speed the steps up or slow them down over each loop; the loop keeps its length, so step 1 always lands on time.

## Building

```
git submodule update --init
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
obliqsound/sc/fetch_sc.sh                                     # once: SuperCollider's server for ObliqSound / ObliqSonic (skipped with a warning without it)
cmake --build build --target faltung_all faltungTest sndstudioTest PartialsTest
./build/faltungTest_artefacts/Release/faltungTest              # renders and checks all seventeen faltung plug-ins
./build/sndstudioTest_artefacts/Release/sndstudioTest          # sndstudio: timing, locks, sends, outputs, automation, clips, recording, hosting
./build/partials/PartialsTest_artefacts/Release/PartialsTest   # Partials' own tests
./build/cloudfin/CloudfinTest_artefacts/Release/CloudfinTest   # Cloudfin's (and CloudfinHostTest for its window)
./build/convosolution/ECRTest_artefacts/Release/ECRTest        # ConvoSolution's (and ECREngineTest for the convolution engine)
./build/obliqsound/ObliqSoundTest_artefacts/Release/ObliqSoundTest   # ObliqSound's (ObliqSonicTest for the twin)
./build/ballon/ballonwinkelTest_artefacts/Release/ballonwinkelTest   # ballonwinkel against the original Balloon Shop's own processor (ballonpaleisTest for ballonpaleis)
putz/build.sh                                                 # putz.app (macOS only, Swift, no CMake); putz/build.sh --install copies it to /Applications
cmake -S umleitung -B umleitung/build -G Ninja && cmake --build umleitung/build --target umleitung   # umleitung.app (macOS only)
```

GitHub Actions builds and tests everything on macOS (universal), Windows and Linux; a `v*` tag publishes a release.
On Linux the plug-ins are VST3, LV2 and VST2; copy them to `~/.vst3`, `~/.lv2` and `~/.vst`.
On Windows copy the `.vst3` folders to `C:\Program Files\Common Files\VST3`.

`faltungTest --wav dir --screenshots dir` writes audio and UI pictures. The app icons of every product of the house come from `scripts/mkicon.py`.

## Requests

Everything here was made from typed requests; they are logged in [REQUESTS.md](REQUESTS.md).

## Licence

AGPL-3.0 (obliqsound/ is GPL-3.0, as SuperCollider requires). Fonts: Inter, IBM Plex Mono and Barlow, SIL Open Font License (Resources/fonts).
ConvoSolution's impulse responses are CC BY 4.0 (OpenAIR, University of York) and CC BY-SA 4.0 (the HybridReverb2 database): sources in [convosolution/Resources/IR-CREDITS.txt](convosolution/Resources/IR-CREDITS.txt).
ObliqSound's field recordings are the author's own.
