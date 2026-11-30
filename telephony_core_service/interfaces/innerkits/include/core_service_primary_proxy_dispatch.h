/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 */

#ifndef OHOS_TELEPHONY_CORE_SERVICE_PRIMARY_PROXY_DISPATCH_H
#define OHOS_TELEPHONY_CORE_SERVICE_PRIMARY_PROXY_DISPATCH_H

#include <utility>

#include "telephony_errors.h"

namespace OHOS::Telephony {
template<typename ValidSlot, typename SendRequest>
int32_t DispatchPrimarySlotIdFromProxy(int32_t slotId, ValidSlot &&validSlot, SendRequest &&sendRequest)
{
    if (!std::forward<ValidSlot>(validSlot)(slotId)) {
        return TELEPHONY_ERR_SLOTID_INVALID;
    }
    return std::forward<SendRequest>(sendRequest)(slotId);
}
} // namespace OHOS::Telephony

#endif
