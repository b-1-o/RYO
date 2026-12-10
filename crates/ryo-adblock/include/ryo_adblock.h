#ifndef RYO_ADBLOCK_H_
#define RYO_ADBLOCK_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RyoAdblock RyoAdblock;

RyoAdblock* ryo_adblock_new(void);
void ryo_adblock_free(RyoAdblock* handle);

// Load a complete, combined filter-list text on initialization or update.
// Never call this inside the hot network-request path.
int32_t ryo_adblock_load_filter_text(
    RyoAdblock* handle,
    const char* filter_text);

// Metadata should be pre-parsed by Chromium to avoid duplicate URL parsing.
// request_type examples: document, script, image, stylesheet, xmlhttprequest, media.
// source_domain is the registrable source domain (not the full source host).
// is_third_party must follow the same public-suffix/site policy as Chromium.
// Returns 1 = block, 0 = allow, -1 = invalid input, -2 = caught Rust panic.
// The engine is single-sequence and must not be called concurrently.
int32_t ryo_adblock_should_block(
    const RyoAdblock* handle,
    const char* url,
    const char* hostname,
    const char* source_domain,
    const char* request_type,
    const char* method,
    uint8_t is_third_party);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // RYO_ADBLOCK_H_
