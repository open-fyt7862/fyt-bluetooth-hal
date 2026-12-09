// SPDX-License-Identifier: Apache-2.0
#define LOG_TAG "BluetoothHciFyt"

#include "BluetoothHciFyt.h"

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <log/log.h>

#include <cstdlib>
#include <memory>
#include <string>

using aidl::android::hardware::bluetooth::fyt::BluetoothHciFyt;

int main() {
    if (!ABinderProcess_setThreadPoolMaxThreadCount(0)) {
        ALOGE("failed to configure binder thread pool");
        return EXIT_FAILURE;
    }

    const std::shared_ptr<BluetoothHciFyt> service = ndk::SharedRefBase::make<BluetoothHciFyt>();
    const std::string instance = std::string(BluetoothHciFyt::descriptor) + "/default";
    const binder_status_t status =
            AServiceManager_addService(service->asBinder().get(), instance.c_str());
    if (status != STATUS_OK) {
        ALOGE("failed to register %s: %d", instance.c_str(), static_cast<int>(status));
        return EXIT_FAILURE;
    }

    ALOGI("registered %s in fail-closed mode", instance.c_str());
    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
