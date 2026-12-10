# RYO Adblock Core

This crate is the first Rust component in RYO. It wraps the official Brave adblock-rust library and exposes a deliberately small C ABI for a future Chromium integration.

## Current scope

- Compile a set of network filter rules into an optimized adblock-rust Engine.
- Check a request against those rules.
- Accept URL metadata that Chromium has already parsed.
- Keep the engine sequence-bound using adblock-rust's single-thread optimization.

## Deliberate size/performance choices

- Default features are disabled.
- The embedded domain resolver is disabled. Chromium must supply the request host, registrable source domain, request type, method and third-party bit.
- The single-thread feature is enabled. The handle must stay on one sequence and must not be called concurrently.
- Debug rule information is disabled.
- Rules are compiled on initialization or update, never for each request.

The dependency is pinned to adblock-rust 0.13.6 for reproducible API expectations. The Cargo feature set can be revisited only after measurements.

## C ABI

See include/ryo_adblock.h. The C++ caller owns the opaque RyoAdblock handle and must free it once. Invalid input returns a negative status; a matching blocking rule returns 1.

## Not implemented yet

This is not yet the complete Brave browser blocker. Chromium request interception, filter-list downloading/updating, redirect resources, cosmetic filtering, scriptlet resources, and site-specific controls are later milestones. Do not present the prototype as complete ad blocking until those pieces are implemented and tested.
