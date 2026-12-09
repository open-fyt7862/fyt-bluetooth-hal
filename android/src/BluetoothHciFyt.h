// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <aidl/android/hardware/bluetooth/BnBluetoothHci.h>
#include <aidl/android/hardware/bluetooth/IBluetoothHciCallbacks.h>

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace aidl::android::hardware::bluetooth::fyt {

class BluetoothHciFyt final : public BnBluetoothHci {
  public:
    ndk::ScopedAStatus initialize(const std::shared_ptr<IBluetoothHciCallbacks>& callback) override;
    ndk::ScopedAStatus sendHciCommand(const std::vector<std::uint8_t>& packet) override;
    ndk::ScopedAStatus sendAclData(const std::vector<std::uint8_t>& packet) override;
    ndk::ScopedAStatus sendScoData(const std::vector<std::uint8_t>& packet) override;
    ndk::ScopedAStatus sendIsoData(const std::vector<std::uint8_t>& packet) override;
    ndk::ScopedAStatus close() override;

  private:
    ndk::ScopedAStatus TransportUnavailable() const;

    std::mutex mutex_;
    std::shared_ptr<IBluetoothHciCallbacks> callback_;
};

}  // namespace aidl::android::hardware::bluetooth::fyt
