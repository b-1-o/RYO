# Adblock integration status

## Implemented in the RYO repository

- Rust wrapper around Brave's adblock-rust 0.13.6.
- Standalone feature using adblock-rust's bundled Public Suffix List.
- Chromium feature that registers callbacks to Chromium's Public Suffix List.
- C ABI for engine creation, filter-list compilation and request matching.
- Pre-parsed request metadata path using adblock-rust's Request::preparsed.
- C++ resolver adapter using net::registry_controlled_domains.
- Reference-counted, sequence-bound C++ RyoAdblockEngine. Its Rust engine is destroyed on its owning sequence.
- URLLoaderFactoryBuilder proxy that checks incoming HTTP(S) requests and forwards allowed requests unchanged.
- Blocked requests complete with net::ERR_BLOCKED_BY_CLIENT.
- Request destination mapping for documents, subframes, stylesheets, scripts, images, fonts, media, Fetch/XHR-like requests and report/ping resources. For service-worker-mediated requests, the original destination is preserved when Chromium supplies it.
- Chromium marks Fetch, XHR and EventSource with the same `is_fetch_like_api` flag and empty destination; this layer maps the group to `xmlhttprequest`, so `$fetch`-only type matching is not yet distinguishable.
- Tests for request-type mapping, matching script/document rules, requests without initiator context and non-network schemes.
- Manual GitHub Actions workflow for a full Chromium source checkout and adapter build on a sufficiently large runner.
- A Chromium `gnrt` patch for FlatBuffers 25.12.19 that restores the missing upstream Apache-2.0 license; CI verifies the locked version and exact Git blob SHA before `gnrt vendor`.

The Rust core passed the current 3 unit tests in the developer's CachyOS environment and the Chromium resolver feature check. The new C++ interceptor has not yet been compiled against Chromium. The manual Actions workflow is provided for that verification. It removes common unused preinstalled toolchains before checking resources, requires at least 12 GiB RAM and 100 GiB free disk, and recommends 16 GiB RAM or more.

## Not yet complete

- Calling InitializeAdblockDomainResolver and creating/loading one engine per BrowserContext from actual browser startup.
- Adding AppendRyoAdblockURLLoaderInterceptor to RYO's concrete ChromeContentBrowserClient::WillCreateURLLoaderFactory call site in a Chromium checkout. The helper is ready, but the Chromium browser source tree is separate from this repository.
- Profile-scoped filter-list service, persistent compiled cache and atomic engine replacement.
- Redirect re-checking. This first proxy checks the URL entering CreateLoaderAndStart; redirect targets need a URLLoader/URLLoaderClient layer.
- WebSocket handshake interception through Chromium's separate WillInterceptWebSocket/CreateWebSocket hooks. WebSockets do not travel through URLLoaderFactory.
- Requests served by non-network URLLoaderFactories and browser APIs that bypass this factory chain.
- Full exception/important/redirect/CSP/resource-replacement/scriptlet semantics.
- Cosmetic filtering and dynamic DOM filtering.
- Filter-list download, integrity/signature checks, update policy and atomic engine replacement.
- End-to-end browser tests and performance measurements.

A URLLoaderFactory interceptor is broader than a navigation-only throttle. Chromium creates factories for navigation, document subresources, worker main/subresources and service-worker scripts/subresources. Requests sent through those factories pass through the appended proxy. This does not imply complete ad blocking: redirects, WebSockets, non-network factories and cosmetic filtering remain separate work.

## Integration invariants

1. Register exactly one domain resolver before parsing any filter list.
2. Create each RyoAdblockEngine on its owning IO sequence and keep all Rust Engine calls on that sequence.
3. Compile rules only on startup or update, never in a request callback.
4. Keep request matching synchronous and bounded; do not perform disk or network I/O in the hot path.
5. Use the request's own initiator when supplied. An explicitly opaque initiator is not replaced with a possibly incorrect factory origin.
6. Preserve Chromium's sandbox and site isolation.
