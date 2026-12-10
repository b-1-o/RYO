// Copyright 2026 RYO contributors.
// SPDX-License-Identifier: MPL-2.0

#include "ryo_adblock_url_loader_interceptor.h"

#include "base/memory/ref_counted.h"
#include "base/memory/scoped_refptr.h"
#include "base/task/sequenced_task_runner.h"
#include "base/test/task_environment.h"
#include "ryo_domain_resolver.h"
#include "services/network/public/mojom/fetch_api.mojom-shared.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"
#include "url/origin.h"

namespace ryo {
namespace {

class RyoAdblockURLLoaderInterceptorTest : public testing::Test {
 protected:
  static void SetUpTestSuite() {
    ASSERT_TRUE(InitializeAdblockDomainResolver());
  }

  void SetUp() override {
    engine_ = base::MakeRefCounted<RyoAdblockEngine>(
        base::SequencedTaskRunner::GetCurrentDefault());
    ASSERT_TRUE(engine_->LoadFilterText("||ads.example^"));
  }

  base::test::SingleThreadTaskEnvironment task_environment_;
  scoped_refptr<RyoAdblockEngine> engine_;
};

TEST_F(RyoAdblockURLLoaderInterceptorTest, MapsMainFrameNavigation) {
  network::ResourceRequest request;
  request.mode = network::mojom::RequestMode::kNavigate;
  request.destination = network::mojom::RequestDestination::kDocument;
  request.is_outermost_main_frame = true;

  EXPECT_EQ(GetAdblockRequestType(request), AdblockRequestType::kMainFrame);
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, MapsSubframeNavigation) {
  network::ResourceRequest request;
  request.mode = network::mojom::RequestMode::kNavigate;
  request.destination = network::mojom::RequestDestination::kIframe;

  EXPECT_EQ(GetAdblockRequestType(request), AdblockRequestType::kSubFrame);
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, MapsScriptWorkerAndFetchLikeApi) {
  network::ResourceRequest script;
  script.destination = network::mojom::RequestDestination::kScript;
  EXPECT_EQ(GetAdblockRequestType(script), AdblockRequestType::kScript);

  network::ResourceRequest worker;
  worker.destination = network::mojom::RequestDestination::kServiceWorker;
  EXPECT_EQ(GetAdblockRequestType(worker), AdblockRequestType::kScript);

  network::ResourceRequest fetch_like;
  fetch_like.destination = network::mojom::RequestDestination::kEmpty;
  fetch_like.is_fetch_like_api = true;
  EXPECT_EQ(GetAdblockRequestType(fetch_like),
            AdblockRequestType::kXmlHttpRequest);

  network::ResourceRequest service_worker_script;
  service_worker_script.destination =
      network::mojom::RequestDestination::kEmpty;
  service_worker_script.original_destination =
      network::mojom::RequestDestination::kScript;
  EXPECT_EQ(GetAdblockRequestType(service_worker_script),
            AdblockRequestType::kScript);
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, BlocksMatchingScriptRequest) {
  network::ResourceRequest request;
  request.url = GURL("https://ads.example/banner.js");
  request.method = "GET";
  request.destination = network::mojom::RequestDestination::kScript;
  request.request_initiator =
      url::Origin::Create(GURL("https://news.example"));

  EXPECT_TRUE(ShouldBlockResourceRequest(request, url::Origin(), *engine_));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest,
       BlocksTopLevelDocumentWithoutFactoryInitiator) {
  auto filter_engine = base::MakeRefCounted<RyoAdblockEngine>(
      base::SequencedTaskRunner::GetCurrentDefault());
  ASSERT_TRUE(filter_engine->LoadFilterText("||ads.example^$document"));

  network::ResourceRequest request;
  request.url = GURL("https://ads.example/page");
  request.mode = network::mojom::RequestMode::kNavigate;
  request.destination = network::mojom::RequestDestination::kDocument;
  request.is_outermost_main_frame = true;

  EXPECT_TRUE(ShouldBlockResourceRequest(request, url::Origin(),
                                         *filter_engine));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest,
       DoesNotReplaceExplicitOpaqueInitiator) {
  network::ResourceRequest request;
  request.url = GURL("https://ads.example/banner.js");
  request.destination = network::mojom::RequestDestination::kScript;
  request.request_initiator = url::Origin();

  const url::Origin factory_initiator =
      url::Origin::Create(GURL("https://news.example"));
  EXPECT_FALSE(
      ShouldBlockResourceRequest(request, factory_initiator, *engine_));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest,
       DoesNotReplaceOpaqueMainFrameInitiator) {
  auto filter_engine = base::MakeRefCounted<RyoAdblockEngine>(
      base::SequencedTaskRunner::GetCurrentDefault());
  ASSERT_TRUE(filter_engine->LoadFilterText("||ads.example^$document"));

  network::ResourceRequest request;
  request.url = GURL("https://ads.example/page");
  request.mode = network::mojom::RequestMode::kNavigate;
  request.destination = network::mojom::RequestDestination::kDocument;
  request.is_outermost_main_frame = true;
  request.request_initiator = url::Origin();

  EXPECT_FALSE(
      ShouldBlockResourceRequest(request, url::Origin(), *filter_engine));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, AllowsRequestWithoutInitiator) {
  network::ResourceRequest request;
  request.url = GURL("https://ads.example/banner.js");
  request.destination = network::mojom::RequestDestination::kScript;

  EXPECT_FALSE(ShouldBlockResourceRequest(request, url::Origin(), *engine_));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, AllowsNonNetworkSchemes) {
  network::ResourceRequest request;
  request.url = GURL("data:text/plain,hello");
  request.destination = network::mojom::RequestDestination::kScript;
  request.request_initiator =
      url::Origin::Create(GURL("https://news.example"));

  EXPECT_FALSE(ShouldBlockResourceRequest(request, url::Origin(), *engine_));
}

TEST_F(RyoAdblockURLLoaderInterceptorTest, AllowsUnmatchedRequest) {
  network::ResourceRequest request;
  request.url = GURL("https://cdn.example/content.js");
  request.destination = network::mojom::RequestDestination::kScript;
  request.request_initiator =
      url::Origin::Create(GURL("https://news.example"));

  EXPECT_FALSE(ShouldBlockResourceRequest(request, url::Origin(), *engine_));
}

}  // namespace
}  // namespace ryo
