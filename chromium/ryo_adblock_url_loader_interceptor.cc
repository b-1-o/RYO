// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#include "ryo_adblock_url_loader_interceptor.h"

#include <memory>
#include <utility>

#include "base/check.h"
#include "base/functional/bind.h"
#include "base/location.h"
#include "content/public/browser/browser_task_traits.h"
#include "content/public/browser/browser_thread.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/remote.h"
#include "mojo/public/cpp/bindings/self_owned_receiver.h"
#include "net/base/net_errors.h"
#include "services/network/public/cpp/url_loader_completion_status.h"
#include "services/network/public/mojom/url_loader.mojom.h"

namespace {

class RyoURLLoaderFactoryProxy final
    : public network::mojom::URLLoaderFactory {
 public:
  RyoURLLoaderFactoryProxy(
      scoped_refptr<ryo::RyoAdblockEngine> engine,
      url::Origin factory_initiator,
      mojo::PendingRemote<network::mojom::URLLoaderFactory> downstream)
      : engine_(std::move(engine)),
        factory_initiator_(std::move(factory_initiator)),
        downstream_(std::move(downstream)) {
    CHECK(engine_);
  }

  RyoURLLoaderFactoryProxy(const RyoURLLoaderFactoryProxy&) = delete;
  RyoURLLoaderFactoryProxy& operator=(const RyoURLLoaderFactoryProxy&) = delete;

  ~RyoURLLoaderFactoryProxy() override = default;

 private:
  void CreateLoaderAndStart(
      mojo::PendingReceiver<network::mojom::URLLoader> loader,
      int32_t request_id,
      uint32_t options,
      const network::ResourceRequest& request,
      mojo::PendingRemote<network::mojom::URLLoaderClient> client,
      const net::MutableNetworkTrafficAnnotationTag& traffic_annotation)
      override {
    if (ryo::ShouldBlockResourceRequest(request, factory_initiator_,
                                         *engine_)) {
      mojo::Remote<network::mojom::URLLoaderClient> client_remote(
          std::move(client));
      client_remote->OnComplete(
          network::URLLoaderCompletionStatus(net::ERR_BLOCKED_BY_CLIENT));
      return;
    }

    downstream_->CreateLoaderAndStart(
        std::move(loader), request_id, options, request, std::move(client),
        traffic_annotation);
  }

  void Clone(
      mojo::PendingReceiver<network::mojom::URLLoaderFactory> receiver)
      override {
    mojo::PendingRemote<network::mojom::URLLoaderFactory> downstream_clone;
    auto downstream_receiver =
        downstream_clone.InitWithNewPipeAndPassReceiver();

    mojo::MakeSelfOwnedReceiver(
        std::make_unique<RyoURLLoaderFactoryProxy>(
            engine_, factory_initiator_, std::move(downstream_clone)),
        std::move(receiver));

    downstream_->Clone(std::move(downstream_receiver));
  }

  const scoped_refptr<ryo::RyoAdblockEngine> engine_;
  const url::Origin factory_initiator_;
  mojo::Remote<network::mojom::URLLoaderFactory> downstream_;
};

void BindRyoURLLoaderFactoryProxyOnIO(
    mojo::PendingReceiver<network::mojom::URLLoaderFactory> receiver,
    mojo::PendingRemote<network::mojom::URLLoaderFactory> downstream,
    scoped_refptr<ryo::RyoAdblockEngine> engine,
    url::Origin factory_initiator) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::IO);
  mojo::MakeSelfOwnedReceiver(
      std::make_unique<RyoURLLoaderFactoryProxy>(
          std::move(engine), std::move(factory_initiator),
          std::move(downstream)),
      std::move(receiver));
}

}  // namespace

namespace ryo {

AdblockRequestType GetAdblockRequestType(
    const network::ResourceRequest& request) {
  using network::mojom::RequestDestination;

  if (request.mode == network::mojom::RequestMode::kNavigate) {
    if (request.is_outermost_main_frame ||
        request.destination == RequestDestination::kDocument ||
        request.original_destination == RequestDestination::kDocument) {
      return AdblockRequestType::kMainFrame;
    }
    return AdblockRequestType::kSubFrame;
  }

  // When a request is intercepted by a service worker, Chromium preserves the
  // original Fetch destination separately. Prefer that metadata when present
  // so a service-worker-mediated script/image/etc. keeps its filter type.
  const RequestDestination destination =
      request.destination != RequestDestination::kEmpty
          ? request.destination
          : request.original_destination;

  switch (destination) {
    case RequestDestination::kDocument:
      return request.is_outermost_main_frame ? AdblockRequestType::kMainFrame
                                             : AdblockRequestType::kSubFrame;
    case RequestDestination::kFrame:
    case RequestDestination::kIframe:
    case RequestDestination::kFencedframe:
      return AdblockRequestType::kSubFrame;
    case RequestDestination::kStyle:
      return AdblockRequestType::kStylesheet;
    case RequestDestination::kScript:
    case RequestDestination::kAudioWorklet:
    case RequestDestination::kPaintWorklet:
    case RequestDestination::kServiceWorker:
    case RequestDestination::kSharedWorker:
    case RequestDestination::kWorker:
      return AdblockRequestType::kScript;
    case RequestDestination::kImage:
      return AdblockRequestType::kImage;
    case RequestDestination::kFont:
      return AdblockRequestType::kFont;
    case RequestDestination::kAudio:
    case RequestDestination::kVideo:
    case RequestDestination::kTrack:
      return AdblockRequestType::kMedia;
    case RequestDestination::kReport:
      return AdblockRequestType::kPing;
    case RequestDestination::kEmpty:
      // Chromium marks XHR, Fetch and EventSource as fetch-like APIs, but that
      // flag does not distinguish them. Preserve broad network matching using
      // the shared xmlhttprequest resource type rather than guessing $fetch.
      return AdblockRequestType::kXmlHttpRequest;
    default:
      return AdblockRequestType::kOther;
  }
}

bool ShouldBlockResourceRequest(const network::ResourceRequest& request,
                                const url::Origin& factory_initiator,
                                const RyoAdblockEngine& engine) {
  if (!request.url.is_valid() || !request.url.SchemeIsHTTPOrHTTPS()) {
    return false;
  }

  const bool is_main_frame_navigation =
      request.mode == network::mojom::RequestMode::kNavigate &&
      request.is_outermost_main_frame;

  const url::Origin* initiator = nullptr;
  if (request.request_initiator) {
    // request_initiator is security-sensitive. An explicitly opaque origin
    // must not be replaced with the factory origin, which may be inaccurate
    // for sandboxed frames.
    if (!request.request_initiator->opaque()) {
      initiator = &request.request_initiator.value();
    }
  } else if (!factory_initiator.opaque()) {
    initiator = &factory_initiator;
  }

  if (!initiator && !request.request_initiator && is_main_frame_navigation) {
    // Navigation factories intentionally receive an opaque factory origin.
    // For a top-level document request, using the target origin treats the
    // document as first-party while still evaluating $document rules.
    const url::Origin target_origin = url::Origin::Create(request.url);
    return !target_origin.opaque() &&
           engine.ShouldBlock(request.url, target_origin,
                              GetAdblockRequestType(request), request.method);
  }

  if (!initiator) {
    return false;
  }

  return engine.ShouldBlock(request.url, *initiator,
                            GetAdblockRequestType(request), request.method);
}

void AppendRyoAdblockURLLoaderInterceptor(
    network::URLLoaderFactoryBuilder& factory_builder,
    scoped_refptr<RyoAdblockEngine> engine,
    const url::Origin& factory_initiator) {
  DCHECK_CURRENTLY_ON(content::BrowserThread::UI);
  DCHECK(engine);

  auto [receiver, downstream] = factory_builder.Append();
  content::GetIOThreadTaskRunner({})->PostTask(
      FROM_HERE,
      base::BindOnce(&BindRyoURLLoaderFactoryProxyOnIO, std::move(receiver),
                     std::move(downstream), std::move(engine),
                     factory_initiator));
}

}  // namespace ryo
