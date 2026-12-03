#!/usr/bin/env bash
# Collects the built plug-ins, apps and manuals (sndstudio: the application only, it has no plug-in formats) into dist/faltung-<os>/<product>/
# (each faltung plug-in carries its deep mode, the DEEP button, since 1.5.0: there is no separate faltung deep download)
# usage: ci/package.sh <macOS|Windows|Linux> <build dir>
set -euo pipefail
OS="$1"; B="$2"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NAME="faltung"
OUT="$ROOT/dist/$NAME-$OS"
rm -rf "$OUT"; mkdir -p "$OUT"

art() {   # artefact folder of a target (single- or multi-config generators)
    local tgt="$1"
    for sub in "" partials/ cloudfin/ convosolution/ obliqsound/; do for d in "$B/${sub}${tgt}_artefacts/Release" "$B/${sub}${tgt}_artefacts"; do
        { [ -d "$d/VST3" ] || [ -d "$d/Standalone" ]; } && { echo "$d"; return; }
    done; done
    echo "missing artefacts for $tgt" >&2; exit 1
}

product() {   # product <folder name> <target> <file name>
    local name="$1" tgt="$2" file="$3"
    local A; A="$(art "$tgt")"
    local P="$OUT/$name"; mkdir -p "$P"
    cp -R "$A/VST3/$file.vst3" "$P/"
    case "$OS" in
        macOS)
            cp -R "$A/AU/$file.component" "$A/Standalone/$file.app" "$P/"
            for f in "$P"/*.app "$P"/*.component "$P"/*.vst3; do
                [ -e "$f" ] && codesign --force --deep -s - "$f"
            done ;;
        Windows)
            cp "$A/Standalone/$file.exe" "$P/"
            # ObliqSound / ObliqSonic: the program reads an "<Name> Resources" folder beside it
            [ -d "$A/Standalone/$file Resources" ] && cp -R "$A/Standalone/$file Resources" "$P/" || true ;;
        Linux)
            cp "$A/Standalone/$file" "$P/"
            [ -d "$A/LV2/$file.lv2" ] && cp -R "$A/LV2/$file.lv2" "$P/" || true
            [ -d "$A/Standalone/$file Resources" ] && cp -R "$A/Standalone/$file Resources" "$P/" || true ;;
    esac
    return 0   # optional formats above may be missing; that is not a failure
}

clap() {   # clap <folder name> <target> <file name>: the CLAP of a product (and, outside macOS, its resources beside it)
    local name="$1" tgt="$2" file="$3"
    local A; A="$(art "$tgt")"
    local P="$OUT/$name"; mkdir -p "$P"
    cp -R "$A/CLAP/$file.clap" "$P/"
    case "$OS" in
        macOS) codesign --force --deep -s - "$P/$file.clap" ;;
        *) [ -d "$A/CLAP/$file Resources" ] && cp -R "$A/CLAP/$file Resources" "$P/" || true ;;
    esac
}

app_only() {   # app_only <folder name> <target> <file name>: a standalone application without plug-in formats
    local name="$1" tgt="$2" file="$3"
    local A; A="$(art "$tgt")"
    local P="$OUT/$name"; mkdir -p "$P"
    case "$OS" in
        macOS)   cp -R "$A/Standalone/$file.app" "$P/"; codesign --force --deep -s - "$P/$file.app" ;;
        Windows) cp "$A/Standalone/$file.exe" "$P/" ;;
        Linux)   cp "$A/Standalone/$file" "$P/" ;;
    esac
}

for p in kt1 kt2 bd1 sd2 rm3 hh4 cp6 pc7 cl8 tm9 mc3 dl4 rv5 sw6 fl7 gl8 wb1 ms0; do
    product "faltung $p" "faltung_$p" "faltung $p"
done
app_only "faltung sndstudio" faltung_sndstudio "faltung sndstudio"   # (one studio with the faltung and the faltung deep devices)
product Partials Partials Partials
product Cloudfin Cloudfin Cloudfin
product ConvoSolution ConvoSolution ConvoSolution
cp "$ROOT/convosolution/Resources/IR-CREDITS.txt" "$OUT/ConvoSolution/"
if [ -d "$B/obliqsound/ObliqSound_artefacts" ]; then   # (needs SuperCollider's server: skipped when it was not built)
    product ObliqSound ObliqSound ObliqSound
    product ObliqSonic ObliqSonic ObliqSonic
    clap ObliqSonic ObliqSonic ObliqSonic   # (ObliqSonic is also a CLAP; ObliqSound is not)
    cp "$ROOT/obliqsound/docs/manual/obliqsound Manual.pdf" "$OUT/"
fi
cp "$ROOT/docs/manual/faltung Manual.pdf" "$ROOT/docs/manual-deep/faltung deep Manual.pdf" "$ROOT/docs/manual/ms0 master Manual.pdf" "$ROOT/docs/manual/sndstudio Manual.pdf" "$OUT/"
cp "$ROOT/partials/docs/manual/manual.pdf" "$OUT/Partials Manual.pdf"
cp "$ROOT/cloudfin/docs/manual/Cloudfin Manual.pdf" "$OUT/"
cp "$ROOT/convosolution/docs/manual/convosolution Manual.pdf" "$OUT/"
cp "$ROOT/README.md" "$ROOT/LICENSE" "$OUT/"

archive() {   # archive <folder in dist> : <folder>.zip (macOS, Windows) or <folder>.tar.gz (Linux)
    ( cd "$ROOT/dist" && case "$OS" in
        macOS)   ditto -c -k --keepParent "$1" "$1.zip" ;;
        Windows) 7z a -tzip -r "$1.zip" "$1" > /dev/null ;;
        Linux)   tar -czf "$1.tar.gz" "$1" ;;
    esac )
}
archive "$NAME-$OS"

# ---- one archive per product: just that product's formats, its own manual and an INSTALL.txt, under a name without
# the version, so  releases/latest/download/<name>  always points at the newest (the README's download table)
single() {   # single <archive name> <folder in the suite> <manual file in the suite or ""> [more files]
    local base="$1-$OS" folder="$2" manual="$3"; shift 3
    local D="$ROOT/dist/single/$base"
    rm -rf "$D"; mkdir -p "$D"
    cp -R "$OUT/$folder/." "$D/"
    [ -n "$manual" ] && cp "$OUT/$manual" "$D/"
    for f in "$@"; do cp "$OUT/$f" "$D/"; done
    cp "$ROOT/LICENSE" "$D/"
    {
        echo "$folder for $OS - part of faltung (https://github.com/femifleming/faltung)"
        echo
        echo "In this folder:"
        ( cd "$D" && ls -1 | grep -v -e '^INSTALL.txt$' -e '^LICENSE$' | sed 's/^/  /' )
        echo
        case "$OS" in
            macOS) cat <<'TXT'
Copy what is here to where macOS keeps it:
  *.vst3       ->  ~/Library/Audio/Plug-Ins/VST3/
  *.component  ->  ~/Library/Audio/Plug-Ins/Components/   (Audio Unit)
  *.app        ->  /Applications/  (or anywhere)
The builds are not notarised: if macOS refuses one, run once in Terminal
  xattr -dr com.apple.quarantine <the copied file>
Then rescan the plug-ins in your host (Ableton Live: Settings > Plug-Ins > Rescan).
All of faltung at once: brew install --cask femifleming/tap/faltung
TXT
            ;;
            Windows) cat <<'TXT'
Copy what is here to where Windows keeps it:
  *.vst3 (a folder)  ->  C:\Program Files\Common Files\VST3\
  *.exe              ->  anywhere (keep a "... Resources" folder next to it if there is one)
Then rescan the plug-ins in your host.
TXT
            ;;
            Linux) cat <<'TXT'
Copy what is here to where Linux hosts look:
  *.vst3 (a folder)  ->  ~/.vst3/
  *.lv2 (a folder)   ->  ~/.lv2/
  the program        ->  anywhere, e.g. ~/.local/bin (keep a "... Resources" folder next to it if there is one)
Then rescan the plug-ins in your host.
TXT
            ;;
        esac
        if ls "$D"/*.clap >/dev/null 2>&1; then
            case "$OS" in
                macOS) echo "  *.clap       ->  ~/Library/Audio/Plug-Ins/CLAP/" ;;
                Windows) echo "  *.clap             ->  C:\\Program Files\\Common Files\\CLAP\\ (keep its Resources folder next to it)" ;;
                Linux) echo "  *.clap             ->  ~/.clap/ (keep its Resources folder next to it)" ;;
            esac
        fi
    } > "$D/INSTALL.txt"
    ( cd "$ROOT/dist/single" && case "$OS" in
        macOS)   ditto -c -k --keepParent "$base" "../$base.zip" ;;
        Windows) 7z a -tzip -r "../$base.zip" "$base" > /dev/null ;;
        Linux)   tar -czf "../$base.tar.gz" "$base" ;;
    esac )
    rm -rf "$D"
}
for p in kt1 kt2 bd1 sd2 rm3 hh4 cp6 pc7 cl8 tm9 mc3 dl4 rv5 sw6 fl7 gl8 wb1; do
    single "faltung-$p" "faltung $p" "faltung Manual.pdf" "faltung deep Manual.pdf"   # (the deep mode's manual: every one of these has the DEEP button)
done
single faltung-ms0 "faltung ms0" "ms0 master Manual.pdf"
single faltung-sndstudio "faltung sndstudio" "sndstudio Manual.pdf"
single Partials Partials "Partials Manual.pdf"
single Cloudfin Cloudfin "Cloudfin Manual.pdf"
single ConvoSolution ConvoSolution "convosolution Manual.pdf"
if [ -d "$OUT/ObliqSound" ]; then
    single ObliqSound ObliqSound "obliqsound Manual.pdf"
    single ObliqSonic ObliqSonic "obliqsound Manual.pdf"
fi
rm -rf "$ROOT/dist/single"
ls -la "$ROOT/dist"
