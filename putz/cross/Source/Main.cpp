// putz for Windows and Linux — the window, in the faltung look of the mac putz: a dark slate sidebar with the page
// codes, one flat colour field per page, lowercase Inter and IBM Plex Mono, skewed parallelograms, a wireframe solid.
//   putz              the app
//   putz --scan       a dry run of every rule of this system, printed (nothing is removed)
//   putz --selftest   the safety checks in a sandbox (see Core.h); --report <file> also writes the output to a file;
//                     --with-trash also moves a sandbox folder to the recycle bin / trash (for CI machines)
#include "Core.h"
#include "Ui.h"
#include <juce_gui_extra/juce_gui_extra.h>
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
#endif

using namespace putz;
namespace ui = fal::ui;
using juce::Colour;

// ---- look --------------------------------------------------------------------------------------------------------
struct Look
{
    Colour ground, ink, dim, fill, paper;
    static Look of (juce::uint32 g, juce::uint32 a)
    {
        Look l; l.ground = Colour (g); l.ink = ui::inkFor (l.ground); l.fill = Colour (a);
        if (std::abs (l.fill.getPerceivedBrightness() - l.ground.getPerceivedBrightness()) < 0.12f) l.fill = l.ink;
        l.dim = l.ink.withAlpha (0.6f);
        l.paper = l.ground.getPerceivedBrightness() > 0.42f ? l.ground.interpolatedWith (juce::Colours::white, 0.55f) : l.ground.interpolatedWith (juce::Colours::black, 0.3f);
        return l;
    }
};

enum class Page { health, clean, large, system };
struct PageInfo { Page page; const char* code; const char* title; const char* subtitle; juce::uint32 ground, accent; };
static const PageInfo kPages[] = {
    { Page::health, "hc0", "health", "how this computer is doing, and what there is to clean", 0xffc9b53b, 0xfff4f2ec },
    { Page::clean, "cl1", "clean", "temp files, caches, browsers, the bin - analyse first, then clean", 0xff79e04a, 0xff2f4a52 },
    { Page::large, "dk4", "large and old", "the biggest files you have not opened in a long time", 0xfff4f9fb, 0xff9fd3ec },
    { Page::system, "mt7", "system", "places that need the system's permission", 0xfffbfbf8, 0xff2f7fd1 },
};

// a small parallelogram button in the house style
struct Link : juce::Component
{
    juce::String text; Look look; bool lit = false, enabled = true; std::function<void()> onClick;
    Link (juce::String t) : text (std::move (t)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
        const auto shape = ui::skewRect (b.withTrimmedRight (b.getHeight() * 0.35f), 0.35f);
        g.setColour (look.ink.withAlpha (enabled ? 1.0f : 0.35f));
        if (lit) { g.setColour (look.fill.withAlpha (enabled ? 1.0f : 0.4f)); g.fillPath (shape); g.setColour (ui::inkFor (look.fill)); }
        else g.strokePath (shape, juce::PathStrokeType (1.0f));
        g.setFont (ui::mono (12.0f, true));
        g.drawText (text, b, juce::Justification::centred);
    }
    void mouseDown (const juce::MouseEvent&) override { if (enabled && onClick) onClick(); }
};

// the wireframe solid of the header (turns while putz works)
struct Solid : juce::Component, juce::Timer
{
    Look look; bool busy = false; float a = 0.5f;
    Solid() { startTimerHz (30); }
    void timerCallback() override { a += busy ? 0.05f : 0.004f; repaint(); }
    void paint (juce::Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float r = (float) getHeight() * 0.36f;
        std::array<juce::Point<float>, 8> p;
        for (int i = 0; i < 8; ++i)
        {
            const float x = (i & 1) ? 1.f : -1.f, y = (i & 2) ? 1.f : -1.f, z = (i & 4) ? 1.f : -1.f;
            const float x1 = x * std::cos (a) - z * std::sin (a), z1 = x * std::sin (a) + z * std::cos (a);
            const float y1 = y * std::cos (0.5f) - z1 * std::sin (0.5f);
            p[(size_t) i] = { c.x + x1 * r * 0.8f, c.y + y1 * r * 0.8f };
        }
        g.setColour (look.ink.withAlpha (0.8f));
        for (int i = 0; i < 8; ++i) for (int b = 0; b < 3; ++b) { const int j = i ^ (1 << b); if (j > i) g.drawLine ({ p[(size_t) i], p[(size_t) j] }, 1.0f); }
        juce::Path face; face.startNewSubPath (p[2]); face.lineTo (p[3]); face.lineTo (p[7]); face.lineTo (p[6]); face.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillPath (face);
    }
};

// ---- a scrolling list of rows ----------------------------------------------------------------------------------------
struct Rows : juce::Component
{
    struct Row { juce::String left, mid, right; bool toggle = false, on = false, dim = false, link = false; };
    std::vector<Row> rows; Look look; int selected = -1, rowH = 22; float leftW = 0.55f, midW = 0.27f;
    std::function<void (int)> onSelect, onToggle;
    void set (std::vector<Row> r) { rows = std::move (r); setSize (getWidth(), juce::jmax (40, (int) rows.size() * rowH + 4)); repaint(); }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < (int) rows.size(); ++i)
        {
            const auto& r = rows[(size_t) i];
            auto b = juce::Rectangle<float> (0.0f, (float) (i * rowH), (float) getWidth(), (float) rowH);
            if (i == selected) { g.setColour (look.fill.withAlpha (0.35f)); g.fillPath (ui::skewRect (b.reduced (2.0f, 1.0f), 0.2f)); }
            g.setColour (look.ink.withAlpha (r.dim ? 0.45f : 1.0f));
            float x = 6.0f;
            if (r.toggle)
            {
                auto t = ui::skewRect ({ x, b.getCentreY() - 5.0f, 16.0f, 10.0f });
                if (r.on) g.fillPath (t); else g.strokePath (t, juce::PathStrokeType (1.0f));
                x += 28.0f;
            }
            g.setFont (ui::mono (11.0f, i == selected));
            const float w = b.getWidth(), rightX = w * (leftW + midW);
            g.drawText (r.left, juce::Rectangle<float> (x, b.getY(), w * leftW - x - 6.0f, b.getHeight()), juce::Justification::centredLeft, true);
            g.setColour (look.ink.withAlpha (0.6f));
            g.drawText (r.mid, juce::Rectangle<float> (w * leftW, b.getY(), w * midW, b.getHeight()), juce::Justification::centredLeft, true);
            g.setColour (look.ink.withAlpha (r.dim ? 0.45f : 1.0f));
            g.drawText (r.right, juce::Rectangle<float> (rightX, b.getY(), w - rightX - 6.0f, b.getHeight()), juce::Justification::centredRight, true);
        }
        if (rows.empty()) { g.setColour (look.dim); g.setFont (ui::mono (11.0f)); g.drawText ("(nothing yet)", getLocalBounds().reduced (6, 0), juce::Justification::topLeft); }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = e.y / rowH;
        if (i < 0 || i >= (int) rows.size()) return;
        if (rows[(size_t) i].toggle && e.x < 34) { if (onToggle) onToggle (i); return; }
        selected = i; repaint();
        if (onSelect) onSelect (i);
    }
};

struct Scroll : juce::Viewport
{
    Rows rows;
    Scroll() { setViewedComponent (&rows, false); setScrollBarsShown (true, false); setScrollBarThickness (8); }
    void resized() override { juce::Viewport::resized(); rows.setSize (getMaximumVisibleWidth(), rows.getHeight()); }
};

// ---- pages -------------------------------------------------------------------------------------------------------------
class Pages;
struct PageView : juce::Component
{
    Look look; std::function<void (bool)> onBusy; std::function<void (juce::String)> onStatus;
    virtual void shown() {}
};

static Removal gRemoval = Removal::toTrash;
static juce::String binName() { return systemName() == "windows" ? "recycle bin" : "trash"; }

/** confirm a removal: exactly what goes, how, and where to */
static void confirm (juce::Component* parent, const juce::String& title, const std::vector<Item>& items, bool forGood, std::function<void()> go)
{
    std::uintmax_t bytes = 0; for (auto& i : items) bytes += i.bytes;
    juce::String msg;
    msg << (int) items.size() << " items, " << bytesText (bytes) << (forGood ? " - removed for good, not to the " + binName() : " - moved to the " + binName() + " (you can put them back)") << ":\n\n";
    for (int i = 0; i < juce::jmin (14, (int) items.size()); ++i) msg << juce::String (items[(size_t) i].path.wstring().c_str()) << (items[(size_t) i].link ? "  (a link: only the link goes)" : "") << "\n";
    if (items.size() > 14) msg << "... and " << (int) items.size() - 14 << " more (listed on the page)\n";
    juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::WarningIcon).withTitle (title).withMessage (msg)
                                      .withButton (forGood ? "remove for good" : "move to the " + binName(), 1).withButton ("cancel", 0).withAssociatedComponent (parent),
                                  [go] (int r) { if (r == 1) go(); });
}

// ---- cl1 clean ---------------------------------------------------------------------------------------------------------
struct CleanPage : PageView, juce::Thread
{
    std::vector<Rule> rules; std::vector<Scan> scans; std::vector<bool> on;
    Scroll list, items; Link analyse { "analyse" }, clean { "clean..." }, how { "to the bin" };
    int sel = -1; std::atomic<bool> cancel { false }; juce::String totalText;
    std::function<void (std::uintmax_t)> onTotal;

    CleanPage() : juce::Thread ("putz scan")
    {
        rules = rulesForThisSystem(); scans.resize (rules.size()); for (auto& r : rules) on.push_back (r.defaultOn && r.kind == Rule::Kind::contents);
        for (auto* c : std::initializer_list<juce::Component*> { &list, &items, &analyse, &clean, &how }) addAndMakeVisible (c);
        items.rows.leftW = 0.70f; items.rows.midW = 0.14f;
        list.rows.onToggle = [this] (int i) { if (i < (int) on.size() && rules[(size_t) i].kind != Rule::Kind::command) { on[(size_t) i] = ! on[(size_t) i]; refresh(); } };
        list.rows.onSelect = [this] (int i) { sel = i; showItems(); };
        analyse.onClick = [this] { if (! isThreadRunning()) { cancel = false; if (onBusy) onBusy (true); startThread(); } };
        clean.onClick = [this] { askClean(); };
        how.onClick = [this] { gRemoval = gRemoval == Removal::toTrash ? Removal::permanently : Removal::toTrash; refresh(); };
        refresh();
    }
    ~CleanPage() override { cancel = true; stopThread (4000); }
    void run() override
    {
        std::vector<Scan> out (rules.size());
        for (size_t i = 0; i < rules.size() && ! threadShouldExit() && ! cancel; ++i)
        {
            const auto name = rules[i].name;
            juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<CleanPage> (this), name] { if (sp && sp->onStatus) sp->onStatus ("looking at " + name + " ..."); });
            out[i] = scan (rules[i], &cancel);
        }
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<CleanPage> (this), out]
        {
            if (! sp) return;
            sp->scans = out; sp->refresh(); sp->showItems();
            if (sp->onBusy) sp->onBusy (false);
            if (sp->onStatus) sp->onStatus ("analysed: " + sp->totalText + " can go (nothing was removed)");
        });
    }
    std::uintmax_t chosenBytes() const
    {
        std::uintmax_t t = 0;
        for (size_t i = 0; i < rules.size(); ++i) if (on[i] && ! scans[i].readOnly && rules[i].kind != Rule::Kind::command) t += scans[i].bytes;
        return t;
    }
    void refresh()
    {
        std::vector<Rows::Row> r;
        for (size_t i = 0; i < rules.size(); ++i)
        {
            const auto& s = scans[i];
            Rows::Row row; row.toggle = rules[i].kind != Rule::Kind::command; row.on = on[i];
            row.left = rules[i].name; row.mid = groupName (rules[i].group) + (rules[i].admin ? (rules[i].kind == Rule::Kind::command ? " · system tool" : " · administrator") : "");
            row.right = s.items.empty() && s.bytes == 0 ? juce::String ("-") : bytesText (s.bytes);
            row.dim = s.readOnly || rules[i].kind == Rule::Kind::command;
            r.push_back (row);
        }
        list.rows.look = look; list.rows.set (r); list.resized();
        totalText = bytesText (chosenBytes());
        how.text = gRemoval == Removal::toTrash ? "to the " + binName() : "for good"; how.lit = gRemoval == Removal::permanently;
        for (auto* l : { &analyse, &clean, &how }) l->look = look;
        clean.text = "clean " + totalText + "...";
        repaint();
    }
    void showItems()
    {
        std::vector<Rows::Row> r;
        if (sel >= 0 && sel < (int) rules.size())
            for (const auto& it : scans[(size_t) sel].items)
            {
                Rows::Row row; row.left = juce::String (it.path.wstring().c_str()); row.right = it.link ? juce::String ("link") : bytesText (it.bytes);
                row.mid = it.files > 0 ? juce::String ((juce::int64) it.files) + " files" : juce::String(); row.link = it.link;
                r.push_back (row);
                if (r.size() >= 400) { Rows::Row more; more.left = "... (" + juce::String ((int) scans[(size_t) sel].items.size() - 400) + " more)"; r.push_back (more); break; }
            }
        items.rows.look = look; items.rows.set (r); items.resized(); repaint();
    }
    void askClean()
    {
        std::vector<Item> all; std::vector<std::pair<size_t, std::vector<Item>>> per;
        for (size_t i = 0; i < rules.size(); ++i)
            if (on[i] && ! scans[i].readOnly && rules[i].kind != Rule::Kind::command && ! scans[i].items.empty())
            { per.push_back ({ i, scans[i].items }); all.insert (all.end(), scans[i].items.begin(), scans[i].items.end()); }
        if (all.empty()) { if (onStatus) onStatus ("nothing to clean: analyse first, and tick what should go"); return; }
        bool bin = false; for (auto& p : per) bin |= rules[p.first].kind == Rule::Kind::trash;
        confirm (this, "clean", all, gRemoval == Removal::permanently || bin, [this, per]
        {
            std::uintmax_t freed = 0; int failed = 0, refused = 0;
            for (auto& [i, its] : per) { auto res = remove (rules[i], its, gRemoval); freed += res.bytes; failed += res.failed.size(); refused += res.refused.size(); scans[i] = Scan(); }
            refresh(); showItems();
            if (onTotal) onTotal (freed);
            if (onStatus) onStatus ("cleaned " + bytesText (freed) + (failed > 0 ? ", " + juce::String (failed) + " in use or locked (left)" : juce::String())
                                    + (refused > 0 ? ", " + juce::String (refused) + " refused" : juce::String()));
        });
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (look.paper); g.fillRect (list.getBounds().expanded (8)); g.fillRect (items.getBounds().expanded (8));
        g.setColour (look.ink); g.setFont (ui::mono (10.0f));
        g.drawText ("what putz looks at (tick = clean it)", list.getX(), list.getY() - 26, 300, 14, juce::Justification::left);
        g.drawText (sel >= 0 && sel < (int) rules.size() ? rules[(size_t) sel].what : juce::String ("click a line to see exactly what it found"), items.getX(), items.getY() - 26, items.getWidth(), 14, juce::Justification::left, true);
    }
    void resized() override
    {
        auto b = getLocalBounds();
        auto bar = b.removeFromBottom (34);
        analyse.setBounds (bar.removeFromLeft (110)); bar.removeFromLeft (10);
        clean.setBounds (bar.removeFromLeft (190)); bar.removeFromLeft (10);
        how.setBounds (bar.removeFromLeft (170));
        b.removeFromBottom (14); b.removeFromTop (30);
        list.setBounds (b.removeFromLeft (b.getWidth() * 46 / 100).reduced (8)); b.removeFromLeft (16);
        items.setBounds (b.reduced (8));
    }
};

// ---- dk4 large and old ------------------------------------------------------------------------------------------------
struct LargePage : PageView, juce::Thread
{
    juce::File folder { juce::File::getSpecialLocation (juce::File::userHomeDirectory) };
    Link choose { "choose a folder..." }, size { "" }, age { "" }, find { "find" }, go { "move to the bin..." };
    Scroll list; std::vector<Item> found; std::vector<bool> on; std::atomic<bool> cancel { false };
    int sizeStep = 2, ageStep = 2; std::unique_ptr<juce::FileChooser> chooser;
    static constexpr int kMB[] = { 10, 50, 100, 500, 1000 }; static constexpr int kDays[] = { 0, 30, 90, 180, 365 };

    LargePage() : juce::Thread ("putz large")
    {
        for (auto* c : std::initializer_list<juce::Component*> { &choose, &size, &age, &find, &go, &list }) addAndMakeVisible (c);
        list.rows.leftW = 0.62f; list.rows.midW = 0.22f;
        choose.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("a folder to look in", folder);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                  [this] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) { folder = fc.getResult(); refresh(); } });
        };
        size.onClick = [this] { sizeStep = (sizeStep + 1) % 5; refresh(); };
        age.onClick = [this] { ageStep = (ageStep + 1) % 5; refresh(); };
        find.onClick = [this] { if (! isThreadRunning()) { cancel = false; if (onBusy) onBusy (true); startThread(); } };
        go.onClick = [this] { askRemove(); };
        list.rows.onToggle = [this] (int i) { if (i < (int) on.size()) { on[(size_t) i] = ! on[(size_t) i]; refresh(); } };
        refresh();
    }
    ~LargePage() override { cancel = true; stopThread (4000); }
    void run() override
    {
        const fs::path root (folder.getFullPathName().toWideCharPointer());
        auto res = findLarge (root, (std::uintmax_t) kMB[sizeStep] * 1000 * 1000, kDays[ageStep], 500, &cancel);
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<LargePage> (this), res]
        {
            if (! sp) return;
            sp->found = res; sp->on.assign (res.size(), false); sp->refresh();
            if (sp->onBusy) sp->onBusy (false);
            if (sp->onStatus) sp->onStatus (juce::String ((int) res.size()) + " files found - tick the ones to move to the " + binName());
        });
    }
    void refresh()
    {
        for (auto* l : { &choose, &size, &age, &find, &go }) l->look = look;
        size.text = "at least " + juce::String (kMB[sizeStep]) + " mb";
        age.text = kDays[ageStep] == 0 ? juce::String ("any age") : "untouched " + juce::String (kDays[ageStep]) + " days";
        std::vector<Rows::Row> r; std::uintmax_t chosen = 0; int n = 0;
        for (size_t i = 0; i < found.size(); ++i)
        {
            Rows::Row row; row.toggle = true; row.on = on[i]; row.left = juce::String (found[i].path.wstring().c_str());
            const auto t = juce::File (row.left).getLastModificationTime();
            row.mid = "last changed " + t.formatted ("%Y-%m-%d"); row.right = bytesText (found[i].bytes);
            r.push_back (row); if (on[i]) { chosen += found[i].bytes; ++n; }
        }
        list.rows.look = look; list.rows.set (r); list.resized();
        go.text = n > 0 ? "move " + juce::String (n) + " (" + bytesText (chosen) + ") to the " + binName() + "..." : "tick files to move them";
        go.enabled = n > 0;
        repaint();
    }
    void askRemove()
    {
        std::vector<Item> chosen; for (size_t i = 0; i < found.size(); ++i) if (on[i]) chosen.push_back (found[i]);
        if (chosen.empty()) return;
        confirm (this, "large and old files", chosen, false, [this, chosen]
        {
            int moved = 0; juce::StringArray failed; std::uintmax_t bytes = 0;
            for (auto& it : chosen) { juce::String e; if (removeOne (it.path, Removal::toTrash, e)) { ++moved; bytes += it.bytes; } else failed.add (e); }
            std::vector<Item> keep; for (size_t i = 0; i < found.size(); ++i) if (! on[i]) keep.push_back (found[i]);
            found = keep; on.assign (found.size(), false); refresh();
            if (onStatus) onStatus (juce::String (moved) + " files (" + bytesText (bytes) + ") moved to the " + binName() + (failed.isEmpty() ? juce::String() : ", " + juce::String (failed.size()) + " could not be moved"));
        });
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (look.paper); g.fillRect (list.getBounds().expanded (8));
        g.setColour (look.ink); g.setFont (ui::mono (11.0f, true));
        g.drawText (folder.getFullPathName(), 0, 0, getWidth(), 18, juce::Justification::left, true);
        g.setFont (ui::mono (10.0f)); g.setColour (look.dim);
        g.drawText ("files only, largest first; links are never followed; nothing moves until you tick it and confirm", 0, 56, getWidth(), 14, juce::Justification::left, true);
    }
    void resized() override
    {
        auto b = getLocalBounds();
        auto row = b.withTrimmedTop (22).removeFromTop (28);
        choose.setBounds (row.removeFromLeft (170)); row.removeFromLeft (10);
        size.setBounds (row.removeFromLeft (140)); row.removeFromLeft (10);
        age.setBounds (row.removeFromLeft (170)); row.removeFromLeft (10);
        find.setBounds (row.removeFromLeft (80));
        auto bar = b.removeFromBottom (34); go.setBounds (bar.removeFromLeft (360));
        b.removeFromBottom (14); b.removeFromTop (84);
        list.setBounds (b.reduced (8));
    }
};

// ---- mt7 system --------------------------------------------------------------------------------------------------------
struct SystemPage : PageView, juce::Thread
{
    std::vector<Rule> rules; std::vector<Scan> scans; Scroll list; Link refresh { "look again" }, act { "" }, elevate { "restart as administrator" };
    int sel = -1;
    SystemPage() : juce::Thread ("putz system")
    {
        for (auto& r : rulesForThisSystem()) if (r.admin || r.kind == Rule::Kind::trash) rules.push_back (r);
        scans.resize (rules.size());
        for (auto* c : std::initializer_list<juce::Component*> { &list, &refresh, &act, &elevate }) addAndMakeVisible (c);
        elevate.setVisible (systemName() == "windows" && ! isElevated());
        refresh.onClick = [this] { if (! isThreadRunning()) { if (onBusy) onBusy (true); startThread(); } };
        list.rows.onSelect = [this] (int i) { sel = i; update(); };
        act.onClick = [this] { doAction(); };
        elevate.onClick = []
        {
           #if JUCE_WINDOWS
            const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName();
            if ((INT_PTR) ShellExecuteW (nullptr, L"runas", exe.toWideCharPointer(), nullptr, nullptr, SW_SHOWNORMAL) > 32)
                juce::JUCEApplication::getInstance()->systemRequestedQuit();
           #endif
        };
    }
    ~SystemPage() override { stopThread (4000); }
    void shown() override { if (! isThreadRunning()) { if (onBusy) onBusy (true); startThread(); } }
    void run() override
    {
        std::vector<Scan> out (rules.size());
        for (size_t i = 0; i < rules.size() && ! threadShouldExit(); ++i) out[i] = scan (rules[i]);
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<SystemPage> (this), out] { if (sp) { sp->scans = out; sp->update(); if (sp->onBusy) sp->onBusy (false); } });
    }
    void update()
    {
        std::vector<Rows::Row> r;
        for (size_t i = 0; i < rules.size(); ++i)
        {
            Rows::Row row; row.left = rules[i].name; row.right = bytesText (scans[i].bytes);
            row.mid = rules[i].kind == Rule::Kind::command ? "system tool" : rules[i].kind == Rule::Kind::trash ? binName() : (scans[i].readOnly ? "administrator: listed only" : "administrator");
            r.push_back (row);
        }
        list.rows.look = look; list.rows.selected = sel; list.rows.set (r); list.resized();
        for (auto* l : { &refresh, &act, &elevate }) l->look = look;
        act.setVisible (sel >= 0);
        if (sel >= 0 && sel < (int) rules.size())
        {
            const auto& rule = rules[(size_t) sel];
            act.text = rule.kind == Rule::Kind::command ? "run it (asks for your password)" : rule.kind == Rule::Kind::trash ? "empty the " + binName() + "..." : "clean...";
            act.enabled = rule.kind != Rule::Kind::contents || ! scans[(size_t) sel].readOnly;
        }
        repaint();
    }
    void doAction()
    {
        if (sel < 0 || sel >= (int) rules.size()) return;
        const auto rule = rules[(size_t) sel];
        const auto s = scans[(size_t) sel];
        if (rule.kind == Rule::Kind::command)
        {
            juce::AlertWindow::showAsync (juce::MessageBoxOptions().withIconType (juce::MessageBoxIconType::QuestionIcon).withTitle (rule.name)
                                              .withMessage ("putz will run, as administrator (the system asks for your password):\n\n    " + rule.command + "\n\n" + rule.what)
                                              .withButton ("run it", 1).withButton ("cancel", 0).withAssociatedComponent (this),
                [this, rule] (int r)
                {
                    if (r != 1) return;
                    int code = -1; const auto out = runPrivileged (rule.command, code);
                    if (onStatus) onStatus (rule.command + (code == 0 ? ": done" : ": not run (exit " + juce::String (code) + ")") + (out.trim().isNotEmpty() ? " - " + out.trim().upToFirstOccurrenceOf ("\n", false, false) : juce::String()));
                    shown();
                });
            return;
        }
        if (s.items.empty()) { if (onStatus) onStatus ("nothing there"); return; }
        confirm (this, rule.name, s.items, true, [this, rule, s]
        {
            auto res = remove (rule, s.items, Removal::permanently);   // (system places and the bin: for good, as their own tools do)
            if (onStatus) onStatus (rule.name + ": " + bytesText (res.bytes) + " removed" + (res.failed.isEmpty() ? juce::String() : ", " + juce::String (res.failed.size()) + " in use"));
            shown();
        });
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (look.paper); g.fillRect (list.getBounds().expanded (8));
        g.setColour (look.ink); g.setFont (ui::mono (10.0f));
        juce::String head = isElevated() ? "putz runs as administrator: these can be cleaned" : (systemName() == "windows" ? "putz runs as you: the windows places are listed only (restart as administrator to clean them)"
                                                                                                                         : "the system's own tools clean these, through pkexec: the system asks for your password");
        g.drawText (head, list.getX(), 0, getWidth(), 14, juce::Justification::left, true);
        if (sel >= 0 && sel < (int) rules.size())
        {
            g.setColour (look.dim);
            g.drawFittedText (rules[(size_t) sel].what + (scans[(size_t) sel].note.isNotEmpty() ? "\n" + scans[(size_t) sel].note : juce::String()),
                              list.getX(), list.getBottom() + 14, getWidth() - 20, 32, juce::Justification::topLeft, 3);
        }
    }
    void resized() override
    {
        auto b = getLocalBounds();
        auto bar = b.removeFromBottom (34);
        refresh.setBounds (bar.removeFromLeft (130)); bar.removeFromLeft (10);
        act.setBounds (bar.removeFromLeft (280)); bar.removeFromLeft (10);
        elevate.setBounds (bar.removeFromLeft (240));
        b.removeFromBottom (60); b.removeFromTop (26);
        list.setBounds (b.reduced (8));
    }
};

// ---- hc0 health -------------------------------------------------------------------------------------------------------
struct HealthPage : PageView
{
    std::uintmax_t freed = 0; Link go { "analyse on the clean page" }; std::function<void()> onGo;
    HealthPage() { addAndMakeVisible (go); go.onClick = [this] { if (onGo) onGo(); }; }
    void paint (juce::Graphics& g) override
    {
        go.look = look;
        const auto d = homeDisk();
        g.setColour (look.ink);
        auto stat = [&] (int x, int y, const juce::String& label, const juce::String& value, const juce::String& sub)
        {
            g.setColour (look.dim); g.setFont (ui::mono (10.0f)); g.drawText (label, x, y, 300, 14, juce::Justification::left);
            g.setColour (look.ink); g.setFont (ui::sans (22.0f, true)); g.drawText (value, x, y + 14, 300, 28, juce::Justification::left);
            g.setColour (look.dim); g.setFont (ui::mono (10.0f)); g.drawText (sub, x, y + 42, 300, 14, juce::Justification::left);
        };
        stat (0, 0, "disk " + d.name, bytesText (d.free) + " free", "of " + bytesText (d.total));
        std::uintmax_t n = 0; const auto bin = trashSize (n);
        stat (300, 0, binName(), bytesText (bin), juce::String ((juce::int64) n) + " items");
        stat (600, 0, "freed this time", bytesText (freed), isElevated() ? "running as administrator" : "running as you");
        // the disk as a skewed bar
        auto bar = juce::Rectangle<float> (0.0f, 90.0f, (float) getWidth() - 20.0f, 22.0f);
        g.setColour (look.ink.withAlpha (0.25f)); g.strokePath (ui::skewRect (bar, 0.6f), juce::PathStrokeType (1.0f));
        const float used = d.total > 0 ? (float) ((double) (d.total - d.free) / (double) d.total) : 0.0f;
        g.setColour (look.fill); g.fillPath (ui::skewRect (bar.withWidth (bar.getWidth() * used), 0.6f));
        g.setColour (look.ink); g.setFont (ui::mono (10.0f));
        g.drawText (juce::String (juce::roundToInt (used * 100.0f)) + "% used", bar.translated (0, 26).toNearestInt(), juce::Justification::left);
        g.setFont (ui::sans (13.0f));
        g.drawFittedText ("putz for " + systemName() + " looks at temp files, browser and app caches, the " + binName() + " and the places that need the system's permission. "
                          "nothing is removed by looking: every page shows exactly what it found first, removing asks again, "
                          "and things go to the " + binName() + " unless you choose otherwise. links are never followed.",
                          0, 160, getWidth() - 40, 80, juce::Justification::topLeft, 4);
    }
    void resized() override { go.setBounds (0, 250, 240, 30); }
};

// ---- the window ----------------------------------------------------------------------------------------------------------
class MainView : public juce::Component
{
public:
    MainView()
    {
        pages[0] = &health; pages[1] = &clean; pages[2] = &large; pages[3] = &system;
        for (int i = 0; i < 4; ++i)
        {
            auto* p = pages[i];
            p->look = Look::of (kPages[i].ground, kPages[i].accent);
            p->onBusy = [this] (bool b) { solid.busy = b; };
            p->onStatus = [this] (juce::String s) { status = std::move (s); repaint(); };
            addChildComponent (p);
        }
        clean.onTotal = [this] (std::uintmax_t b) { health.freed += b; };
        health.onGo = [this] { show (1); clean.analyse.onClick(); };
        clean.refresh();
        addAndMakeVisible (solid);
        show (0);
        setSize (1100, 720);
    }
    void show (int i)
    {
        current = i;
        for (int k = 0; k < 4; ++k) pages[k]->setVisible (k == i);
        solid.look = pages[i]->look;
        pages[i]->shown();
        if (i == 1) clean.refresh();
        resized(); repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const auto side = Look::of (0xff1a242c, 0xff5aaad8);
        auto b = getLocalBounds();
        auto s = b.removeFromLeft (210);
        g.setColour (side.ground); g.fillRect (s);
        g.setColour (side.ink); g.setFont (ui::sans (26.0f, true)); g.drawText ("putz", 22, 40, 180, 32, juce::Justification::left);
        g.setColour (side.dim); g.setFont (ui::mono (10.0f)); g.drawText ("a cleaner for " + systemName(), 22, 72, 180, 14, juce::Justification::left);
        for (int i = 0; i < 4; ++i)
        {
            auto r = juce::Rectangle<float> (8.0f, 110.0f + (float) i * 34.0f, 194.0f, 28.0f);
            const bool on = i == current;
            if (on) { g.setColour (Colour (kPages[i].ground)); g.fillPath (ui::skewRect (r, 0.35f)); }
            g.setColour (on ? Colour (0xff1d1c15) : side.dim); g.setFont (ui::mono (10.0f)); g.drawText (kPages[i].code, r.withTrimmedLeft (14.0f).withWidth (30.0f), juce::Justification::centredLeft);
            g.setColour (on ? Colour (0xff1d1c15) : side.ink); g.setFont (ui::sans (13.0f, on)); g.drawText (kPages[i].title, r.withTrimmedLeft (50.0f), juce::Justification::centredLeft);
            if (! on) { g.setColour (Colour (kPages[i].ground)); g.fillPath (ui::skewRect ({ r.getRight() - 26.0f, r.getCentreY() - 4.0f, 14.0f, 8.0f })); }
        }
        const auto& l = pages[current]->look;
        g.setColour (l.ground); g.fillRect (b);
        g.setColour (l.dim); g.setFont (ui::mono (11.0f)); g.drawText (kPages[current].code, b.getX() + 36, 34, 100, 14, juce::Justification::left);
        g.setColour (l.ink); g.setFont (ui::sans (32.0f, true)); g.drawText (kPages[current].title, b.getX() + 36, 50, 600, 40, juce::Justification::left);
        g.setColour (l.dim); g.setFont (ui::sans (13.0f)); g.drawText (kPages[current].subtitle, b.getX() + 36, 92, 700, 18, juce::Justification::left);
        g.setColour (l.ink); g.setFont (ui::mono (11.0f));
        g.drawText (status, b.getX() + 36, getHeight() - 30, b.getWidth() - 72, 16, juce::Justification::left, true);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.x < 210) for (int i = 0; i < 4; ++i) if (e.y >= 110 + i * 34 && e.y < 138 + i * 34) show (i);
    }
    void resized() override
    {
        auto b = getLocalBounds().withTrimmedLeft (210);
        solid.setBounds (b.getRight() - 140, 20, 110, 110);
        pages[current]->setBounds (b.getX() + 36, 140, b.getWidth() - 72, b.getHeight() - 140 - 44);
    }
    HealthPage health; CleanPage clean; LargePage large; SystemPage system;
private:
    PageView* pages[4] {}; int current = 0; Solid solid; juce::String status { "nothing is removed until you confirm it" };
};

class PutzApp : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "putz"; }
    const juce::String getApplicationVersion() override { return PUTZ_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }
    void initialise (const juce::String& cmd) override
    {
        const auto args = juce::StringArray::fromTokens (cmd, true);
        const int ri = args.indexOf ("--report");
        const juce::File report = ri >= 0 && ri + 1 < args.size() ? juce::File::getCurrentWorkingDirectory().getChildFile (args[ri + 1].unquoted()) : juce::File();
        auto emit = [&] (const juce::String& text)
        {
            std::fputs (text.toRawUTF8(), stdout); std::fflush (stdout);
            if (report != juce::File()) report.replaceWithText (text);
        };
        if (args.contains ("--selftest"))
        {
            juce::String rep; const int f = selftest (rep, args.contains ("--with-trash"));
            emit (rep); setApplicationReturnValue (f == 0 ? 0 : 1); quit(); return;
        }
        if (args.contains ("--scan")) { emit (scanReport()); setApplicationReturnValue (0); quit(); return; }
        if (const int si = args.indexOf ("--screenshots"); si >= 0 && si + 1 < args.size())
        {   // a picture of every page (for the docs): the clean page after a dry run of this system's rules
            const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (args[si + 1].unquoted()); dir.createDirectory();
            MainView v;
            for (size_t i = 0; i < v.clean.rules.size(); ++i) v.clean.scans[i] = scan (v.clean.rules[i]);
            v.clean.sel = 0; v.clean.refresh(); v.clean.showItems();
            for (int i = 0; i < 4; ++i)
            {
                v.show (i);
                if (i == 3) { for (size_t k = 0; k < v.system.rules.size(); ++k) v.system.scans[k] = scan (v.system.rules[k]); v.system.update(); }
                const auto img = v.createComponentSnapshot (v.getLocalBounds(), true, 1.0f);
                juce::FileOutputStream os (dir.getChildFile ("putz-" + juce::String (kPages[i].code) + ".png")); os.setPosition (0); os.truncate();
                juce::PNGImageFormat().writeImageToStream (img, os);
            }
            v.system.stopThread (4000);
            emit ("pictures in " + dir.getFullPathName() + "\n"); setApplicationReturnValue (0); quit(); return;
        }
        window = std::make_unique<Window>();
    }
    void shutdown() override { window.reset(); }
    void systemRequestedQuit() override { quit(); }
private:
    struct Window : juce::DocumentWindow
    {
        Window() : juce::DocumentWindow ("putz", Colour (0xff1a242c), juce::DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainView(), true);
            setResizable (true, true); setResizeLimits (900, 620, 2400, 1600);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (PutzApp)
