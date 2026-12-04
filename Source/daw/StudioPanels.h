#pragma once
// sndstudio — small panels the editor opens: search, the undo history, the keyboard shortcuts (in a header so the
// tests can use them as the editor does)
#include "StudioWidgets.h"
#include "Session.h"
#include "Undo.h"

namespace fal::daw
{
/** every keyboard shortcut (the sheet on ?, and the manual) */
inline const std::vector<std::pair<juce::String, juce::String>>& shortcutList()
{
    static const std::vector<std::pair<const char*, const char*>> raw {
        { "space", "play / stop" }, { "shift+space", "play from the selection (or the loop's start)" }, { "/", "back to where playing last started" }, { "r or *", "record" },
        { "l", "loop on / off" }, { "f (hold)", "fill" }, { "1 - 8", "launch a scene" }, { "shift+1 - 8", "a pattern of the selected track" }, { "m · s", "mute · solo the selected track" },
        { "up · down", "the track above / below" }, { "tab", "the next page" }, { "enter", "stop the selected track" }, { "?", "this sheet" },
        { "cmd+z · cmd+shift+z", "undo · redo" }, { "cmd+alt+z", "the undo history" }, { "cmd+s · cmd+shift+s", "save · save as" }, { "cmd+o · cmd+n", "open · new" }, { "cmd+e", "export" },
        { "cmd+f", "find tracks, clips, markers, devices" }, { "cmd+b", "the browser" }, { "cmd+= · cmd+- · cmd+0", "everything bigger · smaller · actual size" },
        { "cmd+x · cmd+c · cmd+v", "cut · copy · paste clips" }, { "cmd+d", "duplicate the clips" }, { "cmd+t", "split at the playhead" }, { "delete", "delete the clips" },
        { "cmd+j", "join the clips" }, { "cmd+u", "quantise the clips to the grid" }, { "cmd+i", "rename the clip (or the track)" }, { "cmd+shift+m", "mute / unmute the clips" },
        { "cmd+a", "select every clip" }, { "cmd+l", "loop the selection" }, { "cmd+r", "render the time selection in place" }, { "cmd+shift+r", "reverse the time selection" },
        { "cmd+alt+backspace", "silence the time selection" }, { "cmd+shift+i", "insert time" }, { "cmd+shift+backspace", "delete the looped time" },
        { "cmd+k", "a marker at the playhead" }, { "[ · ]", "the marker before / after" }, { "home · end", "the start · the end" }, { "cmd+g", "go to a position" },
        { "alt+1 - 9", "go to a locator" }, { "alt+shift+1 - 9", "keep this place as a locator" },
        { "cmd+shift+t · cmd+alt+t", "new instrument · audio track" }, { "cmd+shift+d", "duplicate the track" }, { "cmd+alt+f", "freeze / unfreeze the track" },
        { "left · right", "the playhead or the clips by the grid" }, { "cmd+left · right", "the clips by a tick" }, { "alt+left · right", "the clips by a millisecond" },
        { ", · .", "nudge the clips by 5 ms" }, { "alt+up · down", "the take before / after" },
        { "= · -", "zoom in · out (where the mouse is)" }, { "z · shift+z", "zoom to the selection · the whole project" }, { "n", "snap on / off" },
        { "cmd+1 · cmd+2", "the grid finer · coarser" }, { "cmd+3", "the grid triplet / straight" }, { "cmd+4", "snap on / off" },
        { "esc", "deselect; close an editor" }, { "note editor: q", "quantise the notes" }, { "note editor: up · down", "transpose (shift: an octave)" }, { "note editor: cmd+a", "every note" },
    };
    // (the source is utf-8: the dots and arrows read as such)
    static const std::vector<std::pair<juce::String, juce::String>> v = [] { std::vector<std::pair<juce::String, juce::String>> o; for (auto& [k, w] : raw) o.push_back ({ juce::String::fromUTF8 (k), juce::String::fromUTF8 (w) }); return o; }();
    return v;
}

/** search: tracks, clips (their names, their files), markers, locators and devices, by part of a name */
class SearchPanel : public juce::Component
{
public:
    struct Hit { int kind; juce::String text; int trackUid = 0; ClipRef clip; double bar = -1; };   // kind 0 track 1 clip 2 marker 3 locator 4 device
    SearchPanel (Session& s, std::function<void (const Hit&)> go) : session (s), onGo (std::move (go)), theme (studioTheme())
    {
        addAndMakeVisible (box); box.setTextToShowWhenEmpty ("a name, part of one, a file ...", theme.ink.withAlpha (0.5f));
        box.setColour (juce::TextEditor::backgroundColourId, fieldC()); box.setColour (juce::TextEditor::textColourId, theme.ink);
        box.setFont (uiFont (12.0f));
        box.onTextChange = [this] { find(); };
        box.onReturnKey = [this] { if (! hits.empty() && onGo) onGo (hits[(size_t) std::max (0, chosen)]); };
        box.onEscapeKey = [this] { if (auto* c = findParentComponentOfClass<juce::CallOutBox>()) c->dismiss(); };
        setSize (460, 380); find();
    }
    void visibilityChanged() override { if (isVisible()) box.grabKeyboardFocus(); }
    void find()
    {
        hits.clear(); chosen = 0;
        const auto q = box.getText().trim().toLowerCase();
        auto has = [&] (const juce::String& x) { return q.isEmpty() || x.toLowerCase().contains (q); };
        for (auto& tp : session.tracks)
        {
            auto& t = *tp;
            if (has (t.name)) hits.push_back ({ 0, "track  " + t.name, t.uid });
            for (auto& c : *t.clips) { const auto nm = c.name.isNotEmpty() ? c.name : "p" + juce::String (c.pattern + 1); if (q.isNotEmpty() && has (nm)) hits.push_back ({ 1, "clip  " + nm + "  on " + t.name + "  at " + session.formatRuler (session.rulerMain.load(), c.startBar * 4.0), t.uid, { t.uid, c.id, false }, c.startBar }); }
            for (auto& c : *t.aclips) { const auto nm = c.name.isNotEmpty() ? c.name : juce::File (c.path).getFileNameWithoutExtension(); if (q.isNotEmpty() && (has (nm) || has (juce::File (c.path).getFileName()))) hits.push_back ({ 1, "audio  " + nm + "  on " + t.name + "  at " + session.formatRuler (session.rulerMain.load(), c.startBar * 4.0), t.uid, { t.uid, c.id, true }, c.startBar }); }
            t.forEachDevice ([&] (Device& d) { if (q.isNotEmpty() && d.uid != 0 && has (d.name)) hits.push_back ({ 4, "device  " + d.name + "  on " + t.name, t.uid }); });
        }
        for (auto& m : *session.markers) if (has (m.name)) hits.push_back ({ 2, "marker  " + m.name + "  at " + session.formatRuler (session.rulerMain.load(), m.bar * 4.0), 0, {}, m.bar });
        for (auto& L : session.locators) if (L.set && has (L.name)) hits.push_back ({ 3, "locator  " + L.name + "  at " + session.formatRuler (session.rulerMain.load(), L.bar * 4.0), 0, {}, L.bar });
        if (hits.size() > 200) hits.resize (200);
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (fieldB());
        g.setFont (uiFont (10.5f));
        for (int i = 0; i < (int) hits.size() && 40 + i * 20 < getHeight(); ++i)
        {
            if (i == chosen) { g.setColour (accentColour()); g.fillRect (4, 40 + i * 20, getWidth() - 8, 20); g.setColour (onAccent()); } else g.setColour (theme.ink);
            g.drawText (hits[(size_t) i].text, 10, 40 + i * 20, getWidth() - 20, 20, juce::Justification::centredLeft, true);
        }
        if (hits.empty()) { g.setColour (theme.ink.withAlpha (0.6f)); g.drawText ("nothing by that name", 10, 40, getWidth() - 20, 20, juce::Justification::centredLeft); }
    }
    void resized() override { box.setBounds (6, 6, getWidth() - 12, 26); }
    void mouseDown (const juce::MouseEvent& e) override { const int i = (e.y - 40) / 20; if (e.y >= 40 && i < (int) hits.size()) { chosen = i; if (onGo) onGo (hits[(size_t) i]); } }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k.getKeyCode() == juce::KeyPress::downKey) { chosen = std::min ((int) hits.size() - 1, chosen + 1); repaint(); return true; }
        if (k.getKeyCode() == juce::KeyPress::upKey) { chosen = std::max (0, chosen - 1); repaint(); return true; }
        return false;
    }
    std::vector<Hit> hits; int chosen = 0; juce::TextEditor box;
private:
    Session& session; std::function<void (const Hit&)> onGo; ui::Theme theme;
};

/** every step of the history: click one to go to it (back or forward) */
class HistoryPanel : public juce::Component, private juce::Timer
{
public:
    HistoryPanel (UndoHistory& h, std::function<void (const juce::String&)> s) : history (h), say (std::move (s)), theme (studioTheme())
    {
        viewport.setViewedComponent (&list, false); viewport.setScrollBarsShown (true, false); addAndMakeVisible (viewport);
        list.paintFn = [this] (juce::Graphics& g) { paintList (g); };
        list.clickFn = [this] (int y) { const auto e = history.entries(); const int i = y / rowH; if (i >= 0 && i < (int) e.size() && ! e[(size_t) i].now) { history.jumpTo (e[(size_t) i].index); say ("history: " + e[(size_t) i].label); refresh(); } };
        setSize (420, 420); refresh(); startTimerHz (4);
    }
    struct List : juce::Component { std::function<void (juce::Graphics&)> paintFn; std::function<void (int)> clickFn; void paint (juce::Graphics& g) override { if (paintFn) paintFn (g); } void mouseDown (const juce::MouseEvent& e) override { if (clickFn) clickFn (e.y); } };
    static constexpr int rowH = 20;
    void refresh() { const auto n = (int) history.entries().size(); list.setSize (viewport.getWidth() - 10, std::max (viewport.getHeight(), n * rowH)); list.repaint(); repaint(); }
    void paintList (juce::Graphics& g)
    {
        const auto e = history.entries();
        g.setFont (uiFont (10.0f));
        for (int i = 0; i < (int) e.size(); ++i)
        {
            const bool past = ! e[(size_t) i].now && e[(size_t) i].index < (int) std::count_if (e.begin(), e.end(), [] (auto& x) { return ! x.now; }) && [&] { for (auto& x : e) if (x.now) return e[(size_t) i].index < x.index; return false; }();
            if (e[(size_t) i].now) { g.setColour (accentColour()); g.fillRect (0, i * rowH, list.getWidth(), rowH); g.setColour (onAccent()); }
            else g.setColour (theme.ink.withAlpha (past ? 0.9f : 0.45f));
            g.drawText (juce::String (i + 1) + ".  " + e[(size_t) i].label + (e[(size_t) i].now ? "   (now)" : juce::String()), 8, i * rowH, list.getWidth() - 16, rowH, juce::Justification::centredLeft, true);
        }
    }
    void paint (juce::Graphics& g) override { g.fillAll (fieldB()); g.setColour (theme.ink); g.setFont (nameFont (12.5f, true)); g.drawText ("Undo history", 8, 4, 110, 18, juce::Justification::centredLeft); g.setColour (dimInk()); g.setFont (uiFont (10.0f)); g.drawText ("click a step to go to it (dim: undone, can be redone)", 104, 5, getWidth() - 112, 18, juce::Justification::centredLeft, true); }
    void resized() override { viewport.setBounds (4, 26, getWidth() - 8, getHeight() - 30); refresh(); }
private:
    void timerCallback() override { refresh(); }
    UndoHistory& history; std::function<void (const juce::String&)> say; ui::Theme theme;
    juce::Viewport viewport; List list;
};

struct ShortcutSheet : juce::Component
{
    ShortcutSheet() : theme (studioTheme())
    {
        addAndMakeVisible (box); box.setTextToShowWhenEmpty ("find a key or an action ...", theme.ink.withAlpha (0.5f));
        box.setColour (juce::TextEditor::backgroundColourId, fieldC()); box.setColour (juce::TextEditor::textColourId, theme.ink); box.setFont (uiFont (12.0f));
        box.onTextChange = [this] { repaint(); };
        setSize (620, 560);
    }
    void resized() override { box.setBounds (6, 6, getWidth() - 12, 24); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (fieldB()); const auto q = box.getText().trim().toLowerCase(); int y = 38;
        for (auto& [k, w] : shortcutList())
        {
            if (q.isNotEmpty() && ! k.toLowerCase().contains (q) && ! w.toLowerCase().contains (q)) continue;
            if (y > getHeight() - 16) break;
            g.setColour (theme.ink); g.setFont (uiFont (10.0f, true)); g.drawText (k, 10, y, 190, 16, juce::Justification::centredLeft, true);
            g.setColour (theme.ink.withAlpha (0.82f)); g.setFont (nameFont (11.5f)); g.drawText (w, 200, y, getWidth() - 210, 16, juce::Justification::centredLeft, true); y += 17;
        }
    }
    ui::Theme theme; juce::TextEditor box;
};
/** a shortcut sheet's rows as shown now (for the tests): the ones the search text matches */
inline int shortcutMatches (const juce::String& q) { int n = 0; for (auto& [k, w] : shortcutList()) if (q.isEmpty() || k.toLowerCase().contains (q.toLowerCase()) || w.toLowerCase().contains (q.toLowerCase())) ++n; return n; }
} // namespace fal::daw
