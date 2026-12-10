// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#ifndef RYO_CHROMIUM_RYO_ADBLOCK_URL_LOADER_INTERCEPTOR_H_
#define RYO_CHROMIUM_RYO_ADBLOCK_URL_LOADER_INTERCEPTOR_H_

#include "chromium/ryo_adblock_engine.h"
#include "services/network/public/cpp/resource_request.h"
#include "services/network/public/cpp/url_loader_factory_builder.h"
#include "url/origin.h"

namespace ryo {

AdblockRequestType GetAdblockRequestType(
    const network::ResourceRequest& request);

// Missing/opaque initiator data fails open for subresources. Top-level
// navigations without an initiator use their destination origin so document
// rules can still be evaluated without inventing a parent site.
bool ShouldBlockResourceRequest(const network::ResourceRequest& request,
                                const url::Origin& factory_initiator,
                                const RyoAdblockEngine& engine);

// Call from ContentBrowserClient::WillCreateURLLoaderFactory() on the UI
// sequence. The proxy binds on Chromium's IO sequence; |engine| must have been
// created and its rules loaded on that same IO sequence.
void AppendRyoAdblockURLLoaderInterceptor(
    network::URLLoaderFactoryBuilder& factory_builder,
    scoped_refptr<RyoAdblockEngine> engine,
    const url::Origin& factory_initiator);

}  // namespace ryo

#endif  // RYO_CHROMIUM_RYO_ADBLOCK_URL_LOADER_INTERCEPTOR_H_
