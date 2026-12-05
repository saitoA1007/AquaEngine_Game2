#include "pch.h"
#include "BossRetryRecord.h"

void BossRetryRecord::RecordArrival(int32_t shotCountItems, int32_t cooldownItems) {
    hasArrived_ = true;
    shotCountItems_ = shotCountItems;
    cooldownItems_ = cooldownItems;
}

bool BossRetryRecord::ConsumeRetryRequest() {
    bool isRetry = isRetryRequested_ && hasArrived_;
    isRetryRequested_ = false;
    return isRetry;
}

void BossRetryRecord::Clear() {
    hasArrived_ = false;
    isRetryRequested_ = false;
    shotCountItems_ = 0;
    cooldownItems_ = 0;
}
