/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 */

#ifndef OHOS_TELEPHONY_CORE_SERVICE_PRIMARY_STUB_DISPATCH_H
#define OHOS_TELEPHONY_CORE_SERVICE_PRIMARY_STUB_DISPATCH_H

#include <utility>

#include "telephony_errors.h"

namespace OHOS::Telephony {
constexpr int32_t kPrimaryStubDispatchSuccess = 0;

template<typename ReadSlot, typename SetPrimarySlot, typename WriteResult>
int32_t DispatchPrimarySlotId(ReadSlot &&readSlot, SetPrimarySlot &&setPrimarySlot,
    WriteResult &&writeResult)
{
    const int32_t slotId = std::forward<ReadSlot>(readSlot)();
    const int32_t result = std::forward<SetPrimarySlot>(setPrimarySlot)(slotId);
    if (!std::forward<WriteResult>(writeResult)(result)) {
        return TELEPHONY_ERR_WRITE_REPLY_FAIL;
    }
    return kPrimaryStubDispatchSuccess;
}
} // namespace OHOS::Telephony

#endif
