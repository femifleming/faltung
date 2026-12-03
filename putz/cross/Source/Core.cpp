#include "Core.h"
#include <algorithm>
#include <chrono>
#include <map>
#include <set>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
 #include <shlobj.h>
#else
 #include <unistd.h>
 #include <sys/stat.h>
#endif

namespace putz
{
juce::String groupName (Group g)
{
    switch (g)
    {
        case Group::system:   return "system";
        case Group::browsers: return "browsers";
        case Group::apps:     return "apps";
        case Group::trash:    return "trash";
        case Group::packages: return "packages";
    }
    return {};
}

juce::String systemName()
{
   #if JUCE_WINDOWS
    return "windows";
   #elif JUCE_LINUX
    return "linux";
   #else
    return "macos (development build)";
   #endif
}

#if JUCE_WINDOWS
constexpr bool kWindows = true;
static fs::path P (const juce::String& s) { return fs::path (s.toWideCharPointer()); }
static juce::String S (const fs::path& p) { return juce::String (p.wstring().c_str()); }
#else
constexpr bool kWindows = false;
static fs::path P (const juce::String& s) { return fs::path (s.toStdString()); }
static juce::String S (const fs::path& p) { return juce::String::fromUTF8 (p.string().c_str()); }
#endif
static fs::path env (const char* name)
{
    const auto v = juce::SystemStats::getEnvironmentVariable (name, {});
    return v.isEmpty() ? fs::path() : P (v);
}

fs::path homeFolder() { return P (juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName()); }

juce::String bytesText (std::uintmax_t b)
{
    const double d = (double) b;
    if (d >= 1.0e9) return juce::String (d / 1.0e9, 2) + " gb";
    if (d >= 1.0e6) return juce::String (d / 1.0e6, 1) + " mb";
    if (d >= 1.0e3) return juce::String (d / 1.0e3, 0) + " kb";
    return juce::String ((juce::int64) b) + " b";
}

// ---- links: symbolic links, and on Windows every reparse point (junctions, mount points) --------------------------
static bool isLink (const fs::path& p)
{
   #if JUCE_WINDOWS
    const DWORD a = GetFileAttributesW (p.c_str());
    if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_REPARSE_POINT) != 0) return true;
   #endif
    std::error_code ec;
    return fs::is_symlink (fs::symlink_status (p, ec));
}

static bool isDirNoFollow (const fs::path& p)
{
    std::error_code ec;
    return ! isLink (p) && fs::is_directory (fs::symlink_status (p, ec));
}

static std::vector<fs::path> children (const fs::path& dir, int* unreadable = nullptr)
{
    std::vector<fs::path> out;
    std::error_code ec;
    fs::directory_iterator it (dir, fs::directory_options::skip_permission_denied, ec);
    if (ec) { if (unreadable) ++*unreadable; return out; }
    for (const fs::directory_iterator end; it != end; it.increment (ec))
    {
        if (ec) { if (unreadable) ++*unreadable; break; }
        out.push_back (it->path());
    }
    return out;
}

static fs::path normal (const fs::path& p)
{
    std::error_code ec;
    auto a = fs::absolute (p, ec);
    return (ec ? p : a).lexically_normal();
}

bool safelyInside (const fs::path& root0, const fs::path& p0)
{
    const auto root = normal (root0), p = normal (p0);
    auto r = root.begin(), q = p.begin();
    for (; r != root.end(); ++r, ++q)
    {
        if (r->empty() && std::next (r) == root.end()) break;   // (a trailing separator)
        if (q == p.end() || *r != *q) return false;
    }
    if (q == p.end()) return false;                             // p is the root itself
    if (isLink (root)) return false;                            // the root must be a real folder
    // no link on the way down: every folder between the root and p (p itself may be a link: it goes as a link)
    fs::path walk = root;
    for (auto k = q; std::next (k) != p.end(); ++k)
    {
        walk /= *k;
        if (isLink (walk) || ! isDirNoFollow (walk)) return false;
    }
    return true;
}

std::uintmax_t sizeOf (const fs::path& p, std::uintmax_t& files, int& links, int& unreadable, const std::atomic<bool>* cancel)
{
    std::error_code ec;
    if (isLink (p)) { ++links; return 0; }
    const auto st = fs::symlink_status (p, ec);
    if (ec) { ++unreadable; return 0; }
    if (fs::is_regular_file (st))
    {
        const auto n = fs::file_size (p, ec);
        ++files;
        return ec ? 0 : n;
    }
    if (! fs::is_directory (st)) return 0;
    std::uintmax_t total = 0;
    std::vector<fs::path> stack { p };
    while (! stack.empty())
    {
        if (cancel != nullptr && cancel->load()) break;
        const auto dir = stack.back(); stack.pop_back();
        for (const auto& c : children (dir, &unreadable))
        {
            if (isLink (c)) { ++links; continue; }            // never followed
            const auto s = fs::symlink_status (c, ec);
            if (ec) { ++unreadable; continue; }
            if (fs::is_directory (s)) stack.push_back (c);
            else if (fs::is_regular_file (s)) { const auto n = fs::file_size (c, ec); if (! ec) total += n; ++files; }
        }
    }
    return total;
}

static double ageHours (const fs::path& p)
{
    std::error_code ec;
    const auto t = fs::last_write_time (p, ec);
    if (ec) return 0.0;
    const auto now = fs::file_time_type::clock::now();
    return std::chrono::duration<double, std::ratio<3600>> (now - t).count();
}

bool isElevated()
{
   #if JUCE_WINDOWS
    BOOL elevated = FALSE; HANDLE token = nullptr;
    if (OpenProcessToken (GetCurrentProcess(), TOKEN_QUERY, &token))
    {
        TOKEN_ELEVATION e {}; DWORD size = sizeof (e);
        if (GetTokenInformation (token, TokenElevation, &e, sizeof (e), &size)) elevated = e.TokenIsElevated;
        CloseHandle (token);
    }
    return elevated != FALSE;
   #else
    return geteuid() == 0;
   #endif
}

// ---- the rules ---------------------------------------------------------------------------------------------------
static void addIf (std::vector<fs::path>& v, const fs::path& p) { if (isDirNoFollow (p)) v.push_back (p); }

static Rule contents (juce::String id, juce::String name, juce::String what, Group g, std::vector<fs::path> roots, int minAgeHours = 0, bool admin = false, bool on = true)
{
    Rule r; r.id = id; r.name = name; r.what = what; r.group = g; r.roots = std::move (roots); r.minAgeHours = minAgeHours; r.admin = admin; r.defaultOn = on;
    return r;
}

// the cache folders inside one Chromium profile folder ("Default", "Profile 1" …)
static void chromiumProfile (std::vector<fs::path>& roots, const fs::path& profile)
{
    for (const char* sub : { "Cache", "Code Cache", "GPUCache", "DawnCache", "DawnGraphiteCache", "DawnWebGPUCache", "Service Worker/CacheStorage", "Service Worker/ScriptCache" })
        addIf (roots, profile / fs::path (sub).make_preferred());
}
static void chromium (std::vector<fs::path>& roots, const fs::path& userData)
{
    if (! isDirNoFollow (userData)) return;
    for (const auto& c : children (userData))
    {
        const auto n = S (c.filename());
        if (n == "Default" || n.startsWith ("Profile ") || n == "Guest Profile" || n == "System Profile") chromiumProfile (roots, c);
    }
    for (const char* sub : { "ShaderCache", "GrShaderCache", "GraphiteDawnCache" }) addIf (roots, userData / sub);
}
static void firefox (std::vector<fs::path>& roots, const fs::path& profiles)
{
    if (! isDirNoFollow (profiles)) return;
    for (const auto& c : children (profiles))
        if (isDirNoFollow (c)) { addIf (roots, c / "cache2"); addIf (roots, c / "thumbnails"); addIf (roots, c / "startupCache"); }
}

[[maybe_unused]] static std::vector<Rule> windowsRules (const fs::path& home, const fs::path& local, const fs::path& roaming, const fs::path& temp, const fs::path& windir)
{
    juce::ignoreUnused (home);
    std::vector<Rule> v;
    v.push_back (contents ("temp", "temp files", "your temp folder: files and folders not touched for a day", Group::system, { temp }, 24));
    if (! windir.empty())
    {
        auto r = contents ("wintemp", "windows temp", "the system's temp folder (C:\\Windows\\Temp): needs administrator", Group::system, {}, 24, true);
        addIf (r.roots, windir / "Temp"); if (! r.roots.empty()) v.push_back (r);
        auto u = contents ("winupdate", "windows update cache", "downloaded updates already installed (SoftwareDistribution\\Download): needs administrator", Group::system, {}, 0, true, false);
        addIf (u.roots, windir / "SoftwareDistribution" / "Download"); if (! u.roots.empty()) v.push_back (u);
    }
    struct B { const char* id; const char* name; fs::path userData; };
    const B browsers[] = { { "chrome", "chrome", local / "Google" / "Chrome" / "User Data" }, { "edge", "edge", local / "Microsoft" / "Edge" / "User Data" },
                           { "brave", "brave", local / "BraveSoftware" / "Brave-Browser" / "User Data" }, { "vivaldi", "vivaldi", local / "Vivaldi" / "User Data" },
                           { "chromium", "chromium", local / "Chromium" / "User Data" } };
    for (const auto& b : browsers)
    {
        auto r = contents (b.id, juce::String (b.name) + " cache", "web cache, code cache and gpu cache of every profile (sign-ins, history and bookmarks stay)", Group::browsers, {});
        chromium (r.roots, b.userData);
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("opera", "opera cache", "opera's web and gpu caches", Group::browsers, {});
        chromiumProfile (r.roots, local / "Opera Software" / "Opera Stable"); chromiumProfile (r.roots, roaming / "Opera Software" / "Opera Stable");
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("firefox", "firefox cache", "firefox's web cache, thumbnails and startup cache (history, passwords and bookmarks stay)", Group::browsers, {});
        firefox (r.roots, local / "Mozilla" / "Firefox" / "Profiles");
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("appcaches", "app caches", "caches under AppData\\Local: crash dumps, shader caches, the internet cache, error reports, pip / npm / yarn", Group::apps, {});
        for (const char* sub : { "CrashDumps", "D3DSCache", "Microsoft/Windows/INetCache", "Microsoft/Windows/WER/ReportArchive", "Microsoft/Windows/WER/ReportQueue",
                                 "NVIDIA/DXCache", "NVIDIA/GLCache", "AMD/DxCache", "AMD/DxcCache", "AMD/VkCache", "Intel/ShaderCache", "pip/Cache", "npm-cache/_cacache", "Yarn/Cache" })
            addIf (r.roots, local / fs::path (sub).make_preferred());
        if (! r.roots.empty()) v.push_back (r);
    }
    // Electron / CEF apps (Discord, Slack, Teams, VS Code, Spotify …): their cache folders under AppData\Roaming and Local
    std::set<std::wstring> claimed;
    for (const auto& r : v) for (const auto& p : r.roots) claimed.insert (normal (p).wstring());
    for (const auto& base : { roaming, local })
    {
        if (! isDirNoFollow (base)) continue;
        for (const auto& app : children (base))
        {
            if (! isDirNoFollow (app)) continue;
            auto r = contents ("app:" + S (app.filename()), S (app.filename()).toLowerCase() + " cache", "the app's own cache folders (it rebuilds them; close it first)", Group::apps, {}, 0, false, false);
            for (const char* sub : { "Cache", "Code Cache", "GPUCache", "DawnCache", "Service Worker/CacheStorage" })
            {
                const auto p = app / fs::path (sub).make_preferred();
                if (isDirNoFollow (p) && claimed.count (normal (p).wstring()) == 0) r.roots.push_back (p);
            }
            if (! r.roots.empty()) v.push_back (r);
        }
    }
    Rule bin; bin.id = "recyclebin"; bin.name = "recycle bin"; bin.what = "everything in the recycle bin, for good"; bin.group = Group::trash; bin.kind = Rule::Kind::trash; bin.defaultOn = false;
    v.push_back (bin);
    return v;
}

[[maybe_unused]] static std::vector<Rule> linuxRules (const fs::path& home, const fs::path& cache, const fs::path& data, bool system)
{
    std::vector<Rule> v;
    const fs::path config = home / ".config";
    std::set<std::string> claimedNames { "thumbnails", "mozilla", "google-chrome", "chromium", "BraveSoftware", "vivaldi", "opera", "microsoft-edge" };
    {
        auto r = contents ("thumbnails", "thumbnails", "the picture previews of the file manager (~/.cache/thumbnails); made again when needed", Group::system, {});
        addIf (r.roots, cache / "thumbnails");
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("firefox", "firefox cache", "firefox's web cache and startup cache (history, passwords and bookmarks stay)", Group::browsers, {});
        firefox (r.roots, cache / "mozilla" / "firefox");
        if (! r.roots.empty()) v.push_back (r);
    }
    struct B { const char* id; const char* name; const char* dir; };
    for (const auto& b : { B { "chrome", "chrome", "google-chrome" }, B { "chromium", "chromium", "chromium" }, B { "brave", "brave", "BraveSoftware/Brave-Browser" },
                           B { "vivaldi", "vivaldi", "vivaldi" }, B { "edge", "edge", "microsoft-edge" }, B { "opera", "opera", "opera" } })
    {
        auto r = contents (b.id, juce::String (b.name) + " cache", "web cache, code cache and gpu cache of every profile (sign-ins, history and bookmarks stay)", Group::browsers, {});
        chromium (r.roots, cache / b.dir); chromium (r.roots, config / b.dir);
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("cache", "app caches (~/.cache)", "every other app's folder in ~/.cache (pip, fontconfig, mesa shaders, electron apps …); apps make them again", Group::apps, {});
        if (isDirNoFollow (cache))
            for (const auto& c : children (cache))
                if (isDirNoFollow (c) && claimedNames.count (c.filename().string()) == 0) r.roots.push_back (c);
        if (! r.roots.empty()) v.push_back (r);
    }
    {
        auto r = contents ("flatpak", "flatpak app caches", "the cache folder of every flatpak app (~/.var/app/*/cache)", Group::apps, {}, 0, false, false);
        const auto apps = home / ".var" / "app";
        if (isDirNoFollow (apps)) for (const auto& a : children (apps)) addIf (r.roots, a / "cache");
        if (! r.roots.empty()) v.push_back (r);
    }
    Rule trash; trash.id = "trash"; trash.name = "trash"; trash.what = "everything in the trash (~/.local/share/Trash), for good"; trash.group = Group::trash; trash.kind = Rule::Kind::trash; trash.defaultOn = false;
    trash.roots = { data / "Trash" };
    v.push_back (trash);
    if (system)
    {
        auto cmd = [&] (const char* id, const char* name, const char* what, Group g, const char* command, const char* estimate, const char* needs)
        {
            if (needs != nullptr && ! juce::File (needs).exists()) return;
            Rule r; r.id = id; r.name = name; r.what = what; r.group = g; r.kind = Rule::Kind::command; r.admin = true; r.defaultOn = false;
            r.command = command; r.estimate = estimate; v.push_back (r);
        };
        cmd ("journal", "system journal", "the systemd journal: keeps the last two weeks (journalctl --vacuum-time=2weeks, asks for your password)", Group::system,
             "journalctl --vacuum-time=2weeks", "/var/log/journal", "/var/log/journal");
        cmd ("apt", "apt package cache", "downloaded .deb packages (apt-get clean, asks for your password)", Group::packages, "apt-get clean", "/var/cache/apt/archives", "/var/cache/apt/archives");
        cmd ("dnf", "dnf package cache", "downloaded rpm packages (dnf clean packages, asks for your password)", Group::packages, "dnf clean packages", "/var/cache/dnf", "/var/cache/dnf");
        cmd ("pacman", "pacman package cache", "old package versions (pacman -Sc, asks for your password)", Group::packages, "pacman -Sc --noconfirm", "/var/cache/pacman/pkg", "/var/cache/pacman/pkg");
    }
    return v;
}

std::vector<Rule> rulesFor (const fs::path& home, const fs::path& local, const fs::path& temp)
{
   #if JUCE_WINDOWS
    return windowsRules (home, local, home / "AppData" / "Roaming", temp, {});
   #else
    juce::ignoreUnused (temp);
    return linuxRules (home, local, home / ".local" / "share", false);
   #endif
}

std::vector<Rule> rulesForThisSystem()
{
    const auto home = homeFolder();
   #if JUCE_WINDOWS
    auto local = env ("LOCALAPPDATA"); if (local.empty()) local = home / "AppData" / "Local";
    auto roaming = env ("APPDATA"); if (roaming.empty()) roaming = home / "AppData" / "Roaming";
    auto windir = env ("SystemRoot"); if (windir.empty()) windir = "C:\\Windows";
    return windowsRules (home, local, roaming, P (juce::File::getSpecialLocation (juce::File::tempDirectory).getFullPathName()), windir);
   #elif JUCE_LINUX
    auto cache = env ("XDG_CACHE_HOME"); if (cache.empty()) cache = home / ".cache";
    auto data = env ("XDG_DATA_HOME"); if (data.empty()) data = home / ".local" / "share";
    return linuxRules (home, cache, data, true);
   #else
    // macOS has its own putz (Swift); this build exists to develop the shared engine: caches are listed only
    auto r = contents ("caches", "~/Library/Caches (listed only)", "the mac putz cleans these; this build only lists them", Group::apps, { home / "Library" / "Caches" }, 0, true, false);
    return { r };
   #endif
}

// ---- dry run ------------------------------------------------------------------------------------------------------
Scan scan (const Rule& r, const std::atomic<bool>* cancel)
{
    Scan s;
    switch (r.kind)
    {
        case Rule::Kind::command:
        {
            s.readOnly = true;
            if (! r.estimate.empty() && isDirNoFollow (r.estimate))
            {
                Item it; it.path = r.estimate; it.bytes = sizeOf (r.estimate, it.files, s.links, s.unreadable, cancel);
                s.items.push_back (it); s.bytes = it.bytes; s.files = it.files;
            }
            s.note = "cleaned by: " + r.command;
            if (r.id == "journal") s.note = runQuiet ("journalctl --disk-usage").trim() + " · " + s.note;
            return s;
        }
        case Rule::Kind::trash:
        {
            std::uintmax_t n = 0;
            Item it; it.bytes = trashSize (n); it.files = n;
            it.path = r.roots.empty() ? fs::path ("recycle bin") : r.roots.front();
            if (it.bytes > 0 || n > 0) { s.items.push_back (it); s.bytes = it.bytes; s.files = n; }
            return s;
        }
        case Rule::Kind::contents:
            break;
    }
    s.readOnly = r.admin && ! isElevated();
    if (s.readOnly) s.note = "needs administrator: listed only";
    for (const auto& root : r.roots)
    {
        if (cancel != nullptr && cancel->load()) break;
        if (isLink (root)) { ++s.links; s.note = "a root is a link: skipped"; continue; }
        if (! isDirNoFollow (root)) continue;
        for (const auto& c : children (root, &s.unreadable))
        {
            if (cancel != nullptr && cancel->load()) break;
            if (r.minAgeHours > 0 && ageHours (c) < (double) r.minAgeHours) continue;
            Item it; it.path = c;
            if (isLink (c)) { it.link = true; ++s.links; }
            else it.bytes = sizeOf (c, it.files, s.links, s.unreadable, cancel);
            s.bytes += it.bytes; s.files += it.files;
            s.items.push_back (it);
        }
    }
    std::sort (s.items.begin(), s.items.end(), [] (const Item& a, const Item& b) { return a.bytes > b.bytes; });
    return s;
}

// ---- removing -----------------------------------------------------------------------------------------------------
// a tree, permanently, never through a link: links (and Windows reparse points) are removed as links
static bool removeTree (const fs::path& p, juce::String& error)
{
    std::error_code ec;
    if (isLink (p))
    {
       #if JUCE_WINDOWS
        const DWORD a = GetFileAttributesW (p.c_str());
        const BOOL ok = (a & FILE_ATTRIBUTE_DIRECTORY) != 0 ? RemoveDirectoryW (p.c_str()) : DeleteFileW (p.c_str());
        if (! ok) { error = "could not remove the link " + S (p); return false; }
        return true;
       #else
        fs::remove (p, ec);
        if (ec) error = juce::String (ec.message());
        return ! ec;
       #endif
    }
    if (isDirNoFollow (p))
    {
        bool ok = true;
        for (const auto& c : children (p)) ok = removeTree (c, error) && ok;
        fs::remove (p, ec);
        if (ec) { error = S (p) + ": " + juce::String (ec.message()); return false; }
        return ok;
    }
   #if JUCE_WINDOWS
    SetFileAttributesW (p.c_str(), FILE_ATTRIBUTE_NORMAL);   // (read-only files in caches)
   #endif
    fs::remove (p, ec);
    if (ec) { error = S (p) + ": " + juce::String (ec.message()); return false; }
    return true;
}

bool removeOne (const fs::path& p, Removal how, juce::String& error)
{
    std::error_code ec;
    if (! fs::exists (fs::symlink_status (p, ec))) return true;
    if (how == Removal::toTrash)
    {
        // Windows: the Recycle Bin (SHFileOperation, undoable); Linux: the freedesktop Trash (gio, with its .trashinfo)
        if (juce::File (S (p)).moveToTrash()) return ! fs::exists (fs::symlink_status (p, ec));
        error = "could not move to the " + juce::String (kWindows ? "recycle bin: " : "trash: ") + S (p);
        return false;
    }
    return removeTree (p, error);
}

Result remove (const Rule& r, const std::vector<Item>& items, Removal how, const std::atomic<bool>* cancel)
{
    Result res;
    if (r.kind == Rule::Kind::command) { for (auto& it : items) res.refused.add (S (it.path) + " (cleaned by its system tool only)"); return res; }
    if (r.kind == Rule::Kind::trash)
    {
        std::uintmax_t n = 0; const auto b = trashSize (n);
        juce::String e;
        if (emptyTrash (e)) { res.bytes = b; res.removed = (int) n; } else res.failed.add (e);
        return res;
    }
    if (r.admin && ! isElevated()) { for (auto& it : items) res.refused.add (S (it.path) + " (needs administrator)"); return res; }
    for (const auto& it : items)
    {
        if (cancel != nullptr && cancel->load()) break;
        // only a direct child of one of this rule's roots, reached without a link
        bool ok = false;
        for (const auto& root : r.roots)
            if (normal (it.path).parent_path() == normal (root) && safelyInside (root, it.path)) { ok = true; break; }
        if (! ok) { res.refused.add (S (it.path)); continue; }
        juce::String e;
        if (removeOne (it.path, how, e)) { res.bytes += it.bytes; ++res.removed; }
        else res.failed.add (e.isNotEmpty() ? e : S (it.path));
    }
    return res;
}

// ---- large and old files ------------------------------------------------------------------------------------------
std::vector<Item> findLarge (const fs::path& root, std::uintmax_t minBytes, int minAgeDays, int limit, const std::atomic<bool>* cancel)
{
    std::vector<Item> out;
    if (isLink (root) || ! isDirNoFollow (root)) return out;
    std::vector<fs::path> stack { root };
    std::error_code ec;
    while (! stack.empty())
    {
        if (cancel != nullptr && cancel->load()) break;
        const auto dir = stack.back(); stack.pop_back();
        for (const auto& c : children (dir))
        {
            if (isLink (c)) continue;                                  // never followed, never offered
            const auto st = fs::symlink_status (c, ec);
            if (ec) continue;
            if (fs::is_directory (st)) { stack.push_back (c); continue; }
            if (! fs::is_regular_file (st)) continue;
            const auto n = fs::file_size (c, ec);
            if (ec || n < minBytes) continue;
            if (minAgeDays > 0 && ageHours (c) < minAgeDays * 24.0) continue;
            Item it; it.path = c; it.bytes = n; it.files = 1;
            out.push_back (it);
        }
    }
    std::sort (out.begin(), out.end(), [] (const Item& a, const Item& b) { return a.bytes > b.bytes; });
    if ((int) out.size() > limit) out.resize ((size_t) limit);
    return out;
}

// ---- the recycle bin / trash --------------------------------------------------------------------------------------
#if ! JUCE_WINDOWS
static fs::path trashDir()
{
    auto data = env ("XDG_DATA_HOME"); if (data.empty()) data = homeFolder() / ".local" / "share";
   #if JUCE_MAC
    return homeFolder() / ".Trash";
   #else
    return data / "Trash";
   #endif
}
#endif

std::uintmax_t trashSize (std::uintmax_t& items)
{
    items = 0;
   #if JUCE_WINDOWS
    SHQUERYRBINFO info {}; info.cbSize = sizeof (info);
    if (SUCCEEDED (SHQueryRecycleBinW (nullptr, &info))) { items = (std::uintmax_t) info.i64NumItems; return (std::uintmax_t) info.i64Size; }
    return 0;
   #else
    int links = 0, unreadable = 0;
    const auto files = trashDir() / "files";
    std::uintmax_t total = 0;
    if (isDirNoFollow (files))
        for (const auto& c : children (files)) { std::uintmax_t f = 0; total += sizeOf (c, f, links, unreadable); ++items; }
    return total;
   #endif
}

bool emptyTrash (juce::String& error)
{
   #if JUCE_WINDOWS
    const HRESULT h = SHEmptyRecycleBinW (nullptr, nullptr, SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI | SHERB_NOSOUND);
    if (SUCCEEDED (h) || h == E_UNEXPECTED) return true;   // (E_UNEXPECTED: it was empty)
    error = "the recycle bin could not be emptied";
    return false;
   #elif JUCE_MAC
    error = "the mac putz empties the trash"; return false;
   #else
    bool ok = true;
    for (const char* sub : { "files", "info", "expunged" })
    {
        const auto d = trashDir() / sub;
        if (! isDirNoFollow (d)) continue;
        for (const auto& c : children (d)) ok = removeTree (c, error) && ok;
    }
    return ok;
   #endif
}

// ---- commands -----------------------------------------------------------------------------------------------------
juce::String runQuiet (const juce::String& command)
{
   #if JUCE_WINDOWS
    juce::ignoreUnused (command); return {};
   #else
    juce::ChildProcess c;
    if (! c.start (juce::StringArray { "sh", "-c", command + " 2>/dev/null" })) return {};
    auto out = c.readAllProcessOutput();
    c.waitForProcessToFinish (5000);
    return out;
   #endif
}

juce::String runPrivileged (const juce::String& command, int& exitCode)
{
    exitCode = -1;
   #if JUCE_LINUX
    juce::ChildProcess c;
    if (! c.start (juce::StringArray { "pkexec", "sh", "-c", command })) return "pkexec is not available: run in a terminal:  sudo " + command;
    auto out = c.readAllProcessOutput();
    c.waitForProcessToFinish (-1);
    exitCode = (int) c.getExitCode();
    return out;
   #else
    juce::ignoreUnused (command);
    return "not on this system";
   #endif
}

Disk homeDisk()
{
    Disk d;
    const juce::File h (juce::File::getSpecialLocation (juce::File::userHomeDirectory));
    d.total = (std::uintmax_t) juce::jmax ((juce::int64) 0, h.getVolumeTotalSize());
    d.free = (std::uintmax_t) juce::jmax ((juce::int64) 0, h.getBytesFreeOnVolume());
    d.name = h.getVolumeLabel();
    if (d.name.isEmpty()) d.name = kWindows ? h.getFullPathName().substring (0, 2) : juce::String ("home");
    return d;
}

// ---- headless ------------------------------------------------------------------------------------------------------
juce::String scanReport()
{
    juce::String out;
    out << "putz for " << systemName() << " - a dry run: nothing is removed\n";
    out << (isElevated() ? "running elevated\n" : "running as a normal user: system places are listed only\n");
    std::uintmax_t total = 0;
    for (const auto& r : rulesForThisSystem())
    {
        const auto s = scan (r);
        total += s.readOnly ? 0 : s.bytes;
        out << juce::String (groupName (r.group)).paddedRight (' ', 9) << r.name.paddedRight (' ', 28) << bytesText (s.bytes).paddedLeft (' ', 10)
            << "  " << juce::String ((int) s.items.size()) << " items" << (s.links > 0 ? ", " + juce::String (s.links) + " links (not followed)" : juce::String())
            << (s.readOnly ? "  [listed only]" : "") << (s.note.isNotEmpty() ? "  " + s.note : juce::String()) << "\n";
    }
    const auto d = homeDisk();
    out << "could be freed: " << bytesText (total) << " · disk " << d.name << ": " << bytesText (d.free) << " free of " << bytesText (d.total) << "\n";
    return out;
}

static void writeFile (const fs::path& p, std::size_t bytes, double hoursOld = 0.0)
{
    fs::create_directories (p.parent_path());
    juce::File f (S (p));
    juce::MemoryBlock mb (bytes, true);
    f.replaceWithData (mb.getData(), mb.getSize());
    if (hoursOld > 0.0) f.setLastModificationTime (juce::Time::getCurrentTime() - juce::RelativeTime::hours (hoursOld));
}

int selftest (juce::String& rep, bool withTrash)
{
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what) { rep << (ok ? "ok    " : "FAIL  ") << what << "\n"; if (! ok) ++failures; };
    const auto box = P (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("putz-selftest-" + juce::String (juce::Time::currentTimeMillis())).getFullPathName());
    const auto home = box / "home", outside = box / "precious";
   #if JUCE_WINDOWS
    const auto local = home / "AppData" / "Local", temp = local / "Temp";
    const auto cacheA = local / "CrashDumps", browserCache = local / "Google" / "Chrome" / "User Data" / "Default" / "Cache";
   #else
    const auto local = home / ".cache", temp = box / "tmp";
    const auto cacheA = local / "someapp", browserCache = local / "google-chrome" / "Default" / "Cache";
   #endif
    rep << "putz selftest on " << systemName() << " in " << S (box) << "\n";
    // the sandbox: caches, a browser cache, temp files old and new, a precious folder outside, a big old download
    writeFile (cacheA / "a.bin", 1000);
    writeFile (cacheA / "sub" / "b.bin", 2000);
    writeFile (browserCache / "Cache_Data" / "data_1", 3000);
    writeFile (temp / "old.tmp", 500, 72.0);
    writeFile (temp / "new.tmp", 500);
    writeFile (outside / "keep.txt", 777777);
    writeFile (home / "Downloads" / "big.iso", 3 * 1024 * 1024, 24.0 * 400);
    writeFile (home / "Downloads" / "small.txt", 10, 24.0 * 400);
    // a link inside a cache root that points out of it (a junction on Windows when a symbolic link is not allowed)
    bool haveLink = false;
    {
        std::error_code ec;
        fs::create_directory_symlink (outside, cacheA / "escape", ec);
        haveLink = ! ec;
       #if JUCE_WINDOWS
        if (! haveLink)
        {
            juce::ChildProcess c;
            if (c.start ("cmd /c mklink /J \"" + S (cacheA / "escape") + "\" \"" + S (outside) + "\"")) { c.waitForProcessToFinish (10000); haveLink = isLink (cacheA / "escape"); }
        }
       #endif
        rep << (haveLink ? "      a link from the cache to the precious folder made\n" : "      (no link could be made here: the link checks are skipped)\n");
    }

    auto rules = rulesFor (home, local, temp);
    auto find = [&] (const juce::String& id) -> const Rule* { for (auto& r : rules) if (r.id == id) return &r; return nullptr; };
   #if JUCE_WINDOWS
    const Rule* appRule = find ("appcaches"); const Rule* browser = find ("chrome"); const Rule* tempRule = find ("temp");
   #else
    const Rule* appRule = find ("cache"); const Rule* browser = find ("chrome"); const Rule* tempRule = nullptr;
   #endif
    check (appRule != nullptr && browser != nullptr, "the rules see the sandbox's app cache and browser cache");
    if (appRule == nullptr || browser == nullptr) { juce::String e; removeTree (box, e); return failures; }

    // a dry run removes nothing, never follows the link, never counts what is behind it
    const auto s = scan (*appRule);
    check (s.bytes == 3000, "dry run: the app cache holds 3000 bytes (" + juce::String ((juce::int64) s.bytes) + "), the 777777 behind the link not counted");
    if (haveLink) check (s.links >= 1 && std::any_of (s.items.begin(), s.items.end(), [] (const Item& i) { return i.link; }), "the link is listed as a link, not followed");
    check (fs::exists (cacheA / "a.bin") && fs::exists (cacheA / "sub" / "b.bin"), "a dry run removes nothing");
    const auto sb = scan (*browser);
    check (sb.bytes == 3000 && ! sb.items.empty(), "the browser cache is found (" + juce::String ((juce::int64) sb.bytes) + " bytes)");
    if (tempRule != nullptr)
    {
        const auto st = scan (*tempRule);
        check (st.items.size() == 1 && st.items[0].path.filename() == "old.tmp", "temp: only the file older than a day");
    }

    // removing: refused outside the rule, refused through a link, the found items gone, the precious folder intact
    {
        Item forged; forged.path = outside / "keep.txt";
        auto r = remove (*appRule, { forged }, Removal::permanently);
        check (r.removed == 0 && r.refused.size() == 1 && fs::exists (outside / "keep.txt"), "an item outside the rule's roots is refused");
        if (haveLink)
        {
            Item through; through.path = cacheA / "escape" / "keep.txt";
            auto r2 = remove (*appRule, { through }, Removal::permanently);
            check (r2.removed == 0 && r2.refused.size() == 1 && fs::exists (outside / "keep.txt"), "an item reached through a link is refused");
        }
        Item root; root.path = cacheA;
        auto r3 = remove (*appRule, { root }, Removal::permanently);
        check (r3.removed == 0 && fs::exists (cacheA / "a.bin"), "a rule's root itself is never removed");
    }
    {
        auto r = remove (*appRule, s.items, Removal::permanently);
        check (r.removed == (int) s.items.size() && r.failed.isEmpty(), "every found item of the app cache removed (" + juce::String (r.removed) + ")");
        check (! fs::exists (cacheA / "a.bin") && ! fs::exists (cacheA / "sub") && fs::exists (cacheA), "the cache is empty, its folder kept");
        check (fs::exists (outside / "keep.txt") && fs::file_size (outside / "keep.txt") == 777777, "the folder behind the link is untouched");
    }
    if (! withTrash)
        rep << "      (the move to the " << (kWindows ? "recycle bin" : "trash") << " is checked with --with-trash: it would leave a test folder in yours)\n";
    else
    {
        // to the recycle bin / trash (soft: a bare CI machine may have no desktop trash)
        auto r = remove (*browser, sb.items, Removal::toTrash);
        if (r.removed == (int) sb.items.size()) rep << "ok    the browser cache went to the " << (kWindows ? "recycle bin" : "trash") << "\n";
        else rep << "note  moving to the trash failed here (" << r.failed.joinIntoString ("; ") << "): permanently is the other choice\n";
        check (fs::exists (browserCache), "the browser's cache folder itself stays");
    }
    {
        const auto big = findLarge (home / "Downloads", 1024 * 1024, 365, 50);
        check (big.size() == 1 && big[0].path.filename() == "big.iso", "large and old: the 3 mb file of 400 days, not the small one");
        if (haveLink)
        {
            writeFile (outside / "huge.bin", 2 * 1024 * 1024, 24.0 * 400);
            const auto viaLink = findLarge (cacheA, 1024 * 1024, 0, 50);
            check (viaLink.empty(), "large and old never looks behind a link");
        }
    }
    {
        juce::String e;
        removeTree (box, e);
        check (! fs::exists (box), "the sandbox removed");
    }
    rep << (failures == 0 ? "all good\n" : juce::String (failures) + " failure(s)\n");
    return failures;
}
} // namespace putz
