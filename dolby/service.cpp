/*
 * Copyright 2018 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Adapted from the AOSP vendor Codec2 service. This version registers
 * the Samsung decoder in a separate store with its own policy path.
 */

#include "store_compat.h"

#include <C2ComponentFactory.h>
#include <C2PlatformSupport.h>
#include <android-base/logging.h>
#include <binder/ProcessState.h>
#include <codec2/hidl/1.0/ComponentStore.h>
#include <hidl/HidlTransportSupport.h>
#include <minijail.h>
#include <utils/Errors.h>

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string_view>

extern "C" C2ComponentFactory* CreateCodec2Factory();
extern "C" void DestroyCodec2Factory(C2ComponentFactory* factory);

namespace {
constexpr char kDecoderName[] = "c2.dolby.eac3.decoder";
constexpr char kSeccompPolicy[] = "/vendor/etc/seccomp_policy/p613-codec2-arm64.policy";

int CheckDecoder(const std::shared_ptr<C2ComponentStore>& store) {
    for (const auto& traits : store->listComponents()) {
        std::printf("Store lists %s (%s)\n", traits->name.c_str(), traits->mediaType.c_str());
    }
    std::fflush(stdout);

    std::shared_ptr<C2Component> component;
    const auto status = store->createComponent(kDecoderName, &component);
    if (status != C2_OK || !component) {
        std::fprintf(stderr, "Could not create %s (Codec2 status %d)\n",
                     kDecoderName, static_cast<int>(status));
        return EXIT_FAILURE;
    }
    component.reset();
    std::printf("P613 runtime check passed: created and destroyed %s\n", kDecoderName);
    return EXIT_SUCCESS;
}
}

int main(int argc, char** argv) {
    using Store = android::hardware::media::c2::V1_0::utils::ComponentStore;

    const bool instantiate = argc == 2 && std::string_view(argv[1]) == "--instantiate";
    if (argc != 1 && !instantiate) {
        std::fprintf(stderr, "Usage: %s [--instantiate]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (!instantiate) {
        std::signal(SIGPIPE, SIG_IGN);
        android::SetUpMinijail(kSeccompPolicy, "");
        android::ProcessState::initWithDriver("/dev/vndbinder");
    }

    const auto decoderStore = android::GetTestComponentStore({
        {kDecoderName, CreateCodec2Factory, DestroyCodec2Factory},
    });
    if (!decoderStore) {
        LOG(ERROR) << "Could not create the P613 Codec2 test store";
        return EXIT_FAILURE;
    }
    p613::P613SetDecoderStore(decoderStore);

    if (instantiate) {
        return CheckDecoder(decoderStore);
    }

    android::ProcessState::self()->startThreadPool();
    android::hardware::configureRpcThreadpool(8, true);

    const auto service = android::sp<Store>::make(decoderStore);
    const auto status = service->registerAsService("default1");
    if (status != android::OK) {
        LOG(ERROR) << "Could not register Codec2 default1: " << status;
        return EXIT_FAILURE;
    }

    android::hardware::joinRpcThreadpool();
    return EXIT_FAILURE;
}
