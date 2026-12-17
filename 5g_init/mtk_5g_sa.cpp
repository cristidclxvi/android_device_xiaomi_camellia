//
// SPDX-FileCopyrightText: The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
//

#define LOG_TAG "mtk_5g_sa"

#include <android-base/logging.h>
#include <hidl/HidlTransportSupport.h>
#include <vendor/mediatek/hardware/mtkradioex/3.0/IMtkRadioEx.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

using ::android::sp;
using ::android::hardware::Return;
using ::android::hardware::Void;
using ::android::hardware::radio::V1_0::RadioError;
using ::android::hardware::radio::V1_0::RadioIndicationType;
using ::android::hardware::radio::V1_0::RadioResponseInfo;
using ::vendor::mediatek::hardware::mtkradioex::V3_0::IMtkRadioEx;
using ::vendor::mediatek::hardware::mtkradioex::V3_0::ISmartRatSwitchRadioIndication;
using ::vendor::mediatek::hardware::mtkradioex::V3_0::ISmartRatSwitchRadioResponse;

namespace {

constexpr int32_t kModeNrSa = 5;
constexpr int32_t kRatEnable = 1;
constexpr int kMaxWaitAttempts = 15;
constexpr auto kRetryInterval = std::chrono::seconds(2);
constexpr auto kResponseTimeout = std::chrono::seconds(5);

struct WaitState {
    std::mutex mtx;
    std::condition_variable cv;
    int32_t expectedSerial = 0;
    bool ready = false;
    RadioError error = RadioError::GENERIC_FAILURE;
    int32_t state = -1;

    void reset(int32_t serial) {
        std::lock_guard<std::mutex> lk(mtx);
        expectedSerial = serial;
        ready = false;
        error = RadioError::GENERIC_FAILURE;
        state = -1;
    }

    void complete(int32_t serial, RadioError err, int32_t val) {
        std::lock_guard<std::mutex> lk(mtx);
        if (serial != expectedSerial) return;
        error = err;
        state = val;
        ready = true;
        cv.notify_all();
    }

    bool wait() {
        std::unique_lock<std::mutex> lk(mtx);
        return cv.wait_for(lk, kResponseTimeout, [this] { return ready; });
    }
};

struct SmartRatResp : public ISmartRatSwitchRadioResponse {
    explicit SmartRatResp(WaitState& ws) : ws_(ws) {}

    Return<void> smartRatSwitchResponse(const RadioResponseInfo& info) override {
        ws_.complete(info.serial, info.error, 0);
        return Void();
    }

    Return<void> getSmartRatSwitchResponse(const RadioResponseInfo& info, int32_t state) override {
        ws_.complete(info.serial, info.error, state);
        return Void();
    }

    Return<void> setSmartSceneSwitchResponse(const RadioResponseInfo& info) override {
        ws_.complete(info.serial, info.error, 0);
        return Void();
    }

  private:
    WaitState& ws_;
};

struct SmartRatInd : public ISmartRatSwitchRadioIndication {
    Return<void> smartRatSwitchInd(RadioIndicationType, int32_t) override { return Void(); }
    Return<void> codecActiveInd(RadioIndicationType, int32_t, bool) override { return Void(); }
    Return<void> codecFpsInd(RadioIndicationType, int32_t, int32_t) override { return Void(); }
    Return<void> codecResolutionInd(RadioIndicationType, int32_t, int32_t, int32_t) override {
        return Void();
    }
    Return<void> codecEmptyInd(RadioIndicationType, int32_t, bool) override { return Void(); }
};

sp<IMtkRadioEx> waitForService(const std::string& svcName, int maxAttempts) {
    for (int i = 0; i < maxAttempts; ++i) {
        sp<IMtkRadioEx> radio = IMtkRadioEx::tryGetService(svcName);
        if (radio != nullptr) return radio;
        if (i + 1 < maxAttempts) std::this_thread::sleep_for(kRetryInterval);
    }
    return nullptr;
}

bool ensureNrSaForSlot(const std::string& svcName, int maxAttempts) {
    sp<IMtkRadioEx> radio = waitForService(svcName, maxAttempts);
    if (radio == nullptr) {
        LOG(WARNING) << svcName << " not available; skipping NR SA check";
        return false;
    }

    WaitState ws;
    sp<SmartRatResp> resp = new SmartRatResp(ws);
    sp<SmartRatInd> ind = new SmartRatInd();

    auto regRet = radio->setResponseFunctionsSmartRatSwitch(resp, ind);
    if (!regRet.isOk()) {
        LOG(ERROR) << "setResponseFunctionsSmartRatSwitch(" << svcName
                   << ") failed: " << regRet.description();
        return false;
    }

    for (int attempt = 0; attempt < 5; ++attempt) {
        ws.reset(1 + attempt * 2);
        auto getRet = radio->getSmartRatSwitch(ws.expectedSerial, kModeNrSa);
        if (!getRet.isOk()) {
            LOG(WARNING) << "IPC error querying NR SA on " << svcName << ": "
                         << getRet.description();
            radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
            return false;
        }
        if (!ws.wait()) {
            LOG(WARNING) << "Timed out querying NR SA on " << svcName;
            std::this_thread::sleep_for(kRetryInterval);
            continue;
        }
        if (ws.error == RadioError::RADIO_NOT_AVAILABLE) {
            LOG(INFO) << svcName << " radio not ready yet; retrying";
            std::this_thread::sleep_for(kRetryInterval);
            continue;
        }
        if (ws.error != RadioError::NONE) {
            LOG(WARNING) << "getSmartRatSwitch failed on " << svcName
                         << " err=" << static_cast<int>(ws.error);
            radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
            return false;
        }

        if (ws.state != 0) {
            LOG(INFO) << svcName << " already has NR SA enabled (state=" << ws.state << ")";
            radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
            return true;
        }

        LOG(INFO) << "Enabling NR SA on " << svcName << " (was state=0)";
        ws.reset(100 + attempt);
        auto setRet = radio->smartRatSwitch(ws.expectedSerial, kModeNrSa, kRatEnable);
        if (!setRet.isOk() || !ws.wait() || ws.error != RadioError::NONE) {
            LOG(ERROR) << "Failed to enable NR SA on " << svcName
                       << " err=" << static_cast<int>(ws.error);
            radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
            return false;
        }

        LOG(INFO) << "Enabled NR SA successfully on " << svcName;
        radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
        return true;
    }

    radio->setResponseFunctionsSmartRatSwitch(nullptr, nullptr);
    return false;
}

}  // namespace

int main(int, char**) {
    android::hardware::configureRpcThreadpool(1, false);

    // Wait up to 30s for primary RIL slot to publish mtkSmartRatSwitch1, then
    // check secondary slot immediately if present (DSDS shares modem NVRAM bits).
    ensureNrSaForSlot("mtkSmartRatSwitch1", kMaxWaitAttempts);
    ensureNrSaForSlot("mtkSmartRatSwitch2", 2);
    return 0;
}
