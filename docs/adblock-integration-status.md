# Adblock integration status

## Implemented in the RYO repository

- Rust wrapper around Brave's adblock-rust 0.13.6.
- Standalone feature using adblock-rust's bundled Public Suffix List.
- Chromium feature that registers callbacks to Chromium's Public Suffix List.
- C ABI for engine creation, filter-list compilation and request matching.
- Pre-parsed request metadata path using adblock-rust's Request::preparsed.
- C++ resolver adapter using net::registry_controlled_domains.
- Sequence-bound C++ RyoAdblockEngine wrapper using GURL, url::Origin and Chromium's third-party-site check.
- GN target skeleton for the Rust library and C++ helpers.

The Rust core has passed the current 3 unit tests in the standalone configuration and a cargo check using chromium-domain-resolver, as reported from the developer's CachyOS environment.

## Not implemented / must not be mistaken for finished ad blocking

- Importing adblock-rust and its dependencies into a real Chromium checkout with gnrt and completing Chromium third-party/security review.
- Calling InitializeAdblockDomainResolver from actual browser startup.
- A profile-scoped or browser-process filter-list service and persistent compiled cache.
- A live browser request interception hook.
- Full coverage for navigations, document subresources, worker scripts, service-worker fetches, keepalive requests and WebSockets.
- Exception precedence, important rules, redirects, CSP, resource replacements and scriptlet resources.
- Cosmetic filtering and dynamic DOM filtering.
- Filter-list download, signature/integrity checks, update policy and atomic engine replacement.
- End-to-end browser tests and performance measurements.

A browser-side navigation throttle alone is not a complete ad blocker. Chromium has distinct browser-side and renderer-side request paths; RYO must cover them deliberately without duplicate checks or unsafe cross-sequence access.

## Integration invariants

1. Register exactly one domain resolver before parsing any filter list.
2. Own each Engine on one sequenced task runner; the single-thread optimization forbids concurrent calls.
3. Compile rules only on startup or update, never in a request callback.
4. Keep request matching synchronous and bounded; do not perform disk or network I/O in the hot path.
5. Preserve exception/important/redirect semantics from adblock-rust.
6. Keep Chromium's sandbox and site isolation enabled.
