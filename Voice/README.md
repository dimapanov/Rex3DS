# Rex3DS Voice

Optional on-device dictation helper for Apple Silicon Macs. Speech recognition runs on the Mac. Install Tailscale, Rust with Cargo and Xcode Command Line Tools first.

From this directory, fetch the [TinyASR source and models](https://github.com/dkaraush/tinyasr/tree/39021c5372df3d311c9968583c60331e03ab097b).

```sh
git clone https://github.com/dkaraush/tinyasr.git tinyasr
git -C tinyasr checkout 39021c5372df3d311c9968583c60331e03ab097b
gzip -dc tinyasr/models/en-ru-uk.tzf.gz > en-ru-uk.tzf
gzip -dc tinyasr/models/silero_vad.onnx.gz > vad.onnx
shasum -a 256 -c models.sha256
./build.sh ./tinyasr
./Start.command
```

Copy only `private/voice.cfg` to `/3ds/Rex3DS/voice.cfg` on the SD card. This file contains the Mac’s Tailscale IPv4 address and a secret. The helper listens on that address on TCP 34826. The Mac and Rex server can have different Tailscale addresses.

Hold START in a terminal to record up to 15 seconds. Each recording starts in the interface language, even when the keyboard uses a different layout. Press X to switch languages for this recording only. Release to transcribe. Edit the draft before pasting with A. Run `./Stop.command` to stop the service. Start it again after logging back in. To rotate the key after losing an SD card, stop the service, move the private config out of the directory, and start again.

The voice helper and its build script are GPL-3.0-or-later. See [license](TinyASR-LICENSE) and [model information](https://huggingface.co/TelegramMessenger/TinyASR).
