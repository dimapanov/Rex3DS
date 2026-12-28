# Rex3DS user guide

[Overview](../README.md) · [Screenshots](screenshots.md) · [Downloads](https://github.com/dimapanov/Rex3DS/releases/latest)

## Install

Download Rex3DS.zip. Choose one launch method.

- **Homebrew Launcher** — merge the included `3ds/Rex3DS` folder into the SD card's `3ds` folder. Keep other applications intact.
- **HOME Menu** — install `cias/Rex3DS.cia` using FBI on a console with custom firmware. You can install over a previous version with the same title ID, `000400000F5A7D00`. Avoid legacy package 7.0.0, which could freeze HOME.

The current app version is 1.7.2 and the CIA version is 17.0.0. Existing font settings are preserved. The client can import old settings from RexDS and RexPad-Universal.

## Pair with Rex

1. Start the Rex server on the computer and make it available on your tailnet. Connect the console to Wi-Fi or a phone hotspot.
2. Launch Rex3DS, choose your interface language and enable one or both keyboard layouts.
3. On the Mac, open **Remote Hosts → Pair with This Mac**. On the console press **Y**, frame the complete QR code and press **A**. Press **Y** to change cameras or **B** to cancel. You can also press **X** on the connection screen and type the host.
4. If the upper screen displays a Tailscale sign-in code, scan it with your phone. Verify the login.tailscale.com domain and approve the console on the same tailnet as Rex. A tailnet administrator may need to approve the device.
5. Select a session and a terminal. To cancel automatic connection at startup, press **B**.

The client expects HTTPS on a ts.net host on port 443. Custom domains, plain HTTP and rex://pair links are unsupported. Check the console clock if certificate verification fails.

### Alternative sign-in

If browser sign-in is unavailable, create a single-use Tailscale auth key with Reusable and Ephemeral disabled. Press **L** on the server screen to enter the key. The bundled Tailscale-QR.html helper can display a local QR code for scanning. Keep all pairing codes, keys and the SD card private. Remove a lost console from your tailnet.

## Navigate and create

The lower screen shows five rows at a time. Scroll with the D-pad or stylus, or press **L/R** to move five rows. **X** refreshes, **A** opens and **B** goes back. **Y** opens session actions. With search active, **B** clears the filter first.

Press **START** or tap **+ New** in the session list to create a session with its first shell. Use the same control in a window list to add a shell to the current session. Enter a name on the system keyboard. If the server does not confirm creation, refresh before trying again to avoid duplicates.

The upper screen previews up to four terminals. Allow a moment for previews to load. Stationary previews refresh about every 12 seconds. Preview data remains in memory and can include sensitive output.

## Use the terminal

| Control | Action |
|---|---|
| Circle Pad | Scroll history and pan across long lines |
| D-pad | Send arrow keys |
| SELECT + L or R | Switch terminals within the current session |
| SELECT | Return to sessions when the draft is empty |
| X | Edit the draft using the system keyboard |
| A | Paste a draft without Enter, or send Tab if empty |
| Y | Send Enter when the draft is empty |
| START | Refresh, or hold to dictate |
| B | Return to windows or review a draft before discarding it |

Tap the slash, Esc, Tab or Backspace key to send it directly to the active terminal. Backspace sends one DEL byte per deliberate tap. The client requests a fresh frame after input. The polling interval gradually increases to 1.5 seconds on a static screen.

**R** opens the keyboard. Switch between draft and direct input, use **L** for layouts, **R** for symbols and **X** for Backspace. Drafts are stored in memory per window during quick switching. Closing the app clears them. **START** opens saved commands in draft mode.

**L** opens the special keys panel. Change pages with **L/R**, select a key with the D-pad and send it with **A**. **X/Y** decrease or increase the font size. Shoulder buttons can be swapped in settings.

## Customize

Press **SELECT** on the connection or list screen. In a terminal, tap **?** and choose Settings. Use **L/R** for categories, **X** to search and **B** to go back.

- **Interface** supports light, dark and scheduled appearance based on the console clock. Stereoscopic effects use the 3D slider.
- **Themes** changes the terminal palette independently of the interface.
- **Terminal → Text size** previews seven grids, from 80×23 to 36×11. New installations start at 50×16. Tap minus or plus or use left and right.
- **Notifications** controls sounds, volume, LED and banners. Agent status is monitored for the active terminal.

## Pi, voice and photos

When Pi displays suggestions after a slash, the lower screen lists up to five commands per page. Tap one to complete it without Enter. Press **B** to hide the suggestions.

For dictation, [set up the optional Mac helper](../Voice/README.md). Tap **Dictate** or hold **START** for up to 15 seconds. Each recording defaults to the interface language, independent of keyboard layout. **X** changes only the current recording. Release START or tap Transcribe, then review the returned draft. **B** cancels. Audio already sent may still be processed on the Mac.

Tap the camera icon to take a photo. **Y** changes cameras and **X** toggles stereo mode. Press **A** to capture, check the destination, then **A** to send, **Y** to retake or **B** to cancel. Mono JPEGs are 400×240. Stereo JPEGs contain two views side by side at 800×240. The client keeps the image in memory until upload or cancellation.

Rex uploads the file through the active terminal and inserts its path without Enter. If an upload is unconfirmed, check the terminal before trying again. Stereo capture still needs physical console testing.

## Diagnostics

Diagnostics start disabled. On a Mac on the same LAN, run `python3 diagnostics.py --setup` and copy the generated debug.cfg to /3ds/Rex3DS/ on the SD card. Start Debug.command, then press **R** on the server screen. Press **R** again to stop. Console telemetry expires after 30 minutes. Never share configuration files.

Every ten seconds the receiver logs numeric diagnostics. HEAP shows allocated heap and free linear memory in KiB. TRAFFIC shows smoothed response latency in milliseconds and received and transmitted WebSocket bytes, excluding VPN and TLS overhead. DRAW shows redraw count and mean and maximum redraw time in microseconds. The first numeric field after each event name is hexadecimal. The telemetry excludes terminal text, photos and recordings.

## Resume after sleep

On wake, the client waits briefly for Wi-Fi and checks the previous connection with a read-only request. A valid reply refreshes the window or session list without a new login. If the connection was interrupted or the check fails, automatic sign-in reconnects when enabled. With automatic sign-in off, press A on the server screen to reconnect.

The client restores the previous window by its server ID when possible. It keeps drafts in memory and never retries a pending command automatically. A command in flight when the console slept may already have reached the server. Check the terminal before repeating it.

In diagnostic mode, RESUME reports 0 for reuse or 1 for fallback, the previous view (0 terminal, 1 sessions, 2 windows) and elapsed milliseconds before the reconnect decision.
