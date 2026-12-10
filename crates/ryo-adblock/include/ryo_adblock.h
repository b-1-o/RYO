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

// Returns 1 = block, 0 = allow, -1 = invalid input/URL, -2 = caught Rust panic.
// The engine is single-sequence and must not be called concurrently.
int32_t ryo_adblock_should_block(
    const RyoAdblock* handle,
    const char* url,
    const char* source_url,
    const char* request_type);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // RYO_ADBLOCK_H_
