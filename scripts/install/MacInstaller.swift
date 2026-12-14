// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
import Cocoa

let bundles = [
    "Audio/Plug-Ins/VST3/DCineLeqM.vst3",
    "Audio/Plug-Ins/VST3/DCineUpmix.vst3",
    "OFX/Plugins/DCineLightBudget.ofx.bundle"
]

func versions(_ library: URL) -> [String] {
    bundles.compactMap { path in
        let item = library.appendingPathComponent(path)
        guard FileManager.default.fileExists(atPath: item.path) else { return nil }
        let info = item.appendingPathComponent("Contents/Info.plist")
        return NSDictionary(contentsOf: info)?["CFBundleShortVersionString"] as? String ?? "unknown"
    }
}

func prompt(_ current: [String], _ target: String) -> (title: String, action: String, message: String) {
    let labels = Set(current).sorted().joined(separator: ", ")
    if current.isEmpty {
        return ("Install D-Cine \(target)?", "Install",
                "Install Stereo Upmix, Leq(m), Light Budget and the 48-nit LUT for all users.")
    }
    if current.allSatisfy({ $0 == target }) {
        return ("D-Cine \(target) is already installed", "Install again",
                "Restore missing components and reinstall the managed files. Personal presets are kept.")
    }
    return ("Replace the installed version?", "Replace",
            "D-Cine \(labels) is already installed. Replace it with \(target) for all users? Personal presets are kept.")
}

#if TEST_INSTALLER
let target = CommandLine.arguments[1]
precondition(prompt([], target).action == "Install")
precondition(prompt(["0.7.1"], target).action == "Replace")
precondition(prompt(["0.9.0"], target).action == "Replace")
precondition(prompt(["unknown", target], target).action == "Replace")
precondition(prompt([target, target], target).action == "Install again")
for root in CommandLine.arguments.dropFirst(2) {
    let current = versions(URL(fileURLWithPath: root))
    print(current, prompt(current,target).action)
}
#else
let app = NSApplication.shared
app.setActivationPolicy(.regular)
app.activate(ignoringOtherApps: true)
let target = Bundle.main.infoDictionary!["CFBundleShortVersionString"] as! String
let installed = versions(URL(fileURLWithPath: "/Library"))
let personal = versions(FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Library"))
let choice = prompt(installed, target)
let alert = NSAlert()
alert.messageText = choice.title
alert.informativeText = choice.message + "\n\nQuit Resolve and other plugin hosts first. macOS Installer will request approval. Changed or unmanaged files may require a backup and manual removal."
if !personal.isEmpty {
    alert.informativeText += "\n\nAlso found user copies (\(Set(personal).sorted().joined(separator: ", "))). These can override the system plugins. Move them outside your user scan folders before testing."
}
alert.addButton(withTitle: choice.action)
alert.addButton(withTitle: "Exit").keyEquivalent = "\u{1b}"
if alert.runModal() == .alertFirstButtonReturn {
    let running = NSWorkspace.shared.runningApplications.contains { $0.executableURL?.lastPathComponent == "Resolve" }
    if running {
        let stop = NSAlert()
        stop.messageText = "Quit DaVinci Resolve first"
        stop.informativeText = "Save the project, quit Resolve and open D-Cine Installer again."
        stop.runModal()
    } else if let package = Bundle.main.url(forResource: "D-Cine", withExtension: "pkg"),
              NSWorkspace.shared.open(package) {
        // Installer owns authentication, cancellation and progress.
    } else {
        let error = NSAlert()
        error.messageText = "Cannot open the installation package"
        error.informativeText = "Download and extract the complete Mac ZIP, then try again."
        error.runModal()
    }
}
#endif
