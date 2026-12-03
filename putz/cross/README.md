# putz for Windows and Linux

The same idea as the Mac putz, for the other two systems: one window in the faltung look (a dark slate sidebar with the
page codes, a flat colour field per page, lowercase Inter and IBM Plex Mono, skewed parallelograms, a wireframe solid),
and on each system the places worth cleaning there. It is a different cleaner per system, because the junk is different.
Download `putz-Windows.zip` or `putz-Linux.tar.gz` from the [faltung releases](https://github.com/femifleming/faltung/releases)
(the Mac one is `putz-macOS.zip`, or `brew install --cask femifleming/tap/putz`).

## Pages

| | page | what it does |
|---|---|---|
| hc0 | health | the disk (free / total), the recycle bin or trash, what this run freed |
| cl1 | clean | every rule of this system: **analyse** is a dry run that lists exactly what each one found (click a line for its items); **clean** asks again with the list, then moves the items to the recycle bin / trash, or removes them for good if you switch that on |
| dk4 | large and old | files over 10 – 1000 mb not changed for 0 – 365 days under a folder you choose, largest first; tick the ones to move to the recycle bin / trash |
| mt7 | system | the places that need the system's permission (below) |

## What it cleans

**Windows**

- your temp folder (`%TEMP%`): what was not touched for a day
- Windows' temp folder (`C:\Windows\Temp`) and the Windows Update download cache (`SoftwareDistribution\Download`): listed read-only
  unless putz runs as administrator (*restart as administrator* on the system page)
- browser caches: Chrome, Edge, Brave, Vivaldi, Chromium, Opera (web cache, code cache, gpu and shader caches of every profile) and
  Firefox (cache2, thumbnails, startup cache); sign-ins, history, passwords and bookmarks are not touched
- app caches under `%LOCALAPPDATA%`: crash dumps, D3D / NVIDIA / AMD / Intel shader caches, the internet cache, Windows error reports,
  pip / npm / yarn caches; and the cache folders of Electron apps (Discord, Slack, Teams, VS Code, Spotify …), off until you tick them
- the Recycle Bin (emptied for good, after asking)

**Linux**

- `~/.cache`: thumbnails on their own, browser caches (Firefox, Chrome, Chromium, Brave, Vivaldi, Edge, Opera, including the code / gpu
  caches in `~/.config`), every other app's folder (pip, fontconfig, mesa shader caches, electron apps …), flatpak apps' caches
- the Trash (`~/.local/share/Trash`, emptied for good, after asking)
- the systemd journal: its size (`journalctl --disk-usage`); *run it* keeps the last two weeks with `journalctl --vacuum-time=2weeks`
- package caches, where present: apt (`apt-get clean`), dnf (`dnf clean packages`), pacman (`pacman -Sc`); their size is shown and the
  command is run only when you click, through `pkexec`, so the system asks for your password

## Safety

- **Nothing goes by looking.** Every page is a dry run until you confirm a list that names what will go, how many and how much.
- **To the recycle bin / trash by default** (Windows: the Recycle Bin, undoable; Linux: the freedesktop Trash, with its restore
  information). Removing for good is a switch you turn on per clean; emptying the bin and the system places are always for good, and say so.
- **Links are never followed.** Symbolic links, and on Windows every junction and reparse point, are listed and removed as links;
  what they point to is never counted, entered or offered. A rule whose folder is itself a link is skipped.
- **Only what a rule found, inside that rule.** Before anything is removed it is checked again: a direct child of one of the rule's
  folders, reached without a link, never the folder itself. Anything else is refused.
- **System places need the system.** Windows' own folders are read-only unless putz runs as administrator; on Linux putz never
  writes to system folders itself, it runs the distribution's own tool through `pkexec`.

## Building and checking

From the faltung root: `cmake -B build && cmake --build build --target putz_cross`, then

```
putz --selftest [--with-trash] [--report file]   # the safety checks in a throw-away sandbox (a link pointing out, old / new temp files, a big old file)
putz --scan [--report file]                      # every rule of this system, a dry run: nothing is removed
putz --screenshots dir                           # a picture of every page
```

CI (`.github/workflows/putz.yml`) builds it on Windows and Linux, runs the self-test and the dry run on the runners and packages the
zip / tarball. It also builds on macOS, to work on the shared engine; the Mac putz (Swift, `putz/Sources`) is the one that ships there.
Source: `Source/Core.*` (rules, dry run, removal, the checks), `Source/Main.cpp` (the window).
