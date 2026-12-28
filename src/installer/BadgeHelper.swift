import Cocoa
import Carbon

// Optional full-size badge: a small input method in ~/Library/Input Methods that shows a 22x16 pt
// badge and types with the installed AZERTY Digits layout. See badge/main.swift.

struct AppleSizeBadge {
    let file: String
    let title: String
}

let appleSizeBadges = [
    AppleSizeBadge(file: "app", title: ">_"),
    AppleSizeBadge(file: "az12", title: "AZ12"),
    AppleSizeBadge(file: "fr12", title: "FR12"),
    AppleSizeBadge(file: "fr", title: "FR"),
    AppleSizeBadge(file: "be", title: "BE"),
    AppleSizeBadge(file: "lu", title: "LU"),
    AppleSizeBadge(file: "ma", title: "MA"),
    AppleSizeBadge(file: "dz", title: "DZ"),
    AppleSizeBadge(file: "frpc", title: "FRPC"),
    AppleSizeBadge(file: "123", title: "123"),
    AppleSizeBadge(file: "dg", title: "DG"),
]

enum BadgeHelper {
    static let bundleID = "com.kceryrk.inputmethod.AZERTYDigits"
    static let appName = "AZERTY Digits Badge.app"
    static let installedURL = FileManager.default.homeDirectoryForCurrentUser
        .appendingPathComponent("Library/Input Methods/\(appName)")

    static var isInstalled: Bool { FileManager.default.fileExists(atPath: installedURL.path) }

    static func bundledURL(file: String, filled: Bool) -> URL? {
        let url = Bundle.main.resourceURL?
            .appendingPathComponent("badges/\(file)\(filled ? "-filled" : "")/\(appName)")
        return url.flatMap { FileManager.default.fileExists(atPath: $0.path) ? $0 : nil }
    }

    /// Template image, so controls draw it in the right color for light and dark mode.
    static func image(file: String, filled: Bool) -> NSImage? {
        guard let url = bundledURL(file: file, filled: filled),
              let image = NSImage(contentsOf: url.appendingPathComponent("Contents/Resources/Badge.pdf")) else { return nil }
        image.isTemplate = true
        return image
    }

    static func install(file: String, filled: Bool) throws {
        guard let source = bundledURL(file: file, filled: filled) else {
            throw NSError(domain: "AZERTYDigitsBadge", code: 1, userInfo: [NSLocalizedDescriptionKey: "Badge missing from the app bundle."])
        }
        let fm = FileManager.default
        let replacing = isInstalled
        if replacing, fm.contentsEqual(atPath: source.path, andPath: installedURL.path) { return }
        try fm.createDirectory(at: installedURL.deletingLastPathComponent(), withIntermediateDirectories: true)
        // Copy next to the target first, so a failed copy never leaves a broken helper behind.
        let staged = installedURL.deletingLastPathComponent().appendingPathComponent(".\(appName)")
        try? fm.removeItem(at: staged)
        try fm.copyItem(at: source, to: staged)
        clearQuarantine(staged)
        quitHelper()
        if replacing { try fm.removeItem(at: installedURL) }
        try fm.moveItem(at: staged, to: installedURL)
        TISRegisterInputSource(installedURL as CFURL)
        if replacing { reloadInputMenu() }
    }

    static func remove() throws {
        guard isInstalled else { return }
        // Turn it off first: macOS keeps listing sources whose files vanish while they are enabled.
        let sources = TISCreateInputSourceList([kTISPropertyBundleID as String: bundleID] as CFDictionary, true)?
            .takeRetainedValue() as? [TISInputSource] ?? []
        for source in sources { TISDisableInputSource(source) }
        quitHelper()
        try FileManager.default.removeItem(at: installedURL)
    }

    /// A downloaded installer passes its quarantine flag on to the copy, and macOS could then refuse to start the
    /// helper in the background, where it can't ask. The user has already approved the installer it comes from.
    static func clearQuarantine(_ app: URL) {
        let files = FileManager.default.enumerator(at: app, includingPropertiesForKeys: nil)?.compactMap { $0 as? URL } ?? []
        for file in [app] + files { removexattr(file.path, "com.apple.quarantine", XATTR_NOFOLLOW) }
    }

    private static func quitHelper() {
        for app in NSRunningApplication.runningApplications(withBundleIdentifier: bundleID) { app.terminate() }
    }

    /// The input menu keeps the first picture it loaded. macOS starts it again by itself.
    private static func reloadInputMenu() {
        let task = Process()
        task.executableURL = URL(fileURLWithPath: "/usr/bin/killall")
        task.arguments = ["TextInputMenuAgent"]
        try? task.run()
    }
}
