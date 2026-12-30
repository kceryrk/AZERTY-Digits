import SwiftUI

/// Short result notices, same design and motion as MetaSorta's: the icon pops in, the pill widens to show the
/// text, then folds back into the icon. A new notice while one is showing changes it in place.
struct Toast: Equatable {
    var icon: String
    var title: String
    var detail = ""
    var tint: Color
    var action: String?

    static let good = Color.green, bad = Color.red, warn = Color.orange

    static func show(icon: String, title: String, detail: String = "", tint: Color, seconds: TimeInterval = 4,
                     action: String? = nil, onAction: (() -> Void)? = nil) {
        MainActor.assumeIsolated {
            ToastPresenter.shared.onAction = onAction
            ToastPresenter.shared.show(Toast(icon: icon, title: title, detail: detail, tint: tint, action: action), seconds: seconds)
        }
    }
}

@MainActor
final class ToastPresenter: ObservableObject {
    static let shared = ToastPresenter()
    static let shadowRoom: CGFloat = 26

    @Published private(set) var toast = Toast(icon: "checkmark", title: "", tint: .green)
    /// The icon is on screen.
    @Published private(set) var shown = false
    /// The pill is open, showing the text.
    @Published private(set) var open = false
    /// Bumped to replay the icon's bounce.
    @Published private(set) var bounce = 0
    var onAction: (() -> Void)?

    private var panel: NSPanel?
    private var hideWork: DispatchWorkItem?
    private var steps: [DispatchWorkItem] = []
    private var reduceMotion: Bool { NSWorkspace.shared.accessibilityDisplayShouldReduceMotion }

    private static let grow = Animation.spring(response: 0.42, dampingFraction: 0.78)
    private static let pop = Animation.spring(response: 0.32, dampingFraction: 0.55)

    func show(_ new: Toast, seconds: TimeInterval) {
        let panel = self.panel ?? makePanel()
        self.panel = panel
        cancelSteps()
        let inPlace = panel.isVisible && shown
        place(panel, for: new, growOnly: inPlace)
        if inPlace {
            withAnimation(Self.grow) { toast = new; open = true }
            bounce += 1
        } else {
            toast = new
            shown = false
            open = false
            panel.orderFrontRegardless()
            if reduceMotion {
                withAnimation(.easeOut(duration: 0.2)) { shown = true; open = true }
            } else {
                withAnimation(Self.pop) { shown = true }
                bounce += 1
                later(0.14) { withAnimation(Self.grow) { self.open = true } }
            }
        }
        NSAccessibility.post(element: NSApp as Any, notification: .announcementRequested, userInfo: [
            .announcement: [new.title, new.detail].filter { !$0.isEmpty }.joined(separator: ". "),
            .priority: NSAccessibilityPriorityLevel.high.rawValue,
        ])
        let work = DispatchWorkItem { [weak self] in self?.dismiss() }
        hideWork = work
        DispatchQueue.main.asyncAfter(deadline: .now() + seconds, execute: work)
    }

    func dismiss() {
        cancelSteps()
        guard let panel = panel, panel.isVisible else { return }
        if reduceMotion {
            withAnimation(.easeIn(duration: 0.18)) { shown = false; open = false }
            later(0.2) { panel.orderOut(nil) }
            return
        }
        withAnimation(.spring(response: 0.34, dampingFraction: 0.9)) { open = false }
        later(0.26) { withAnimation(.easeIn(duration: 0.16)) { self.shown = false } }
        later(0.46) { panel.orderOut(nil) }
    }

    private func cancelSteps() {
        hideWork?.cancel()
        steps.forEach { $0.cancel() }
        steps = []
    }

    private func later(_ delay: TimeInterval, _ step: @escaping () -> Void) {
        let work = DispatchWorkItem(block: step)
        steps.append(work)
        DispatchQueue.main.asyncAfter(deadline: .now() + delay, execute: work)
    }

    /// Big enough for the open pill and its shadow. The pill sits centred, so resizing never moves it.
    private func place(_ panel: NSPanel, for toast: Toast, growOnly: Bool) {
        let measure = NSHostingView(rootView: ToastPill(toast: toast, shown: true, open: true, bounce: 0))
        measure.layoutSubtreeIfNeeded()
        var size = measure.fittingSize
        if growOnly {
            size.width = max(size.width, panel.frame.width)
            size.height = max(size.height, panel.frame.height)
        }
        guard let area = (NSApp.mainWindow?.screen ?? NSScreen.main)?.visibleFrame else { return }
        panel.setFrame(NSRect(x: area.midX - size.width / 2, y: area.minY + 110 - Self.shadowRoom, width: size.width, height: size.height), display: false)
        if growOnly { later(0.6) { [weak self] in self?.place(panel, for: toast, growOnly: false) } }
    }

    private func makePanel() -> NSPanel {
        let panel = NSPanel(contentRect: .zero, styleMask: [.borderless, .nonactivatingPanel], backing: .buffered, defer: false)
        panel.level = .statusBar
        panel.collectionBehavior = [.canJoinAllSpaces, .fullScreenAuxiliary, .transient, .ignoresCycle]
        panel.backgroundColor = .clear
        panel.isOpaque = false
        panel.hasShadow = false   // drawn by the pill, the window's own shadow lags behind the animation
        panel.isReleasedWhenClosed = false
        panel.hidesOnDeactivate = false
        panel.contentView = NSHostingView(rootView: ToastHost())
        return panel
    }
}

private struct ToastHost: View {
    @ObservedObject var model = ToastPresenter.shared
    var body: some View {
        ToastPill(toast: model.toast, shown: model.shown, open: model.open, bounce: model.bounce)
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            .onTapGesture { model.dismiss() }
    }
}

/// The notice in any stage: icon only (closed) or icon and text (open).
private struct ToastPill: View {
    let toast: Toast
    let shown: Bool
    let open: Bool
    let bounce: Int

    var body: some View {
        HStack(spacing: 12) {
            ToastIcon(toast: toast, bounce: bounce)
            if open {
                HStack(spacing: 12) {
                    Text(toast.title)
                        .font(.system(size: 17, weight: .semibold))
                        .lineLimit(1)
                    if !toast.detail.isEmpty {
                        Text(toast.detail)
                            .font(.system(size: 13)).foregroundStyle(.secondary)
                            .lineLimit(2)
                            .fixedSize(horizontal: false, vertical: true)
                            .frame(maxWidth: 260, alignment: .leading)
                    }
                }
                .id(toast.title + "\u{1}" + toast.detail)   // a new line crossfades in
                .transition(.asymmetric(insertion: .opacity.combined(with: .offset(x: -14)).combined(with: .scale(scale: 0.96, anchor: .leading)),
                                        removal: .opacity.combined(with: .offset(x: -8))))
                .padding(.trailing, toast.action == nil ? 11 : 2)
                if let action = toast.action {
                    Button(action) { ToastPresenter.shared.onAction?(); ToastPresenter.shared.dismiss() }
                        .buttonStyle(.bordered).buttonBorderShape(.capsule)
                        .padding(.trailing, 4)
                        .transition(.opacity.combined(with: .scale(scale: 0.8)))
                }
            }
        }
        .padding(9)
        .fixedSize()
        .background(.regularMaterial, in: Capsule(style: .continuous))
        .clipShape(Capsule(style: .continuous))   // the text is revealed as the pill widens
        .overlay(Capsule(style: .continuous).stroke(Color.primary.opacity(0.08)))
        .contentShape(Capsule(style: .continuous))
        .padding(ToastPresenter.shadowRoom)
        .shadow(color: .black.opacity(shown ? 0.25 : 0), radius: 12, y: 4)
        .scaleEffect(shown ? 1 : 0.35)
        .opacity(shown ? 1 : 0)
    }
}

/// The tinted circle: the symbol bounces and a soft ring spreads out.
private struct ToastIcon: View {
    let toast: Toast
    let bounce: Int
    // Plain State values: the @State macro needs Xcode, and build.sh only needs the command line tools.
    private let ring = State<CGFloat>(initialValue: 1)
    private let ringOpacity = State<Double>(initialValue: 0)

    var body: some View {
        ZStack {
            Circle().stroke(toast.tint, lineWidth: 2).scaleEffect(ring.wrappedValue).opacity(ringOpacity.wrappedValue)
            Circle().fill(toast.tint.gradient)
            Image(systemName: toast.icon)
                .font(.system(size: 16, weight: .bold))
                .foregroundStyle(.white)
                .contentTransition(.symbolEffect(.replace))
                .symbolEffect(.bounce, value: bounce)
        }
        .frame(width: 34, height: 34)
        .animation(.easeInOut(duration: 0.3), value: toast.tint)
        .onChange(of: bounce) { _, _ in
            guard !NSWorkspace.shared.accessibilityDisplayShouldReduceMotion else { return }
            ring.wrappedValue = 1
            ringOpacity.wrappedValue = 0.55
            withAnimation(.easeOut(duration: 0.6)) { ring.wrappedValue = 1.9; ringOpacity.wrappedValue = 0 }
        }
    }
}
