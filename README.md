# Rex3DS

A homebrew [Rex](https://www.superlogical.com/rex) terminal client for the Nintendo 3DS family. Keep a shell or coding agent running on your computer, then pick up the same session on your handheld over Tailscale.

[Download the latest build](https://github.com/dimapanov/Rex3DS/releases/latest) · [Screenshots](docs/screenshots.md) · [Руководство на русском](docs/guide-ru.md) · [Build from source](#build-from-source)

![Front and back of the Rex3DS concept packaging beside a white 3DS XL showing a terminal and touch controls](docs/rex3ds.png)

## Two screens, one session

The upper screen shows terminal output. The touch screen handles typing, navigation and shortcuts. Create sessions and windows directly on the server, switch between terminals without losing drafts, or check up to four previews at once.

| Windows | Terminal | Font size |
|:---:|:---:|:---:|
| ![Window previews](docs/windows.png) | ![Shell and input controls](docs/terminal.png) | ![Live size preview](docs/size.png) |

*The cover is a generated concept mockup. The screenshots are rendered by the client UI with demo data.*

- Seven font sizes, Nerd Font symbols, ANSI colors and separate terminal palettes.
- English and Russian interfaces, switchable keyboards and a symbols layer.
- Pi slash-command suggestions, agent status icons and sounds for the open terminal.
- Camera uploads with a confirmation screen. Stereo photos use one side-by-side JPEG.
- Optional [local dictation on Apple Silicon](Voice/README.md) with TinyASR.

## Screenshots

| Russian keyboard | Pi slash commands | Recording |
|:---:|:---:|:---:|
| [![Russian keyboard](docs/screens/keyboard-ru.png)](docs/screens/keyboard-ru.png) | [![Pi slash commands](docs/screens/pi.png)](docs/screens/pi.png) | [![Recording](docs/screens/dictation.png)](docs/screens/dictation.png) |

| Saved Rex host | Interface settings | Terminal palettes |
|:---:|:---:|:---:|
| [![Saved Rex host](docs/screens/connect.png)](docs/screens/connect.png) | [![Interface settings](docs/screens/interface.png)](docs/screens/interface.png) | [![Terminal palettes](docs/screens/themes.png)](docs/screens/themes.png) |

[Browse all 30 screenshots →](docs/screenshots.md)

## Get connected

1. Download **Rex3DS.zip** from [Releases](https://github.com/dimapanov/Rex3DS/releases/latest). For Homebrew Launcher, merge the included `3ds/Rex3DS` folder into your SD card. For a HOME Menu icon, install `cias/Rex3DS.cia` with FBI on a console with custom firmware.
2. On the Mac running Rex, open **Remote Hosts → Pair with This Mac**. Choose the Tailscale host.
3. On the 3DS, press **Y** to open the camera, frame the Rex QR code and press **A**. Alternatively, press **X** and enter the host manually.
4. If the upper screen shows a Tailscale sign-in code, scan it with your phone and approve the console on the same tailnet. Select a session and a terminal.

The client connects to the Rex server directly. Only dictation needs the separate Mac helper. Pairing expects an HTTPS host under `ts.net` on port 443. The client targets Rex control API revision 31. It displays snapshots of terminal output, so some full-screen programs may look different from the desktop app.

**Keep the SD card private.** It contains the console’s Tailscale identity. Never share pairing codes, `tailscale.state`, voice keys or a copy of your SD card in an issue.

## Controls

| In the terminal | Action |
|---|---|
| D-pad / Circle Pad | Send arrow keys / scroll the view |
| L / R | Special keys / keyboard |
| L then X or Y | Decrease or increase text size |
| SELECT + L or R | Previous or next terminal |
| A / Y | Paste draft or Tab / Enter |
| Hold START | Dictate a draft with the optional helper |
| Camera icon | Capture, review and upload a photo |
| B | Go back |

In the session or window list, **START** creates a session or terminal. **X** refreshes the list. **SELECT** opens settings.

## Build from source

Install Docker and start its daemon. The script runs a pinned devkitARM image. The font atlas and static libraries ship with the source tree.

```sh
git clone https://github.com/dimapanov/Rex3DS.git
cd Rex3DS
./build.sh
```

The output is `build/Rex3DS.3dsx`. To also build the CIA, install [makerom](https://github.com/3DSGuy/Project_CTR) and run `./build.sh --cia`. Set `MAKEROM` to an absolute path if needed. The CIA uses title ID `000400000F5A7D00` and package version 15.0.0. The app version is 1.7.

Use `./tailscale.sh` to rebuild the patched libts3ds dependency and `./scripts/json-c.sh` to rebuild json-c. [Earlier host benchmarks](docs/performance-14.md) cover package 14. Hardware testing of the current build, particularly stereo capture, is still needed.

## Credits

Unofficial homebrew by [dimapanov](https://github.com/dimapanov). Not affiliated with Nintendo, Superlogical or Tailscale. Rex artwork and third-party marks belong to their respective owners. The physical packaging is illustrative.

See [third-party notices](licenses/) and the [voice helper license](Voice/TinyASR-LICENSE). This software is based in part on the work of the Independent JPEG Group.
