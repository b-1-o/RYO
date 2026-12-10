// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#ifndef RYO_CHROMIUM_RYO_DOMAIN_RESOLVER_H_
#define RYO_CHROMIUM_RYO_DOMAIN_RESOLVER_H_

namespace ryo {

// Must be called exactly once before creating an adblock engine or parsing
// filter lists. Uses Chromium's Public Suffix List implementation.
bool InitializeAdblockDomainResolver();

}  // namespace ryo

#endif  // RYO_CHROMIUM_RYO_DOMAIN_RESOLVER_H_
