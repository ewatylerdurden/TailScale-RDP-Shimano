import AppKit

// One local panel per connection. Never store these permissions in preferences.
@MainActor
final class GuestPanel: NSObject, NSWindowDelegate {
    private let window = NSPanel(contentRect: NSRect(x: 0, y: 0, width: 364, height: 194),
                                 styleMask: [.titled, .closable, .utilityWindow],
                                 backing: .buffered, defer: false)
    private let mouse = NSButton(checkboxWithTitle: "Allow mouse", target: nil, action: nil)
    private let keyboard = NSButton(checkboxWithTitle: "Allow keyboard", target: nil, action: nil)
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
        window.backgroundColor = NSColor(srgbRed: 0.045, green: 0.073, blue: 0.14, alpha: 1)
        let identity = NSTextField(labelWithString: peer)
        identity.font = .systemFont(ofSize: 15, weight: .semibold)
        identity.textColor = .systemCyan
        identity.lineBreakMode = .byTruncatingMiddle
        identity.toolTip = peer
        identity.frame = NSRect(x: 18, y: 155, width: 328, height: 24)
        window.contentView?.addSubview(identity)
        for (index, button) in [mouse, keyboard].enumerated() {
            button.frame = NSRect(x: 18, y: CGFloat(125 - index * 29), width: 325, height: 24)
            button.target = self
            button.action = #selector(change(_:))
            button.state = .off
            window.contentView?.addSubview(button)
        }
        let hint = NSTextField(labelWithString: "Closing this window leaves the screen visible.")
        hint.textColor = .secondaryLabelColor
        hint.font = .systemFont(ofSize: 12)
        hint.frame = NSRect(x: 18, y: 63, width: 330, height: 22)
        window.contentView?.addSubview(hint)
        let revoke = NSButton(title: "View only", target: self, action: #selector(block))
        let stop = NSButton(title: "End session", target: self, action: #selector(end))
        revoke.frame = NSRect(x: 12, y: 13, width: 161, height: 36)
        stop.frame = NSRect(x: 179, y: 13, width: 170, height: 36)
        stop.bezelColor = .systemRed
        window.contentView?.addSubview(revoke)
        window.contentView?.addSubview(stop)
        window.center()
        window.orderFrontRegardless()
    }

    @objc private func change(_ sender: NSButton) {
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
                return
            }
        }
        controls.setGuestAccess(mouse: mouse.state == .on, keyboard: keyboard.state == .on)
    }

    @objc private func block() {
        mouse.state = .off
        keyboard.state = .off
        controls.setGuestAccess(mouse: false, keyboard: false)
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
