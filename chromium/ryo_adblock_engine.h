// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#ifndef RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_
#define RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_

#include <string>
#include <string_view>

#include "base/memory/raw_ptr.h"
#include "base/sequence_checker.h"
#include "url/gurl.h"
#include "url/origin.h"

struct RyoAdblock;

namespace ryo {

enum class AdblockRequestType {
  kMainFrame,
  kSubFrame,
  kStylesheet,
  kScript,
  kImage,
  kFont,
  kMedia,
  kXmlHttpRequest,
  kPing,
  kWebSocket,
  kOther,
};

// Owns one Brave adblock-rust Engine handle. Create and use this object on one
// sequenced task runner; the dependency is compiled with its single-thread
// optimization and must not be accessed concurrently.
class RyoAdblockEngine {
 public:
  RyoAdblockEngine();

  RyoAdblockEngine(const RyoAdblockEngine&) = delete;
  RyoAdblockEngine& operator=(const RyoAdblockEngine&) = delete;

  ~RyoAdblockEngine();

  // Compiles the combined rules away from the request hot path.
  bool LoadFilterText(std::string_view filter_text);

  // Checks an HTTP(S)/WebSocket request using URL metadata already parsed by
  // Chromium. Returns false for unsupported URL schemes or invalid handles.
  bool ShouldBlock(const GURL& url,
                   const url::Origin& initiator,
                   AdblockRequestType request_type,
                   std::string_view method) const;

 private:
  raw_ptr<RyoAdblock> engine_ = nullptr;

  SEQUENCE_CHECKER(sequence_checker_);
};

}  // namespace ryo

#endif  // RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_
