// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <memory>

class C2ComponentStore;

namespace p613 {
// Set before starting the service threads and creating any decoder factories.
extern "C" void P613SetDecoderStore(const std::shared_ptr<C2ComponentStore>& store);
}
