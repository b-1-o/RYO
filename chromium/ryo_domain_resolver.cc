// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#include "chromium/ryo_domain_resolver.h"

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <string_view>

#include "../crates/ryo-adblock/include/ryo_adblock.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"

namespace {

using net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES;

// Returns the byte range of the registrable domain (eTLD+1) within |host|.
// If the host has no registrable domain (IP, localhost, a bare public suffix,
// etc.), the entire host is returned, matching adblock-rust's resolver contract.
uint8_t ResolveHostDomain(const uint8_t* host_data,
                          size_t host_length,
                          size_t* domain_start,
                          size_t* domain_end) {
  if (!host_data || !domain_start || !domain_end) {
    return 0;
  }

  const std::string_view host(
      reinterpret_cast<const char*>(host_data), host_length);
  const std::string registrable_domain =
      net::registry_controlled_domains::GetDomainAndRegistry(
          host, INCLUDE_PRIVATE_REGISTRIES);

  if (registrable_domain.empty()) {
    *domain_start = 0;
    *domain_end = host.size();
    return 1;
  }

  const size_t start = host.rfind(registrable_domain);
  if (start == std::string_view::npos) {
    *domain_start = 0;
    *domain_end = host.size();
    return 1;
  }

  *domain_start = start;
  *domain_end = start + registrable_domain.size();
  return 1;
}

// Reports whether |domain| is itself a public suffix / registry identifier.
// The single-label fallback mirrors adblock-rust's conservative default for
// names without a dot.
uint8_t IsPublicSuffix(const uint8_t* domain_data, size_t domain_length) {
  if (!domain_data) {
    return 0;
  }

  const std::string_view domain(
      reinterpret_cast<const char*>(domain_data), domain_length);

  if (domain.find('.') == std::string_view::npos) {
    return 1;
  }

  return net::registry_controlled_domains::HostIsRegistryIdentifier(
             domain, INCLUDE_PRIVATE_REGISTRIES)
         ? 1
         : 0;
}

}  // namespace

namespace ryo {

bool InitializeAdblockDomainResolver() {
  return ryo_adblock_set_domain_resolver(
             &ResolveHostDomain, &IsPublicSuffix) == 0;
}

}  // namespace ryo
