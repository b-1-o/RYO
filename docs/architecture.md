# RYO architecture

## Product shape

RYO is a downstream Chromium browser, not an app that embeds a second browser engine.

- Start from upstream Chromium source.
- Keep RYO-specific changes as a small, reviewable patch set.
- Use Chromium's native Views UI for tabs, toolbar, menus and settings.
- Do not add Electron, a Qt WebEngine layer, or a separate always-running Rust service.
- Keep Chromium's sandbox, site isolation and normal process boundaries.

## Language boundaries

### C++

Use C++ for Chromium integration points: browser UI, profile preferences, navigation, network-service hooks, downloads and native platform APIs.

### Rust

Use Rust for modules that are independently useful and memory-sensitive:

- Brave adblock-rust adapter.
- Filter-list parsing, validation, compilation and update metadata.
- SponsorBlock response parsing and cache model.
- Password-vault data model and cryptographic boundary.
- Small performance/policy helpers where Rust reduces risk.

Do not rewrite Chromium subsystems in Rust. Do not add a language boundary to a trivial C++ call.

### JavaScript / TypeScript

Keep page-specific integrations in their natural environment:

- Dark Reader's original engine, controlled by RYO.
- SponsorBlock's page/video integration.
- Small isolated content scripts only where required.

## Ad blocking

The standalone crates/ryo-adblock crate currently wraps Brave's adblock-rust network matcher and exposes a narrow C ABI. Standalone Cargo tests use adblock-rust's bundled Public Suffix List. Chromium builds use the chromium-domain-resolver feature and register callbacks backed by Chromium's own Public Suffix List before constructing the engine. Request checks receive the full canonical source hostname plus Chromium's precomputed third-party bit. A small C++ adapter maps hostnames through net::registry_controlled_domains so RYO does not ship a duplicate PSL copy. Its initial API is sequence-bound because the dependency is built with the single-thread feature.

The next Chromium integration steps are:

1. Vendor and review adblock-rust and its dependencies using Chromium's supported third-party Rust workflow.
2. Add the Rust target to Chromium's GN build using Chromium's Rust build templates and approved crate metadata.
3. Connect the adapter to the Network Service request path on one sequenced context.
4. Add redirect/resource handling and uBlock-compatible resources.
5. Connect cosmetic filtering to document-start style/script injection.
6. Add an update manager that downloads lists away from the request hot path, validates them and atomically swaps a newly compiled engine.

Never download or parse filter lists during a page request. Build the engine at startup or after an update, then use it for matching.

## Dark Reader

Use the upstream Dark Reader implementation. Add a toolbar button with three states:

- On for this site.
- Off for this site.
- Follow global default.

Persist a per-origin preference in the browser profile. Initialize Dark Reader only after the user has enabled it for the current site. Do not run an always-on content script that repeatedly scans pages when dark mode is disabled.

Restricted browser-internal pages and privileged origins must remain excluded.

## Performance modes

### Normal

- No speculative preload by default in the first prototype.
- No unnecessary background polling.
- Standard Chromium process isolation and security.
- Extensions/page integrations should be event-driven.

### Game Mode

- Stop optional prefetch and speculative work.
- Stop RYO-owned background animations and nonessential polling.
- Suspend or discard eligible inactive pages using Chromium's supported lifecycle mechanisms.
- Do not unload pages with active media, downloads, audio, forms or other user-visible activity.
- Do not disable the GPU, sandbox, site isolation or security features to chase a benchmark.
- Do not attempt to kill or reprioritize unrelated applications automatically.

Game Mode must be reversible and must not corrupt sessions or lose form state.

## Performance measurement

Compare identical workloads on the same machine:

1. No browser.
2. Stock Chromium.
3. Brave.
4. RYO.

Record CPU time, RSS/PSS, GPU/video-engine use, power/thermals and osu! frame-time percentiles. Use the same call application, capture mode, site set, resolution and duration each time.

FPS alone is insufficient: frame-time spikes and 1%/0.1% lows matter more for perceived stutter.
