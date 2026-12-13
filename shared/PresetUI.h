// SPDX-License-Identifier: MIT  |  D-Cine  |  https://github.com/jamiegau/d-cine-vst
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
        if (y < 54 || y >= 88)
            return false;
        error.clear();
        library.refresh();
        int i = library.find(selected);
        if (x >= 82 && x < 457) {
            page = std::max(i, 0) / rows;
            dialog = Browse;
        } else if (x >= 457 && x < 523) {
            int n = int(library.items.size());
            choose(library.items[i < 0 ? 0 : (i + (x < 490 ? n - 1 : 1)) % n]);
        } else if (x >= 554 && x < 654) {
            dialog = Naming;
            beginName(i >= 0 && !library.items[i].factory ? selected.c_str() : "");
        } else if (x >= 664 && x < 762 && i >= 0 && !library.items[i].factory) {
            pending = selected;
            dialog = Deleting;
        }
        return true;
    }
    x -= 70;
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
        g.roundBox(94, 64, 592, 450, 5, card);
        g.text(118, 79, 17, ink, "Select a preset", true);
        for (int j = 0; j < rows; ++j) {
            int i = page * rows + j;
            if (i >= int(library.items.size()))
                break;
            auto &p = library.items[i];
            int y = 111 + j * 42;
            bool on = selected == p.name;
            g.box(118, y, 544, 38, on ? rail : bg);
            g.text(131, y + 10, 14, on ? orange : ink, p.name.c_str(), true);
            g.text(531, y + 11, 12, dim,
                   i == 0      ? "Factory  /  Default"
                   : p.factory ? "Factory"
                               : "User");
        }
        button(g, 118, 467, 90, "Previous", page > 0 ? ink : muted, rail);
        button(g, 222, 467, 90, "Next", (page + 1) * rows < int(library.items.size()) ? ink : muted,
               rail);
        char buf[48];
        std::snprintf(buf, sizeof(buf), "Page %d of %d", page + 1,
                      (int(library.items.size()) + rows - 1) / rows);
        g.text(340, 476, 13, dim, buf);
        button(g, 562, 467, 100, "Cancel", ink, rail);
        return;
    }
    bool naming = dialog == Naming, deleting = dialog == Deleting;
    g.roundBox(118, 171, 544, 222, 5, card);
    g.text(142, 192, 19, ink,
           naming     ? "Save preset"
           : deleting ? "Delete preset?"
                      : "Replace preset?",
           true);
    if (!naming)
        g.text(142, 237, 16, teal, pending.c_str(), true);
    g.text(142, 277, 13, dim,
           naming     ? "Saves the profile and four dials. Solo and bypass stay separate."
           : deleting ? "This removes the saved preset. Your current mix will stay as it is."
                      : "The current profile and dials will replace the saved settings.");
    g.text(142, 304, 13, orange, error.c_str());
    button(g, 412, 336, 108, "Cancel", ink, rail);
    button(g, 530, 336, 108,
           naming     ? "Save"
           : deleting ? "Delete"
                      : "Replace",
           edge, deleting ? orange : ink);
}
void presetBar(Canvas &g) {
    int i = library.find(selected);
    bool editable = i >= 0 && !library.items[i].factory;
    g.box(0, 48, W, 46, bg);
    g.box(0, 93, W, 1, edge);
    g.text(20, 62, 13, dim, "Preset", true);
    g.roundBox(82, 57, 441, 28, 4, edge);
    g.roundBox(83, 58, 373, 26, 3, field);
    std::string title = i < 0 ? "Custom" : selected;
    if (i >= 0 && !matches(library.items[i]))
        title += "  *";
    g.text(94, 62, 13, ink, title.c_str());
    Point menu[] = {{434, 69}, {438, 73}, {442, 69}};
    g.path(menu, 3, dim, 2);
    for (int j = 0; j < 2; ++j) {
        int x = 457 + j * 33;
        g.box(x, 58, 32, 26, card);
        Point arrow[] = {
            {x + double(j ? 14 : 18), 67}, {x + double(j ? 18 : 14), 71}, {x + double(j ? 14 : 18), 75}};
        g.path(arrow, 3, ink, 2);
    }
    button(g, 554, 54, 100, "Save as", ink, rail);
    button(g, 664, 54, 98, "Delete", editable ? ink : muted, editable ? rail : card);
}
