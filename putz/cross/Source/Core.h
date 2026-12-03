// putz for Windows and Linux — the engine: what can be cleaned on this system, finding it, and removing it safely.
// No user interface here: the window (Main.cpp) and the headless checks (putz --scan, putz --selftest) share it.
//
// The rules of safety, in the code below and not only in the window:
//   - nothing is removed by looking: every page analyses first (a dry run) and shows exactly what it found;
//   - removing takes an explicit list of found items, and every item is checked again against its rule's roots
//     (inside a root, not a root itself, no symbolic link on the way down) before it is touched;
//   - symbolic links / junctions are never followed: a link found inside a root is listed and removed as a link,
//     the folder it points to is never counted, listed or entered;
//   - items go to the Recycle Bin (Windows) / the Trash (Linux) by default; "permanently" is a choice per clean;
//   - system places (Windows' own temp and update caches, package caches, the journal) are listed read-only unless
//     putz runs elevated (Windows), and on Linux are cleaned only by the system's own tool through pkexec, which asks.
#pragma once
#include <juce_core/juce_core.h>
#include <atomic>
#include <filesystem>
#include <vector>

namespace putz
{
namespace fs = std::filesystem;

enum class Group { system, browsers, apps, trash, packages };
juce::String groupName (Group);

struct Rule
{
    juce::String id, name, what;            // "chrome", "chrome cache", one line on what it is
    Group group = Group::apps;
    enum class Kind { contents, trash, command } kind = Kind::contents;
    std::vector<fs::path> roots;            // contents: the children of each root are the candidates (never the root)
    int minAgeHours = 0;                    // contents: only children not modified for this long (temp folders)
    bool admin = false;                     // a system place: read-only unless elevated (Windows) / its tool via pkexec (Linux)
    bool defaultOn = true;
    juce::String command;                   // command: what cleans it (shown; run on request through pkexec)
    fs::path estimate;                      // command: a folder whose size is shown
};

struct Item
{
    fs::path path;
    std::uintmax_t bytes = 0;
    std::uintmax_t files = 0;
    bool link = false;                      // a symbolic link / junction: removed as a link, never followed
};

struct Scan
{
    std::vector<Item> items;
    std::uintmax_t bytes = 0, files = 0;
    int links = 0, unreadable = 0;
    bool readOnly = false;                  // listed only (needs elevation / a system tool)
    juce::String note;
};

struct Result
{
    std::uintmax_t bytes = 0;
    int removed = 0;
    juce::StringArray failed, refused;      // could not be removed / not allowed (outside its rule, a link on the way)
};

enum class Removal { toTrash, permanently };

/** every rule for the system putz runs on (Windows or Linux; on macOS a small set for development only) */
std::vector<Rule> rulesForThisSystem();
/** the same rules with their roots under another home / local-app-data folder (the self-test's sandbox) */
std::vector<Rule> rulesFor (const fs::path& home, const fs::path& localAppData, const fs::path& temp);

/** a dry run: what the rule would remove now */
Scan scan (const Rule&, const std::atomic<bool>* cancel = nullptr);
/** remove these items of this rule (each checked again); a read-only rule removes nothing */
Result remove (const Rule&, const std::vector<Item>&, Removal, const std::atomic<bool>* cancel = nullptr);

/** the size of a file or a folder tree, without following links */
std::uintmax_t sizeOf (const fs::path&, std::uintmax_t& files, int& links, int& unreadable, const std::atomic<bool>* cancel = nullptr);
/** true when p is strictly inside root and no part of the way from root down to p is a link */
bool safelyInside (const fs::path& root, const fs::path& p);

/** large and old files under a folder you choose (files only, links skipped), largest first */
std::vector<Item> findLarge (const fs::path& root, std::uintmax_t minBytes, int minAgeDays, int limit, const std::atomic<bool>* cancel = nullptr);
/** move to the Recycle Bin / Trash, or delete; false when it could not */
bool removeOne (const fs::path&, Removal, juce::String& error);

/** running elevated (Windows: as administrator; elsewhere: as root) */
bool isElevated();
/** Linux: run a system tool through pkexec (the system asks for the password); returns its output */
juce::String runPrivileged (const juce::String& command, int& exitCode);
/** the output of a command, for read-only figures (journalctl --disk-usage) */
juce::String runQuiet (const juce::String& command);

/** the Recycle Bin (Windows) or the Trash (Linux): size, and emptying it (Windows: SHEmptyRecycleBin) */
std::uintmax_t trashSize (std::uintmax_t& items);
bool emptyTrash (juce::String& error);

/** the volume holding the home folder */
struct Disk { std::uintmax_t total = 0, free = 0; juce::String name; };
Disk homeDisk();

juce::String bytesText (std::uintmax_t);
juce::String systemName();
fs::path homeFolder();

/** putz --selftest: a sandbox with caches, temp files, a link pointing out of its root, a large old file; checks
    that a dry run removes nothing, that links are never followed, that only the found items go, that a rule
    cannot remove outside its roots; withTrash also moves one sandbox folder to the recycle bin / trash (CI only: it
    stays there). Returns the number of failures. */
int selftest (juce::String& report, bool withTrash = false);
/** putz --scan: every rule of this system, a dry run, printed; nothing is removed */
juce::String scanReport();
} // namespace putz
