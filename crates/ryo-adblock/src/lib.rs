//! RYO's first Rust integration point for Brave's adblock-rust engine.
//!
//! This crate is intentionally small. Chromium integration, cosmetic filtering,
//! redirect resources and filter-list updating are separate follow-up milestones.

use adblock::{
    Engine, FilterSet,
    lists::ParseOptions,
    request::Request,
};
use std::{
    ffi::{CStr, c_char},
    panic::{AssertUnwindSafe, catch_unwind},
};

/// Opaque handle owned by the caller through the C ABI.
pub struct RyoAdblock {
    engine: Engine,
}

impl Default for RyoAdblock {
    fn default() -> Self {
        Self {
            engine: Engine::default(),
        }
    }
}

fn copy_c_string(value: *const c_char) -> Option<String> {
    if value.is_null() {
        return None;
    }

    // The caller must provide a valid, NUL-terminated UTF-8 string.
    let value = unsafe { CStr::from_ptr(value) };
    value.to_str().ok().map(str::to_owned)
}

/// Creates an empty ad-block engine. The handle must later be freed.
#[unsafe(no_mangle)]
pub extern "C" fn ryo_adblock_new() -> *mut RyoAdblock {
    Box::into_raw(Box::new(RyoAdblock::default()))
}

/// Destroys a handle created by ryo_adblock_new. Passing null is allowed.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ryo_adblock_free(handle: *mut RyoAdblock) {
    if !handle.is_null() {
        // SAFETY: ownership of the Box was transferred to the caller.
        unsafe { drop(Box::from_raw(handle)) };
    }
}

/// Replaces the active rules with one complete, combined filter-list text.
///
/// Return values: 0 loaded, -1 invalid input, -2 caught Rust panic.
/// Call for initialization or updates, never for each network request.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ryo_adblock_load_filter_text(
    handle: *mut RyoAdblock,
    filter_text: *const c_char,
) -> i32 {
    let Some(filter_text) = copy_c_string(filter_text) else {
        return -1;
    };

    let result = catch_unwind(AssertUnwindSafe(|| {
        // SAFETY: the caller must pass a live handle from ryo_adblock_new.
        let Some(state) = (unsafe { handle.as_mut() }) else {
            return -1;
        };

        let mut filter_set = FilterSet::new(false);
        filter_set.add_filter_list(filter_text, ParseOptions::default());

        // The engine is optimized for querying, not mutation.
        state.engine = Engine::new_with_filter_set(filter_set);
        0
    }));

    result.unwrap_or(-2)
}

/// Checks one HTTP request against the loaded network rules.
///
/// request_type examples: document, script, image, stylesheet, xmlhttprequest, media.
///
/// Return values: 1 blocked, 0 allowed, -1 invalid input/URL, -2 caught Rust panic.
/// This crate enables adblock-rust's single-thread optimization: call on one sequence.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ryo_adblock_should_block(
    handle: *const RyoAdblock,
    url: *const c_char,
    source_url: *const c_char,
    request_type: *const c_char,
) -> i32 {
    let (Some(url), Some(source_url), Some(request_type)) = (
        copy_c_string(url),
        copy_c_string(source_url),
        copy_c_string(request_type),
    ) else {
        return -1;
    };

    let result = catch_unwind(AssertUnwindSafe(|| {
        // SAFETY: the caller must pass a live handle from ryo_adblock_new.
        let Some(state) = (unsafe { handle.as_ref() }) else {
            return -1;
        };

        let Ok(request) = Request::new(&url, &source_url, &request_type, "GET") else {
            return -1;
        };

        if state.engine.check_network_request(&request).should_block() {
            1
        } else {
            0
        }
    }));

    result.unwrap_or(-2)
}

#[cfg(test)]
mod tests {
    use super::*;

    fn engine_with_rules(rules: &str) -> RyoAdblock {
        let mut filter_set = FilterSet::new(false);
        filter_set.add_filter_list(rules.to_owned(), ParseOptions::default());
        RyoAdblock {
            engine: Engine::new_with_filter_set(filter_set),
        }
    }

    #[test]
    fn blocks_matching_network_rule() {
        let state = engine_with_rules("||ads.example^");
        let request = Request::new(
            "https://ads.example/banner.js",
            "https://news.example/",
            "script",
            "GET",
        ).expect("valid request");

        assert!(state.engine.check_network_request(&request).should_block());
    }

    #[test]
    fn allows_unmatched_request() {
        let state = engine_with_rules("||ads.example^");
        let request = Request::new(
            "https://cdn.example/content.js",
            "https://news.example/",
            "script",
            "GET",
        ).expect("valid request");

        assert!(!state.engine.check_network_request(&request).should_block());
    }
}
