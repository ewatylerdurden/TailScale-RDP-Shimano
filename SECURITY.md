# Shimano guest access

## Before sharing

Use a private network you control. Restrict the host to the intended device and person. An authorized viewer can see the screen before you interact with the local controls. The input switches do not protect visible information, audio or the host's available display choices.

Use Tailscale mode where possible. Direct LAN mode uses HTTP for the viewer and signaling. Keep that mode inside a trusted, protected network. Never post connection links, QR codes, passwords, access tokens or logs containing private addresses.

## While connected

Only give control to a trusted person. Either device can have broad effects. For example, a mouse can operate an on-screen keyboard. Both switches filter input from this application. Neither isolates the Windows or macOS account.

A guest needs mouse access to change a display resolution or to add or remove a virtual display. The host identifies a guest by network address. Guests that share one address, for example behind the same router in Direct LAN mode, count as one guest for this rule.

A session belongs to the viewer that opened it. Another guest cannot end it, change its stream settings or switch its display.

Any device on your tailnet can ask the host to send a Wake-on-LAN packet. This is the wake relay of the original TailRemote. A guest can therefore wake a computer on the network of the host. It cannot do more with that route.

To revoke input, choose **Bediening uitzetten**. Closing that panel also revokes input but leaves the screen visible. **Stop sessie** ends the current session. A dropped connection can trigger a viewer retry. Quit the host and revoke guest access at the network level to prevent reconnection. Verify this from a second device.

## Reporting problems

Use a private security advisory for this repository if available. Otherwise contact its owner privately. For a public issue include only the build revision, platform and a sanitized description. Do not send sensitive reports about Shimano to the original project.

This fork is experimental. The portable Windows executable is unsigned. The macOS build script uses ad hoc signing when invoked as documented. No external security audit or production deployment is claimed.
