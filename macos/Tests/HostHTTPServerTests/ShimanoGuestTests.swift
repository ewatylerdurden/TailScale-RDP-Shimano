import AppKit
import XCTest
@testable import TailRemote

final class ShimanoGuestTests: XCTestCase {
    @MainActor
    func testIndependentPermissionsAndFreshConnection() {
        let rect = CGRect(x: 0, y: 0, width: 256, height: 128)
        var events: [CGEvent] = []
        let session = PlatformInputSession(bounds: rect) { events.append($0) }
        let move = Data([1, 8, 0, 64, 0, 64, 0, 0, 0, 0])
        let key = Data([5, 0, 0, 4] + Array("KeyA".utf8))
        let pointer = Data(#"{"type":"pointer","action":"move","x":0.2,"y":0.7,"modifiers":8}"#.utf8)
        let text = Data(#"{"type":"text","text":"z"}"#.utf8)
        for data in [move, pointer, key, text, Data([5, 1]), Data()] { session.handleDirect(data) }
        XCTAssertTrue(events.isEmpty)

        session.setGuestAccess(mouse: true, keyboard: false)
        for data in [move, pointer, key, text] { session.handleDirect(data) }
        XCTAssertEqual(events.map(\.type), [.mouseMoved, .mouseMoved])
        XCTAssertTrue(events.allSatisfy { !$0.flags.contains(.maskCommand) })

        events.removeAll()
        session.setGuestAccess(mouse: false, keyboard: true)
        for data in [move, pointer, key, text] { session.handleDirect(data) }
        XCTAssertEqual(events.map(\.type), [.keyDown, .keyDown, .keyUp])
        session.setGuestAccess(mouse: false, keyboard: false)
        XCTAssertEqual(events.last?.type, .keyUp)
        XCTAssertEqual(events.count, 4)

        events.removeAll()
        session.setGuestAccess(mouse: true, keyboard: true)
        session.handleDirect(Data([2, 0, 0, 0, 64, 0, 64, 0, 0, 0, 0]))
        session.handleDirect(key)
        session.setGuestAccess(mouse: false, keyboard: true)
        XCTAssertEqual(events.map(\.type), [.leftMouseDown, .keyDown, .leftMouseUp])
        session.releaseHeld()
        XCTAssertEqual(events.last?.type, .keyUp)
        let next = PlatformInputSession(bounds: rect) { events.append($0) }
        next.handleDirect(key)
        next.handleDirect(move)
        XCTAssertEqual(events.count, 4)
    }

    @MainActor
    func testSecureInputDropsKeyboardButKeepsPointer() {
        let rect = CGRect(x: 0, y: 0, width: 256, height: 128)
        var events: [CGEvent] = []
        var secure = false
        let session = PlatformInputSession(bounds: rect, postEvent: { events.append($0) }, secureInput: { secure })
        session.setGuestAccess(mouse: true, keyboard: true)
        let keyDown = Data([5, 0, 0, 4] + Array("KeyA".utf8))
        let keyUp = Data([6, 0, 0, 4] + Array("KeyA".utf8))
        // Pointer frames carry the Command modifier bit (8).
        let buttonDown = Data([2, 8, 0, 0, 64, 0, 64, 0, 0, 0, 0])
        let buttonUp = Data([3, 8, 0, 0, 64, 0, 64, 0, 0, 0, 0])
        let move = Data([1, 8, 0, 96, 0, 96, 0, 0, 0, 0])
        let jsonKey = Data(#"{"type":"key","action":"down","code":"KeyB"}"#.utf8)
        let text = Data(#"{"type":"text","text":"z"}"#.utf8)
        let pointer = Data(#"{"type":"pointer","action":"move","x":0.2,"y":0.7,"modifiers":8}"#.utf8)

        session.handle(keyDown)
        session.handle(buttonDown)
        XCTAssertEqual(events.map(\.type), [.keyDown, .leftMouseDown])
        XCTAssertTrue(events.last?.flags.contains(.maskCommand) == true)

        // A password field takes focus: the held key goes up, the held button stays down.
        secure = true
        session.handle(move)
        XCTAssertEqual(events.map(\.type), [.keyDown, .leftMouseDown, .keyUp, .leftMouseDragged])

        // Key and text frames post nothing.
        events.removeAll()
        for data in [keyDown, keyUp, jsonKey, text] { session.handle(data) }
        XCTAssertTrue(events.isEmpty)

        // Pointer frames still post, without the guest's modifier flags.
        for data in [buttonUp, buttonDown, buttonUp, pointer] { session.handle(data) }
        XCTAssertEqual(events.map(\.type), [.leftMouseUp, .leftMouseDown, .leftMouseUp, .mouseMoved])
        XCTAssertTrue(events.allSatisfy { !$0.flags.contains(.maskCommand) })

        // The keyboard returns when secure input ends.
        events.removeAll()
        secure = false
        session.handle(keyDown)
        session.handle(keyUp)
        XCTAssertEqual(events.map(\.type), [.keyDown, .keyUp])
    }

    @MainActor
    func testOnlyLocalOrMouseAccessMayChangeDisplays() async throws {
        let session = PlatformInputSession(bounds: .zero) { _ in }
        XCTAssertFalse(session.mouseAllowed)
        session.setGuestAccess(mouse: false, keyboard: true)
        XCTAssertFalse(session.mouseAllowed)
        session.setGuestAccess(mouse: true, keyboard: false)
        XCTAssertTrue(session.mouseAllowed)

        let host = HostController()
        let routes = [
            (method: "POST", path: "/api/displays"),
            (method: "DELETE", path: "/api/displays/none"),
            (method: "POST", path: "/api/displays/none/mode"),
        ]
        // No session has mouse access here: a view-only guest, a missing address and an empty address all fail closed.
        let remoteAddresses: [String?] = ["100.64.0.99", "", nil]
        for route in routes {
            for address in remoteAddresses {
                let denied = await host.handle(HostRequest(
                    method: route.method, path: route.path, body: Data("{}".utf8),
                    local: false, direct: false, directToken: nil,
                    clientIP: address, hostHeader: nil
                ))
                XCTAssertEqual(denied.status, 403, "\(route.method) \(route.path) from \(address ?? "nil")")
                let reply = try JSONSerialization.jsonObject(with: denied.body) as? [String: Any]
                XCTAssertEqual(reply?["error"] as? String, "Mouse access is required to change displays.")
            }
            // The local user passes the gate and reaches the route's own checks. Nothing here changes a display.
            let local = await host.handle(HostRequest(
                method: route.method, path: route.path, body: Data("{}".utf8),
                local: true, direct: false, directToken: nil,
                clientIP: nil, hostHeader: nil
            ))
            XCTAssertNotEqual(local.status, 403, "\(route.method) \(route.path) from the local user")
        }
        XCTAssertFalse(host.media.hasMouseAccess(address: "100.64.0.99"))
        XCTAssertFalse(host.media.hasMouseAccess(address: nil))
    }

    @MainActor
    func testSessionRoutesRefuseAGuestThatDoesNotOwnTheSession() async throws {
        let host = HostController()
        let routes = [
            (method: "DELETE", path: "/api/sessions/not-mine"),
            (method: "POST", path: "/api/sessions/not-mine/stream"),
            (method: "GET", path: "/api/sessions/not-mine/stats"),
        ]
        for route in routes {
            let denied = await host.handle(HostRequest(
                method: route.method, path: route.path, body: Data("{}".utf8),
                local: false, direct: false, directToken: nil,
                clientIP: "100.64.0.99", hostHeader: nil
            ))
            XCTAssertEqual(denied.status, 404, "\(route.method) \(route.path)")
        }
        XCTAssertFalse(host.media.ownsSession(sessionID: "not-mine", address: "100.64.0.99"))
        XCTAssertFalse(host.media.ownsSession(sessionID: "not-mine", address: nil))
    }

    @MainActor
    func testMouseAccessBelongsToTheSessionOwnerOnly() {
        let ips = ["100.64.0.7", "fd7a:115c:a1e0::7"]
        func grants(_ mouse: Bool, peer: String?, ips: [String]?, to address: String?) -> Bool {
            MediaEngine.grantsMouseAccess(mouseAllowed: mouse, peerAddress: peer, tailscaleIPs: ips, to: address)
        }
        // The owner passes by the offer address or by any of its Tailscale addresses.
        XCTAssertTrue(grants(true, peer: "100.64.0.7", ips: ips, to: "100.64.0.7"))
        XCTAssertTrue(grants(true, peer: "100.64.0.7", ips: ips, to: "fd7a:115c:a1e0::7"))
        XCTAssertTrue(grants(true, peer: "192.168.1.20", ips: nil, to: "192.168.1.20"))
        // The owner without mouse access, and another guest while the owner has it, do not.
        XCTAssertFalse(grants(false, peer: "100.64.0.7", ips: ips, to: "100.64.0.7"))
        XCTAssertFalse(grants(true, peer: "100.64.0.7", ips: ips, to: "100.64.0.99"))
        // A missing or empty address never matches, even against a session without an address.
        XCTAssertFalse(grants(true, peer: nil, ips: nil, to: nil))
        XCTAssertFalse(grants(true, peer: "", ips: [""], to: ""))
    }

    func testBundleIdentifierMatchesPackagedInfoPlist() throws {
        // Locate Packaging/Info.plist relative to this test file.
        let plistURL = URL(fileURLWithPath: #filePath)
            .deletingLastPathComponent() // HostHTTPServerTests
            .deletingLastPathComponent() // Tests
            .deletingLastPathComponent() // macos
            .appendingPathComponent("Packaging/Info.plist")
        let plist = try PropertyListSerialization.propertyList(from: Data(contentsOf: plistURL), options: [], format: nil)
        let info = try XCTUnwrap(plist as? [String: Any])
        XCTAssertEqual(info["CFBundleIdentifier"] as? String, ShimanoBuild.bundleID)
    }
}
