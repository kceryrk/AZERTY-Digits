import Cocoa
import Carbon

let layoutName = "AZERTY-Digits.keylayout"
let userInstalledDir = FileManager.default.homeDirectoryForCurrentUser
    .appendingPathComponent("Library/Keyboard Layouts")
let userInstalledURL = userInstalledDir.appendingPathComponent(layoutName)
let installedDir = userInstalledDir
let installedURL = userInstalledURL

let systemInstalledDir = URL(fileURLWithPath: "/Library/Keyboard Layouts")
let systemInstalledURL = systemInstalledDir.appendingPathComponent(layoutName)

var isInstalledSystemWide: Bool {
    FileManager.default.fileExists(atPath: systemInstalledURL.path)
}
var isInstalledUserLevel: Bool {
    FileManager.default.fileExists(atPath: userInstalledURL.path)
}
var isInstalledAnywhere: Bool {
    isInstalledSystemWide || isInstalledUserLevel
}

let allUsersDefaultsKey = "installForAllUsers"
let menuBarDefaultsKey = "menuBarStyleIndex"
let baseLayoutDefaultsKey = "baseLayoutFlavorIndex"
let underscoreDefaultsKey = "includeUnderscore"
let degreeDefaultsKey = "includeDegree"
let darkIconDefaultsKey = "alwaysUseDarkIcon"
let badgeEnabledDefaultsKey = "appleSizeBadgeEnabled"
let badgeFileDefaultsKey = "appleSizeBadgeFile"
let badgeFilledDefaultsKey = "appleSizeBadgeFilled"
let installedVersionDefaultsKey = "installedLayoutVersion"
let kofiURLString = "https://ko-fi.com/kaecr"
let githubReleasesURLString = "https://api.github.com/repos/kceryrk/AZERTY-Digits/releases"

// MARK: - Semantic Versioning

struct SemanticVersion: Comparable, CustomStringConvertible {
    let major: Int
    let minor: Int
    let patch: Int
    let raw: String

    init(_ string: String) {
        self.raw = string
        let cleaned = string.trimmingCharacters(in: .whitespacesAndNewlines)
            .trimmingCharacters(in: CharacterSet(charactersIn: "vV"))
        let parts = cleaned.split(separator: ".").compactMap { Int($0) }
        self.major = parts.indices.contains(0) ? parts[0] : 0
        self.minor = parts.indices.contains(1) ? parts[1] : 0
        self.patch = parts.indices.contains(2) ? parts[2] : 0
    }

    var description: String { "v\(major).\(minor).\(patch)" }

    static func < (lhs: SemanticVersion, rhs: SemanticVersion) -> Bool {
        if lhs.major != rhs.major { return lhs.major < rhs.major }
        if lhs.minor != rhs.minor { return lhs.minor < rhs.minor }
        return lhs.patch < rhs.patch
    }

    static func == (lhs: SemanticVersion, rhs: SemanticVersion) -> Bool {
        lhs.major == rhs.major && lhs.minor == rhs.minor && lhs.patch == rhs.patch
    }
}

// MARK: - GitHub Release Model

struct GitHubReleaseAsset: Codable {
    let name: String
    let browserDownloadUrl: String
    let size: Int?

    enum CodingKeys: String, CodingKey {
        case name
        case browserDownloadUrl = "browser_download_url"
        case size
    }
}

struct GitHubRelease: Codable {
    let tagName: String
    let name: String?
    let body: String?
    let htmlUrl: String
    let publishedAt: String?
    let draft: Bool
    let prerelease: Bool
    let assets: [GitHubReleaseAsset]?

    enum CodingKeys: String, CodingKey {
        case tagName = "tag_name"
        case name
        case body
        case htmlUrl = "html_url"
        case publishedAt = "published_at"
        case draft
        case prerelease
        case assets
    }
}

// MARK: - Layout Conversion Engine (Ukelele Compatible)

func convertLayoutToDigits(xml: String, newName: String, newId: Int, underscore: Bool, degree: Bool) -> String {
    var lines = xml.components(separatedBy: "\n")

    // Update <keyboard> tag name and id
    for (i, line) in lines.enumerated() {
        if line.contains("<keyboard ") {
            lines[i] = line
                .replacingOccurrences(of: #"name="[^"]*""#, with: "name=\"\(newName)\"", options: .regularExpression)
                .replacingOccurrences(of: #"id="[^"]*""#, with: "id=\"\(newId)\"", options: .regularExpression)
            break
        }
    }

    let numberKeyCodes: [String] = ["18", "19", "20", "21", "23", "22", "26", "28", "25", "29"]
    let numberKeyCodesSet: Set<String> = Set(numberKeyCodes)

    func parseKeyOutputs(mapIndex: String) -> [String: String] {
        var outputs: [String: String] = [:]
        guard let start = lines.firstIndex(where: {
            $0.contains("<keyMap index=\"\(mapIndex)\">") || $0.contains("<keyMap index=\"\(mapIndex)\" ")
        }) else { return outputs }
        var i = start + 1
        while i < lines.count && !lines[i].contains("</keyMap>") {
            let l = lines[i]
            for code in numberKeyCodesSet {
                if l.contains("code=\"\(code)\"") {
                    if let range = l.range(of: #"output="([^"]*)""#, options: .regularExpression) {
                        let match = String(l[range])
                        let val = match.replacingOccurrences(of: "output=\"", with: "").replacingOccurrences(of: "\"", with: "")
                        outputs[code] = val
                    }
                }
            }
            i += 1
        }
        return outputs
    }

    let baseOutputs = parseKeyOutputs(mapIndex: "0")
    let shiftOutputs = parseKeyOutputs(mapIndex: "1")

    func setKeyOutputInMap(mapIndex: String, code: String, newOutput: String) {
        guard let start = lines.firstIndex(where: {
            $0.contains("<keyMap index=\"\(mapIndex)\">") || $0.contains("<keyMap index=\"\(mapIndex)\" ")
        }) else { return }
        var i = start + 1
        while i < lines.count && !lines[i].contains("</keyMap>") {
            if lines[i].contains("code=\"\(code)\"") {
                lines[i] = lines[i].replacingOccurrences(of: #"output="[^"]*""#, with: "output=\"\(newOutput)\"", options: .regularExpression)
                return
            }
            i += 1
        }
    }

    let digitsMap: [String: String] = [
        "18": "1", "19": "2", "20": "3", "21": "4", "23": "5",
        "22": "6", "26": "7", "28": "8", "25": "9", "29": "0"
    ]
    let digitsSet: Set<String> = ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9"]

    let fallbackSymbols: [String: String] = [
        "18": "&#x0026;", "19": "é", "20": "&#x0022;", "21": "&#x0027;", "23": "(",
        "22": "§", "26": "è", "28": "!", "25": "ç", "29": "à"
    ]

    for code in numberKeyCodes {
        let digit = digitsMap[code] ?? "0"

        var symbol: String = ""
        if let b = baseOutputs[code], !digitsSet.contains(b) {
            symbol = b
        } else if let s = shiftOutputs[code], !digitsSet.contains(s) {
            symbol = s
        } else {
            symbol = fallbackSymbols[code] ?? digit
        }

        // Base layer (0) and Caps Lock (2, 9): always type digits without Shift
        setKeyOutputInMap(mapIndex: "0", code: code, newOutput: digit)
        setKeyOutputInMap(mapIndex: "2", code: code, newOutput: digit)
        setKeyOutputInMap(mapIndex: "9", code: code, newOutput: digit)

        // Shift layer (1) and Shift+Caps (8): type the symbols
        setKeyOutputInMap(mapIndex: "1", code: code, newOutput: symbol)
        setKeyOutputInMap(mapIndex: "8", code: code, newOutput: symbol)
    }

    // Key 24 customization: '-' vs '_'
    if underscore {
        for mapIdx in ["0", "2", "9"] {
            setKeyOutputInMap(mapIndex: mapIdx, code: "24", newOutput: "_")
        }
        setKeyOutputInMap(mapIndex: "1", code: "24", newOutput: "_")
        setKeyOutputInMap(mapIndex: "8", code: "24", newOutput: "_")
    }

    // Key 27 customization: ')' vs '°'
    let base27 = degree ? "°" : ")"
    let shift27 = degree ? ")" : "°"
    for mapIdx in ["0", "2", "9"] {
        setKeyOutputInMap(mapIndex: mapIdx, code: "27", newOutput: base27)
    }
    setKeyOutputInMap(mapIndex: "1", code: "27", newOutput: shift27)
    setKeyOutputInMap(mapIndex: "8", code: "27", newOutput: shift27)

    return lines.joined(separator: "\n")
}

// Rewrites key 24 and key 27 on the base (0), Caps-only (9) and Shift (1) layers.
func layoutText(from template: String, underscore: Bool, degree: Bool) -> String {
    convertLayoutToDigits(xml: template, newName: "AZERTY Digits", newId: -28851, underscore: underscore, degree: degree)
}

struct MenuBarStyle {
    let title: String
    let subtitle: String
    let file: String
}

let menuBarStyles = [
    MenuBarStyle(title: "FR", subtitle: "France (2 letters)", file: "fr"),
    MenuBarStyle(title: "BE", subtitle: "Belgium (2 letters)", file: "be"),
    MenuBarStyle(title: "F", subtitle: "France (1 letter)", file: "f"),
    MenuBarStyle(title: "B", subtitle: "Belgium (1 letter)", file: "b"),
    MenuBarStyle(title: ">_", subtitle: "AZERTY Digits App Icon", file: "app"),
    MenuBarStyle(title: "LU", subtitle: "Luxembourg (2 letters)", file: "lu"),
    MenuBarStyle(title: "L", subtitle: "Luxembourg (1 letter)", file: "l"),
    MenuBarStyle(title: "MA", subtitle: "Morocco (2 letters)", file: "ma"),
    MenuBarStyle(title: "M", subtitle: "Morocco (1 letter)", file: "m"),
    MenuBarStyle(title: "DZ", subtitle: "Algeria (2 letters)", file: "dz"),
    MenuBarStyle(title: "D", subtitle: "Algeria (1 letter)", file: "d"),
    MenuBarStyle(title: "DG", subtitle: "Digits", file: "dg"),
    MenuBarStyle(title: "123", subtitle: "Numeric", file: "123"),
    MenuBarStyle(title: "FRPC", subtitle: "French PC", file: "frpc"),
]

struct BaseFlavor {
    let name: String
    let filename: String
    let defaultIconIndex: Int
}

let baseFlavors = [
    BaseFlavor(name: "Belgian – Apple Layout (Belge)", filename: "Belgian.keylayout", defaultIconIndex: 1),
    BaseFlavor(name: "French – Apple Layout (France)", filename: "French.keylayout", defaultIconIndex: 0),
    BaseFlavor(name: "French – PC (Français - PC)", filename: "French-PC.keylayout", defaultIconIndex: 13),
]

// MARK: - Apple-Style Keyboard Preview

final class AppleKeyboardPreviewView: NSView {
    var flavorIndex: Int = 0 // 0: Belgian, 1: French, 2: French-PC
    var underscore: Bool = false
    var degree: Bool = true

    override var isFlipped: Bool { true }

    override func setFrameSize(_ newSize: NSSize) {
        super.setFrameSize(newSize)
        needsDisplay = true
    }

    override func draw(_ dirtyRect: NSRect) {
        let isDark = NSApp.effectiveAppearance.bestMatch(from: [.darkAqua, .aqua]) == .darkAqua
        let isPC = (flavorIndex == 2)

        // Background container in Apple's subtle gray keyboard recessed well style
        let bgPath = NSBezierPath(roundedRect: bounds, xRadius: 8, yRadius: 8)
        let bgColor = isDark
            ? NSColor(white: 0.12, alpha: 0.85)
            : NSColor(white: 0.94, alpha: 0.95)
        bgColor.setFill()
        bgPath.fill()

        let borderColor = isDark
            ? NSColor(white: 0.25, alpha: 0.5)
            : NSColor(white: 0.78, alpha: 0.8)
        borderColor.setStroke()
        bgPath.lineWidth = 1
        bgPath.stroke()

        let padX: CGFloat = 6
        let padY: CGFloat = 5
        let gap: CGFloat = 2.5
        let rows = 5
        let totalW = bounds.width - padX * 2
        let totalH = bounds.height - padY * 2
        let rowH = (totalH - CGFloat(rows - 1) * gap) / CGFloat(rows)

        struct KeyDef {
            let labelTop: String?
            let labelBottom: String
            let widthUnits: CGFloat
            let isHighlighted: Bool
        }

        let sym6 = isPC ? "-" : "§"
        let sym8 = isPC ? "_" : "!"

        let base24 = isPC ? "=" : (underscore ? "_" : "-")
        let shift24 = isPC ? "+" : (underscore ? "_" : "_")
        let base27 = degree ? "°" : ")"
        let shift27 = degree ? ")" : "°"

        let row1: [KeyDef] = [
            KeyDef(labelTop: isPC ? "²" : "#", labelBottom: isPC ? "" : "@", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: "&", labelBottom: "1", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "é", labelBottom: "2", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "\"", labelBottom: "3", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "'", labelBottom: "4", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "(", labelBottom: "5", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: sym6, labelBottom: "6", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "è", labelBottom: "7", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: sym8, labelBottom: "8", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "ç", labelBottom: "9", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: "à", labelBottom: "0", widthUnits: 1.0, isHighlighted: true),
            KeyDef(labelTop: shift27, labelBottom: base27, widthUnits: 1.0, isHighlighted: degree),
            KeyDef(labelTop: shift24, labelBottom: base24, widthUnits: 1.0, isHighlighted: !isPC && underscore),
            KeyDef(labelTop: nil, labelBottom: "⌫", widthUnits: 1.0, isHighlighted: false),
        ]

        let row2: [KeyDef] = [
            KeyDef(labelTop: nil, labelBottom: "⇥", widthUnits: 1.4, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "A", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "Z", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "E", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "R", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "T", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "Y", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "U", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "I", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "O", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "P", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: "¨", labelBottom: "^", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: isPC ? "£" : "*", labelBottom: "$", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: isPC ? "µ" : nil, labelBottom: isPC ? "*" : "`", widthUnits: 0.6, isHighlighted: false),
        ]

        let row3: [KeyDef] = [
            KeyDef(labelTop: nil, labelBottom: "⇪", widthUnits: 1.7, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "Q", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "S", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "D", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "F", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "G", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "H", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "J", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "K", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "L", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "M", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: "%", labelBottom: "ù", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: isPC ? "*" : "¤", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "↩", widthUnits: 1.3, isHighlighted: false),
        ]

        let row4: [KeyDef] = [
            KeyDef(labelTop: nil, labelBottom: "⇧", widthUnits: 1.25, isHighlighted: false),
            KeyDef(labelTop: ">", labelBottom: "<", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "W", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "X", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "C", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "V", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "B", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "N", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: "?", labelBottom: ",", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: ".", labelBottom: ";", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: "/", labelBottom: ":", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: isPC ? "§" : "+", labelBottom: isPC ? "!" : "=", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⇧", widthUnits: 1.75, isHighlighted: false),
        ]

        let row5: [KeyDef] = [
            KeyDef(labelTop: nil, labelBottom: "fn", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⌃", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⌥", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⌘", widthUnits: 1.25, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "", widthUnits: 5.5, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⌘", widthUnits: 1.25, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "⌥", widthUnits: 1.0, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "◀", widthUnits: 0.65, isHighlighted: false),
            KeyDef(labelTop: "▲", labelBottom: "▼", widthUnits: 0.7, isHighlighted: false),
            KeyDef(labelTop: nil, labelBottom: "▶", widthUnits: 0.65, isHighlighted: false),
        ]

        let allRows = [row1, row2, row3, row4, row5]

        var curY = padY
        for row in allRows {
            var curX = padX
            let totalUnitsInRow = row.reduce(0.0) { $0 + $1.widthUnits }
            let availableW = totalW - CGFloat(row.count - 1) * gap
            let rowUnitW = availableW / totalUnitsInRow

            for key in row {
                let kW = key.widthUnits * rowUnitW
                let keyRect = NSRect(x: curX, y: curY, width: kW, height: rowH)
                let keyPath = NSBezierPath(roundedRect: keyRect, xRadius: 3.5, yRadius: 3.5)

                if key.isHighlighted {
                    let accentFill = NSColor.controlAccentColor.withAlphaComponent(isDark ? 0.28 : 0.18)
                    accentFill.setFill()
                    keyPath.fill()

                    let accentBorder = NSColor.controlAccentColor.withAlphaComponent(isDark ? 0.9 : 0.8)
                    accentBorder.setStroke()
                    keyPath.lineWidth = 1.2
                    keyPath.stroke()
                } else {
                    let normalFill = isDark
                        ? NSColor(white: 0.22, alpha: 1.0)
                        : NSColor.white
                    normalFill.setFill()
                    keyPath.fill()

                    let normalBorder = isDark
                        ? NSColor(white: 0.30, alpha: 0.7)
                        : NSColor(white: 0.82, alpha: 1.0)
                    normalBorder.setStroke()
                    keyPath.lineWidth = 0.5
                    keyPath.stroke()
                }

                let fontScale = max(0.85, min(1.8, rowH / 22.0))
                let topFontSize = 7.5 * fontScale
                let botFontSize = 9.5 * fontScale

                // Draw labels: Shift character at top-left
                if let top = key.labelTop {
                    let topColor = key.isHighlighted
                        ? (isDark ? NSColor.controlAccentColor.blended(withFraction: 0.3, of: .white)! : NSColor.controlAccentColor)
                        : (isDark ? NSColor(white: 0.65, alpha: 1.0) : NSColor(white: 0.5, alpha: 1.0))
                    let topAttrs: [NSAttributedString.Key: Any] = [
                        .font: NSFont.systemFont(ofSize: topFontSize, weight: .regular),
                        .foregroundColor: topColor
                    ]
                    let topPt = NSPoint(x: keyRect.minX + 3.0 * fontScale, y: keyRect.minY + 1.5 * fontScale)
                    top.draw(at: topPt, withAttributes: topAttrs)

                    let botColor = key.isHighlighted
                        ? (isDark ? NSColor.white : NSColor.controlAccentColor)
                        : (isDark ? NSColor(white: 0.92, alpha: 1.0) : NSColor(white: 0.15, alpha: 1.0))
                    let botAttrs: [NSAttributedString.Key: Any] = [
                        .font: NSFont.systemFont(ofSize: botFontSize, weight: key.isHighlighted ? .bold : .medium),
                        .foregroundColor: botColor
                    ]
                    let botSize = key.labelBottom.size(withAttributes: botAttrs)
                    let botPt = NSPoint(x: keyRect.midX - botSize.width / 2, y: keyRect.maxY - botSize.height - 1.5 * fontScale)
                    key.labelBottom.draw(at: botPt, withAttributes: botAttrs)
                } else if !key.labelBottom.isEmpty {
                    let botColor = key.isHighlighted
                        ? (isDark ? NSColor.white : NSColor.controlAccentColor)
                        : (isDark ? NSColor(white: 0.85, alpha: 1.0) : NSColor(white: 0.2, alpha: 1.0))
                    let font: NSFont
                    if key.labelBottom.count > 1 && !["fn", "⌃", "⌥", "⌘", "⇪", "⇧", "⌫", "⇥", "↩"].contains(key.labelBottom) {
                        font = NSFont.systemFont(ofSize: topFontSize, weight: .medium)
                    } else {
                        font = NSFont.systemFont(ofSize: botFontSize, weight: .medium)
                    }
                    let attrs: [NSAttributedString.Key: Any] = [
                        .font: font,
                        .foregroundColor: botColor
                    ]
                    let size = key.labelBottom.size(withAttributes: attrs)
                    let pt = NSPoint(x: keyRect.midX - size.width / 2, y: keyRect.midY - size.height / 2)
                    key.labelBottom.draw(at: pt, withAttributes: attrs)
                }

                curX += kW + gap
            }
            curY += rowH + gap
        }
    }
}

// MARK: - In-App Auto-Updater Engine

final class UpdateDownloader: NSObject, URLSessionDownloadDelegate {
    typealias ProgressHandler = (_ percent: Double, _ status: String) -> Void
    typealias CompletionHandler = (Result<URL, Error>) -> Void

    private var session: URLSession!
    private var downloadTask: URLSessionDownloadTask?
    var onProgress: ProgressHandler?
    var onCompletion: CompletionHandler?

    override init() {
        super.init()
        let config = URLSessionConfiguration.default
        self.session = URLSession(configuration: config, delegate: self, delegateQueue: .main)
    }

    func startDownload(url: URL) {
        downloadTask = session.downloadTask(with: url)
        downloadTask?.resume()
    }

    func cancel() {
        downloadTask?.cancel()
        downloadTask = nil
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didWriteData bytesWritten: Int64, totalBytesWritten: Int64, totalBytesExpectedToWrite: Int64) {
        let downloadedMB = Double(totalBytesWritten) / 1_048_576.0
        if totalBytesExpectedToWrite > 0 {
            let totalMB = Double(totalBytesExpectedToWrite) / 1_048_576.0
            let percent = (Double(totalBytesWritten) / Double(totalBytesExpectedToWrite)) * 100.0
            let text = String(format: L10n.updatingProgress, downloadedMB, totalMB)
            onProgress?(percent, text)
        } else {
            let text = String(format: "%.1f MB", downloadedMB)
            onProgress?(-1.0, text)
        }
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didFinishDownloadingTo location: URL) {
        let tempDir = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try? FileManager.default.createDirectory(at: tempDir, withIntermediateDirectories: true)
        let destination = tempDir.appendingPathComponent("update.zip")
        do {
            try FileManager.default.moveItem(at: location, to: destination)
            onCompletion?(.success(destination))
        } catch {
            onCompletion?(.failure(error))
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask, didCompleteWithError error: Error?) {
        if let error = error {
            onCompletion?(.failure(error))
        }
    }
}

// MARK: - App Delegate

final class AppDelegate: NSObject, NSApplicationDelegate, NSWindowDelegate {
    var window: NSWindow!
    let statusLabel = NSTextField(wrappingLabelWithString: "")
    let updateBanner = NSTextField(labelWithString: "")
    /// Kept as a closure so the text follows a language change.
    var updateText: () -> String = { L10n.updateChecking } {
        didSet { updateBanner.stringValue = updateText() }
    }
    let statusPill = StatusPill()
    let subtitleLabel = NSTextField(wrappingLabelWithString: "")
    let languageButton = NSButton(title: "", target: nil, action: nil)

    let flavorLabelField = NSTextField(labelWithString: "")
    let flavorPopup = NSPopUpButton(frame: .zero, pullsDown: false)
    let keyboardPreview = AppleKeyboardPreviewView()
    let previewLegendField = NSTextField(wrappingLabelWithString: "")

    let badgeTitleField = NSTextField(labelWithString: "")
    let menuBarPreview = MenuBarPreviewView()
    let badgeKind = NSSegmentedControl(labels: ["", ""], trackingMode: .selectOne, target: nil, action: nil)
    let iconPopup = NSPopUpButton(frame: .zero, pullsDown: false)
    let badgePopup = NSPopUpButton(frame: .zero, pullsDown: false)
    let badgeStylePopup = NSPopUpButton(frame: .zero, pullsDown: false)
    let badgeHelp = NSTextField(wrappingLabelWithString: "")
    var toggleDarkIcon: SwitchRow!
    var badgeRow: NSStackView!

    let optionsTitleField = NSTextField(labelWithString: "")
    var toggleAllUsers: SwitchRow!
    var toggleUnderscore: SwitchRow!
    var toggleDegree: SwitchRow!

    let stepsField = NSTextField(wrappingLabelWithString: "")
    let installButton = NSButton(title: "", target: nil, action: nil)
    let uninstallButton = NSButton(title: "", target: nil, action: nil)
    let settingsButton = NSButton(title: "", target: nil, action: nil)
    let checkUpdatesButton = NSButton(title: "", target: nil, action: nil)
    let supportButton = NSButton(title: "", target: nil, action: nil)
    let viewNotesButton = NSButton(title: "", target: nil, action: nil)
    let updateNowButton = NSButton(title: "", target: nil, action: nil)
    var currentDownloader: UpdateDownloader?

    var cachedReleases: [GitHubRelease] = []
    var isCheckingUpdates = false
    var lastSelectedFlavorIndex = 0

    var kluchrtoxmlURL: URL? {
        if let bundled = Bundle.main.url(forResource: "kluchrtoxml", withExtension: nil),
           FileManager.default.isExecutableFile(atPath: bundled.path) {
            return bundled
        }
        let ukeleleApp = "/Applications/Ukelele.app/Contents/MacOS/kluchrtoxml"
        if FileManager.default.isExecutableFile(atPath: ukeleleApp) {
            return URL(fileURLWithPath: ukeleleApp)
        }
        let local = URL(fileURLWithPath: "kluchrtoxml")
        if FileManager.default.isExecutableFile(atPath: local.path) {
            return local
        }
        return nil
    }

    var selectedFlavor: BaseFlavor {
        let idx = flavorPopup.indexOfSelectedItem
        if (0..<baseFlavors.count).contains(idx) {
            return baseFlavors[idx]
        }
        return baseFlavors[0]
    }

    var bundledLayout: URL? {
        let name = selectedFlavor.filename.replacingOccurrences(of: ".keylayout", with: "")
        return Bundle.main.url(forResource: name, withExtension: "keylayout")
            ?? Bundle.main.url(forResource: "AZERTY-Digits", withExtension: "keylayout")
    }

    func getAppVersion() -> String {
        Bundle.main.infoDictionary?["CFBundleShortVersionString"] as? String ?? "1.2.0"
    }

    func getInstalledVersion() -> String? {
        let checkURL = isInstalledSystemWide ? systemInstalledURL : userInstalledURL
        guard FileManager.default.fileExists(atPath: checkURL.path) else {
            return nil
        }
        if let stored = UserDefaults.standard.string(forKey: installedVersionDefaultsKey), !stored.isEmpty {
            return stored
        }
        if let content = try? String(contentsOf: checkURL, encoding: .utf8) {
            let pattern = #"<!--\s*version="([^"]+)"\s*-->"#
            if let regex = try? NSRegularExpression(pattern: pattern),
               let match = regex.firstMatch(in: content, range: NSRange(content.startIndex..., in: content)),
               let range = Range(match.range(at: 1), in: content) {
                let v = String(content[range])
                UserDefaults.standard.set(v, forKey: installedVersionDefaultsKey)
                return v
            }
        }
        return getAppVersion()
    }

    func applicationDidFinishLaunching(_ notification: Notification) {
        buildWindow()
        let savedFlavor = UserDefaults.standard.integer(forKey: baseLayoutDefaultsKey)
        lastSelectedFlavorIndex = (0..<baseFlavors.count).contains(savedFlavor) ? savedFlavor : 0
        flavorPopup.selectItem(at: lastSelectedFlavorIndex)
        let defaultIcon = baseFlavors[lastSelectedFlavorIndex].defaultIconIndex
        let savedIcon = UserDefaults.standard.object(forKey: menuBarDefaultsKey) != nil
            ? UserDefaults.standard.integer(forKey: menuBarDefaultsKey)
            : defaultIcon
        selectMenuBarStyle(index: savedIcon)
        keyboardPreview.flavorIndex = lastSelectedFlavorIndex
        keyboardPreview.underscore = toggleUnderscore.state == .on
        keyboardPreview.degree = toggleDegree.state == .on
        keyboardPreview.needsDisplay = true
        let isPC = (lastSelectedFlavorIndex == 2)
        toggleUnderscore.isHidden = isPC
        refreshStatus()
        updateWindowHeight(animate: false)
        window.makeKeyAndOrderFront(nil)
        window.makeFirstResponder(nil)
        NSApp.activate(ignoringOtherApps: true)

        // Listen for system appearance / theme change (Light / Dark mode)
        DistributedNotificationCenter.default().addObserver(
            self,
            selector: #selector(appearanceDidChange),
            name: NSNotification.Name("AppleInterfaceThemeChangedNotification"),
            object: nil
        )

        // Automatic update check in background
        checkForUpdates(silent: true)
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }

    func makeSeparator() -> NSBox {
        let box = NSBox()
        box.boxType = .separator
        box.translatesAutoresizingMaskIntoConstraints = false
        return box
    }

    // MARK: - Window

    static let windowWidth: CGFloat = 760

    func buildWindow() {
        window = NSWindow(
            contentRect: NSRect(x: 0, y: 0, width: Self.windowWidth, height: 660),
            styleMask: [.titled, .closable, .miniaturizable, .fullSizeContentView],
            backing: .buffered,
            defer: false
        )
        window.titlebarAppearsTransparent = true
        window.titleVisibility = .hidden
        window.isMovableByWindowBackground = true
        window.delegate = self

        let content = NSVisualEffectView()
        content.material = .windowBackground
        content.blendingMode = .behindWindow
        window.contentView = content

        let stack = NSStackView(views: [buildHeader(), buildKeyboardCard(), buildSettingsCards(), stepsField, buildFooter()])
        stack.orientation = .vertical
        stack.alignment = .leading
        stack.spacing = 14
        stack.translatesAutoresizingMaskIntoConstraints = false
        content.addSubview(stack)
        style(caption: stepsField)
        NSLayoutConstraint.activate([
            content.widthAnchor.constraint(equalToConstant: Self.windowWidth),
            stack.leadingAnchor.constraint(equalTo: content.leadingAnchor, constant: 22),
            stack.trailingAnchor.constraint(equalTo: content.trailingAnchor, constant: -22),
            stack.topAnchor.constraint(equalTo: content.topAnchor, constant: 38),
            stack.bottomAnchor.constraint(equalTo: content.bottomAnchor, constant: -18),
        ])
        for view in stack.arrangedSubviews {
            view.widthAnchor.constraint(equalTo: stack.widthAnchor).isActive = true
        }
        applyLocalization()
        updateWindowHeight(animate: false)
        window.center()
    }

    private func style(caption field: NSTextField) {
        field.font = .systemFont(ofSize: 11)
        field.textColor = .secondaryLabelColor
        field.isSelectable = false
    }

    private func style(button: NSButton, action: Selector, link: Bool = false) {
        button.target = self
        button.action = action
        button.bezelStyle = link ? .inline : .rounded
        if link {
            button.isBordered = false
            button.font = .systemFont(ofSize: 11)
            button.contentTintColor = .linkColor
        }
    }

    private func buildHeader() -> NSView {
        let icon = NSImageView(image: NSApp.applicationIconImage)
        icon.widthAnchor.constraint(equalToConstant: 54).isActive = true
        icon.heightAnchor.constraint(equalToConstant: 54).isActive = true
        let title = NSTextField(labelWithString: "AZERTY Digits")
        title.font = .systemFont(ofSize: 22, weight: .bold)
        let titleRow = NSStackView(views: [title, statusPill])
        titleRow.spacing = 12
        titleRow.alignment = .centerY
        subtitleLabel.font = .systemFont(ofSize: 12)
        subtitleLabel.textColor = .secondaryLabelColor
        subtitleLabel.isSelectable = false
        subtitleLabel.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        let text = NSStackView(views: [titleRow, subtitleLabel])
        text.orientation = .vertical
        text.alignment = .leading
        text.spacing = 3
        style(button: languageButton, action: #selector(toggleLanguageAction))
        languageButton.controlSize = .small
        languageButton.font = .systemFont(ofSize: 11)
        languageButton.setContentHuggingPriority(.required, for: .horizontal)
        let header = NSStackView(views: [icon, text, languageButton])
        header.spacing = 14
        header.alignment = .centerY
        return header
    }

    private func buildKeyboardCard() -> NSView {
        for flavor in baseFlavors { flavorPopup.addItem(withTitle: flavor.name) }
        flavorPopup.menu?.addItem(NSMenuItem.separator())
        flavorPopup.addItem(withTitle: L10n.otherLayout)
        flavorPopup.target = self
        flavorPopup.action = #selector(flavorChanged)
        flavorLabelField.font = .systemFont(ofSize: 13, weight: .semibold)
        style(caption: previewLegendField)
        previewLegendField.alignment = .center
        let row = NSStackView(views: [flavorLabelField, NSView(), flavorPopup])
        let card = NSStackView(views: [row, keyboardPreview, previewLegendField])
        card.orientation = .vertical
        card.spacing = 10
        for view in card.arrangedSubviews { view.widthAnchor.constraint(equalTo: card.widthAnchor).isActive = true }
        keyboardPreview.heightAnchor.constraint(equalTo: keyboardPreview.widthAnchor, multiplier: 0.24).isActive = true
        return CardView(card)
    }

    private func buildSettingsCards() -> NSView {
        let defaults = UserDefaults.standard
        defaults.register(defaults: [allUsersDefaultsKey: false, underscoreDefaultsKey: false, degreeDefaultsKey: true])

        // Badge
        badgeTitleField.font = .systemFont(ofSize: 13, weight: .semibold)
        for popup in [badgePopup, badgeStylePopup] {
            popup.target = self
            popup.action = #selector(badgeChanged)
        }
        iconPopup.target = self
        iconPopup.action = #selector(menuBarChanged)
        badgeKind.target = self
        badgeKind.action = #selector(badgeChanged)
        badgeKind.segmentDistribution = .fillEqually
        badgeKind.selectedSegment = BadgeHelper.isInstalled || defaults.bool(forKey: badgeEnabledDefaultsKey) ? 1 : 0
        badgeStylePopup.addItems(withTitles: ["", ""])
        badgeStylePopup.selectItem(at: defaults.bool(forKey: badgeFilledDefaultsKey) ? 1 : 0)
        badgeStylePopup.setContentHuggingPriority(.required, for: .horizontal)
        badgePopup.setContentHuggingPriority(.defaultLow, for: .horizontal)
        badgeRow = NSStackView(views: [badgePopup, badgeStylePopup])
        badgeRow.spacing = 8
        toggleDarkIcon = SwitchRow(target: self, action: #selector(toggleDarkIconChanged))
        toggleDarkIcon.state = defaults.bool(forKey: darkIconDefaultsKey) ? .on : .off
        style(caption: badgeHelp)
        refreshMenuBarStyleItems()
        refreshBadgeItems(selecting: defaults.string(forKey: badgeFileDefaultsKey))
        let badge = NSStackView(views: [badgeTitleField, menuBarPreview, badgeKind, iconPopup, toggleDarkIcon, badgeRow, badgeHelp])

        // Options
        optionsTitleField.font = .systemFont(ofSize: 13, weight: .semibold)
        toggleAllUsers = SwitchRow(target: self, action: #selector(toggleAllUsersChanged))
        toggleUnderscore = SwitchRow(target: self, action: #selector(toggleChanged))
        toggleDegree = SwitchRow(target: self, action: #selector(toggleChanged))
        let allUsers = isInstalledAnywhere ? isInstalledSystemWide : defaults.bool(forKey: allUsersDefaultsKey)
        toggleAllUsers.state = allUsers ? .on : .off
        toggleUnderscore.state = defaults.bool(forKey: underscoreDefaultsKey) ? .on : .off
        toggleDegree.state = defaults.bool(forKey: degreeDefaultsKey) ? .on : .off
        let options = NSStackView(views: [optionsTitleField, toggleAllUsers, toggleUnderscore, toggleDegree])
        options.setCustomSpacing(12, after: optionsTitleField)

        for (column, spacing) in [(badge, CGFloat(10)), (options, CGFloat(16))] {
            column.orientation = .vertical
            column.alignment = .leading
            column.spacing = spacing
            for view in column.arrangedSubviews { view.widthAnchor.constraint(equalTo: column.widthAnchor).isActive = true }
        }
        let left = CardView(badge), right = CardView(options), cards = NSView()
        cards.addSubview(left)
        cards.addSubview(right)
        NSLayoutConstraint.activate([
            left.leadingAnchor.constraint(equalTo: cards.leadingAnchor),
            right.leadingAnchor.constraint(equalTo: left.trailingAnchor, constant: 14),
            right.trailingAnchor.constraint(equalTo: cards.trailingAnchor),
            right.widthAnchor.constraint(equalTo: left.widthAnchor),
            left.topAnchor.constraint(equalTo: cards.topAnchor),
            left.bottomAnchor.constraint(equalTo: cards.bottomAnchor),
            right.topAnchor.constraint(equalTo: cards.topAnchor),
            right.bottomAnchor.constraint(equalTo: cards.bottomAnchor),
        ])
        return cards
    }

    private func buildFooter() -> NSView {
        statusLabel.font = .systemFont(ofSize: 12)
        statusLabel.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        statusLabel.setContentHuggingPriority(.defaultLow, for: .horizontal)
        style(button: uninstallButton, action: #selector(uninstallAction))
        style(button: settingsButton, action: #selector(openSettings))
        style(button: installButton, action: #selector(primaryAction))
        installButton.keyEquivalent = "\r"
        for button in [uninstallButton, settingsButton, installButton] {
            button.controlSize = .large
            button.setContentCompressionResistancePriority(.required, for: .horizontal)
        }
        installButton.widthAnchor.constraint(greaterThanOrEqualToConstant: 110).isActive = true
        let actions = NSStackView(views: [statusLabel, uninstallButton, settingsButton, installButton])
        actions.spacing = 10
        actions.distribution = .fill
        actions.alignment = .centerY

        style(caption: updateBanner)
        style(button: updateNowButton, action: #selector(startInAppUpdateFromBanner), link: true)
        style(button: viewNotesButton, action: #selector(viewNotesAction), link: true)
        style(button: checkUpdatesButton, action: #selector(checkUpdatesAction), link: true)
        style(button: supportButton, action: #selector(supportAction), link: true)
        updateNowButton.isHidden = true
        viewNotesButton.isHidden = true
        let links = NSStackView(views: [updateBanner, updateNowButton, viewNotesButton, NSView(), checkUpdatesButton, supportButton])
        links.spacing = 12
        links.alignment = .centerY

        let footer = NSStackView(views: [actions, makeSeparator(), links])
        footer.orientation = .vertical
        footer.spacing = 12
        for view in footer.arrangedSubviews { view.widthAnchor.constraint(equalTo: footer.widthAnchor).isActive = true }
        return footer
    }

    func updateWindowHeight(animate: Bool = false) {
        window.layoutIfNeeded()
        guard let fitting = window.contentView?.fittingSize else { return }
        let height = window.frameRect(forContentRect: NSRect(origin: .zero, size: fitting)).height
        var frame = window.frame
        guard abs(height - frame.height) > 1 else { return }
        frame.origin.y -= height - frame.height
        frame.size.height = height
        window.setFrame(frame, display: true, animate: animate)
    }

    var isSystemDark: Bool {
        NSApp.effectiveAppearance.bestMatch(from: [.darkAqua, .aqua]) == .darkAqua
    }

    var alwaysUseDarkIcon: Bool {
        UserDefaults.standard.bool(forKey: darkIconDefaultsKey)
    }

    func iconURL(for file: String, forceBlack: Bool? = nil) -> URL? {
        let useBlack = forceBlack ?? (alwaysUseDarkIcon || !isSystemDark)
        let suffix = useBlack ? "-black" : ""
        if let u = Bundle.main.url(forResource: "\(file)\(suffix)", withExtension: "icns") {
            return u
        }
        return Bundle.main.url(forResource: file, withExtension: "icns")
    }

    var selectedStyle: MenuBarStyle {
        let safe = (0..<menuBarStyles.count).contains(iconPopup.indexOfSelectedItem) ? iconPopup.indexOfSelectedItem : 0
        return menuBarStyles[safe]
    }

    var selectedStyleURL: URL? {
        iconURL(for: selectedStyle.file)
    }

    func refreshMenuBarStyleItems() {
        let currentIdx = (0..<menuBarStyles.count).contains(iconPopup.indexOfSelectedItem) ? iconPopup.indexOfSelectedItem : 0
        iconPopup.removeAllItems()
        for style in menuBarStyles {
            let subtitle = L10n.iconSubtitleForStyle(file: style.file); let item = NSMenuItem(title: "\(style.title) · \(subtitle.isEmpty ? style.subtitle : subtitle)", action: nil, keyEquivalent: "")
            if let url = iconURL(for: style.file), let image = NSImage(contentsOf: url) {
                item.image = menuPicture(image, size: NSSize(width: 18, height: 18))
            }
            iconPopup.menu?.addItem(item)
        }
        iconPopup.selectItem(at: currentIdx)
        updateIconPreview()
    }

    func updateIconPreview() {
        if badgeEnabled {
            menuBarPreview.badgeSize = NSSize(width: 22, height: 16)
            menuBarPreview.badge = BadgeHelper.image(file: selectedBadge.file, filled: badgeIsFilled)
        } else {
            menuBarPreview.badgeSize = NSSize(width: 16, height: 16)
            menuBarPreview.badge = selectedStyleURL.flatMap { NSImage(contentsOf: $0) }
        }
    }

    func selectMenuBarStyle(index: Int) {
        let safe = (0..<menuBarStyles.count).contains(index) ? index : 0
        iconPopup.selectItem(at: safe)
        UserDefaults.standard.set(safe, forKey: menuBarDefaultsKey)
        updateIconPreview()
    }

    // MARK: - Full-Size Badge

    var badgeEnabled: Bool { badgeKind.selectedSegment == 1 }
    var badgeIsFilled: Bool { badgeStylePopup.indexOfSelectedItem == 1 }

    var selectedBadge: AppleSizeBadge {
        let idx = badgePopup.indexOfSelectedItem
        return appleSizeBadges.indices.contains(idx) ? appleSizeBadges[idx] : appleSizeBadges[0]
    }

    func refreshBadgeItems(selecting file: String?) {
        badgePopup.removeAllItems()
        for badge in appleSizeBadges {
            let item = NSMenuItem(title: "\(badge.title) · \(L10n.badgeSubtitle(file: badge.file))", action: nil, keyEquivalent: "")
            item.image = BadgeHelper.image(file: badge.file, filled: badgeIsFilled).map { menuPicture($0, size: NSSize(width: 22, height: 16)) }
            badgePopup.menu?.addItem(item)
        }
        badgePopup.selectItem(at: appleSizeBadges.firstIndex { $0.file == file } ?? 0)
        badgeStylePopup.item(at: 0)?.title = L10n.badgeHollow
        badgeStylePopup.item(at: 1)?.title = L10n.badgeFilled
        badgeKind.setLabel(L10n.badgeKindStandard, forSegment: 0)
        badgeKind.setLabel(L10n.badgeKindApple, forSegment: 1)
        badgeHelp.stringValue = L10n.badgeHelp
        badgeHelp.isHidden = !badgeEnabled
        stepsField.stringValue = badgeEnabled ? L10n.nextStepsBadge : L10n.nextStepsNote
        badgeRow.isHidden = !badgeEnabled
        iconPopup.isHidden = badgeEnabled
        toggleDarkIcon.isHidden = badgeEnabled
        updateIconPreview()
    }

    @objc func badgeChanged() {
        let defaults = UserDefaults.standard
        defaults.set(badgeEnabled, forKey: badgeEnabledDefaultsKey)
        defaults.set(selectedBadge.file, forKey: badgeFileDefaultsKey)
        defaults.set(badgeIsFilled, forKey: badgeFilledDefaultsKey)
        refreshBadgeItems(selecting: selectedBadge.file)
        updateWindowHeight(animate: true)
        setStatus(L10n.statusBadgeChanged)
    }

    /// Installs, refreshes or removes the helper to match the checkbox. Returns a line for the status text.
    enum BadgeOutcome {
        case unchanged, installed, updated, removed
        case failed(String)
    }

    func applyBadge() -> BadgeOutcome {
        do {
            if badgeEnabled {
                let isNew = !BadgeHelper.isInstalled
                try BadgeHelper.install(file: selectedBadge.file, filled: badgeIsFilled)
                return isNew ? .installed : .updated
            }
            guard BadgeHelper.isInstalled else { return .unchanged }
            try BadgeHelper.remove()
            return .removed
        } catch {
            return .failed(error.localizedDescription)
        }
    }

    /// Reports an install or update. What to do next stays readable in the window's hint line.
    func showApplied(updated: Bool, badge: BadgeOutcome) {
        refreshStatus()
        let title = updated ? L10n.toastUpdated : L10n.toastInstalled
        switch badge {
        case .failed(let reason):
            Toast.show(icon: "exclamationmark", title: L10n.toastBadgeFailed, detail: reason, tint: Toast.warn, seconds: 8)
        case .installed:
            offerLogOut(title: L10n.toastBadgeInstalled)
        case .updated, .unchanged, .removed:
            guard updated else { return offerLogOut(title: title) }
            var detail = ""
            if case .removed = badge { detail = L10n.toastBadgeRemoved }
            Toast.show(icon: "checkmark", title: title, detail: detail, tint: Toast.good)
        }
    }

    /// macOS only lists a new input source after a new login.
    func offerLogOut(title: String) {
        Toast.show(icon: "checkmark", title: title, detail: L10n.toastLogOut, tint: Toast.good, seconds: 15,
                   action: L10n.toastLogOutButton) { [weak self] in self?.logOut() }
    }

    /// The same request as Apple menu > Log Out: macOS asks for confirmation, and apps can save or cancel.
    func logOut() {
        let request = NSAppleEventDescriptor(
            eventClass: AEEventClass(kCoreEventClass), eventID: AEEventID(kAELogOut),
            targetDescriptor: NSAppleEventDescriptor(bundleIdentifier: "com.apple.loginwindow"),
            returnID: AEReturnID(kAutoGenerateReturnID), transactionID: AETransactionID(kAnyTransactionID))
        do {
            _ = try request.sendEvent(options: .noReply, timeout: 5)
        } catch {
            // Usually: the user didn't allow the installer to control loginwindow.
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.6) {
                Toast.show(icon: "apple.logo", title: L10n.toastLogOutManually, tint: Toast.warn, seconds: 8)
            }
        }
    }

    func showFailure(_ error: Error) {
        refreshStatus()
        if (error as NSError).code == Self.userCancelled {
            Toast.show(icon: "xmark", title: L10n.toastCancelled, detail: L10n.toastNothingChanged, tint: Toast.warn)
        } else {
            Toast.show(icon: "exclamationmark", title: L10n.toastFailed, detail: error.localizedDescription, tint: Toast.bad, seconds: 8)
        }
    }

    /// AppleScript's code for a cancelled password prompt.
    static let userCancelled = -128

    @objc func appearanceDidChange() {
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            self.refreshMenuBarStyleItems()
            self.syncInstalledIconIfNeeded()
            self.keyboardPreview.needsDisplay = true
        }
    }

    @objc func toggleDarkIconChanged() {
        let isDark = toggleDarkIcon.state == .on
        UserDefaults.standard.set(isDark, forKey: darkIconDefaultsKey)
        refreshMenuBarStyleItems()
        updateIconPreview()
        syncInstalledIconIfNeeded()
        // Reinstall theme sync agent so background script respects the setting
        if isInstalledSystemWide {
            installThemeSyncAgent(targetDir: systemInstalledDir)
        } else if isInstalledUserLevel {
            installThemeSyncAgent(targetDir: userInstalledDir)
        }
        setStatus(L10n.statusIconSaved)
    }

    func syncInstalledIconIfNeeded() {
        let targets = [
            (isInstalledSystemWide, systemInstalledDir),
            (isInstalledUserLevel, userInstalledDir)
        ]
        for (installed, dir) in targets where installed {
            let whiteTarget = dir.appendingPathComponent(".AZERTY-Digits-white.icns")
            let blackTarget = dir.appendingPathComponent(".AZERTY-Digits-black.icns")
            let activeTarget = dir.appendingPathComponent("AZERTY-Digits.icns")

            let source = (alwaysUseDarkIcon || !isSystemDark) ? blackTarget : whiteTarget
            if FileManager.default.fileExists(atPath: source.path) {
                try? FileManager.default.removeItem(at: activeTarget)
                try? FileManager.default.copyItem(at: source, to: activeTarget)
            }
        }
    }

    @objc func flavorChanged() {
        let idx = flavorPopup.indexOfSelectedItem
        if idx < baseFlavors.count {
            lastSelectedFlavorIndex = idx
            UserDefaults.standard.set(idx, forKey: baseLayoutDefaultsKey)
            let recommendedIcon = selectedFlavor.defaultIconIndex
            selectMenuBarStyle(index: recommendedIcon)
            keyboardPreview.flavorIndex = idx
            keyboardPreview.needsDisplay = true
            let isPC = (idx == 2)
            toggleUnderscore.isHidden = isPC
            updateWindowHeight(animate: true)
            setStatus(L10n.statusSelectedLayout(name: selectedFlavor.name))
        } else {
            // "Other Layout..." selected: restore previous selection in popup and open exporter sheet
            flavorPopup.selectItem(at: lastSelectedFlavorIndex)
            openExporterAction()
        }
    }

    @objc func toggleAllUsersChanged() {
        let isAll = toggleAllUsers.state == .on
        UserDefaults.standard.set(isAll, forKey: allUsersDefaultsKey)
        if isAll {
            setStatus(L10n.statusInstallAllSelected)
        } else {
            setStatus(L10n.statusInstallUserSelected)
        }
    }

    @objc func toggleChanged() {
        let under = toggleUnderscore.state == .on
        let deg = toggleDegree.state == .on
        UserDefaults.standard.set(under, forKey: underscoreDefaultsKey)
        UserDefaults.standard.set(deg, forKey: degreeDefaultsKey)
        keyboardPreview.underscore = under
        keyboardPreview.degree = deg
        keyboardPreview.needsDisplay = true
        setStatus(L10n.statusClickUpdateToApply)
    }

    @objc func toggleLanguageAction() {
        L10n.current = (L10n.current == .en) ? .fr : .en
        applyLocalization()
        refreshStatus()
        updateWindowHeight(animate: true)
    }

    func applyLocalization() {
        window.title = "\(L10n.windowTitle) (v\(getAppVersion()))"
        languageButton.title = L10n.current.toggleTitle
        subtitleLabel.stringValue = L10n.subtitle
        flavorLabelField.stringValue = L10n.layoutTitle
        flavorPopup.lastItem?.title = L10n.otherLayout
        previewLegendField.stringValue = L10n.previewLegend
        badgeTitleField.stringValue = L10n.menuBarIconLabel
        toggleDarkIcon.setText(L10n.darkIconTitle, caption: L10n.darkIconCaption, help: L10n.alwaysDarkIcon)
        optionsTitleField.stringValue = L10n.optionsTitle
        toggleAllUsers.setText(L10n.allUsersTitle, caption: L10n.allUsersCaption, help: L10n.allUsersHelp)
        toggleUnderscore.setText(L10n.underscoreTitle, caption: L10n.underscoreCaption, help: L10n.underscoreHelp)
        toggleDegree.setText(L10n.degreeTitle, caption: L10n.degreeCaption, help: L10n.degreeHelp)
        uninstallButton.title = L10n.uninstallButton
        settingsButton.title = L10n.keyboardSettingsButton
        checkUpdatesButton.title = L10n.checkUpdatesButton
        supportButton.title = L10n.supportButton
        viewNotesButton.title = L10n.releaseNotesButton
        updateNowButton.title = L10n.installUpdate
        updateBanner.stringValue = updateText()
        refreshInstallState()
        refreshMenuBarStyleItems()
        refreshBadgeItems(selecting: selectedBadge.file)
    }

    @objc func menuBarChanged() {
        selectMenuBarStyle(index: iconPopup.indexOfSelectedItem)
    }

    func setStatus(_ text: String) {
        statusLabel.stringValue = text
        refreshInstallState()
        updateWindowHeight()
    }

    /// True if the layout is already where the all-users switch says it should go.
    var isInstalledAtTarget: Bool {
        toggleAllUsers.state == .on ? isInstalledSystemWide : isInstalledUserLevel
    }

    func refreshInstallState() {
        installButton.title = isInstalledAtTarget ? L10n.updateButton : L10n.installButton
        uninstallButton.isHidden = !isInstalledAnywhere && !BadgeHelper.isInstalled
        statusPill.show(isInstalledAnywhere ? L10n.pillInstalled(ver: getAppVersion()) : L10n.pillNotInstalled, installed: isInstalledAnywhere)
    }

    @objc func primaryAction() {
        isInstalledAtTarget ? updateAction() : installAction()
    }

    func refreshStatus() {
        if isInstalledSystemWide {
            setStatus(L10n.statusInstalledSystem)
        } else if isInstalledUserLevel {
            setStatus(L10n.statusInstalledUser)
        } else {
            setStatus(L10n.statusNotInstalled)
        }
    }

    // MARK: - Admin Execution Helper

    func runAsAdmin(_ command: String) throws {
        let escaped = command
            .replacingOccurrences(of: "\\", with: "\\\\")
            .replacingOccurrences(of: "\"", with: "\\\"")
        let script = "do shell script \"\(escaped)\" with administrator privileges"
        var errorInfo: NSDictionary?
        if let appleScript = NSAppleScript(source: script) {
            appleScript.executeAndReturnError(&errorInfo)
            if let errorInfo = errorInfo {
                let msg = errorInfo[NSAppleScript.errorMessage] as? String ?? "Authentication cancelled or failed."
                let code = errorInfo[NSAppleScript.errorNumber] as? Int ?? 1
                throw NSError(domain: "AZERTYDigitsAdmin", code: code, userInfo: [NSLocalizedDescriptionKey: msg])
            }
        } else {
            throw NSError(domain: "AZERTYDigitsAdmin", code: 1, userInfo: [NSLocalizedDescriptionKey: "Failed to initialize NSAppleScript."])
        }
    }

    // MARK: - Actions

    @objc func installAction() {
        guard let source = bundledLayout else {
            Toast.show(icon: "exclamationmark", title: L10n.toastFailed, detail: L10n.toastLayoutMissing, tint: Toast.bad, seconds: 8)
            return
        }
        if isInstalledAtTarget {
            Toast.show(icon: "checkmark", title: L10n.statusAlreadyInstalled, tint: Toast.good)
            return
        }
        copyLayout(from: source, action: "Installed")
    }

    @objc func updateAction() {
        guard let source = bundledLayout else {
            Toast.show(icon: "exclamationmark", title: L10n.toastFailed, detail: L10n.toastLayoutMissing, tint: Toast.bad, seconds: 8)
            return
        }
        copyLayout(from: source, action: "Updated")
    }

    @objc func uninstallAction() {
        var didRemove = false
        if isInstalledSystemWide {
            do {
                let cmd = "rm -f '/Library/Keyboard Layouts/AZERTY-Digits.keylayout' '/Library/Keyboard Layouts/AZERTY-Digits.icns' '/Library/Keyboard Layouts/.AZERTY-Digits-white.icns' '/Library/Keyboard Layouts/.AZERTY-Digits-black.icns'"
                try runAsAdmin(cmd)
                didRemove = true
            } catch {
                showFailure(error)
                return
            }
        }
        if isInstalledUserLevel {
            do {
                try FileManager.default.removeItem(at: userInstalledURL)
                let iconTarget = userInstalledDir.appendingPathComponent("AZERTY-Digits.icns")
                if FileManager.default.fileExists(atPath: iconTarget.path) {
                    try FileManager.default.removeItem(at: iconTarget)
                }
                didRemove = true
            } catch {
                showFailure(error)
                return
            }
        }
        if BadgeHelper.isInstalled {
            do {
                try BadgeHelper.remove()
                didRemove = true
            } catch {
                showFailure(error)
                return
            }
        }
        if didRemove {
            uninstallThemeSyncAgent()
            UserDefaults.standard.removeObject(forKey: installedVersionDefaultsKey)
            refreshStatus()
            Toast.show(icon: "trash.fill", title: L10n.toastRemoved, detail: L10n.toastRemovedHint, tint: Toast.good, seconds: 8,
                       action: L10n.toastOpenSettings) { [weak self] in self?.openSettings() }
        } else {
            Toast.show(icon: "info", title: L10n.statusNothingToRemove, tint: Toast.warn)
        }
    }

    func copyLayout(from source: URL, action: String) {
        do {
            let template = try String(contentsOf: source, encoding: .utf8)
            let text = layoutText(
                from: template,
                underscore: toggleUnderscore.state == .on,
                degree: toggleDegree.state == .on)

            let whiteIcon = iconURL(for: selectedStyle.file, forceBlack: false)
            let blackIcon = iconURL(for: selectedStyle.file, forceBlack: true)
            let activeSource = ((alwaysUseDarkIcon || !isSystemDark) ? blackIcon : whiteIcon) ?? whiteIcon

            let isAllUsers = toggleAllUsers.state == .on

            if isAllUsers {
                let tempDir = FileManager.default.temporaryDirectory
                let tempLayout = tempDir.appendingPathComponent("AZERTY-Digits.keylayout")
                let tempIcon = tempDir.appendingPathComponent("AZERTY-Digits.icns")
                let tempWhite = tempDir.appendingPathComponent(".AZERTY-Digits-white.icns")
                let tempBlack = tempDir.appendingPathComponent(".AZERTY-Digits-black.icns")

                try text.write(to: tempLayout, atomically: true, encoding: .utf8)
                if let activeSource = activeSource {
                    try? FileManager.default.removeItem(at: tempIcon)
                    try FileManager.default.copyItem(at: activeSource, to: tempIcon)
                }
                if let whiteIcon = whiteIcon {
                    try? FileManager.default.removeItem(at: tempWhite)
                    try FileManager.default.copyItem(at: whiteIcon, to: tempWhite)
                }
                if let blackIcon = blackIcon {
                    try? FileManager.default.removeItem(at: tempBlack)
                    try FileManager.default.copyItem(at: blackIcon, to: tempBlack)
                }

                let adminCmd = """
                mkdir -p "/Library/Keyboard Layouts" && \
                cp -f "\(tempLayout.path)" "/Library/Keyboard Layouts/AZERTY-Digits.keylayout" && \
                cp -f "\(tempIcon.path)" "/Library/Keyboard Layouts/AZERTY-Digits.icns" && \
                ([ ! -f "\(tempWhite.path)" ] || cp -f "\(tempWhite.path)" "/Library/Keyboard Layouts/.AZERTY-Digits-white.icns") && \
                ([ ! -f "\(tempBlack.path)" ] || cp -f "\(tempBlack.path)" "/Library/Keyboard Layouts/.AZERTY-Digits-black.icns") && \
                chmod 644 "/Library/Keyboard Layouts/AZERTY-Digits.keylayout" && \
                chmod 666 "/Library/Keyboard Layouts/AZERTY-Digits.icns" && \
                ([ ! -f "/Library/Keyboard Layouts/.AZERTY-Digits-white.icns" ] || chmod 666 "/Library/Keyboard Layouts/.AZERTY-Digits-white.icns") && \
                ([ ! -f "/Library/Keyboard Layouts/.AZERTY-Digits-black.icns" ] || chmod 666 "/Library/Keyboard Layouts/.AZERTY-Digits-black.icns")
                """
                try runAsAdmin(adminCmd)

                // Clean up any user-level copy so macOS has no duplicate
                if FileManager.default.fileExists(atPath: userInstalledURL.path) {
                    try? FileManager.default.removeItem(at: userInstalledURL)
                    let userIcon = userInstalledDir.appendingPathComponent("AZERTY-Digits.icns")
                    try? FileManager.default.removeItem(at: userIcon)
                }

                installThemeSyncAgent(targetDir: systemInstalledDir)

                UserDefaults.standard.set(getAppVersion(), forKey: installedVersionDefaultsKey)
                showApplied(updated: action == "Updated", badge: applyBadge())
            } else {
                try FileManager.default.createDirectory(at: userInstalledDir, withIntermediateDirectories: true)
                if FileManager.default.fileExists(atPath: userInstalledURL.path) {
                    try FileManager.default.removeItem(at: userInstalledURL)
                }
                try text.write(to: userInstalledURL, atomically: true, encoding: .utf8)

                let whiteTarget = userInstalledDir.appendingPathComponent(".AZERTY-Digits-white.icns")
                let blackTarget = userInstalledDir.appendingPathComponent(".AZERTY-Digits-black.icns")
                let activeTarget = userInstalledDir.appendingPathComponent("AZERTY-Digits.icns")

                if let whiteIcon = whiteIcon {
                    try? FileManager.default.removeItem(at: whiteTarget)
                    try? FileManager.default.copyItem(at: whiteIcon, to: whiteTarget)
                }
                if let blackIcon = blackIcon {
                    try? FileManager.default.removeItem(at: blackTarget)
                    try? FileManager.default.copyItem(at: blackIcon, to: blackTarget)
                }
                if let activeSource = activeSource {
                    try? FileManager.default.removeItem(at: activeTarget)
                    try? FileManager.default.copyItem(at: activeSource, to: activeTarget)
                }

                // If installed in /Library, remove it with admin privileges so it doesn't conflict
                if isInstalledSystemWide {
                    let cmd = "rm -f '/Library/Keyboard Layouts/AZERTY-Digits.keylayout' '/Library/Keyboard Layouts/AZERTY-Digits.icns' '/Library/Keyboard Layouts/.AZERTY-Digits-white.icns' '/Library/Keyboard Layouts/.AZERTY-Digits-black.icns'"
                    try? runAsAdmin(cmd)
                }

                installThemeSyncAgent(targetDir: userInstalledDir)

                UserDefaults.standard.set(getAppVersion(), forKey: installedVersionDefaultsKey)
                showApplied(updated: action == "Updated", badge: applyBadge())
            }
        } catch {
            showFailure(error)
        }
    }

    var launchAgentsDir: URL {
        FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Library/LaunchAgents")
    }
    var agentPlistURL: URL {
        launchAgentsDir.appendingPathComponent("com.kceryrk.azerty-digits.theme-sync.plist")
    }
    var syncScriptURL: URL {
        userInstalledDir.appendingPathComponent(".theme-sync.sh")
    }

    func installThemeSyncAgent(targetDir: URL) {
        let script = """
        #!/bin/sh
        ALWAYS_DARK=$(defaults read com.kceryrk.azerty-digits \(darkIconDefaultsKey) 2>/dev/null || echo "0")
        STYLE=$(defaults read -g AppleInterfaceStyle 2>/dev/null || echo "Light")
        DIR="\(targetDir.path)"
        if [ "$ALWAYS_DARK" = "1" ] || [ "$ALWAYS_DARK" = "true" ] || [ "$ALWAYS_DARK" = "YES" ]; then
            [ -f "$DIR/.AZERTY-Digits-black.icns" ] && cp -f "$DIR/.AZERTY-Digits-black.icns" "$DIR/AZERTY-Digits.icns" 2>/dev/null
        elif [ "$STYLE" = "Dark" ]; then
            [ -f "$DIR/.AZERTY-Digits-white.icns" ] && cp -f "$DIR/.AZERTY-Digits-white.icns" "$DIR/AZERTY-Digits.icns" 2>/dev/null
        else
            [ -f "$DIR/.AZERTY-Digits-black.icns" ] && cp -f "$DIR/.AZERTY-Digits-black.icns" "$DIR/AZERTY-Digits.icns" 2>/dev/null
        fi
        """
        try? FileManager.default.createDirectory(at: userInstalledDir, withIntermediateDirectories: true)
        try? script.write(to: syncScriptURL, atomically: true, encoding: .utf8)
        try? FileManager.default.setAttributes([.posixPermissions: 0o755], ofItemAtPath: syncScriptURL.path)

        let globalPrefs = FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Library/Preferences/.GlobalPreferences.plist").path

        let plist = """
        <?xml version="1.0" encoding="UTF-8"?>
        <!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
        <plist version="1.0">
        <dict>
            <key>Label</key>
            <string>com.kceryrk.azerty-digits.theme-sync</string>
            <key>ProgramArguments</key>
            <array>
                <string>/bin/sh</string>
                <string>\(syncScriptURL.path)</string>
            </array>
            <key>WatchPaths</key>
            <array>
                <string>\(globalPrefs)</string>
            </array>
            <key>RunAtLoad</key>
            <true/>
        </dict>
        </plist>
        """
        try? FileManager.default.createDirectory(at: launchAgentsDir, withIntermediateDirectories: true)
        try? plist.write(to: agentPlistURL, atomically: true, encoding: .utf8)

        let task = Process()
        task.executableURL = URL(fileURLWithPath: "/bin/launchctl")
        task.arguments = ["load", agentPlistURL.path]
        try? task.run()
    }

    func uninstallThemeSyncAgent() {
        let task = Process()
        task.executableURL = URL(fileURLWithPath: "/bin/launchctl")
        task.arguments = ["unload", agentPlistURL.path]
        try? task.run()
        task.waitUntilExit()

        try? FileManager.default.removeItem(at: agentPlistURL)
        try? FileManager.default.removeItem(at: syncScriptURL)
        try? FileManager.default.removeItem(at: installedDir.appendingPathComponent(".AZERTY-Digits-white.icns"))
        try? FileManager.default.removeItem(at: installedDir.appendingPathComponent(".AZERTY-Digits-black.icns"))
    }

    @objc func openSettings() {
        if let url = URL(string: "x-apple.systempreferences:com.apple.Keyboard-Settings.extension") {
            NSWorkspace.shared.open(url)
        }
    }

    // MARK: - Support Me (Ko-fi)

    @objc func supportAction() {
        let alert = NSAlert()
        alert.messageText = "Support AZERTY Digits ❤️"
        alert.informativeText = "AZERTY Digits is free and open-source.\n\nIf it makes typing easier and saves you time every day, consider supporting its development on Ko-fi!"
        alert.addButton(withTitle: "☕ Support on Ko-fi")
        alert.addButton(withTitle: "Maybe Later")
        alert.alertStyle = .informational

        alert.beginSheetModal(for: window) { response in
            if response == .alertFirstButtonReturn {
                if let url = URL(string: kofiURLString) {
                    NSWorkspace.shared.open(url)
                }
            }
        }
    }

    // MARK: - GitHub Releases & Update Checking

    @objc func checkUpdatesAction() {
        checkForUpdates(silent: false)
    }

    @objc func viewNotesAction() {
        guard !cachedReleases.isEmpty else { return }
        showReleaseNotesSheet(releases: cachedReleases)
    }

    func checkForUpdates(silent: Bool) {
        guard !isCheckingUpdates else { return }
        isCheckingUpdates = true
        if !silent {
            checkUpdatesButton.isEnabled = false
            updateText = { L10n.updateChecking }
        }

        guard let url = URL(string: githubReleasesURLString) else {
            isCheckingUpdates = false
            return
        }

        var req = URLRequest(url: url)
        req.setValue("AZERTY-Digits-Installer", forHTTPHeaderField: "User-Agent")
        req.timeoutInterval = 10

        URLSession.shared.dataTask(with: req) { [weak self] data, response, error in
            DispatchQueue.main.async {
                guard let self = self else { return }
                self.isCheckingUpdates = false
                self.checkUpdatesButton.isEnabled = true

                guard let data = data, error == nil else {
                    if !silent {
                        self.updateText = { L10n.updateCheckFailed }
                    }
                    return
                }

                do {
                    let decoded = try JSONDecoder().decode([GitHubRelease].self, from: data)
                    let validReleases = decoded
                        .filter { !$0.draft && !$0.prerelease }
                        .sorted { SemanticVersion($0.tagName) > SemanticVersion($1.tagName) }

                    self.cachedReleases = validReleases

                    guard let latest = validReleases.first else {
                        self.updateBanner.stringValue = "No releases found on GitHub."
                        return
                    }

                    let currentApp = self.getAppVersion()
                    let currentAppSem = SemanticVersion(currentApp)
                    let latestSem = SemanticVersion(latest.tagName)

                    if latestSem > currentAppSem {
                        self.updateText = { L10n.updateAvailable(latest.tagName) }
                        self.updateNowButton.title = L10n.installUpdate
                        self.updateNowButton.isHidden = false
                        self.viewNotesButton.isHidden = false
                        self.showUpdatePrompt(for: latest)
                    } else {
                        self.updateText = { L10n.updateNone }
                        self.updateNowButton.isHidden = true
                        self.viewNotesButton.isHidden = false
                        if !silent {
                            self.showReleaseNotesSheet(releases: validReleases)
                        }
                    }
                } catch {
                    if !silent {
                        self.updateBanner.stringValue = "Could not parse GitHub release data."
                    }
                }
            }
        }.resume()
    }

    // MARK: - Update Prompt

    /// Offers a new version, both when the app opens and after Check for Updates.
    func showUpdatePrompt(for release: GitHubRelease) {
        guard window.attachedSheet == nil else { return }   // never interrupt another window
        let sheet = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 380, height: 260), styleMask: [.titled], backing: .buffered, defer: false)
        let content = NSView()
        sheet.contentView = content

        let icon = NSImageView(image: NSApp.applicationIconImage)
        icon.widthAnchor.constraint(equalToConstant: 64).isActive = true
        icon.heightAnchor.constraint(equalToConstant: 64).isActive = true
        let title = NSTextField(wrappingLabelWithString: L10n.updatePromptTitle(release.tagName))
        title.font = .systemFont(ofSize: 17, weight: .bold)
        let text = NSTextField(wrappingLabelWithString: L10n.updatePromptText(current: getAppVersion()))
        text.font = .systemFont(ofSize: 12)
        text.textColor = .secondaryLabelColor
        for field in [title, text] {
            field.alignment = .center
            field.isSelectable = false
        }

        let install = NSButton(title: L10n.installUpdate, target: self, action: #selector(performInAppUpdateAction(_:)))
        install.keyEquivalent = "\r"
        let notes = NSButton(title: L10n.updateWhatsNew, target: self, action: #selector(promptNotesAction(_:)))
        let later = NSButton(title: L10n.updateLater, target: self, action: #selector(closeSheetAction(_:)))
        later.keyEquivalent = "\u{1b}"
        for button in [install, notes, later] {
            button.bezelStyle = .rounded
            button.controlSize = .large
        }
        let secondary = NSStackView(views: [notes, later])
        secondary.distribution = .fillEqually
        secondary.spacing = 10

        let stack = NSStackView(views: [icon, title, text, install, secondary])
        stack.orientation = .vertical
        stack.spacing = 10
        stack.setCustomSpacing(4, after: title)
        stack.setCustomSpacing(18, after: text)
        stack.translatesAutoresizingMaskIntoConstraints = false
        content.addSubview(stack)
        for view in [title, text, install, secondary] { view.widthAnchor.constraint(equalTo: stack.widthAnchor).isActive = true }
        NSLayoutConstraint.activate([
            content.widthAnchor.constraint(equalToConstant: 380),
            stack.leadingAnchor.constraint(equalTo: content.leadingAnchor, constant: 28),
            stack.trailingAnchor.constraint(equalTo: content.trailingAnchor, constant: -28),
            stack.topAnchor.constraint(equalTo: content.topAnchor, constant: 24),
            stack.bottomAnchor.constraint(equalTo: content.bottomAnchor, constant: -22),
        ])
        fitHeight(of: sheet)
        window.beginSheet(sheet, completionHandler: nil)
    }

    @objc func promptNotesAction(_ sender: NSButton) {
        closeSheetAction(sender)
        showReleaseNotesSheet(releases: cachedReleases)
    }

    // MARK: - Release Notes Sheet Modal

    func showReleaseNotesSheet(releases: [GitHubRelease]) {
        let currentApp = getAppVersion()
        let currentAppSem = SemanticVersion(currentApp)

        var targetReleases = releases.filter { SemanticVersion($0.tagName) >= currentAppSem }
        if targetReleases.isEmpty {
            targetReleases = releases
        }

        let sheetRect = NSRect(x: 0, y: 0, width: 520, height: 490)
        let sheet = NSWindow(contentRect: sheetRect, styleMask: [.titled], backing: .buffered, defer: false)

        let content = NSView(frame: sheetRect)
        sheet.contentView = content

        let header = NSTextField(labelWithString: L10n.releaseNotesButton)
        header.font = .boldSystemFont(ofSize: 18)

        let subtitleText: String
        let latestSem = releases.first.map { SemanticVersion($0.tagName) } ?? currentAppSem
        if latestSem > currentAppSem {
            subtitleText = L10n.notesNewer(current: currentApp)
        } else {
            subtitleText = L10n.notesUpToDate(current: currentApp)
        }
        let subtitle = NSTextField(wrappingLabelWithString: subtitleText)
        subtitle.font = .systemFont(ofSize: 12)
        subtitle.textColor = .secondaryLabelColor

        let scrollView = NSScrollView()
        scrollView.hasVerticalScroller = true
        scrollView.drawsBackground = true
        scrollView.backgroundColor = .controlBackgroundColor
        scrollView.wantsLayer = true
        scrollView.layer?.cornerRadius = 8
        scrollView.layer?.borderWidth = 1
        scrollView.layer?.borderColor = NSColor.separatorColor.cgColor
        scrollView.borderType = .noBorder
        scrollView.translatesAutoresizingMaskIntoConstraints = false

        let textView = NSTextView()
        textView.isEditable = false
        textView.isSelectable = true
        textView.drawsBackground = false
        textView.textContainerInset = NSSize(width: 14, height: 14)
        textView.textStorage?.setAttributedString(buildReleaseNotesAttributedString(releases: targetReleases, installed: currentApp))
        scrollView.documentView = textView

        let closeButton = NSButton(title: L10n.exporterClose, target: self, action: #selector(closeSheetAction(_:)))
        closeButton.bezelStyle = .rounded
        closeButton.keyEquivalent = latestSem > currentAppSem ? "\u{1b}" : "\r"

        var bottomViews: [NSView] = []
        if latestSem > currentAppSem {
            let updateButton = NSButton(title: L10n.installUpdate, target: self, action: #selector(performInAppUpdateAction(_:)))
            updateButton.bezelStyle = .rounded
            updateButton.keyEquivalent = "\r"
            bottomViews.append(updateButton)
        }
        bottomViews.append(closeButton)

        let buttonStack = NSStackView(views: bottomViews)
        buttonStack.spacing = 10
        buttonStack.alignment = .centerY

        let buttonRow = NSStackView(views: [NSView(), buttonStack])
        buttonRow.orientation = .horizontal
        buttonRow.distribution = .fill
        buttonRow.translatesAutoresizingMaskIntoConstraints = false

        let mainStack = NSStackView(views: [header, subtitle, scrollView, buttonRow])
        mainStack.orientation = .vertical
        mainStack.alignment = .leading
        mainStack.spacing = 12
        mainStack.edgeInsets = NSEdgeInsets(top: 18, left: 20, bottom: 18, right: 20)
        mainStack.translatesAutoresizingMaskIntoConstraints = false
        content.addSubview(mainStack)

        NSLayoutConstraint.activate([
            mainStack.leadingAnchor.constraint(equalTo: content.leadingAnchor),
            mainStack.trailingAnchor.constraint(equalTo: content.trailingAnchor),
            mainStack.topAnchor.constraint(equalTo: content.topAnchor),
            mainStack.bottomAnchor.constraint(equalTo: content.bottomAnchor),
            scrollView.widthAnchor.constraint(equalToConstant: 480),
            scrollView.heightAnchor.constraint(equalToConstant: 330),
            buttonRow.widthAnchor.constraint(equalTo: scrollView.widthAnchor),
        ])

        window.beginSheet(sheet, completionHandler: nil)
    }

    @objc func closeSheetAction(_ sender: NSButton) {
        if let sheet = sender.window {
            window.endSheet(sheet)
        }
    }

    // MARK: - In-App Auto-Updater Actions

    @objc func startInAppUpdateFromBanner() {
        guard let latest = cachedReleases.first else { return }
        startInAppUpdate(release: latest)
    }

    @objc func performInAppUpdateAction(_ sender: NSButton) {
        if let sheet = sender.window {
            window.endSheet(sheet)
        }
        guard let latest = cachedReleases.first else { return }
        startInAppUpdate(release: latest)
    }

    @objc func cancelUpdateAction(_ sender: NSButton) {
        currentDownloader?.cancel()
        currentDownloader = nil
        if let sheet = sender.window {
            window.endSheet(sheet)
        }
    }

    func startInAppUpdate(release: GitHubRelease) {
        if let currentSheet = window.attachedSheet {
            window.endSheet(currentSheet)
        }

        var zipURLString: String? = nil
        if let assets = release.assets {
            if let asset = assets.first(where: { $0.name == "AZERTY-Digits-Installer.zip" }) {
                zipURLString = asset.browserDownloadUrl
            }
        }
        if zipURLString == nil {
            zipURLString = "https://github.com/kceryrk/AZERTY-Digits/releases/download/\(release.tagName)/AZERTY-Digits-Installer.zip"
        }

        guard let downloadURL = URL(string: zipURLString!) else {
            return
        }

        let sheetRect = NSRect(x: 0, y: 0, width: 440, height: 185)
        let sheet = NSWindow(contentRect: sheetRect, styleMask: [.titled], backing: .buffered, defer: false)
        let content = NSView(frame: sheetRect)
        sheet.contentView = content

        let header = NSTextField(labelWithString: L10n.updatingTitle)
        header.font = .boldSystemFont(ofSize: 16)

        let subtitle = NSTextField(labelWithString: L10n.updatingDownload(release.tagName))
        subtitle.font = .systemFont(ofSize: 12)
        subtitle.textColor = .secondaryLabelColor

        let progressBar = NSProgressIndicator()
        progressBar.style = .bar
        progressBar.isIndeterminate = false
        progressBar.minValue = 0.0
        progressBar.maxValue = 100.0
        progressBar.doubleValue = 0.0
        progressBar.translatesAutoresizingMaskIntoConstraints = false

        let statusLabel = NSTextField(labelWithString: L10n.updatingConnect)
        statusLabel.font = .monospacedSystemFont(ofSize: 11, weight: .regular)
        statusLabel.textColor = .secondaryLabelColor

        let cancelButton = NSButton(title: L10n.updatingCancel, target: self, action: #selector(cancelUpdateAction(_:)))
        cancelButton.bezelStyle = .rounded

        let buttonRow = NSStackView(views: [NSView(), cancelButton])
        buttonRow.orientation = .horizontal
        buttonRow.distribution = .fill
        buttonRow.translatesAutoresizingMaskIntoConstraints = false

        let stack = NSStackView(views: [header, subtitle, progressBar, statusLabel, buttonRow])
        stack.orientation = .vertical
        stack.alignment = .leading
        stack.spacing = 10
        stack.edgeInsets = NSEdgeInsets(top: 20, left: 24, bottom: 20, right: 24)
        stack.translatesAutoresizingMaskIntoConstraints = false
        content.addSubview(stack)

        NSLayoutConstraint.activate([
            stack.leadingAnchor.constraint(equalTo: content.leadingAnchor),
            stack.trailingAnchor.constraint(equalTo: content.trailingAnchor),
            stack.topAnchor.constraint(equalTo: content.topAnchor),
            stack.bottomAnchor.constraint(equalTo: content.bottomAnchor),
            progressBar.widthAnchor.constraint(equalTo: stack.widthAnchor),
            buttonRow.widthAnchor.constraint(equalTo: stack.widthAnchor),
        ])

        window.beginSheet(sheet, completionHandler: nil)

        let downloader = UpdateDownloader()
        self.currentDownloader = downloader

        downloader.onProgress = { percent, status in
            DispatchQueue.main.async {
                if percent >= 0 {
                    progressBar.isIndeterminate = false
                    progressBar.doubleValue = percent * 0.70
                } else {
                    progressBar.isIndeterminate = true
                    progressBar.startAnimation(nil)
                }
                statusLabel.stringValue = status
            }
        }

        downloader.onCompletion = { [weak self] result in
            DispatchQueue.main.async {
                guard let self = self else { return }
                switch result {
                case .success(let downloadedZip):
                    progressBar.isIndeterminate = false
                    progressBar.doubleValue = 75.0
                    statusLabel.stringValue = L10n.updatingInstall
                    cancelButton.isEnabled = false

                    DispatchQueue.global(qos: .userInitiated).async {
                        self.applyUpdateAndRelaunch(zipURL: downloadedZip, sheet: sheet, progressBar: progressBar, statusLabel: statusLabel)
                    }
                case .failure(let error):
                    if (error as NSError).code == NSURLErrorCancelled {
                        self.window.endSheet(sheet)
                    } else {
                        statusLabel.stringValue = "\(L10n.toastFailed): \(error.localizedDescription)"
                        cancelButton.title = L10n.exporterClose
                    }
                }
            }
        }

        downloader.startDownload(url: downloadURL)
    }

    func applyUpdateAndRelaunch(zipURL: URL, sheet: NSWindow, progressBar: NSProgressIndicator, statusLabel: NSTextField) {
        let tempDir = zipURL.deletingLastPathComponent()
        let extractDir = tempDir.appendingPathComponent("extracted")
        try? FileManager.default.createDirectory(at: extractDir, withIntermediateDirectories: true)

        let unzip = Process()
        unzip.executableURL = URL(fileURLWithPath: "/usr/bin/unzip")
        unzip.arguments = ["-q", "-o", zipURL.path, "-d", extractDir.path]
        do {
            try unzip.run()
            unzip.waitUntilExit()
        } catch {
            DispatchQueue.main.async {
                let alert = NSAlert(error: error)
                alert.messageText = "Failed to extract update package."
                alert.beginSheetModal(for: sheet)
            }
            return
        }

        let newAppURL = extractDir.appendingPathComponent("AZERTY Digits Installer.app")
        guard FileManager.default.fileExists(atPath: newAppURL.path) else {
            DispatchQueue.main.async {
                let alert = NSAlert()
                alert.messageText = "Update package is missing application bundle."
                alert.beginSheetModal(for: sheet)
            }
            return
        }

        DispatchQueue.main.async {
            progressBar.doubleValue = 90.0
            statusLabel.stringValue = L10n.updatingInstall
        }

        // Update installed keyboard layout if currently active in user Library
        let userLayout = userInstalledURL
        let bundledKeylayout = newAppURL.appendingPathComponent("Contents/Resources/AZERTY-Digits.keylayout")
        if FileManager.default.fileExists(atPath: userLayout.path) && FileManager.default.fileExists(atPath: bundledKeylayout.path) {
            try? FileManager.default.removeItem(at: userLayout)
            try? FileManager.default.copyItem(at: bundledKeylayout, to: userLayout)
            UserDefaults.standard.removeObject(forKey: installedVersionDefaultsKey)
        }

        DispatchQueue.main.async {
            progressBar.doubleValue = 100.0
            statusLabel.stringValue = L10n.updatingRelaunch
        }

        var targetURL = Bundle.main.bundleURL
        if targetURL.path.hasPrefix("/Volumes/") || !FileManager.default.isWritableFile(atPath: targetURL.deletingLastPathComponent().path) {
            targetURL = URL(fileURLWithPath: "/Applications/AZERTY Digits Installer.app")
        }
        let pid = ProcessInfo.processInfo.processIdentifier

        let relaunchScript = """
        #!/bin/sh
        PID=\(pid)
        SOURCE="\(newAppURL.path)"
        TARGET="\(targetURL.path)"
        TEMPDIR="\(tempDir.path)"

        while kill -0 "$PID" 2>/dev/null; do
            sleep 0.05
        done

        rm -rf "$TARGET"
        cp -R "$SOURCE" "$TARGET"
        xattr -d com.apple.quarantine "$TARGET" 2>/dev/null || true
        open "$TARGET"

        rm -rf "$TEMPDIR"
        rm -f "$0"
        """

        let scriptURL = tempDir.appendingPathComponent("relaunch.sh")
        do {
            try relaunchScript.write(to: scriptURL, atomically: true, encoding: .utf8)
            let chmod = Process()
            chmod.executableURL = URL(fileURLWithPath: "/bin/chmod")
            chmod.arguments = ["+x", scriptURL.path]
            try chmod.run()
            chmod.waitUntilExit()

            let relauncher = Process()
            relauncher.executableURL = URL(fileURLWithPath: "/bin/sh")
            relauncher.arguments = [scriptURL.path]
            try relauncher.run()

            DispatchQueue.main.async {
                exit(0)
            }
        } catch {
            DispatchQueue.main.async {
                let alert = NSAlert(error: error)
                alert.messageText = "Failed to relaunch new version."
                alert.beginSheetModal(for: sheet)
            }
        }
    }

    func parseMarkdown(_ markdown: String) -> NSAttributedString {
        let result = NSMutableAttributedString()
        // Pictures are for the release page on GitHub.
        let lines = markdown.components(separatedBy: "\n").filter { !$0.hasPrefix("![") && !$0.hasPrefix("<img") }

        let baseFont = NSFont.systemFont(ofSize: 12)
        let boldFont = NSFont.boldSystemFont(ofSize: 12)
        let monoFont = NSFont.monospacedSystemFont(ofSize: 11, weight: .regular)
        let h2Font = NSFont.boldSystemFont(ofSize: 14)
        let h3Font = NSFont.systemFont(ofSize: 13, weight: .semibold)

        func parseInline(_ text: String, defaultFont: NSFont) -> NSAttributedString {
            let attr = NSMutableAttributedString()
            var i = text.startIndex

            while i < text.endIndex {
                if text[i...].hasPrefix("**") {
                    let start = text.index(i, offsetBy: 2)
                    if let end = text[start...].range(of: "**") {
                        let boldText = String(text[start..<end.lowerBound])
                        attr.append(NSAttributedString(string: boldText, attributes: [
                            .font: boldFont,
                            .foregroundColor: NSColor.labelColor
                        ]))
                        i = end.upperBound
                        continue
                    }
                } else if text[i] == "`" {
                    let start = text.index(after: i)
                    if let end = text[start...].firstIndex(of: "`") {
                        let codeText = String(text[start..<end])
                        attr.append(NSAttributedString(string: codeText, attributes: [
                            .font: monoFont,
                            .foregroundColor: NSColor.labelColor,
                            .backgroundColor: NSColor.quaternaryLabelColor
                        ]))
                        i = text.index(after: end)
                        continue
                    }
                }

                attr.append(NSAttributedString(string: String(text[i]), attributes: [
                    .font: defaultFont,
                    .foregroundColor: NSColor.labelColor
                ]))
                i = text.index(after: i)
            }
            return attr
        }

        var lastWasEmpty = true

        for rawLine in lines {
            let trimmed = rawLine.trimmingCharacters(in: .whitespaces)
            if trimmed.isEmpty {
                if !lastWasEmpty {
                    result.append(NSAttributedString(string: "\n"))
                    lastWasEmpty = true
                }
                continue
            }
            lastWasEmpty = false

            if trimmed.hasPrefix("## ") {
                let title = String(trimmed.dropFirst(3))
                result.append(NSAttributedString(string: "\n" + title + "\n\n", attributes: [
                    .font: h2Font,
                    .foregroundColor: NSColor.labelColor
                ]))
            } else if trimmed.hasPrefix("### ") {
                let title = String(trimmed.dropFirst(4))
                result.append(NSAttributedString(string: "\n" + title + "\n\n", attributes: [
                    .font: h3Font,
                    .foregroundColor: NSColor.labelColor
                ]))
            } else if trimmed.hasPrefix("* ") || trimmed.hasPrefix("- ") {
                let content = String(trimmed.dropFirst(2))
                let indent = rawLine.prefix(while: { $0 == " " || $0 == "\t" }).count
                let prefix = indent >= 2 ? "      ◦  " : "  •  "
                result.append(NSAttributedString(string: prefix, attributes: [
                    .font: baseFont,
                    .foregroundColor: NSColor.secondaryLabelColor
                ]))
                result.append(parseInline(content, defaultFont: baseFont))
                result.append(NSAttributedString(string: "\n"))
            } else {
                result.append(parseInline(trimmed, defaultFont: baseFont))
                result.append(NSAttributedString(string: "\n"))
            }
        }

        return result
    }

    func buildReleaseNotesAttributedString(releases: [GitHubRelease], installed: String) -> NSAttributedString {
        let result = NSMutableAttributedString()
        let dateFormatter = DateFormatter()
        dateFormatter.dateStyle = .medium
        let isoFormatter = ISO8601DateFormatter()

        let tagAttrs: [NSAttributedString.Key: Any] = [
            .font: NSFont.boldSystemFont(ofSize: 15),
            .foregroundColor: NSColor.labelColor
        ]
        let dateAttrs: [NSAttributedString.Key: Any] = [
            .font: NSFont.systemFont(ofSize: 11),
            .foregroundColor: NSColor.secondaryLabelColor
        ]
        let badgeInstalledAttrs: [NSAttributedString.Key: Any] = [
            .font: NSFont.systemFont(ofSize: 11, weight: .semibold),
            .foregroundColor: NSColor.systemBlue
        ]
        let badgeNewAttrs: [NSAttributedString.Key: Any] = [
            .font: NSFont.systemFont(ofSize: 11, weight: .semibold),
            .foregroundColor: NSColor.systemGreen
        ]

        let installedSem = SemanticVersion(installed)

        for (i, rel) in releases.enumerated() {
            if i > 0 {
                result.append(NSAttributedString(string: "\n\n──────────────────────────────────────────────────\n\n", attributes: [
                    .font: NSFont.systemFont(ofSize: 10),
                    .foregroundColor: NSColor.separatorColor
                ]))
            }

            let relSem = SemanticVersion(rel.tagName)
            let rawName = (rel.name ?? "").trimmingCharacters(in: .whitespacesAndNewlines)
            let heading: String
            if rawName.isEmpty {
                heading = rel.tagName
            } else if rawName.hasPrefix(rel.tagName) {
                heading = rawName
            } else {
                heading = "\(rel.tagName) — \(rawName)"
            }

            result.append(NSAttributedString(string: heading, attributes: tagAttrs))

            if let dateStr = rel.publishedAt, let date = isoFormatter.date(from: dateStr) {
                result.append(NSAttributedString(string: "  •  \(dateFormatter.string(from: date))", attributes: dateAttrs))
            }

            if relSem == installedSem {
                result.append(NSAttributedString(string: "  [Current Version]", attributes: badgeInstalledAttrs))
            } else if relSem > installedSem {
                result.append(NSAttributedString(string: "  [\(L10n.updateNewTag)]", attributes: badgeNewAttrs))
            }

            result.append(NSAttributedString(string: "\n"))

            let body = (rel.body ?? "No release notes provided.").trimmingCharacters(in: .whitespacesAndNewlines)
            result.append(parseMarkdown(body))
        }

        return result
    }

    // MARK: - Ukelele Layout Exporter & Customizer

    @objc func openExporterAction() {
        showExporterSheet()
    }

    func showExporterSheet() {
        let sheet = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 540, height: 480), styleMask: [.titled], backing: .buffered, defer: false)
        let content = NSView()
        sheet.contentView = content

        let header = NSTextField(labelWithString: L10n.exporterTitle)
        header.font = .systemFont(ofSize: 18, weight: .bold)
        let subtitle = NSTextField(wrappingLabelWithString: L10n.exporterSubtitle)
        subtitle.font = .systemFont(ofSize: 12)
        subtitle.textColor = .secondaryLabelColor
        subtitle.isSelectable = false

        // Source, name and icon
        let sourcePopup = NSPopUpButton(frame: .zero, pullsDown: false)
        sourcePopup.addItems(withTitles: L10n.exporterSources)
        sourcePopup.target = self
        sourcePopup.action = #selector(exporterSourceChanged(_:))

        let customFileLabel = NSTextField(labelWithString: L10n.exporterNoFile)
        style(caption: customFileLabel)
        customFileLabel.lineBreakMode = .byTruncatingMiddle
        customFileLabel.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        customFileLabel.isHidden = true
        let browseButton = NSButton(title: L10n.exporterBrowse, target: nil, action: nil)
        browseButton.bezelStyle = .rounded
        browseButton.isHidden = true

        let nameField = NSTextField(string: "French – PC Digits")

        let expIconPopup = NSPopUpButton(frame: .zero, pullsDown: false)
        for (index, style) in menuBarStyles.enumerated() {
            let item = NSMenuItem(title: iconPopup.item(at: index)?.title ?? style.title, action: nil, keyEquivalent: "")
            if let url = iconURL(for: style.file), let image = NSImage(contentsOf: url) {
                item.image = menuPicture(image, size: NSSize(width: 18, height: 18))
            }
            expIconPopup.menu?.addItem(item)
        }
        expIconPopup.selectItem(at: baseFlavors[2].defaultIconIndex)

        func row(_ title: String, _ controls: [NSView]) -> NSStackView {
            let label = NSTextField(labelWithString: title)
            label.widthAnchor.constraint(equalToConstant: 140).isActive = true
            let row = NSStackView(views: [label] + controls)
            row.spacing = 10
            row.distribution = .fill
            controls[0].setContentHuggingPriority(.defaultLow, for: .horizontal)
            return row
        }
        let expUnderscore = SwitchRow(target: self, action: #selector(exporterOptionChanged))
        let expDegree = SwitchRow(target: self, action: #selector(exporterOptionChanged))
        expUnderscore.setText(L10n.underscoreTitle, caption: L10n.underscoreCaption, help: L10n.underscoreHelp)
        expDegree.setText(L10n.degreeTitle, caption: L10n.degreeCaption, help: L10n.degreeHelp)
        expUnderscore.state = toggleUnderscore.state
        expDegree.state = toggleDegree.state

        let form = NSStackView(views: [
            row(L10n.exporterSourceLabel, [sourcePopup, browseButton]), customFileLabel,
            row(L10n.exporterNameLabel, [nameField]),
            row(L10n.menuBarIconLabel, [expIconPopup]),
        ])
        let options = NSStackView(views: [expUnderscore, expDegree])

        let infoBox = NSTextField(wrappingLabelWithString: L10n.exporterInfo)
        style(caption: infoBox)

        // Buttons
        let exportFileButton = NSButton(title: L10n.exporterSave, target: nil, action: nil)
        let installCustomButton = NSButton(title: L10n.installButton, target: nil, action: nil)
        installCustomButton.keyEquivalent = "\r"
        let openUkeleleButton = NSButton(title: L10n.exporterOpenUkelele, target: nil, action: nil)
        openUkeleleButton.isHidden = !FileManager.default.fileExists(atPath: "/Applications/Ukelele.app")
        let cancelSheetButton = NSButton(title: L10n.exporterClose, target: self, action: #selector(closeSheetAction(_:)))
        cancelSheetButton.keyEquivalent = "\u{1b}"
        for button in [exportFileButton, installCustomButton, openUkeleleButton, cancelSheetButton] {
            button.bezelStyle = .rounded
            button.controlSize = .large
        }
        let bottomRow = NSStackView(views: [cancelSheetButton, NSView(), openUkeleleButton, exportFileButton, installCustomButton])
        bottomRow.spacing = 10

        let formStack = NSStackView(views: [header, subtitle, CardView(form), CardView(options), infoBox, bottomRow])
        for (column, spacing) in [(form, CGFloat(10)), (options, CGFloat(14)), (formStack, CGFloat(14))] {
            column.orientation = .vertical
            column.alignment = .leading
            column.spacing = spacing
            for view in column.arrangedSubviews { view.widthAnchor.constraint(equalTo: column.widthAnchor).isActive = true }
        }
        formStack.setCustomSpacing(4, after: header)
        formStack.translatesAutoresizingMaskIntoConstraints = false
        content.addSubview(formStack)
        NSLayoutConstraint.activate([
            content.widthAnchor.constraint(equalToConstant: 540),
            formStack.leadingAnchor.constraint(equalTo: content.leadingAnchor, constant: 22),
            formStack.trailingAnchor.constraint(equalTo: content.trailingAnchor, constant: -22),
            formStack.topAnchor.constraint(equalTo: content.topAnchor, constant: 20),
            formStack.bottomAnchor.constraint(equalTo: content.bottomAnchor, constant: -18),
        ])

        // Generator Closure
        func generateConvertedXML() -> (xml: String, filename: String)? {
            let choice = sourcePopup.indexOfSelectedItem
            var sourceXML: String? = nil

            if choice == 0 {
                // French-PC
                if let u = Bundle.main.url(forResource: "French-PC", withExtension: "keylayout"),
                   let s = try? String(contentsOf: u, encoding: .utf8) {
                    sourceXML = s
                } else {
                    sourceXML = exportLayoutWithTool(inputSourceID: "com.apple.keylayout.French-PC")
                }
            } else if choice == 1 {
                // French Standard
                if let u = Bundle.main.url(forResource: "AZERTY-Digits", withExtension: "keylayout"),
                   let s = try? String(contentsOf: u, encoding: .utf8) {
                    sourceXML = s
                }
            } else if choice == 2 {
                // Current Active
                sourceXML = exportLayoutWithTool(inputSourceID: nil)
            } else if choice == 3, let u = objc_getAssociatedObject(sheet, "importedURL") as? URL {
                sourceXML = try? String(contentsOf: u, encoding: .utf8)
            }

            guard let raw = sourceXML, !raw.isEmpty else {
                let alert = NSAlert()
                alert.messageText = "Could Not Read Layout"
                alert.informativeText = "Unable to read source keyboard layout data. Please verify your selection."
                alert.runModal()
                return nil
            }

            let chosenName = nameField.stringValue.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty
                ? "Custom Digits"
                : nameField.stringValue
            let randomId = -Int.random(in: 28860...32000)

            let resultXML = convertLayoutToDigits(
                xml: raw,
                newName: chosenName,
                newId: randomId,
                underscore: expUnderscore.state == .on,
                degree: expDegree.state == .on
            )

            let safeFilename = chosenName
                .replacingOccurrences(of: "/", with: "-")
                .replacingOccurrences(of: ":", with: "-")
            return (resultXML, "\(safeFilename).keylayout")
        }

        // Browse handler
        browseButton.target = self
        browseButton.action = #selector(browseCustomFileAction(_:))

        // Export button handler
        exportFileButton.target = self
        exportFileButton.action = #selector(exportCustomLayoutSaveAction(_:))

        // Install button handler
        installCustomButton.target = self
        installCustomButton.action = #selector(installCustomLayoutAction(_:))

        // Open in Ukelele handler
        openUkeleleButton.target = self
        openUkeleleButton.action = #selector(openInUkeleleAction(_:))

        // Retain references for event handlers
        objc_setAssociatedObject(sheet, "generateXML", generateConvertedXML, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
        objc_setAssociatedObject(sheet, "sourcePopup", sourcePopup, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
        objc_setAssociatedObject(sheet, "nameField", nameField, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
        objc_setAssociatedObject(sheet, "customFileLabel", customFileLabel, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
        objc_setAssociatedObject(sheet, "browseButton", browseButton, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
        objc_setAssociatedObject(sheet, "expIconPopup", expIconPopup, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)

        fitHeight(of: sheet)
        window.beginSheet(sheet, completionHandler: nil)
    }

    /// Resizes a window to its content, keeping the top edge in place.
    func fitHeight(of sheet: NSWindow) {
        sheet.layoutIfNeeded()
        guard let fitting = sheet.contentView?.fittingSize else { return }
        let frame = sheet.frame
        let size = sheet.frameRect(forContentRect: NSRect(origin: .zero, size: fitting)).size
        sheet.setFrame(NSRect(x: frame.minX, y: frame.maxY - size.height, width: size.width, height: size.height), display: true)
    }

    /// The switches are read when the layout is generated.
    @objc func exporterOptionChanged() {}

    @objc func exporterSourceChanged(_ sender: NSPopUpButton) {
        guard let sheet = sender.window else { return }
        let nameField = objc_getAssociatedObject(sheet, "nameField") as? NSTextField
        let browseButton = objc_getAssociatedObject(sheet, "browseButton") as? NSButton
        let customFileLabel = objc_getAssociatedObject(sheet, "customFileLabel") as? NSTextField
        let expIconPopup = objc_getAssociatedObject(sheet, "expIconPopup") as? NSPopUpButton

        switch sender.indexOfSelectedItem {
        case 0:
            nameField?.stringValue = "French – PC Digits"
            expIconPopup?.selectItem(at: baseFlavors[2].defaultIconIndex)
            browseButton?.isHidden = true
            customFileLabel?.isHidden = true
        case 1:
            nameField?.stringValue = "French Digits"
            expIconPopup?.selectItem(at: 0) // FR
            browseButton?.isHidden = true
            customFileLabel?.isHidden = true
        case 2:
            nameField?.stringValue = "Current Layout Digits"
            expIconPopup?.selectItem(at: menuBarStyles.firstIndex { $0.file == "dg" } ?? 0)
            browseButton?.isHidden = true
            customFileLabel?.isHidden = true
        case 3:
            nameField?.stringValue = "Custom Digits"
            browseButton?.isHidden = false
            customFileLabel?.isHidden = false
        default:
            break
        }
        fitHeight(of: sheet)
    }

    @objc func browseCustomFileAction(_ sender: NSButton) {
        guard let sheet = sender.window else { return }
        let panel = NSOpenPanel()
        panel.allowedContentTypes = []
        panel.allowsOtherFileTypes = true
        panel.canChooseDirectories = false
        panel.canChooseFiles = true
        panel.message = "Choose an existing .keylayout XML file to convert:"

        panel.beginSheetModal(for: sheet) { response in
            if response == .OK, let url = panel.url {
                objc_setAssociatedObject(sheet, "importedURL", url, .OBJC_ASSOCIATION_RETAIN_NONATOMIC)
                let customFileLabel = objc_getAssociatedObject(sheet, "customFileLabel") as? NSTextField
                customFileLabel?.stringValue = url.lastPathComponent
                let nameField = objc_getAssociatedObject(sheet, "nameField") as? NSTextField
                let base = url.deletingPathExtension().lastPathComponent
                nameField?.stringValue = "\(base) Digits"
            }
        }
    }

    @objc func exportCustomLayoutSaveAction(_ sender: NSButton) {
        guard let sheet = sender.window,
              let gen = objc_getAssociatedObject(sheet, "generateXML") as? () -> (xml: String, filename: String)?
        else { return }

        guard let result = gen() else { return }

        let panel = NSSavePanel()
        panel.nameFieldStringValue = result.filename
        panel.allowedContentTypes = []
        panel.message = "Export Ukelele-Compatible Keyboard Layout:"

        panel.beginSheetModal(for: sheet) { response in
            if response == .OK, let url = panel.url {
                do {
                    try result.xml.write(to: url, atomically: true, encoding: .utf8)
                    let alert = NSAlert()
                    alert.messageText = "Layout Exported! 🎉"
                    alert.informativeText = "Saved to \(url.lastPathComponent).\nYou can open and edit it in Ukelele or copy it into ~/Library/Keyboard Layouts."
                    alert.beginSheetModal(for: sheet, completionHandler: nil)
                } catch {
                    let alert = NSAlert()
                    alert.messageText = "Export Failed"
                    alert.informativeText = error.localizedDescription
                    alert.beginSheetModal(for: sheet, completionHandler: nil)
                }
            }
        }
    }

    @objc func installCustomLayoutAction(_ sender: NSButton) {
        guard let sheet = sender.window,
              let gen = objc_getAssociatedObject(sheet, "generateXML") as? () -> (xml: String, filename: String)?
        else { return }

        guard let result = gen() else { return }

        let targetURL = installedDir.appendingPathComponent(result.filename)
        let iconPopup = objc_getAssociatedObject(sheet, "expIconPopup") as? NSPopUpButton
        let iconIndex = iconPopup?.indexOfSelectedItem ?? 0
        let iconURL = self.iconURL(for: menuBarStyles[iconIndex].file)

        do {
            try FileManager.default.createDirectory(at: installedDir, withIntermediateDirectories: true)
            if FileManager.default.fileExists(atPath: targetURL.path) {
                try FileManager.default.removeItem(at: targetURL)
            }
            try result.xml.write(to: targetURL, atomically: true, encoding: .utf8)

            let iconTargetName = result.filename.replacingOccurrences(of: ".keylayout", with: ".icns")
            let iconTargetURL = installedDir.appendingPathComponent(iconTargetName)
            if let iconURL = iconURL {
                if FileManager.default.fileExists(atPath: iconTargetURL.path) {
                    try FileManager.default.removeItem(at: iconTargetURL)
                }
                try FileManager.default.copyItem(at: iconURL, to: iconTargetURL)
            }

            let alert = NSAlert()
            alert.messageText = "Layout Installed! 🎉"
            alert.informativeText = "Installed \(result.filename) to ~/Library/Keyboard Layouts.\n\nNext: Log out and back into macOS, then add it in System Settings > Keyboard > Input Sources (+ > Others)."
            alert.beginSheetModal(for: sheet) { _ in
                self.window.endSheet(sheet)
                self.refreshStatus()
            }
        } catch {
            let alert = NSAlert()
            alert.messageText = "Install Failed"
            alert.informativeText = error.localizedDescription
            alert.beginSheetModal(for: sheet, completionHandler: nil)
        }
    }

    @objc func openInUkeleleAction(_ sender: NSButton) {
        guard let sheet = sender.window,
              let gen = objc_getAssociatedObject(sheet, "generateXML") as? () -> (xml: String, filename: String)?
        else { return }

        guard let result = gen() else { return }

        let tempURL = URL(fileURLWithPath: NSTemporaryDirectory()).appendingPathComponent(result.filename)
        do {
            try result.xml.write(to: tempURL, atomically: true, encoding: .utf8)
            let ukeleleURL = URL(fileURLWithPath: "/Applications/Ukelele.app")
            NSWorkspace.shared.open([tempURL], withApplicationAt: ukeleleURL, configuration: NSWorkspace.OpenConfiguration()) { _, err in
                if let err = err {
                    DispatchQueue.main.async {
                        let alert = NSAlert()
                        alert.messageText = "Could Not Open in Ukelele"
                        alert.informativeText = err.localizedDescription
                        alert.beginSheetModal(for: sheet, completionHandler: nil)
                    }
                }
            }
        } catch {
            let alert = NSAlert()
            alert.messageText = "Could Not Create Temporary File"
            alert.informativeText = error.localizedDescription
            alert.beginSheetModal(for: sheet, completionHandler: nil)
        }
    }

    func exportLayoutWithTool(inputSourceID: String?) -> String? {
        guard let toolURL = kluchrtoxmlURL else { return nil }

        var originalSource: TISInputSource?
        if let targetID = inputSourceID {
            let current = TISCopyCurrentKeyboardInputSource().takeRetainedValue()
            originalSource = current
            let list = TISCreateInputSourceList(nil, false).takeRetainedValue() as! [TISInputSource]
            if let target = list.first(where: {
                if let idPtr = TISGetInputSourceProperty($0, kTISPropertyInputSourceID) {
                    return (Unmanaged<CFString>.fromOpaque(idPtr).takeUnretainedValue() as String) == targetID
                }
                return false
            }) {
                TISEnableInputSource(target)
                TISSelectInputSource(target)
            }
        }

        defer {
            if let orig = originalSource {
                TISSelectInputSource(orig)
            }
        }

        let task = Process()
        task.executableURL = toolURL
        task.arguments = ["-k", "-s"]
        let pipe = Pipe()
        task.standardOutput = pipe
        do {
            try task.run()
            task.waitUntilExit()
            let data = pipe.fileHandleForReading.readDataToEndOfFile()
            return String(data: data, encoding: .utf8)
        } catch {
            return nil
        }
    }
}

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
