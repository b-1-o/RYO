#ifndef RYO_ADBLOCK_H_
#define RYO_ADBLOCK_H_

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RyoAdblock RyoAdblock;

typedef uint8_t (*RyoHostDomainCallback)(
    const uint8_t* host,
    size_t host_length,
    size_t* domain_start,
    size_t* domain_end);

typedef uint8_t (*RyoIsPublicSuffixCallback)(
    const uint8_t* domain,
    size_t domain_length);

// Available in Chromium builds compiled with the chromium-domain-resolver feature.
// Register Chromium's Public Suffix List implementation exactly once,
// before constructing an engine or parsing filter lists.
int32_t ryo_adblock_set_domain_resolver(
    RyoHostDomainCallback host_domain,
    RyoIsPublicSuffixCallback is_public_suffix);

RyoAdblock* ryo_adblock_new(void);
void ryo_adblock_free(RyoAdblock* handle);

// Load a complete, combined filter-list text on initialization or update.
// Never call this inside the hot network-request path.
int32_t ryo_adblock_load_filter_text(
    RyoAdblock* handle,
    const char* filter_text);

// Metadata should be pre-parsed by Chromium to avoid duplicate URL parsing.
// hostname and source_hostname are full canonical hostnames, not registrable domains.
// is_third_party must follow the same public-suffix/site policy as Chromium.
// Returns 1 = block, 0 = allow, -1 = invalid input, -2 = caught Rust panic.
// The engine is single-sequence and must not be called concurrently.
int32_t ryo_adblock_should_block(
    const RyoAdblock* handle,
    const char* url,
    const char* hostname,
    const char* source_hostname,
    const char* request_type,
    const char* method,
    uint8_t is_third_party);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // RYO_ADBLOCK_H_
