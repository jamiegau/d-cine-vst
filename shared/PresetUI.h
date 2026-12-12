#pragma once
// Included inside Editor, on the UI thread.
Presets library;
std::string selected, pending, error;
int page = 0;
static constexpr int rows = 8;
virtual void beginName(const char *name) = 0;
virtual std::string readName() = 0;
virtual void endName() = 0;

Settings settings() {
    Settings s{};
    for (int i = 0; i < 5; ++i)
        s[i] = value(Program + i);
    return s;
}
bool matches(const Preset &p) {
    auto s = settings();
    for (int i = 0; i < 5; ++i)
        if (std::abs(s[i] - p.values[i]) > 1e-6)
            return false;
    return true;
}
void matchPreset() {
    selected.clear();
    for (const auto &p : library.items)
        if (matches(p)) {
            selected = p.name;
            return;
        }
}
void choose(const Preset &p) {
    for (int i = 0; i < 5; ++i)
        click(Program + i, p.values[i]);
    click(Monitor, 0);
    selected = p.name;
    dialog = None;
}
void savePreset(bool overwrite) {
    if (!overwrite) {
        pending = readName();
        if (!Presets::valid(pending)) {
            error = "Use 1-28 letters (A-Z), digits, spaces, hyphens or underscores.";
            return;
        }
        library.refresh();
        int i = library.find(pending);
        if (i >= 0 && library.items[i].factory) {
            error = "Choose a different name to save a copy of a factory preset.";
            return;
        }
        endName();
        if (i >= 0) {
            pending = library.items[i].name;
            dialog = Overwrite;
            return;
        }
    }
    if (library.save(pending, settings(), overwrite)) {
        selected = pending;
        dialog = None;
    } else {
        error = "Could not write the preset. Check your presets folder.";
        dialog = Naming;
        beginName(pending.c_str());
    }
}
bool presetClick(int x, int y) {
    if (dialog == None) {
        if (y < 65 || y >= 99)
            return false;
        error.clear();
        library.refresh();
        int i = library.find(selected);
        if (x >= 24 && x < 421) {
            page = std::max(i, 0) / rows;
            dialog = Browse;
        } else if (x >= 429 && x < 518) {
            dialog = Naming;
            beginName(i >= 0 && !library.items[i].factory ? selected.c_str() : "");
        } else if (x >= 526 && x < 616 && i >= 0 && !library.items[i].factory) {
            pending = selected;
            dialog = Deleting;
        }
        return true;
    }
    if (dialog == Browse) {
        if (x >= 48 && x < 592 && y >= 111 && y < 111 + rows * 42) {
            int i = page * rows + (y - 111) / 42;
            if (i < int(library.items.size()))
                choose(library.items[i]);
        } else if (y >= 467 && y < 501) {
            if (x >= 48 && x < 138 && page > 0)
                --page;
            if (x >= 152 && x < 242 && (page + 1) * rows < int(library.items.size()))
                ++page;
            if (x >= 492 && x < 592)
                dialog = None;
        }
    } else if (y >= 336 && y < 370) {
        if (x >= 342 && x < 450) {
            if (dialog == Naming)
                endName();
            dialog = None;
        } else if (x >= 460 && x < 568) {
            if (dialog == Deleting) {
                if (library.erase(pending)) {
                    selected.clear();
                    dialog = None;
                } else
                    error = "Could not delete the preset.";
            } else
                savePreset(dialog == Overwrite);
        }
    }
    return true;
}
void paintPresets(Canvas &g) {
    if (dialog == Browse) {
        g.box(24, 64, 592, 462, card);
        g.text(48, 79, 17, ink, "Select a preset", true);
        for (int j = 0; j < rows; ++j) {
            int i = page * rows + j;
            if (i >= int(library.items.size()))
                break;
            auto &p = library.items[i];
            int y = 111 + j * 42;
            bool on = selected == p.name;
            g.box(48, y, 544, 38, on ? rail : bg);
            g.text(61, y + 10, 14, on ? teal : ink, p.name.c_str(), true);
            g.text(461, y + 11, 12, dim,
                   i == 0      ? "Factory  /  Default"
                   : p.factory ? "Factory"
                               : "User");
        }
        button(g, 48, 467, 90, "Previous", page > 0 ? ink : muted, rail);
        button(g, 152, 467, 90, "Next", (page + 1) * rows < int(library.items.size()) ? ink : muted,
               rail);
        char buf[48];
        std::snprintf(buf, sizeof(buf), "Page %d of %d", page + 1,
                      (int(library.items.size()) + rows - 1) / rows);
        g.text(270, 476, 13, dim, buf);
        button(g, 492, 467, 100, "Cancel", ink, rail);
        return;
    }
    bool naming = dialog == Naming, deleting = dialog == Deleting;
    g.box(48, 171, 544, 222, card);
    g.text(72, 192, 19, ink,
           naming     ? "Save preset"
           : deleting ? "Delete preset?"
                      : "Replace preset?",
           true);
    if (!naming)
        g.text(72, 237, 16, teal, pending.c_str(), true);
    g.text(72, 277, 13, dim,
           naming     ? "Saves the profile and four sliders. Solo and bypass stay separate."
           : deleting ? "This removes the saved preset. Your current mix will stay as it is."
                      : "The current profile and sliders will replace the saved settings.");
    g.text(72, 304, 13, orange, error.c_str());
    button(g, 342, 336, 108, "Cancel", ink, rail);
    button(g, 460, 336, 108,
           naming     ? "Save"
           : deleting ? "Delete"
                      : "Replace",
           bg, deleting ? orange : teal);
}
void presetBar(Canvas &g) {
    int i = library.find(selected);
    bool editable = i >= 0 && !library.items[i].factory;
    g.box(24, 65, 397, 34, card);
    g.text(36, 75, 12, dim, "PRESET", true);
    std::string title = i < 0 ? "Custom" : selected;
    if (i >= 0 && !matches(library.items[i]))
        title += "  *";
    g.text(99, 74, 13, ink, title.c_str(), true);
    for (int k = 0; k < 5; ++k)
        g.box(395 + k, 80 + k, 10 - 2 * k, 1, teal);
    button(g, 429, 65, 89, "Save as", ink, card);
    button(g, 526, 65, 90, "Delete", editable ? orange : muted, card);
}
