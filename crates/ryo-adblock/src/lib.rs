//! RYO's first Rust integration point for Brave's adblock-rust engine.
//!
//! This crate is intentionally small. Chromium integration, cosmetic filtering,
//! redirect resources and filter-list updating are separate follow-up milestones.

use adblock::{Engine, FilterSet, lists::ParseOptions, request::Request};
use std::{
    ffi::{CStr, c_char},
    panic::{AssertUnwindSafe, catch_unwind},
};


#[cfg(all(feature = "embedded-domain-resolver", feature = "chromium-domain-resolver"))]
compile_error!("Choose either embedded-domain-resolver or chromium-domain-resolver, not both.");

#[cfg(not(any(feature = "embedded-domain-resolver", feature = "chromium-domain-resolver")))]
compile_error!("A domain resolver is required. Enable embedded-domain-resolver or chromium-domain-resolver.");

#[cfg(feature = "chromium-domain-resolver")]
mod chromium_domain_resolver {
    use adblock::url_parser::{set_domain_resolver, ResolvesDomain};
    use std::sync::OnceLock;

    type HostDomainCallback =
        unsafe extern "C" fn(*const u8, usize, *mut usize, *mut usize) -> u8;
    type IsPublicSuffixCallback = unsafe extern "C" fn(*const u8, usize) -> u8;

    #[derive(Clone, Copy)]
    struct ResolverCallbacks {
        host_domain: HostDomainCallback,
        is_public_suffix: IsPublicSuffixCallback,
    }

    static CALLBACKS: OnceLock<ResolverCallbacks> = OnceLock::new();

    struct ChromiumDomainResolver;

    impl ResolvesDomain for ChromiumDomainResolver {
        fn get_host_domain(&self, host: &str) -> (usize, usize) {
            let Some(callbacks) = CALLBACKS.get() else {
                return (0, host.len());
            };

            let mut start = 0usize;
            let mut end = host.len();
            // SAFETY: the callback contract requires read-only access to the host
            // and valid writable pointers for the two output indices.
            let ok = unsafe {
                (callbacks.host_domain)(
                    host.as_ptr(),
                    host.len(),
                    &mut start,
                    &mut end,
                )
            } != 0;

            if ok
                && start <= end
                && end <= host.len()
                && host.is_char_boundary(start)
                && host.is_char_boundary(end)
            {
                (start, end)
            } else {
                (0, host.len())
            }
        }

        fn is_public_suffix(&self, domain: &str) -> bool {
            let Some(callbacks) = CALLBACKS.get() else {
                return !domain.contains('.');
            };

            // SAFETY: the callback receives a read-only byte slice valid for this call.
            unsafe {
                (callbacks.is_public_suffix)(domain.as_ptr(), domain.len()) != 0
            }
        }
    }

    /// Register Chromium's Public Suffix List implementation.
    ///
    /// Call exactly once during browser startup, before constructing an Engine
    /// or parsing filter lists. Return values: 0 = registered, -1 = null callback,
    /// -2 = resolver already registered, -3 = adblock-rust resolver already set.
    #[unsafe(no_mangle)]
    pub extern "C" fn ryo_adblock_set_domain_resolver(
        host_domain: Option<HostDomainCallback>,
        is_public_suffix: Option<IsPublicSuffixCallback>,
    ) -> i32 {
        let (Some(host_domain), Some(is_public_suffix)) = (host_domain, is_public_suffix) else {
            return -1;
        };

        if CALLBACKS.get().is_some() {
            return -2;
        }

        if set_domain_resolver(Box::new(ChromiumDomainResolver)).is_err() {
            return -3;
        }

        if CALLBACKS
            .set(ResolverCallbacks {
                host_domain,
                is_public_suffix,
            })
            .is_err()
        {
            return -2;
        }

        0
    }
}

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

/// Borrows a caller-owned, NUL-terminated UTF-8 string for this FFI call.
///
/// # Safety
/// The pointer must be null or point to a valid NUL-terminated string that
/// remains readable for the duration of the call.
unsafe fn borrowed_c_string<'a>(value: *const c_char) -> Option<&'a str> {
    if value.is_null() {
        return None;
    }

    // SAFETY: guaranteed by this function's caller.
    let value = unsafe { CStr::from_ptr(value) };
    value.to_str().ok()
}

fn copy_c_string(value: *const c_char) -> Option<String> {
    // SAFETY: this helper is only called from the public FFI functions, whose
    // pointer contracts require valid NUL-terminated input strings.
    unsafe { borrowed_c_string(value) }.map(str::to_owned)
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
///
/// # Safety
/// handle must be null or a live handle returned by ryo_adblock_new. filter_text
/// must be null or point to a valid NUL-terminated UTF-8 string for this call.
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

/// Checks one request against the loaded network rules.
///
/// The caller supplies URL metadata already parsed by Chromium. This avoids
/// reparsing the URL and repeating public-suffix/domain work in the hot path.
///
/// request_type examples: document, script, image, stylesheet, xmlhttprequest, media.
/// source_hostname must be the full canonical source hostname, not the registrable domain.
/// is_third_party must use the same public-suffix/site policy as the request context.
///
/// Return values: 1 blocked, 0 allowed, -1 invalid input, -2 caught Rust panic.
/// This crate enables adblock-rust's single-thread optimization: call on one sequence.
///
/// # Safety
/// All string pointers must be valid NUL-terminated UTF-8 strings for this call,
/// and handle must be null or a live RyoAdblock pointer created by ryo_adblock_new.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn ryo_adblock_should_block(
    handle: *const RyoAdblock,
    url: *const c_char,
    hostname: *const c_char,
    source_hostname: *const c_char,
    request_type: *const c_char,
    method: *const c_char,
    is_third_party: u8,
) -> i32 {
    let (Some(url), Some(hostname), Some(source_hostname), Some(request_type), Some(method)) = (
        // SAFETY: the caller guarantees each string pointer remains valid.
        unsafe { borrowed_c_string(url) },
        unsafe { borrowed_c_string(hostname) },
        unsafe { borrowed_c_string(source_hostname) },
        unsafe { borrowed_c_string(request_type) },
        unsafe { borrowed_c_string(method) },
    ) else {
        return -1;
    };

    let result = catch_unwind(AssertUnwindSafe(|| {
        // SAFETY: the caller must pass a live handle from ryo_adblock_new.
        let Some(state) = (unsafe { handle.as_ref() }) else {
            return -1;
        };

        let request = Request::preparsed(
            url,
            hostname,
            source_hostname,
            request_type,
            is_third_party != 0,
            method,
        );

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
        let request = Request::preparsed(
            "https://ads.example/banner.js",
            "ads.example",
            "news.example",
            "script",
            true,
            "GET",
        );

        assert!(state.engine.check_network_request(&request).should_block());
    }


    #[test]
    fn applies_domain_restriction_to_full_source_hostname() {
        let state = engine_with_rules("||ads.example^$domain=news.example.com");
        let matching_request = Request::new(
            "https://ads.example/banner.js",
            "https://www.news.example.com/article",
            "script",
            "GET",
        ).expect("valid request");
        let non_matching_request = Request::new(
            "https://ads.example/banner.js",
            "https://shop.other.example.com/article",
            "script",
            "GET",
        ).expect("valid request");

        assert!(state.engine.check_network_request(&matching_request).should_block());
        assert!(!state.engine.check_network_request(&non_matching_request).should_block());
    }

    #[test]
    fn allows_unmatched_request() {
        let state = engine_with_rules("||ads.example^");
        let request = Request::preparsed(
            "https://cdn.example/content.js",
            "cdn.example",
            "news.example",
            "script",
            true,
            "GET",
        );

        assert!(!state.engine.check_network_request(&request).should_block());
    }
}
