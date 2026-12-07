#pragma once
#include <gmock/gmock.h>
#include "accesstoken_kit.h"
namespace PrimarySlotHost {
using OHOS::Security::AccessToken::ATokenTypeEnum;
/** @brief Strict mock surface for caller identity and parameter side effects. */
class ExternalIdentity {
public:
    MOCK_METHOD(ATokenTypeEnum, TokenType, (uint32_t));
    MOCK_METHOD(bool, SystemApp, (uint64_t));
    MOCK_METHOD(int, Verify, (uint32_t, const std::string &));
    MOCK_METHOD(int, WriteParameter, (const std::string &, const std::string &));
};
/** @brief Installs and restores the process-local ExternalIdentity mock binding. */
class IdentityScope {
public:
    explicit IdentityScope(ExternalIdentity &identity);
    ~IdentityScope();
};
}
