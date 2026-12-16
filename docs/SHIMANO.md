# Shimano verification

Use the [Windows or Mac download](../README.md) to test the host. The standalone mockup uses simulated state. No browser preference grants host access.

## Local checks

- Open the [MacBook browser check](Shimano-MacBook_17-12_0010.html) locally. Test the positive and unknown codec results. Show the test screen, pause and restart the dot, and return with Escape. With reduced motion enabled the dot starts paused. Confirm no requests leave the page unless a help link is opened.

- Run `pwsh -NoProfile -File scripts/Verify-Project.ps1` with Node.js 22.14 or newer and PowerShell 7.6. For the Swift build and native tests, see the [macOS workflow](../.github/workflows/shimano-macos.yml).
- On Windows, the build script also runs `test_input.exe` and the offline controls smoke test. Inspect `TailRemote.exe --panel-preview` and `TailRemote.exe --controls-preview` offline. Check for the same skyline in both windows, the Demo badge in the main window and two switches initially off in the guest window. Close the previews and verify the host is unaffected.
- On macOS run `bash macos/verify-shimano-dmg.sh TailScale-RDP-Shimano-macOS-arm64.dmg`. It checks the disk image, Applications shortcut, executable and signature of a temporary copy after ejecting the volume. To test the latest public DMG on a GitHub Mac runner, supply its published SHA-256 in the workflow's optional field. The app uses ad hoc signing and has no Apple notarization. Test first launch separately on a Mac.
- Check that **Samen** shows two Night City windows sharing the same simulation by default. To compare designs, download the [HTML demo](Shimano-Neon_16-12_2313.html) and open it in a browser. Deny network requests while testing. Check both panes, narrow windows, keyboard focus, reduced motion and reconnect after timeout.

## Acceptance on two trusted devices

Use a test desktop with no personal content. Do not share a production computer to perform these checks.

1. Connect the viewer. Verify the correct guest is shown and both inputs are disabled. Screen sharing starts separately from input approval.
2. In an empty text editor check mouse only, keyboard only, both, then neither. Check that the viewer cannot grant itself access using the panel.
3. Revoke input during a held key and during a drag. Confirm that neither remains held. Verify a second guest does not inherit the first guest's permissions.
4. Close the local panel. Confirm viewing continues but input stops. Reconnect and verify that both controls start off.
5. Check that clipboard sync and file uploads are unavailable. Open **Maxxing** or **Data Saver**, choose a palette under **Theme** and check it survives reload.
6. Stop the session and observe the viewer. Confirm disconnected status and check for reconnects. Quit the host, revoke the temporary network grant and verify that a new connection fails.

## Source and redistribution

The source is derived from TailRemote v2.2.0 at `eaa6c5c97b4585b0eebc2dea0cb643da87209446`. Original build and release workflows are archived as text under `docs/upstream`. The original host binary name and wire protocol remain for compatibility. The viewer links to this repository. When sharing a modified build, provide its users with access to the matching complete source, including build scripts and license notices. A repository that is private to the owner cannot serve that purpose for outside users on its own.
