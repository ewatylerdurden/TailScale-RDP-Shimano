<div align="center">

<img src="web/icon-180.png" width="72" height="72" alt="Shimano Night City icon" />

# TailScale RDP Shimano

**Share a screen from Windows or macOS. Give a guest the mouse, the keyboard, both or neither.**

[Windows → MacBook 🇳🇱](docs/MACBOOK-NL.md) · [Quick start](#quick-start) · [Build from source](#build-from-source) · [Five designs](#five-designs) · [Security](SECURITY.md) · [Original project](https://github.com/LewisOrton/tailremote)

<img src="docs/assets/shimano-native.png" width="960" alt="Night City on Windows. The offline host preview shows two sample devices. The guest panel has independent mouse and keyboard switches." />

<sub>Windows · Night City · offline previews with fictional devices</sub>

</div>

Shimano is an independent fork of [TailRemote 2.2.0](https://github.com/LewisOrton/tailremote/tree/eaa6c5c97b4585b0eebc2dea0cb643da87209446). The host runs on your desktop. Guests open the viewer in a browser on a computer, tablet or phone. The stream uses WebRTC over Tailscale or a trusted LAN. “RDP” is part of the name. Microsoft Remote Desktop clients cannot connect to this host.

> **Who can see your screen?** Anyone with network access and the required host credentials may be able to start watching immediately. The local switches control input. The approval screen and timed access shown in the demo are prototypes. Share only with people you trust.

## Quick start

**Viewing a Windows PC from a MacBook?** Install [Tailscale on the Mac](https://tailscale.com/docs/install/mac), accept the owner's private invitation if needed, then open the HTTPS link from **Copy Link** in Safari or Chrome. The MacBook only needs the viewer served by the Windows host. The native Mac app below is for sharing the Mac's own desktop.

[Dutch walkthrough with screenshots](docs/MACBOOK-NL.md) · [Download the offline browser check and test screen](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/raw/refs/heads/main/docs/Shimano-MacBook_17-12_0010.html)

<img src="docs/assets/shimano-viewer_17-12_0010.png" width="800" alt="Shimano browser viewer showing the Windows to MacBook test pattern with the display, quality and sound controls above it" />

*Local WebRTC test in Edge with synthetic H.264 video at 1440 × 900. A physical MacBook session still needs testing.*

| Platform | Available here | Verification |
| --- | --- | --- |
| Windows 10/11 x64 | [Portable build](#windows) with Dutch guest controls | Built locally. Input tests and offline panel checked. |
| macOS 13+ on Apple silicon | [Native AppKit host](#macos) and [build workflow](.github/workflows/shimano-macos.yml) | Source and packaging checked on Windows. Mac build and device checks pending. |
| Browser | [Viewer](web) included with both hosts | Five themes checked in Edge and Playwright WebKit on Windows. Video and session termination tested locally in Edge. |

1. Build the host below. Quit other TailRemote hosts first. Windows also requires the original TailRemote service to be stopped and disabled. This package does not change it for you.
2. On the host, use Tailscale mode with HTTPS enabled. Restrict access to the intended viewer. Open the **address shown in the host panel** on the second device. The offline examples use an invalid demonstration address.
3. Check who connected in the local guest window. Mouse and keyboard start disabled for every new connection. Enable only what your guest needs.
4. Choose **Bediening uitzetten** on Windows or **View only** on Mac to revoke input. Closing the guest window also revokes input and leaves the screen visible.
5. Choose **Stop sessie** or **End session** to end that connection. **Quit the host and revoke the guest's network access** when the visit is over. Ending a connection alone does not prevent a new one.

[Windows main window](docs/assets/shimano-main.png) · [Compact guest panel](docs/assets/shimano-windows.png) · [Browser controls](docs/assets/shimano-stream.png)

### What changed

- Each browser connection gets its own host-side input permissions. Revoking a permission releases held keys or mouse buttons.
- **Night City** is the default for the Windows and macOS hosts, guest panels and browser. The desktop apps share one skyline and matching icons.
- In the viewer, open the stream settings with the sliders button (**Maxxing** or **Data Saver**) and choose **Theme**. Night City, Cyber Samurai, Neon Grid, Ghost Protocol and Acid Terminal change the viewer controls. The browser remembers the palette.
- Clipboard sync, file transfer, Remote Unlock and upstream update installation are disabled in the Shimano guest builds. Launch at login is opt-in. The original Linux code is retained for reference and has no Shimano host controls.

## Five designs

<img src="docs/assets/shimano-preview.png" width="100%" alt="Offline concept showing the Night City dashboard alongside the compact Night City guest window" />

**[Download the interactive design demo](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/raw/refs/heads/main/docs/Shimano-Neon_16-12_2313.html)** or open [the HTML file in the source tree](docs/Shimano-Neon_16-12_2313.html) locally. It works offline and uses fictional people and devices. The demo is in Dutch. It opens with both Night City windows under **Samen**. On narrow screens the guest panel appears below the main window.

| Design | Main window | Compact guest window |
| --- | --- | --- |
| **Night City** | [Desktop](docs/assets/shimano-A-main.png) | [Guest](docs/assets/shimano-A-guest.png) |
| **Cyber Samurai** | [Desktop](docs/assets/shimano-B-main.png) | [Guest](docs/assets/shimano-B-guest.png) |
| **Neon Grid** | [Desktop](docs/assets/shimano-C-main.png) | [Guest](docs/assets/shimano-C-guest.png) |
| **Ghost Protocol** | [Desktop](docs/assets/shimano-D-main.png) | [Guest](docs/assets/shimano-D-guest.png) |
| **Acid Terminal** | [Desktop](docs/assets/shimano-E-main.png) | [Guest](docs/assets/shimano-E-guest.png) |

Try adding a favorite, renaming a device, approving a visitor, hiding the shared image or letting the timer expire. The demo also includes a session log, sound alerts, local blocking and an emergency stop. **These actions only change the simulation.** The gallery shows the proposed dashboard and features. The native windows use the Night City styling with their platform controls. The native controls and browser palettes described above are in the source.

## Build from source

### Windows

Use PowerShell 7.6+, a UCRT64 toolchain with MinGW-w64 GCC, CMake 3.24+ and Ninja, plus `curl.exe` and `tar.exe`. From the repository root run

```powershell
.\scripts\Build-Shimano.ps1 -OutputRoot $env:TEMP -CompilerBin 'C:\msys64\ucrt64\bin'
```

The script checks the Mbed TLS archive hash, builds the host, runs input tests and checks an offline panel. In the resulting `TailScale-RDP-Shimano-Windows_…` folder, keep `Web` beside `TailRemote.exe`. The executable retains its internal name for compatibility. Preview the main window with `.\TailRemote.exe --panel-preview` or the guest panel with `.\TailRemote.exe --controls-preview`. Both commands work offline. The main preview is read-only. Open the included HTML file for interactive simulations. Running `.\TailRemote.exe` without a preview flag starts the host. This portable build is unsigned.

### macOS

Use an Apple silicon Mac with Xcode, CMake and Python 3. From the repository root run

```bash
export ARCH=arm64 TAILREMOTE_SKIP_WEBRTC=1 SIGN_IDENTITY=-
bash tailrtc/scripts/build_mbedtls_min.sh
swift test --package-path macos --filter 'ShimanoGuestTests|BinaryInputTests'
bash macos/build.sh --release
```

The resulting `macos/.build/TailScale RDP Shimano.app` uses TailRTC. The flag skips an optional test dependency. The app uses ad hoc signing and has no Apple notarization. Grant Screen Recording for screen sharing and Accessibility only if you intend to allow guest input.

The [macOS workflow](https://github.com/ewatylerdurden/TailScale-RDP-Shimano/actions/workflows/shimano-macos.yml) runs when the first push creates `main` in this public repository. For a later build, choose **Actions → Build Shimano for macOS → Run workflow**. After a successful run, sign in and download **Shimano-macOS-arm64** under **Artifacts** within seven days. Extract the outer archive and run `shasum -a 256 -c SHA256SUMS` in its folder before extracting the app ZIP. The workflow checks the architecture, bundle, embedded viewer and signature. It does not publish a release.

## Under the hood

<img src="docs/assets/shimano-hero.svg" width="900" alt="Illustration of a Mac host sharing its screen with a browser. The QR code points to this repository." />

<img src="docs/assets/shimano-path.svg" width="900" alt="Tailscale mode uses HTTPS for the viewer and signaling, and WebRTC for video, audio and input" />

Windows uses C++ and Win32. The Mac host uses Swift and AppKit. Both serve the same viewer and use the original TailRTC transport. The scripts and translated README files inherited from upstream describe TailRemote. For Shimano use the commands on this page. [Verification checklist](docs/SHIMANO.md)

## Credits and license

Modified on 16 December 2026 by ewatylerdurden. Based on [LewisOrton/tailremote](https://github.com/LewisOrton/tailremote) and its contributors. Shimano uses the Night City icon and artwork from the design gallery. The previous TailRemote logo is preserved in the original assets. The two diagrams adapt its hero and architecture artwork. The gallery was captured from the Shimano demo. Upstream benchmark results apply only to the versions tested by their authors.

[GNU AGPL v3](LICENSE) · [Third-party notices](THIRD_PARTY_LICENSES.md) · [Changes](CHANGELOG.md)

This independent project has no affiliation with Tailscale, Microsoft or Shimano.
