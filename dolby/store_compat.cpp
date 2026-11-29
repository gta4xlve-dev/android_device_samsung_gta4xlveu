// SPDX-License-Identifier: Apache-2.0

#include "store_compat.h"

namespace {
std::weak_ptr<C2ComponentStore> gDecoderStore;
}

void p613::P613SetDecoderStore(const std::shared_ptr<C2ComponentStore>& store) {
    gDecoderStore = store;
}

namespace android {
// The stock decoder uses this entry point to get its parameter reflector.
std::shared_ptr<C2ComponentStore> GetCodec2SecComponentStore() {
    return gDecoderStore.lock();
}
}
