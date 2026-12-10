# RYO Adblock Core

This crate wraps Brave's official adblock-rust engine and exposes a narrow C ABI for Chromium.

## Build modes

### Standalone development

The default Cargo feature enables adblock-rust's embedded Public Suffix List:

~~~bash
cargo test -p ryo-adblock
~~~

This makes local development and unit tests independent of Chromium.

### Chromium integration

Chromium builds must disable default features and enable chromium-domain-resolver:

~~~bash
cargo check -p ryo-adblock --no-default-features --features chromium-domain-resolver
~~~

The Chromium embedder registers callbacks backed by Chromium's Public Suffix List exactly once, before creating an Engine or parsing filter lists:

- callback 1 maps a canonical host to its eTLD+1 byte range;
- callback 2 reports whether a domain is itself a public suffix.

The helper implementation is in the sibling chromium/ directory. It reuses net::registry_controlled_domains rather than shipping a second Public Suffix List copy.

## Performance choices

- adblock-rust's single-thread optimization is enabled. Each engine handle is sequence-bound and must not be called concurrently.
- The embedded resolver can be omitted from the Chromium build to avoid bundling another PSL implementation.
- Chromium supplies pre-parsed request metadata to avoid repeating URL and host parsing in the hot path.
- Filter lists are parsed and compiled only at initialization or update, never per network request.
- Debug rule information is disabled.

## C ABI

See include/ryo_adblock.h. The C++ caller owns the opaque RyoAdblock handle and must free it once. A matching network rule returns 1; an allowed request returns 0.

For chromium-domain-resolver builds, call ryo_adblock_set_domain_resolver before any other adblock function that creates an engine or parses filters.

## Chromium-side adapter

A Chromium GN target and C++ wrappers are provided under `chromium/`. The C++ `RyoAdblockEngine` uses Chromium's already-parsed `GURL` / `url::Origin` metadata and is sequence-bound. It is not yet wired into a live request hook.

## Not implemented yet

This is not the complete Brave blocker. Chromium Network Service interception, redirect resources, filter-list downloading/updating, cosmetic filtering, scriptlet resources, and site-specific controls remain follow-up milestones.
