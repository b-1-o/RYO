# Third-party license recovery

## FlatBuffers Rust crate 25.12.19

The published `flatbuffers 25.12.19` crate declares `Apache-2.0`, but the crates.io package archive does not include the root license text. Chromium's `gnrt vendor` requires a license file for shipped Rust crates.

RYO restores the canonical upstream license using Chromium's documented third-party patch mechanism. The patch is stored at:

`third_party/patches/flatbuffers-v25/patches/0001-Restore-the-upstream-Apache-license.diff`

The GitHub Actions workflow verifies that the Chromium lockfile still selects FlatBuffers 25.12.19 and that the checked-in license has the expected Git blob SHA before copying the patch into Chromium's `third_party/rust/chromium_crates_io/patches/flatbuffers-v25/patches` directory. `gnrt vendor` then applies the patch and generates the normal license metadata. This does not disable or waive Chromium's license checks.

Source provenance:
- Crate: https://crates.io/crates/flatbuffers/25.12.19
- Crate VCS commit: `7e163021e59cca4f8e1e35a7c828b5c6b7915953`
- Upstream license file: https://github.com/google/flatbuffers/blob/7e163021e59cca4f8e1e35a7c828b5c6b7915953/LICENSE
