import Cocoa

// Building blocks of the installer window.

/// Rounded panel in the style of System Settings. NSBox keeps its colors right in light and dark mode.
final class CardView: NSBox {
    init(_ content: NSView, inset: CGFloat = 16) {
        super.init(frame: .zero)
        boxType = .custom
        titlePosition = .noTitle
        cornerRadius = 12
        borderWidth = 1
        borderColor = NSColor.separatorColor.withAlphaComponent(0.12)
        fillColor = NSColor(name: nil) { appearance in
            appearance.bestMatch(from: [.darkAqua, .aqua]) == .darkAqua
                ? NSColor(white: 1, alpha: 0.055)
                : NSColor(white: 0, alpha: 0.035)
        }
        contentViewMargins = .zero
        translatesAutoresizingMaskIntoConstraints = false
        content.translatesAutoresizingMaskIntoConstraints = false
        contentView!.addSubview(content)
        NSLayoutConstraint.activate([
            content.leadingAnchor.constraint(equalTo: leadingAnchor, constant: inset),
            content.trailingAnchor.constraint(equalTo: trailingAnchor, constant: -inset),
            content.topAnchor.constraint(equalTo: topAnchor, constant: inset),
            content.bottomAnchor.constraint(lessThanOrEqualTo: bottomAnchor, constant: -inset),
        ])
        let hug = content.bottomAnchor.constraint(equalTo: bottomAnchor, constant: -inset)
        hug.priority = .defaultLow
        hug.isActive = true
    }
    required init?(coder: NSCoder) { fatalError("init(coder:) is not used") }
}

/// Title and caption on the left, switch on the right.
final class SwitchRow: NSStackView {
    let toggle = NSSwitch()
    let title = NSTextField(labelWithString: "")
    let caption = NSTextField(wrappingLabelWithString: "")

    var state: NSControl.StateValue {
        get { toggle.state }
        set { toggle.state = newValue }
    }

    init(target: AnyObject, action: Selector) {
        super.init(frame: .zero)
        title.font = .systemFont(ofSize: 13)
        caption.font = .systemFont(ofSize: 11)
        caption.textColor = .secondaryLabelColor
        caption.isSelectable = false
        caption.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        title.setContentCompressionResistancePriority(.defaultLow, for: .horizontal)
        toggle.target = target
        toggle.action = action
        toggle.controlSize = .small
        toggle.setContentHuggingPriority(.required, for: .horizontal)
        let text = NSStackView(views: [title, caption])
        text.orientation = .vertical
        text.alignment = .leading
        text.spacing = 2
        text.setHuggingPriority(.defaultLow, for: .horizontal)
        orientation = .horizontal
        alignment = .top
        spacing = 12
        distribution = .fill
        addArrangedSubview(text)
        addArrangedSubview(toggle)
    }
    required init?(coder: NSCoder) { fatalError("init(coder:) is not used") }

    func setText(_ titleText: String, caption captionText: String, help: String) {
        title.stringValue = titleText
        caption.stringValue = captionText
        toolTip = help
        toggle.setAccessibilityLabel(titleText)
    }
}

/// A piece of menu bar showing the chosen badge at its real proportions.
final class MenuBarPreviewView: NSView {
    var badge: NSImage? { didSet { needsDisplay = true } }
    /// Size macOS gives the picture: 16x16 pt for a layout, 22x16 pt for an input method.
    var badgeSize = NSSize(width: 16, height: 16) { didSet { needsDisplay = true } }

    override var intrinsicContentSize: NSSize { NSSize(width: NSView.noIntrinsicMetric, height: 54) }

    override func draw(_ dirtyRect: NSRect) {
        let zoom: CGFloat = 1.45
        NSBezierPath(roundedRect: bounds, xRadius: 9, yRadius: 9).addClip()
        NSGradient(colors: [
            NSColor(srgbRed: 0.20, green: 0.27, blue: 0.62, alpha: 1),
            NSColor(srgbRed: 0.45, green: 0.32, blue: 0.70, alpha: 1),
            NSColor(srgbRed: 0.78, green: 0.38, blue: 0.56, alpha: 1),
        ])!.draw(in: bounds, angle: -12)

        let slot: CGFloat = 22 * zoom
        let gap: CGFloat = 17
        let clock = NSAttributedString(string: "9:41", attributes: [
            .font: NSFont.systemFont(ofSize: 13 * zoom, weight: .medium), .foregroundColor: NSColor.white,
        ])
        let icons = ["wifi", "battery.100"].map { symbol($0, pointSize: 14 * zoom) }
        let total = icons.reduce(slot + clock.size().width + gap * 3) { $0 + $1.size.width }
        var x = bounds.midX - total / 2

        func place(_ image: NSImage) {
            image.draw(in: NSRect(x: x, y: bounds.midY - image.size.height / 2, width: image.size.width, height: image.size.height))
            x += image.size.width + gap
        }
        place(icons[0])
        if let badge = badge {
            let size = NSSize(width: badgeSize.width * zoom, height: badgeSize.height * zoom)
            let rect = NSRect(x: x + (slot - size.width) / 2, y: bounds.midY - size.height / 2, width: size.width, height: size.height)
            (badge.isTemplate ? tinted(badge, size: size) : badge).draw(in: rect)
        }
        x += slot + gap
        place(icons[1])
        clock.draw(at: NSPoint(x: x, y: bounds.midY - clock.size().height / 2))
    }

    private func symbol(_ name: String, pointSize: CGFloat) -> NSImage {
        let config = NSImage.SymbolConfiguration(pointSize: pointSize, weight: .medium)
        guard let image = NSImage(systemSymbolName: name, accessibilityDescription: nil)?.withSymbolConfiguration(config) else { return NSImage() }
        return tinted(image, size: image.size)
    }

    private func tinted(_ image: NSImage, size: NSSize) -> NSImage {
        NSImage(size: size, flipped: false) { rect in
            image.draw(in: rect)
            NSColor.white.set()
            rect.fill(using: .sourceAtop)
            return true
        }
    }
}

/// Small colored dot with a short install state.
final class StatusPill: NSStackView {
    private let dot = NSTextField(labelWithString: "●")
    private let label = NSTextField(labelWithString: "")

    init() {
        super.init(frame: .zero)
        dot.font = .systemFont(ofSize: 9)
        label.font = .systemFont(ofSize: 12, weight: .medium)
        label.textColor = .secondaryLabelColor
        spacing = 5
        alignment = .centerY
        addArrangedSubview(dot)
        addArrangedSubview(label)
    }
    required init?(coder: NSCoder) { fatalError("init(coder:) is not used") }

    func show(_ text: String, installed: Bool) {
        label.stringValue = text
        dot.textColor = installed ? .systemGreen : .tertiaryLabelColor
    }
}

/// Popup picture with space before the title, which NSPopUpButton leaves out.
func menuPicture(_ image: NSImage, size: NSSize) -> NSImage {
    let padded = NSImage(size: NSSize(width: size.width + 5, height: size.height), flipped: false) { _ in
        image.draw(in: NSRect(origin: .zero, size: size))
        return true
    }
    padded.isTemplate = image.isTemplate
    return padded
}
