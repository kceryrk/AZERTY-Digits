import AppKit

// Renders 22x16 pt vector badges with the same measurements as Apple's input source badges:
// 1 pt outline, 5 pt corners, 8 pt letters. Black artwork; macOS recolors it (TISIconIsTemplate).
// Usage: swift render-badges.swift <output-dir>   ->  <name>.pdf (hollow), <name>-filled.pdf

let outDir = CommandLine.arguments.count > 1 ? CommandLine.arguments[1] : "badges"

/// `dim` is drawn at half strength before `text`, like the FR in Apple's FRPC badge.
let badges: [(file: String, dim: String, text: String)] = [
    ("app", "", ">_"),
    ("az12", "AZ", "12"),
    ("fr12", "FR", "12"),
    ("fr", "", "FR"),
    ("be", "", "BE"),
    ("lu", "", "LU"),
    ("ma", "", "MA"),
    ("dz", "", "DZ"),
    ("frpc", "FR", "PC"),
    ("123", "", "123"),
    ("dg", "", "DG"),
]

let size = CGSize(width: 22, height: 16)
let maxTextWidth: CGFloat = 16
let dimAlpha: CGFloat = 0.5

/// Outlines of `string` with cap height 8 pt, starting at x = 0 on the baseline.
func outlines(_ string: String, font: NSFont) -> (path: CGPath, advance: CGFloat) {
    let line = CTLineCreateWithAttributedString(NSAttributedString(string: string, attributes: [.font: font]))
    let path = CGMutablePath()
    for run in CTLineGetGlyphRuns(line) as! [CTRun] {
        let count = CTRunGetGlyphCount(run)
        var glyphs = [CGGlyph](repeating: 0, count: count)
        var positions = [CGPoint](repeating: .zero, count: count)
        CTRunGetGlyphs(run, CFRange(), &glyphs)
        CTRunGetPositions(run, CFRange(), &positions)
        let runFont = (CTRunGetAttributes(run) as NSDictionary)[kCTFontAttributeName] as! CTFont
        for i in 0..<count {
            var move = CGAffineTransform(translationX: positions[i].x, y: positions[i].y)
            if let glyph = CTFontCreatePathForGlyph(runFont, glyphs[i], &move) { path.addPath(glyph) }
        }
    }
    return (path, CGFloat(CTLineGetTypographicBounds(line, nil, nil, nil)))
}

func font(for string: String) -> NSFont {
    if string == ">_" { return .monospacedSystemFont(ofSize: 10, weight: .bold) }
    let pointSize: CGFloat = 11.3
    let regular = NSFont.systemFont(ofSize: pointSize, weight: .semibold)
    guard string.count > 2, #available(macOS 13.0, *) else { return regular }
    return .systemFont(ofSize: pointSize, weight: .semibold, width: .compressed)
}

func render(_ badge: (file: String, dim: String, text: String), filled: Bool) {
    let suffix = filled ? "-filled" : ""
    let url = URL(fileURLWithPath: "\(outDir)/\(badge.file)\(suffix).pdf")
    var page = CGRect(origin: .zero, size: size)
    let c = CGContext(url as CFURL, mediaBox: &page, nil)!
    c.beginPDFPage(nil)

    let f = font(for: badge.dim + badge.text)
    let dim = outlines(badge.dim, font: f), text = outlines(badge.text, font: f)
    var shift = CGAffineTransform(translationX: dim.advance, y: 0)
    let bright = text.path.copy(using: &shift)!
    let all = CGMutablePath()
    all.addPath(dim.path)
    all.addPath(bright)
    let box = all.boundingBoxOfPath
    let scale = min(1, maxTextWidth / box.width)
    var place = CGAffineTransform(translationX: size.width / 2, y: size.height / 2)
        .scaledBy(x: scale, y: 1)
        .translatedBy(x: -box.midX, y: -box.midY)
    // Merge overlapping strokes, or the even-odd fill below would leave nicks in B, M, A and P.
    let dimPath = dim.path.copy(using: &place)!.normalized(using: .winding)
    let brightPath = bright.copy(using: &place)!.normalized(using: .winding)

    if filled {
        // Letters are holes in the badge; the dim part is a half-strength hole.
        c.addPath(CGPath(roundedRect: page, cornerWidth: 5, cornerHeight: 5, transform: nil))
        c.addPath(brightPath)
        c.addPath(dimPath)
        c.fillPath(using: .evenOdd)
        c.setFillColor(gray: 0, alpha: 1 - dimAlpha)
        c.addPath(dimPath)
        c.fillPath()
    } else {
        c.setLineWidth(1)
        c.addPath(CGPath(roundedRect: page.insetBy(dx: 0.5, dy: 0.5), cornerWidth: 4.5, cornerHeight: 4.5, transform: nil))
        c.strokePath()
        c.addPath(brightPath)
        c.fillPath()
        c.setFillColor(gray: 0, alpha: dimAlpha)
        c.addPath(dimPath)
        c.fillPath()
    }
    c.endPDFPage()
    c.closePDF()
}

try! FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)
for badge in badges {
    render(badge, filled: false)
    render(badge, filled: true)
}
print("Rendered \(badges.count * 2) badges to \(outDir)")
