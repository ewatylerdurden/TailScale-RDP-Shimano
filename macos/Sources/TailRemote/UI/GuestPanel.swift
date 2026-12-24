import AppKit

// The same two hint lines as city::hintText and city::refusedText on Windows.
private let guestHintText = "Na sluiten blijft je scherm zichtbaar."
private let guestRefusedText = "Geweigerd: alleen deze computer kan bediening geven."

// One local panel per connection. Never store these permissions in preferences.
@MainActor
final class GuestPanel: NSObject, NSWindowDelegate {
    private let window = NSPanel(contentRect: NSRect(x: 0, y: 0, width: 416, height: 338),
                                 styleMask: [.titled, .closable, .utilityWindow],
                                 backing: .buffered, defer: false)
    private let mouse = NSSwitch()
    private let keyboard = NSSwitch()
    private let revoke = NSButton(title: "Alleen kijken", target: nil, action: nil)
    private let hint = NSTextField(labelWithString: guestHintText)
    private let controls: PlatformInputSession
    private let finish: () -> Void
    private var ended = false

    init(peer: String, controls: PlatformInputSession, finish: @escaping () -> Void) {
        self.controls = controls
        self.finish = finish
        super.init()
        window.delegate = self
        window.title = "TailScale RDP Shimano"
        window.isReleasedWhenClosed = false
        window.hidesOnDeactivate = false
        window.level = .floating
        window.appearance = NSAppearance(named: .darkAqua)
        window.backgroundColor = HubTheme.night
        let skyline = HubTheme.cityBanner()
        skyline.frame = NSRect(x: 0, y: 245, width: 416, height: 93)
        window.contentView?.addSubview(skyline)

        let identity = NSTextField(labelWithString: peer)
        identity.font = .systemFont(ofSize: 17, weight: .semibold)
        identity.textColor = .labelColor
        identity.lineBreakMode = .byTruncatingMiddle
        identity.toolTip = peer
        identity.frame = NSRect(x: 22, y: 201, width: 372, height: 28)
        window.contentView?.addSubview(identity)

        for (index, button) in [mouse, keyboard].enumerated() {
            let y = CGFloat(166 - index * 42)
            let title = index == 0 ? "Muis" : "Toetsenbord"
            let label = NSTextField(labelWithString: title)
            label.font = .systemFont(ofSize: 14, weight: .medium)
            label.frame = NSRect(x: 22, y: y, width: 260, height: 22)
            window.contentView?.addSubview(label)
            button.frame = NSRect(x: 350, y: y, width: 44, height: 24)
            button.setAccessibilityLabel(title + " toestaan")
            button.target = self
            button.action = #selector(change(_:))
            button.state = .off
            window.contentView?.addSubview(button)
        }
        hint.textColor = .secondaryLabelColor
        hint.font = .systemFont(ofSize: 13)
        hint.frame = NSRect(x: 22, y: 76, width: 372, height: 24)
        window.contentView?.addSubview(hint)
        revoke.target = self
        revoke.action = #selector(block)
        let stop = NSButton(title: "Stop sessie", target: self, action: #selector(end))
        revoke.frame = NSRect(x: 16, y: 17, width: 187, height: 40)
        stop.frame = NSRect(x: 213, y: 17, width: 187, height: 40)
        revoke.contentTintColor = HubTheme.cyan
        stop.bezelColor = NSColor(srgbRed: 0.75, green: 0.11, blue: 0.31, alpha: 1)
        window.contentView?.addSubview(revoke)
        window.contentView?.addSubview(stop)
        window.center()
        window.orderFrontRegardless()
    }

    @objc private func change(_ sender: NSSwitch) {
        // Only a local pointer event can grant access. Deny keys, accessibility
        // actions, and clicks posted by any of this host's remote sessions.
        if sender.state == .on {
            guard !ended, let event = NSApp.currentEvent,
                  event.type == .leftMouseDown || event.type == .leftMouseUp,
                  event.window === window, let cg = event.cgEvent,
                  cg.getIntegerValueField(.eventSourceUnixProcessID) != Int64(getpid()),
                  cg.getIntegerValueField(.eventSourceUserData) != PlatformInputSession.eventMarker
            else {
                sender.state = .off
                showHint(refused: true)
                return
            }
        }
        controls.setGuestAccess(mouse: mouse.state == .on, keyboard: keyboard.state == .on)
        updateRevokeTitle()
        showHint(refused: false)
    }

    // A refused switch says why, so a forwarded click does not look like a broken switch.
    private func showHint(refused: Bool) {
        hint.stringValue = refused ? guestRefusedText : guestHintText
        hint.textColor = refused ? NSColor(srgbRed: 1, green: 0.424, blue: 0.561, alpha: 1) : .secondaryLabelColor
    }

    // The revoke button says what a click does: with no access on, the guest already only views.
    private func updateRevokeTitle() {
        revoke.title = mouse.state == .on || keyboard.state == .on ? "Bediening uitzetten" : "Alleen kijken"
    }

    @objc private func block() {
        mouse.state = .off
        keyboard.state = .off
        controls.setGuestAccess(mouse: false, keyboard: false)
        updateRevokeTitle()
        showHint(refused: false)
    }

    @objc private func end() {
        dismiss()
        finish()
    }

    func windowWillClose(_ notification: Notification) {
        ended = true
        block()
    }

    func dismiss() {
        block()
        ended = true
        window.orderOut(nil)
    }
}
