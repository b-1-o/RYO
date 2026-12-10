# Third-party license recovery

## FlatBuffers Rust crate 25.12.19

The published `flatbuffers 25.12.19` crate declares `Apache-2.0`, but the crates.io package archive does not include the root license text. Chromium's `gnrt vendor` requires a license file for shipped Rust crates, so the CI workflow restores the canonical upstream license into the unpacked Cargo source before vendoring.

Source provenance:
- Crate: https://crates.io/crates/flatbuffers/25.12.19
- Crate VCS commit: `7e163021e59cca4f8e1e35a7c828b5c6b7915953`
- Upstream license file: https://github.com/google/flatbuffers/blob/7e163021e59cca4f8e1e35a7c828b5c6b7915953/LICENSE

The CI script verifies the crate version, declared SPDX license, upstream repository, and `.cargo_vcs_info.json` commit before copying this file. It does not disable or waive Chromium's license checks.
