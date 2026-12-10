// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#include "ryo_adblock_engine.h"

#include <string>

#include "base/check.h"
#include "base/notreached.h"
#include "../crates/ryo-adblock/include/ryo_adblock.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"

namespace {

using net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES;

const char* RequestTypeToString(ryo::AdblockRequestType request_type) {
  using ryo::AdblockRequestType;
  switch (request_type) {
    case AdblockRequestType::kMainFrame:
      return "document";
    case AdblockRequestType::kSubFrame:
      return "subdocument";
    case AdblockRequestType::kStylesheet:
      return "stylesheet";
    case AdblockRequestType::kScript:
      return "script";
    case AdblockRequestType::kImage:
      return "image";
    case AdblockRequestType::kFont:
      return "font";
    case AdblockRequestType::kMedia:
      return "media";
    case AdblockRequestType::kXmlHttpRequest:
      return "xmlhttprequest";
    case AdblockRequestType::kPing:
      return "ping";
    case AdblockRequestType::kWebSocket:
      return "websocket";
    case AdblockRequestType::kOther:
      return "other";
  }
  NOTREACHED();
  return "other";
}

}  // namespace

namespace ryo {

RyoAdblockEngine::RyoAdblockEngine(
    scoped_refptr<base::SequencedTaskRunner> task_runner)
    : base::RefCountedDeleteOnSequence<RyoAdblockEngine>(task_runner) {
  DCHECK(task_runner);
  DCHECK(task_runner->RunsTasksInCurrentSequence());
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  engine_ = ryo_adblock_new();
  CHECK(engine_);
}

RyoAdblockEngine::~RyoAdblockEngine() {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (engine_) {
    ryo_adblock_free(engine_);
  }
}

bool RyoAdblockEngine::LoadFilterText(std::string_view filter_text) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);
  if (!engine_) {
    return false;
  }

  // The C ABI accepts NUL-terminated UTF-8; reject embedded NUL bytes rather
  // than silently compiling a truncated filter list.
  if (filter_text.find('\0') != std::string_view::npos) {
    return false;
  }

  const std::string owned_filter_text(filter_text);
  return ryo_adblock_load_filter_text(engine_, owned_filter_text.c_str()) == 0;
}

bool RyoAdblockEngine::ShouldBlock(const GURL& url,
                                   const url::Origin& initiator,
                                   AdblockRequestType request_type,
                                   std::string_view method) const {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);

  if (!engine_ || !url.is_valid() ||
      !(url.SchemeIsHTTPOrHTTPS() || url.SchemeIsWSOrWSS())) {
    return false;
  }

  if (method.find('\0') != std::string_view::npos) {
    return false;
  }

  const std::string url_spec = url.spec();
  const std::string hostname = url.host();
  const std::string source_hostname = initiator.host();
  const std::string method_string(method);

  const bool is_third_party =
      !net::registry_controlled_domains::SameDomainOrHost(
          url, initiator, INCLUDE_PRIVATE_REGISTRIES);

  const int32_t result = ryo_adblock_should_block(
      engine_, url_spec.c_str(), hostname.c_str(), source_hostname.c_str(),
      RequestTypeToString(request_type), method_string.c_str(),
      is_third_party ? 1 : 0);

  // Fail open for an invalid request/result; never turn an internal error into
  // a blanket network outage.
  return result == 1;
}

}  // namespace ryo
