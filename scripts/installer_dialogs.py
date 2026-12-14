# SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
"""Standard Windows Installer UI tables. msiexec owns elevation and installation."""


def add_dialogs(table, search, version):
    key = r"SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\[WIX_UPGRADE_DETECTED]"
    search.append(["DCINE_PREVIOUS", "RegisteredVersion"])
    table("RegLocator", ["Signature_", "Root", "Key", "Name", "Type"],
          ["s72", "i2", "s255", "S255", "I2"], ["Signature_"],
          [["RegisteredVersion", "2", key, "DisplayVersion", "18"]])
    table("TextStyle", ["TextStyle", "FaceName", "Size", "Color", "StyleBits"],
          ["s72", "l32", "i2", "I4", "I2"], ["TextStyle"],
          [["Body", "Segoe UI", "9", "", ""], ["Heading", "Segoe UI", "12", "", "1"]])
    dialogs, controls, events = [], [], []
    for name, heading, detail, accept in [
        ("Fresh", "Install D-Cine " + version + "?",
         "Includes Stereo Upmix, Leq(m), HDR Light Budget, the 48-nit LUT and the illustrated manual.", "Install"),
        ("Replace", "Replace the installed version?",
         "D-Cine [DCINE_PREVIOUS] is already installed. Replace it with version " + version + " for all users?", "Replace"),
        ("Again", "Version " + version + " is already installed",
         "Install again to restore the plugins, LUT and manual. Your personal presets will be kept.", "Install again"),
    ]:
        dialogs.append([name, "50", "50", "355", "162", "7", "D-Cine Post Production Tools",
                        "Exit", "Exit", "Exit"])
        for item, kind, x, y, w, h, label, tab in [
            ("Title", "Text", 16, 12, 325, 24, "{\\Heading}" + heading, ""),
            ("Detail", "Text", 16, 44, 325, 38, detail, ""),
            ("Note", "Text", 16, 88, 325, 26, "Close Resolve and all other plugin hosts before continuing.", ""),
            ("Divider", "Line", 0, 116, 355, 1, "", ""),
            ("Exit", "PushButton", 164, 128, 76, 21, "Exit", "Accept"),
            ("Accept", "PushButton", 246, 128, 93, 21, accept, "Exit")
        ]:
            controls.append([name, item, kind, str(x), str(y), str(w), str(h), "3", "", label, tab, ""])
        events.extend([[name, "Exit", "EndDialog", "Exit", "1", "1"],
                       [name, "Accept", "EndDialog", "Return", "1", "4"]])
    events.extend([["Again", "Accept", "[REINSTALLMODE]", "amus", "1", "1"],
                   ["Again", "Accept", "[REINSTALL]", "ALL", "1", "2"],
                   ["Replace", "Accept", "[DCINE_REPLACE]", "1", "1", "1"]])
    table("Dialog", ["Dialog", "HCentering", "VCentering", "Width", "Height", "Attributes",
                     "Title", "Control_First", "Control_Default", "Control_Cancel"],
          ["s72", "i2", "i2", "i2", "i2", "I4", "L128", "s50", "S50", "S50"], ["Dialog"], dialogs)
    table("Control", ["Dialog_", "Control", "Type", "X", "Y", "Width", "Height", "Attributes",
                      "Property", "Text", "Control_Next", "Help"],
          ["s72", "s50", "s20", "i2", "i2", "i2", "i2", "I4", "S50", "L0", "S50", "L50"],
          ["Dialog_", "Control"], controls)
    table("ControlEvent", ["Dialog_", "Control_", "Event", "Argument", "Condition", "Ordering"],
          ["s72", "s50", "s50", "l255", "S255", "I2"],
          ["Dialog_", "Control_", "Event", "Argument", "Condition"], events)
    # Conditions are evaluated in sequence. Never display maintenance UI for removal or /f repair.
    return [(name, "NOT REMOVE AND NOT REINSTALL AND " + test, 600 + i) for i, (name, test) in enumerate([
        ("Fresh", "NOT Installed AND NOT WIX_UPGRADE_DETECTED"),
        ("Replace", "NOT Installed AND WIX_UPGRADE_DETECTED"),
        ("Again", "Installed")])]
