# Chromium integration helpers

This directory contains the first C++ adapter intended to live inside the Chromium source tree. Clone or copy the RYO repository into the Chromium checkout at src/ryo so that the relative paths in this BUILD.gn resolve.

## Public Suffix List bridge

- ryo_domain_resolver.cc reuses Chromium's net::registry_controlled_domains Public Suffix List.
- It registers the C callbacks exposed by crates/ryo-adblock/include/ryo_adblock.h.
- It avoids shipping a second PSL implementation in the Chromium build.
- Initialize it once during browser startup, before constructing an adblock Engine or parsing any filter lists.

## Integration order

1. Import adblock-rust and its transitive crates into Chromium's third_party/rust dependency graph using Chromium's current gnrt workflow.
2. Add the RYO Rust adapter as a Chromium Rust static library target. The provided //ryo/chromium:ryo_adblock GN target selects chromium-domain-resolver.
3. Add //ryo/chromium:ryo_domain_resolver to a suitable browser target. The GN file also defines a sequence-bound C++ RyoAdblockEngine wrapper.
4. Call ryo::InitializeAdblockDomainResolver() early during browser process startup. Treat failure as an initialization error; do not continue parsing filter lists with an unregistered resolver.
5. Create and own the adblock Engine on one sequenced task runner, because adblock-rust's single-thread optimization is enabled.
6. Add the request interception integration only after engine ownership, lifetime, and sequence rules are explicit.

## Important

This is an integration helper, not a complete Chromium patch. The browser startup call, GN target wiring, filter-list manager, cosmetic filtering, redirects/resources and request interception are not implemented here. Do not add the C++ helper to a build until the Rust target has been added and the chromium-domain-resolver feature is selected.
