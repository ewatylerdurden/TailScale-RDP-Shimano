<div align="center">

<img src="web/icon-180.png" width="56" height="56" alt="" />

# TailScale RDP Shimano

Share your screen over Tailscale. Guests join in a browser with view-only access by default.

[![Download for Windows — Windows 10 / 11 · x64 · ZIP](docs/assets/shimano-download-windows_17-12_0031.svg)](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/releases/download/v2.2.0-shimano.1/TailScale-RDP-Shimano-Windows_17-12_0014.zip)
[![Download for Mac — macOS 13+ · Apple silicon · DMG](docs/assets/shimano-download-mac_17-12_0031.svg)](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/releases/download/v2.2.0-shimano.1/TailScale-RDP-Shimano-macOS-arm64.dmg)

[Features](#features) · [Release notes & checksums](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/releases/tag/v2.2.0-shimano.1) · [Windows → MacBook 🇳🇱](docs/MACBOOK-NL.md) · [Security](SECURITY.md)

</div>

## Quick start

1. **Start.** On Windows, extract the ZIP and open `TailRemote.exe`. On Mac, open the DMG, drag **TailScale RDP Shimano** to **Applications** and open it there.
2. **Share.** Connect both devices to [Tailscale](https://tailscale.com/download). Hide private content on all screens before [granting access](https://tailscale.com/docs/features/sharing). Send the HTTPS link from **Copy Link** privately. Guests can see your screen immediately.
3. **Stop.** Choose **Stop sessie**. Quit Shimano and revoke temporary access in Tailscale to prevent reconnection.

**Watching from a MacBook?** Open the link in Safari or Chrome. No Shimano download needed.

<details>
<summary>First launch on Windows or Mac</summary>

- **Windows** — Quit other TailRemote hosts. If the original TailRemote service is installed, stop and disable it first. Keep the `Web` folder next to `TailRemote.exe`. This portable build is unsigned.
- **Mac** — The app requires Apple silicon and macOS 13 or later. It is ad hoc signed and has no Apple notarization. macOS may block it. Allow Screen Recording to share the desktop and Accessibility only if you want to grant control.

</details>

## Features

Select an illustration to see the corresponding screenshot.

<div align="center">

[![Join in a browser. Open the private link in Safari or Chrome. Guests don’t need to install Shimano.](./docs/assets/shimano-feature-browser_17-12_0038.svg)](docs/assets/shimano-main.png)
[![Control per guest. Each guest starts in view-only mode. Allow mouse and keyboard separately.](./docs/assets/shimano-feature-input_17-12_0038.svg)](docs/assets/shimano-windows.png)
[![Switch screens. Choose which monitor to view and toggle sound in the browser toolbar.](./docs/assets/shimano-feature-displays_17-12_0038.svg)](docs/assets/shimano-viewer_17-12_0010.png)
[![Tune the stream. Use Data Saver to reduce bandwidth. See frame rate and latency in Stats HUD.](./docs/assets/shimano-feature-stream_17-12_0038.svg)](docs/assets/shimano-stream.png)

</div>

### Guest controls

<img src="docs/assets/shimano-native.png" width="960" alt="Night City on Windows with Copy Link on the left and separate mouse and keyboard switches on the right. The devices in this preview are fictional." />

Enable the mouse or keyboard separately for each guest. **Bediening uitzetten** revokes both. Closing the guest panel leaves the screen visible.

[See what the guest sees when you end a session](docs/assets/shimano-ended_17-12_0010.png)

<details>
<summary>What changed in Shimano</summary>

- Every connection starts in view-only mode. Turning off input releases held keys and mouse buttons.
- Only a click on the host can turn access on. The guest's own input is always refused, and the panel shows **Geweigerd**. Any click can still turn access off.
- On Windows, a click forwarded by Deskflow or Remote Desktop is refused too. Tab and Space only turn access off. Windows counts accessibility tools such as the on-screen keyboard, Narrator and Voice Access as local input, and a guest with control can open them. On a Mac, clicks that other apps send are not filtered. Give control only to people you trust.
- A guest needs mouse access to change a display resolution or to add or remove a virtual display. The host can always do this in its own panel.
- Night City is the default on both desktops and in the browser. Open **Maxxing** or **Data Saver** and choose **Theme** to change the viewer colors.
- Clipboard sync, file transfer, Remote Unlock and upstream update installation are disabled. Launch at login is opt-in. The original Linux code has no Shimano guest controls.

</details>

## Under the hood

Shimano is an independent fork of [TailRemote 2.2.0](https://github.com/LewisOrton/tailremote/tree/eaa6c5c97b4585b0eebc2dea0cb643da87209446). The Windows (C++ and Win32) and Mac (Swift and AppKit) hosts share a browser viewer. They use TailRTC to stream over WebRTC via Tailscale or a trusted LAN. Microsoft Remote Desktop clients cannot connect to Shimano.

<details>
<summary>Connection diagrams</summary>

<img src="docs/assets/shimano-hero.svg" width="900" alt="Illustration of a Mac host sharing its screen with a browser. The QR code points to this repository." />

<img src="docs/assets/shimano-path.svg" width="900" alt="Tailscale mode uses HTTPS for the viewer and signaling, and WebRTC for video, audio and input" />

</details>

[Verification checklist](docs/SHIMANO.md) · [Offline browser check](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/raw/refs/heads/main/docs/Shimano-MacBook_17-12_0010.html)

## Credits and license

Modified on 16–17 December 2026 by ewatylerdurden. Based on [LewisOrton/tailremote](https://github.com/LewisOrton/tailremote) and its contributors. Shimano uses the Night City icon and artwork. The original logo is preserved in the source. The diagrams adapt TailRemote’s hero and architecture artwork. Translated READMEs and benchmarks refer to upstream versions.

[GNU AGPL v3](LICENSE) · [Third-party notices](THIRD_PARTY_LICENSES.md) · [Changes](CHANGELOG.md)

This independent project has no affiliation with Tailscale, Microsoft or Shimano.
