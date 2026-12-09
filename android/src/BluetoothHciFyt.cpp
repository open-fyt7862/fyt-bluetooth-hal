// SPDX-License-Identifier: Apache-2.0
#define LOG_TAG "BluetoothHciFyt"

#include "BluetoothHciFyt.h"

#include <aidl/android/hardware/bluetooth/Status.h>
#include <android/binder_status.h>
#include <log/log.h>

namespace aidl::android::hardware::bluetooth::fyt {

ndk::ScopedAStatus BluetoothHciFyt::initialize(
        const std::shared_ptr<IBluetoothHciCallbacks>& callback) {
    if (callback == nullptr) {
        return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);
    }

    bool already_initialized = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (callback_ != nullptr) {
            already_initialized = true;
        } else {
            callback_ = callback;
        }
    }
    if (already_initialized) {
        (void)callback->initializationComplete(Status::ALREADY_INITIALIZED);
        return ndk::ScopedAStatus::ok();
    }

    // BT-A1 has not established the tty framing, configuration variant, address format or rfkill
    // path. Registering the HAL lets Android boot, but opening hardware or inventing values would
    // violate the fail-closed contract.
    ALOGE("Marlin3 transport disabled until BT-A1 closes");
    (void)callback->initializationComplete(Status::HARDWARE_INITIALIZATION_ERROR);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (callback_ == callback) {
            callback_.reset();
        }
    }
    return ndk::ScopedAStatus::ok();
}

ndk::ScopedAStatus BluetoothHciFyt::TransportUnavailable() const {
    return ndk::ScopedAStatus::fromExceptionCode(EX_ILLEGAL_STATE);
}

ndk::ScopedAStatus BluetoothHciFyt::sendHciCommand(const std::vector<std::uint8_t>& packet) {
    (void)packet;
    return TransportUnavailable();
}

ndk::ScopedAStatus BluetoothHciFyt::sendAclData(const std::vector<std::uint8_t>& packet) {
    (void)packet;
    return TransportUnavailable();
}

ndk::ScopedAStatus BluetoothHciFyt::sendScoData(const std::vector<std::uint8_t>& packet) {
    (void)packet;
    return TransportUnavailable();
}

ndk::ScopedAStatus BluetoothHciFyt::sendIsoData(const std::vector<std::uint8_t>& packet) {
    (void)packet;
    return TransportUnavailable();
}

ndk::ScopedAStatus BluetoothHciFyt::close() {
    std::lock_guard<std::mutex> lock(mutex_);
    callback_.reset();
    return ndk::ScopedAStatus::ok();
}

}  // namespace aidl::android::hardware::bluetooth::fyt
