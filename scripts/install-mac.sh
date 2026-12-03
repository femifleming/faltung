#!/usr/bin/env bash
# Installs every built faltung plug-in for the current user (VST3 + AU; sndstudio: the application only).
# Apps: /Applications/faltung. Each faltung plug-in carries its deep mode (the DEEP button) since 1.5.0: nothing
# "faltung deep …" is built or installed any more (older installs of those are left alone), and no VST2s.
set -euo pipefail
B="${1:-$(cd "$(dirname "$0")/.." && pwd)/build}"
P="$HOME/Library/Audio/Plug-Ins"
mkdir -p "$P/VST3" "$P/Components" "/Applications/faltung"
for d in "$B"/faltung_*_artefacts/Release; do
    [ -d "$d" ] || continue
    t="$(basename "$(dirname "$d")" _artefacts)"; n="${t//_/ }"          # faltung_kt1 -> "faltung kt1"
    apps="/Applications/faltung"
    rm -rf "$P/VST/$n.vst"                                                # (no VST2 any more)
    case "$t" in
        *_sndstudio)   # sndstudio is an application only: no plug-ins (and none left over from older builds)
            rm -rf "$P/VST3/$n.vst3" "$P/Components/$n.component"
            if [ -d "$d/Standalone/$n.app" ]; then rm -rf "$apps/$n.app"; cp -R "$d/Standalone/$n.app" "$apps/"; fi
            echo "installed $n (application)"; continue ;;
    esac
    if [ -d "$d/VST3/$n.vst3" ]; then rm -rf "$P/VST3/$n.vst3"; cp -R "$d/VST3/$n.vst3" "$P/VST3/"; fi
    if [ -d "$d/AU/$n.component" ]; then rm -rf "$P/Components/$n.component"; cp -R "$d/AU/$n.component" "$P/Components/"; fi
    if [ -d "$d/Standalone/$n.app" ]; then rm -rf "$apps/$n.app"; cp -R "$d/Standalone/$n.app" "$apps/"; fi
    echo "installed $n"
done
# Partials, Cloudfin, ConvoSolution, ObliqSound and ObliqSonic: their apps go straight into /Applications
for n in Partials Cloudfin ConvoSolution ObliqSound ObliqSonic; do
    for d in "$B/partials/${n}_artefacts/Release" "$B/cloudfin/${n}_artefacts/Release" "$B/convosolution/${n}_artefacts/Release" "$B/obliqsound/${n}_artefacts/Release"; do
        [ -d "$d" ] || continue
        rm -rf "$P/VST/$n.vst"
        if [ -d "$d/VST3/$n.vst3" ]; then rm -rf "$P/VST3/$n.vst3"; cp -R "$d/VST3/$n.vst3" "$P/VST3/"; fi
        if [ -d "$d/AU/$n.component" ]; then rm -rf "$P/Components/$n.component"; cp -R "$d/AU/$n.component" "$P/Components/"; fi
        if [ -d "$d/CLAP/$n.clap" ]; then mkdir -p "$P/CLAP"; rm -rf "$P/CLAP/$n.clap"; cp -R "$d/CLAP/$n.clap" "$P/CLAP/"; fi   # (ObliqSonic)
        if [ -d "$d/Standalone/$n.app" ]; then rm -rf "/Applications/$n.app"; cp -R "$d/Standalone/$n.app" "/Applications/"; fi
        echo "installed $n"
    done
done
killall -9 AudioComponentRegistrar 2>/dev/null || true   # make Logic / Live see new AUs
