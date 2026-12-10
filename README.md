# RYO

**Performance-first Chromium browser for Linux.**

RYO is a custom Chromium-based browser project. The first target is CachyOS/Linux on low-memory Intel systems. The goal is to keep browser CPU, memory, GPU and background activity low enough that games such as osu! remain smooth during Telegram/Discord calls and screen sharing.

> Status: bootstrap stage. This repository is not a runnable browser yet. It contains the initial architecture and a standalone Rust ad-block core prototype. Chromium itself is not vendored here.

## Decisions

- **Engine:** upstream Chromium source, maintained as a small downstream patch set. No Electron, CEF or Qt WebEngine wrapper.
- **Browser UI:** Chromium's native Views toolkit. Do not build the browser chrome as another web app.
- **Ad blocking:** Brave's adblock-rust library, not uBlock Origin.
- **Dark mode:** original Dark Reader project, controlled by a RYO toolbar button and per-site settings.
- **YouTube:** SponsorBlock integration.
- **Passwords:** local encrypted vault, using established cryptographic primitives and the OS secret store for key protection.
- **Systems code:** Rust where it gives clear value; C++ where Chromium APIs require it; JavaScript/TypeScript only for page integrations such as Dark Reader and SponsorBlock.
- **Performance:** preserve Chromium sandboxing and site isolation. Do not trade security for a misleadingly low process count.

## Adblock integration status

The Rust and C++ adapter scaffolding exists, but it is not yet connected to Chromium's live request pipeline. See [the integration status checklist](docs/adblock-integration-status.md) for implemented pieces and the remaining work.

## First milestones

The initial Chromium-side Rust target and C++ engine adapter now live under `chromium/`. See [docs/chromium-build.md](docs/chromium-build.md) for the upstream crate import and staged GN build workflow.


1. Establish a reproducible Chromium checkout/build workflow.
2. Compile and test the Rust ad-block core independently.
3. Integrate the Rust core into Chromium's network request path.
4. Add cosmetic filtering and resource/scriptlet handling.
5. Add Dark Reader toolbar toggle with a remembered setting for each site.
6. Add SponsorBlock.
7. Add the password vault.
8. Measure CPU, memory, GPU and osu! frame-time impact after every milestone.

## Build requirements warning

A full Chromium source build is much heavier than building a normal Rust or C++ app. Chromium's Linux instructions currently list **100 GB of free disk space** and **8 GB RAM as a minimum**, while recommending **more than 16 GB RAM**. On an 8 GB machine, a full local build can be slow or fail under memory pressure. Run the host check with bash scripts/check-build-host.sh before starting a checkout; consider an external SSD or a stronger build machine if it reports warnings.

Official instructions: https://chromium.googlesource.com/chromium/src/+/main/docs/linux/build_instructions.md

## Rust core quick check

Install a current stable Rust toolchain, then run:

~~~bash
cargo test -p ryo-adblock
~~~

The Rust crate is an early network-filtering prototype. Standalone tests use the dependency's embedded Public Suffix List; the Chromium build will use the chromium-domain-resolver feature to call Chromium's own Public Suffix List via C callbacks. It is not yet connected to Chromium and does not claim full Brave-level blocking until filter-list updates, redirects, cosmetic filtering, scriptlet resources and Chromium request interception are integrated.

## Performance promise

RYO cannot guarantee a particular osu! FPS number: Telegram/Discord, the compositor, screen capture, video encoding, thermals and the display refresh rate all matter. The measurable target is that RYO adds as little load as possible and does not cause a meaningful regression in osu! frame-time stability while it is open.

We will compare the same workload with no browser, Brave, stock Chromium and RYO. The important metrics are CPU time, resident memory, GPU/video-engine activity and frame-time percentiles—not a made-up RAM target.
