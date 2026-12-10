# Building the Chromium base

RYO keeps its own code and downstream changes in this repository. The full Chromium source tree is checked out separately; do not copy the multi-gigabyte upstream tree into the RYO Git repository.

## Host capacity first

Run:

~~~bash
bash scripts/check-build-host.sh
~~~

Chromium's Linux build guide lists 100 GB free disk space and 8 GB RAM as a minimum, and recommends more than 16 GB RAM. A machine with 8 GiB RAM can experience heavy memory pressure during compilation. Prefer a build host with at least 16 GiB RAM and a fast SSD with more than 100 GB free.

Official guide: https://chromium.googlesource.com/chromium/src/+/main/docs/linux/build_instructions.md

## Initial upstream checkout

Install Git, Python 3, and Chromium's depot_tools as described in the official guide. Then:

~~~bash
mkdir -p "$HOME/src/chromium-work"
cd "$HOME/src/chromium-work"

git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git
export PATH="$HOME/src/chromium-work/depot_tools:$PATH"

fetch --nohooks --no-history chromium
cd src
gclient runhooks
~~~

The checkout is intentionally separate from RYO. Keep the Chromium revision recorded when RYO is tested so that performance comparisons are reproducible.

## First stock build

Build stock Chromium before applying RYO patches. This separates host/toolchain problems from RYO bugs.

~~~bash
gn gen out/Default
autoninja -C out/Default chrome
~~~

Then run the stock browser and record the baseline before integrating Rust or changing browser UI.

## RYO integration order

1. Add the adblock-rust dependency through Chromium's supported GN/Rust dependency workflow.
2. Add the RYO adblock adapter and its C++ call site.
3. Add the native Views browser UI and RYO profile preferences.
4. Add Dark Reader control and per-origin persistence.
5. Add SponsorBlock and the local password vault.
6. Rebuild and benchmark after each integration.

Chromium's Rust build support and third-party crate workflow are documented in its source tree. Follow the current documentation for the exact Chromium revision being used; do not copy GN snippets from an older revision blindly.

## CachyOS note

Chromium's primary Linux build instructions target Ubuntu. CachyOS/Arch may need distro-specific system packages and setup. Keep the upstream checkout and build commands intact, and resolve only the missing host dependencies reported by the current official guide.
