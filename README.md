<p align="center"><img src="docs/icon.png" width="128" alt="faltung icon"></p>

# faltung

**Install:** `brew tap femifleming/tap && brew install --cask femifleming/tap/faltung` (macOS) — or download
`faltung-macOS.zip`, `faltung-Windows.zip` or `faltung-Linux.tar.gz` from the
[releases](https://github.com/femifleming/faltung/releases). Partials alone: `brew install --cask femifleming/tap/partials`; Cloudfin alone: `brew install --cask femifleming/tap/cloudfin`; putz (the Mac cleaner): `brew install --cask femifleming/tap/putz`. umleitung (routing, recording, the system eq) has its own repository since 1.1: [femifleming/umleitung](https://github.com/femifleming/umleitung) (`brew install --cask femifleming/tap/umleitung`).
ConvoSolution, ObliqSound and ObliqSonic come with the faltung cask and zips (their old casks and repositories are retired); ConvoSolution's full response library, `ConvoSolution-IRs.zip` (140 spaces, CC BY / CC BY-SA), is a separate download on the releases page: unpack it into `Music/ConvoSolution`.

**Manuals:** [faltung Manual.pdf](docs/manual/faltung%20Manual.pdf) · [sndstudio Manual.pdf](docs/manual/sndstudio%20Manual.pdf) · [ms0 master Manual.pdf](docs/manual/ms0%20master%20Manual.pdf) · [Partials Manual.pdf](partials/docs/manual/manual.pdf) · [Cloudfin Manual.pdf](cloudfin/docs/manual/Cloudfin%20Manual.pdf) · [convosolution Manual.pdf](convosolution/docs/manual/convosolution%20Manual.pdf) · [obliqsound Manual.pdf](obliqsound/docs/manual/obliqsound%20Manual.pdf) (ObliqSound and ObliqSonic) · [faltung deep Manual.pdf](docs/manual-deep/faltung%20deep%20Manual.pdf) (the deep mode; all of them in every download).

**Two flavours, one set of plug-ins:** *faltung* (minimal / microhouse, below) and *faltung deep* (deep house, drawn as faltung's dark mode).
Since 1.5.0 every faltung plug-in (all but ms0) has a **deep** button that switches it to its deep mode at run time — [further down](#faltung-deep).
There are no separate *faltung deep* plug-ins, downloads or cask any more.

Drums and processes for minimal / microhouse, after the 2000–2015 sound of Perlon, [a:rpia:r],
Villalobos and the Romanian scene. Twenty-three plug-ins: two drum machines, eight single drum modules,
six effects, a bass synth, a linear-phase mastering bus, Partials, an additive synthesizer with image resynthesis, Cloudfin, a floating multi-effect,
convosolution, a dual convolution reverb, and obliqsound with its Ambisonics twin obliqsonic, a polyphonic synth and field-recording instrument.
Every drum module uses the same synthesis code as the kit, so a sound moves between them unchanged.

The look follows the sleeves of that era: Mark Fell's flat colour fields with wireframe solids, snd's
folded pastel strips, Oval's coloured lines, stdio's pale chevrons and tracklists. The pictures are
drawn from the parameters and move as you change them.

Formats: VST3, AU and standalone on macOS; VST3 and standalone on Windows; VST3, LV2 and standalone on Linux. No VST2 since 1.5.0. ObliqSonic is also a CLAP on all three (clap-juce-extensions, pinned in `third_party/`, patched for Ambisonic ports by `cmake/Clap.cmake`).
sndstudio is an application on all three; putz is a cleaner per system: the Mac one (Swift) and one for Windows and Linux (`putz-Windows.zip`, `putz-Linux.tar.gz`). (ObliqSound and ObliqSonic on Windows and Linux keep an `ObliqSound Resources` / `ObliqSonic Resources` folder beside the program: move them together.)

## Downloads

One product, or all of faltung. Each single archive holds just that product (macOS: VST3 + AU + the app, ObliqSonic also CLAP;
Windows: VST3 + the app, ObliqSonic also CLAP; Linux: VST3 + LV2 + the app, ObliqSonic also CLAP; sndstudio and putz are
applications), its manual and an `INSTALL.txt`. The links always point at the newest release; `SHA256SUMS.txt` there covers every file.

| | macOS | Windows | Linux |
|---|---|---|---|
| **kt1 kit** | [faltung-kt1-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt1-macOS.zip) | [faltung-kt1-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt1-Windows.zip) | [faltung-kt1-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt1-Linux.tar.gz) |
| **kt2 loop** | [faltung-kt2-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt2-macOS.zip) | [faltung-kt2-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt2-Windows.zip) | [faltung-kt2-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-kt2-Linux.tar.gz) |
| **bd1 kick** | [faltung-bd1-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-bd1-macOS.zip) | [faltung-bd1-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-bd1-Windows.zip) | [faltung-bd1-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-bd1-Linux.tar.gz) |
| **sd2 snare** | [faltung-sd2-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sd2-macOS.zip) | [faltung-sd2-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sd2-Windows.zip) | [faltung-sd2-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-sd2-Linux.tar.gz) |
| **rm3 rim** | [faltung-rm3-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-rm3-macOS.zip) | [faltung-rm3-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-rm3-Windows.zip) | [faltung-rm3-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-rm3-Linux.tar.gz) |
| **hh4 hats** | [faltung-hh4-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-hh4-macOS.zip) | [faltung-hh4-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-hh4-Windows.zip) | [faltung-hh4-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-hh4-Linux.tar.gz) |
| **cp6 clap** | [faltung-cp6-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-cp6-macOS.zip) | [faltung-cp6-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-cp6-Windows.zip) | [faltung-cp6-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-cp6-Linux.tar.gz) |
| **pc7 perc** | [faltung-pc7-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-pc7-macOS.zip) | [faltung-pc7-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-pc7-Windows.zip) | [faltung-pc7-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-pc7-Linux.tar.gz) |
| **cl8 click** | [faltung-cl8-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-cl8-macOS.zip) | [faltung-cl8-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-cl8-Windows.zip) | [faltung-cl8-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-cl8-Linux.tar.gz) |
| **tm9 tom** | [faltung-tm9-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-tm9-macOS.zip) | [faltung-tm9-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-tm9-Windows.zip) | [faltung-tm9-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-tm9-Linux.tar.gz) |
| **mc3 micro** | [faltung-mc3-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-mc3-macOS.zip) | [faltung-mc3-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-mc3-Windows.zip) | [faltung-mc3-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-mc3-Linux.tar.gz) |
| **dl4 dub** | [faltung-dl4-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-dl4-macOS.zip) | [faltung-dl4-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-dl4-Windows.zip) | [faltung-dl4-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-dl4-Linux.tar.gz) |
| **rv5 room** | [faltung-rv5-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-rv5-macOS.zip) | [faltung-rv5-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-rv5-Windows.zip) | [faltung-rv5-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-rv5-Linux.tar.gz) |
| **sw6 swing** | [faltung-sw6-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sw6-macOS.zip) | [faltung-sw6-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sw6-Windows.zip) | [faltung-sw6-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-sw6-Linux.tar.gz) |
| **fl7 filter** | [faltung-fl7-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-fl7-macOS.zip) | [faltung-fl7-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-fl7-Windows.zip) | [faltung-fl7-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-fl7-Linux.tar.gz) |
| **gl8 glue** | [faltung-gl8-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-gl8-macOS.zip) | [faltung-gl8-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-gl8-Windows.zip) | [faltung-gl8-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-gl8-Linux.tar.gz) |
| **wb1 wub / sb1 stabs** | [faltung-wb1-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-wb1-macOS.zip) | [faltung-wb1-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-wb1-Windows.zip) | [faltung-wb1-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-wb1-Linux.tar.gz) |
| **ms0 master** | [faltung-ms0-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-ms0-macOS.zip) | [faltung-ms0-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-ms0-Windows.zip) | [faltung-ms0-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-ms0-Linux.tar.gz) |
| **sndstudio** | [faltung-sndstudio-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sndstudio-macOS.zip) | [faltung-sndstudio-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-sndstudio-Windows.zip) | [faltung-sndstudio-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-sndstudio-Linux.tar.gz) |
| **Partials** | [Partials-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/Partials-macOS.zip) | [Partials-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/Partials-Windows.zip) | [Partials-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/Partials-Linux.tar.gz) |
| **Cloudfin** | [Cloudfin-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/Cloudfin-macOS.zip) | [Cloudfin-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/Cloudfin-Windows.zip) | [Cloudfin-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/Cloudfin-Linux.tar.gz) |
| **ConvoSolution** | [ConvoSolution-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/ConvoSolution-macOS.zip) | [ConvoSolution-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/ConvoSolution-Windows.zip) | [ConvoSolution-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/ConvoSolution-Linux.tar.gz) |
| **ObliqSound** | [ObliqSound-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/ObliqSound-macOS.zip) | [ObliqSound-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/ObliqSound-Windows.zip) | [ObliqSound-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/ObliqSound-Linux.tar.gz) |
| **ObliqSonic** | [ObliqSonic-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/ObliqSonic-macOS.zip) | [ObliqSonic-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/ObliqSonic-Windows.zip) | [ObliqSonic-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/ObliqSonic-Linux.tar.gz) |
| **putz** | [putz-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/putz-macOS.zip) | [putz-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/putz-Windows.zip) | [putz-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/putz-Linux.tar.gz) |
| **everything** | [faltung-macOS.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-macOS.zip) | [faltung-Windows.zip](https://github.com/femifleming/faltung/releases/latest/download/faltung-Windows.zip) | [faltung-Linux.tar.gz](https://github.com/femifleming/faltung/releases/latest/download/faltung-Linux.tar.gz) |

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
| **ObliqSonic** | obliqsonic | ObliqSound as a sound source for Ambisonics up to 7th order (64 channels by default, any order from 1st with the *Ambisonic Order* parameter; ACN / SN3D, for the IEM and SPARTA decoders; also a CLAP): every voice, six copies of the field recording, the effects and the nature bed are points that fly on a flock, Lorenz attractors or gravity wells, with Doppler, distance and air; a space page with a thin wireframe sphere. Same manual as ObliqSound. |
| **putz** | putz | a Mac cleaner in the faltung look (an application, macOS 14+, Apple silicon; no plug-in): health, cleaning (about 80 rules: system and browser caches, developer caches, Electron apps, Ableton crash dumps and old Live preferences), uninstall with leftovers and same-name plug-ins, startup items, disk map, duplicates (SHA-256), orphaned leftovers, tune-ups. Every removal goes through one safety check; it follows the Mac's dark mode into the deep look. Source and build in [putz/](putz). |
| **putz** (Windows, Linux) | putz | the same idea for Windows and Linux ([putz/cross](putz/cross/README.md), JUCE, the same look): health; clean (Windows: temp folders, browser caches, app caches under AppData, the Windows Update cache and Windows temp read-only unless run as administrator, the Recycle Bin; Linux: `~/.cache`, thumbnails, browser caches, flatpak caches, the Trash, the journal and apt / dnf / pacman caches through their own tools and `pkexec`); large and old files; system. A dry run first, the recycle bin / trash by default, links never followed. |
| **sndstudio** | studio | the daw, a standalone application (no plug-in versions): see [sndstudio](#sndstudio) below. |
| **wb1** | wub | dubstep / neuro bass synth, after DMZ, Hench, Skream, Rusko, Noisa, Current Value, Billain. Two oscillators (sine to saw to square to "hard", up to 7-voice unison, b phase-modulates a), clean sub, noise; lp24/lp12/bp/hp/notch filter with drive; formant filter (a e i o u, the "yoy"); comb tuned to the note; 6 distortions (pre or post filter); host-synced wobble with sine, wow, yoy, ramps, square, random, routable to cutoff, vowel, fm, drive, pitch, volume, comb; mod envelope; mono / legato / glide; mod wheel to wobble depth or rate; 3-band "ott" compression; mono below 140 Hz. Runs at 2× oversampling. 10 presets (sub wob, square pump, wow, yoy, sub pressure, reese, fm growl, neuro growl, talk box, neuro stab). |

## sndstudio

A whole studio made from both suites, for producing full-length microhouse / rominimal and deep house tracks: the faltung and the
faltung deep devices side by side in one application, on macOS, Windows and Linux. **A standalone application only** (no plug-in versions): its own audio engine drives the interface you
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

The deep house flavour: the same engines, retuned and re-preset for warm, swung house — round kicks, wooden
rims, soft room claps, shakers and congas, chord stabs and sub bass. **Every faltung plug-in except ms0 has a `deep` button**
(next to its presets; in kt1 beside *separate outs*) that switches that instance to its deep mode at run time: **kt1** becomes the
deep kit (kick, rim, clap, closed / open hat, shaker, conga, tom), **kt2** the deep loop, the eight modules **bd1 sd2 rm3 hh4 cp6 pc7 cl8 tm9**
and the six effects **mc3 dl4 rv5 sw6 fl7 gl8** their deep selves (cl8 is called *dust*), and **wb1** becomes **sb1 stabs** — the bass
synth with a chord section (one key plays a minor 9, minor 7, 6/9 … in close, open or drop-2 voicing) and organ, electric piano,
pad, stab and sub presets. Partials, Cloudfin, ConvoSolution and ObliqSound / ObliqSonic have no deep flavour and no button.

- **Each mode keeps its own settings.** In deep mode the plug-in plays from a second set of every parameter (host ids `deep_…`,
  names `deep …`; kt1's routing switch *separate outputs* is shared), with its own presets, patterns and, in kt2, its own built-in break.
  Switching is instant and goes both ways; the faltung settings are untouched while you work in deep mode.
- **It is a host parameter**, `deep mode` (id `deep`), so it can be automated and is saved with the session. The host's program list
  has the faltung presets first, then the deep ones (`deep: warehouse` …); choosing one switches to its mode.
- **Drawn as faltung's dark mode**: the layout, type and shapes of the plug-in (folded strips, wireframe solids, coloured lines,
  chevrons and tracklists) on the dark counterpart of its colour field. Before and after: [mockup/dark/index.html](mockup/dark/index.html).
- A fresh instance with deep on sounds exactly as a *faltung deep* plug-in did on its first preset (faltungTest checks it, sample for sample).
- **Older sessions:** projects that used the separate *faltung deep …* plug-ins (1.0 – 1.4, codes `D…`, `com.faltung.deep.…`) will not find
  them any more: put the plug-in of the same name (*faltung kt1* for *faltung deep kt1*) in their place and switch **deep** on. Sessions
  with the faltung plug-ins load as before, with deep off. sndstudio projects are unaffected (sndstudio picks the flavour per device).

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
./build/faltungTest_artefacts/Release/faltungTest              # renders and checks all eighteen faltung plug-ins, deep mode included
./build/sndstudioTest_artefacts/Release/sndstudioTest          # sndstudio: timing, locks, sends, outputs, automation, clips, recording, hosting
./build/partials/PartialsTest_artefacts/Release/PartialsTest   # Partials' own tests
./build/cloudfin/CloudfinTest_artefacts/Release/CloudfinTest   # Cloudfin's (and CloudfinHostTest for its window)
./build/convosolution/ECRTest_artefacts/Release/ECRTest        # ConvoSolution's (and ECREngineTest for the convolution engine)
./build/obliqsound/ObliqSoundTest_artefacts/Release/ObliqSoundTest   # ObliqSound's (ObliqSonicTest for the twin)
putz/build.sh                                                 # the Mac putz.app (Swift, no CMake); putz/build.sh --install copies it to /Applications
cmake --build build --target putz_cross                       # putz for Windows / Linux (builds on macOS too); putz --selftest, putz --scan (dry runs)
```

GitHub Actions builds and tests everything (the plug-ins, their apps and sndstudio) on macOS (universal), Windows and Linux, the Mac putz on macOS and putz for Windows and Linux on those two (self-test and a dry run on the runners); a `v*` tag publishes a release.
On Linux the plug-ins are VST3 and LV2; copy them to `~/.vst3` and `~/.lv2`.
On Windows copy the `.vst3` folders to `C:\Program Files\Common Files\VST3`.

`faltungTest --wav dir --screenshots dir` writes audio and UI pictures. The app icons of every product of the house come from `scripts/mkicon.py`.

## Requests

Everything here was made from typed requests; they are logged in [REQUESTS.md](REQUESTS.md).

## Licence

AGPL-3.0 (obliqsound/ is GPL-3.0, as SuperCollider requires). Fonts: Inter, IBM Plex Mono and Barlow, SIL Open Font License (Resources/fonts).
ConvoSolution's impulse responses are CC BY 4.0 (OpenAIR, University of York) and CC BY-SA 4.0 (the HybridReverb2 database): sources in [convosolution/Resources/IR-CREDITS.txt](convosolution/Resources/IR-CREDITS.txt).
ObliqSound's field recordings are the author's own.
