import Foundation

/// The one named place for what the Shimano guest build identifies as and turns off.
enum ShimanoBuild {
    /// The bundle identifier in Packaging/Info.plist. It tells the packaged guest app apart from upstream TailRemote.
    static let bundleID = "io.github.ewatylerdurden.shimano"

    /// True only inside the packaged guest app, so upstream code and tests that run under another bundle keep upstream behavior.
    static var isGuestBuild: Bool { Bundle.main.bundleIdentifier == bundleID }

    /// Host API paths that every caller gets 403 for: a guest must not reach the clipboard, the drop target or the upstream updater.
    static let blockedRoutes: Set<String> = [
        "/api/clipboard", "/api/drop-target", "/api/update/install", "/api/update/check",
    ]
}
