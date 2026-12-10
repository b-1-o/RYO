# Building the Chromium base

RYO keeps its own code and downstream changes in this repository. The full Chromium source tree is checked out separately; do not copy the multi-gigabyte upstream tree into the RYO Git repository.

## Build host requirements

Chromium's Linux build guide requires a substantial amount of free disk space and RAM. Use a runner with at least 12 GiB RAM and 100 GB free disk after removing unused preinstalled toolchains; 16 GiB RAM is recommended, and 32 GiB RAM with 300 GB free disk gives more headroom. The workflow frees common unused Android, .NET, Haskell, PowerShell and CodeQL toolchains before checking available space.

Official guide: https://chromium.googlesource.com/chromium/src/+/main/docs/linux/build_instructions.md

## GitHub Actions build

The repository contains `.github/workflows/chromium-network-interceptor.yml`. It is manually triggered from the Actions tab and builds/tests the Chromium adapter in CI rather than on the developer's laptop.

The workflow accepts a `runner_label`. Its default, `ubuntu-latest`, is deliberately checked before downloading anything. Standard GitHub-hosted Ubuntu runners have insufficient free disk for a Chromium checkout, so the job stops early with a clear message. Choose a configured runner with at least 12 GiB RAM and 100 GB free disk after cleanup; 16 GiB RAM is recommended, and 8-core / 32-GiB / 300-GB gives more headroom. GitHub larger runners require an eligible organization/plan or a separately configured runner and may incur additional charges. The workflow does not silently fall back to the laptop.

After the capacity check, the job:
1. Checks out RYO into a temporary directory.
2. Installs Chromium's `depot_tools` and fetches Chromium without history.
3. Places RYO at `src/ryo`.
4. Imports pinned `adblock-rust 0.13.6` through Chromium's `gnrt` workflow.
5. Generates GN files, builds the adapter unit-test target and runs it.

## Manual Chromium checkout

Use this only on a separate machine or build runner with enough resources:

~~~bash
git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git
export PATH="$PWD/depot_tools:$PATH"

mkdir -p chromium-work
cd chromium-work
fetch --nohooks --no-history chromium
cd src
gclient runhooks
git clone https://github.com/b-1-o/RYO.git ryo
~~~

Import the Rust dependency using Chromium's current guide:

https://chromium.googlesource.com/chromium/src/+/main/third_party/rust/README-importing-new-crates.md

~~~bash
vpython3 tools/crates/run_gnrt.py add adblock@0.13.6
vpython3 tools/crates/run_gnrt.py vendor
vpython3 tools/crates/run_gnrt.py gen
~~~

The direct dependency entry in `third_party/rust/chromium_crates_io/Cargo.toml` must disable default features and enable only the features used by RYO:

~~~toml
adblock = {
    version = "=0.13.6",
    default-features = false,
    features = ["full-regex-handling", "single-thread"],
}
~~~

Review Chromium's third-party license/security requirements before treating the dependency as production-ready.

## Build and run the adapter tests

~~~bash
gn gen out/Default --args='is_debug=false symbol_level=0'
autoninja -C out/Default -j2 ryo/chromium:ryo_adblock_url_loader_interceptor_unittests
out/Default/ryo/chromium/ryo_adblock_url_loader_interceptor_unittests
~~~

This compiles the Rust engine wrapper, C++ Public Suffix List adapter, URLLoaderFactory proxy and adapter tests. It does not yet wire the helper into RYO's concrete ChromeContentBrowserClient call site.

## Browser integration point

Chromium calls `ChromeContentBrowserClient::WillCreateURLLoaderFactory()` on the UI thread for multiple network factory types. Append RYO's proxy to the provided builder after the profile's engine is available:

~~~cpp
if (ryo_adblock_engine) {
  ryo::AppendRyoAdblockURLLoaderInterceptor(
      factory_builder, ryo_adblock_engine, request_initiator);
}
~~~

The profile-scoped owner must call `ryo::InitializeAdblockDomainResolver()` exactly once before constructing the engine, then create/load the engine on the IO sequence and retain it for as long as the profile's factories can issue requests. Do not parse filter lists or perform file/network I/O in the request callback.

The proxy matches each request as it enters the factory and returns `net::ERR_BLOCKED_BY_CLIENT` for blocked requests. Redirect destinations are not yet rechecked; WebSocket handshakes use separate Chromium hooks; non-network factories are not covered by this URLLoaderFactory adapter.

## Notes

Chromium's primary Linux build instructions target Ubuntu. CachyOS/Arch may need distro-specific host packages if building there, but the intended path for this project is a dedicated CI/build runner.
