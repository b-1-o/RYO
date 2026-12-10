// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#ifndef RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_
#define RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_

#include <string_view>

#include "base/memory/ref_counted_delete_on_sequence.h"
#include "base/memory/scoped_refptr.h"
#include "base/sequence_checker.h"
#include "base/task/sequenced_task_runner.h"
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

// Owns one Brave adblock-rust Engine handle. Construct this object on the
// sequence that will process requests (Chromium's IO sequence in production).
// RefCountedDeleteOnSequence ensures Rust Engine destruction occurs there too.
class RyoAdblockEngine final
    : public base::RefCountedDeleteOnSequence<RyoAdblockEngine> {
 public:
  explicit RyoAdblockEngine(
      scoped_refptr<base::SequencedTaskRunner> task_runner);

  RyoAdblockEngine(const RyoAdblockEngine&) = delete;
  RyoAdblockEngine& operator=(const RyoAdblockEngine&) = delete;

  // Compiles the combined rules away from the request hot path.
  bool LoadFilterText(std::string_view filter_text);

  // Checks an HTTP(S)/WebSocket request using URL metadata already parsed by
  // Chromium. Returns false for unsupported URL schemes or invalid handles.
  bool ShouldBlock(const GURL& url,
                   const url::Origin& initiator,
                   AdblockRequestType request_type,
                   std::string_view method) const;

 private:
  friend class base::RefCountedDeleteOnSequence<RyoAdblockEngine>;
  friend class base::DeleteHelper<RyoAdblockEngine>;

  ~RyoAdblockEngine();

  // Opaque handle allocated and freed by the Rust C ABI.
  RyoAdblock* engine_ = nullptr;

  SEQUENCE_CHECKER(sequence_checker_);
};

}  // namespace ryo

#endif  // RYO_CHROMIUM_RYO_ADBLOCK_ENGINE_H_
