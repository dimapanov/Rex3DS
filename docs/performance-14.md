# Rex3DS 1.7 · package 14.0.0 benchmarks

These measurements cover an earlier build. Host tests used a Mac and an isolated Rex 1.0.1 server with WebSockets over a Unix socket. They do not measure Wi-Fi, Tailscale, TLS, battery life or the 3DS CPU.

## Test results

- **Input.** Each of 64 separate Backspace events sent one request and erased one character. Simulated touch tests covered holding, a 16 ms contact drop and a second deliberate tap.
- **Network.** A short test prompt averaged 646 WebSocket bytes per read in both directions combined over 20,000 reads. The first idle minute at zero network latency took 49 simulated screen requests instead of 200. This count excludes agent status checks.
- **Memory.** The Mac build of json-c 0.16 allocated extra memory during locale switching. With locale switching disabled, the test process used 224,304 bytes of heap at both the 100th and 20,000th reads. The ARM build also disables locale switching.
- **Rendering.** The stress test forced 10,000 redraws of 100 lines across four zoom levels. Peak resident memory stayed flat from frame 1,000 through frame 10,000. All 272 UI image comparisons matched across 68 states, two languages and two themes.
- **Features.** Tests included session and window creation, draft restoration, byte-for-byte JPEG transfers in mono and stereo, speech recognition with English and Russian samples, Pi suggestions and settings.

## Rendering time on Mac

Mean CPU time in microseconds per forced redraw, excluding display synchronization. One run per version with 10,000 terminal frames and 300 frames for each other view.

| Screen | Before | After |
|---|---:|---:|
| Connection | 322.0 | 309.6 |
| Sessions | 334.0 | 310.1 |
| Windows | 331.5 | 312.2 |
| Terminal | 253.5 | 190.8 |
| Keyboard | 283.8 | 153.4 |
| Settings | 359.6 | 321.9 |
| Welcome | 315.4 | 267.7 |
| Special keys | 241.0 | 162.3 |
| Stereoscopic session list | 725.8 | 600.0 |

## Hardware testing

Compare battery use on the same console with identical brightness, 3D slider position, network and workload. Request counts alone cannot predict battery life. Enable diagnostics to monitor HEAP, TRAFFIC and DRAW on the console.
