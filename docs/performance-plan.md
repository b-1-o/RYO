# RYO performance plan

## Primary use case

An Intel N305 Linux laptop with 8 GiB RAM, running osu! while Telegram or Discord is in a call and sharing the screen.

The browser must minimize its incremental load. It cannot guarantee a fixed FPS: the call client, PipeWire capture, video encoder, compositor, thermals, game compatibility layer and display refresh rate are outside RYO's direct control.

## Frame-time reference

- 60 FPS: a frame budget of 16.67 ms.
- 100 FPS: a frame budget of 10.00 ms.
- 120 FPS: a frame budget of 8.33 ms.

These are timing budgets, not promises that the system can sustain those rates. Test against the display's actual refresh rate and the game's frame-time graph.

## Baselines

Capture these scenarios before tuning RYO:

1. osu! alone.
2. osu! + Telegram call, no screen share.
3. osu! + Telegram call + screen share.
4. osu! + Discord call + screen share.
5. Repeat with stock Chromium, Brave and RYO open in the background.

Keep the same map/replay, resolution, audio settings, call participant count, capture resolution and test duration.

## Metrics

- osu! frame-time: median, 95th, 99th percentile and visible stutter count.
- Browser CPU time, not only instantaneous CPU percentage.
- Browser memory: RSS and, where available, PSS.
- GPU/video decode/encode utilization.
- System memory pressure, swap-in/swap-out and major page faults.
- Temperatures and clock throttling.

## Initial acceptance criteria

- No browser-owned background polling when there is no reason to poll.
- No speculative page loading by default in the first release.
- Adblock rules are parsed/compiled on startup or update, never per request.
- Dark Reader is not injected on sites where it is disabled.
- No heavy animated backgrounds or perpetual blur effects.
- Game Mode must reduce RYO's background work without disabling security or breaking active tabs.
- A change is accepted only if repeatable tests show no meaningful regression in osu! 99th-percentile frame time.

## Tools

Use the host's existing tools first:

- btop or htop for process overview.
- pidstat for per-process CPU sampling.
- smem for proportional memory if installed.
- mangohud or the game's frame-time graph for FPS/frame-time observation.
- perf and Perfetto traces for deeper profiling.

Avoid tuning from one short run. Repeat each scenario and compare medians and tail latency.
