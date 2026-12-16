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
}
