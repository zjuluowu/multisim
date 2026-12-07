/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0.
 */
#ifndef OHOS_TELEPHONY_MULTISIM_ICCID_RECORDS_RUNTIME_H
#define OHOS_TELEPHONY_MULTISIM_ICCID_RECORDS_RUNTIME_H

#include <string>

namespace OHOS::Telephony::MultiSim {
/**
 * @brief Two compatible projections of one raw ICCID.
 *
 * `simFull_` preserves the decoded nibble text including permitted padding;
 * `simDecimal_` retains the identity prefix used by decimal matching.
 */
struct SimIccidRecords {
    std::string simFull_;
    std::string simDecimal_;
};

/**
 * @brief Decodes the card file's nibble representation into full and decimal views.
 * @param[in] raw Hexadecimal representation supplied by the EF read path.
 * @return Both projections; short input is preserved without invented padding.
 */
SimIccidRecords DecodeIccid(const std::string &raw);
/**
 * @brief Checks whether the full view is a decimal identity plus valid `F` padding.
 * @param[in] records Full and decimal projections from `DecodeIccid`.
 * @return `true` only when the decimal prefix is nonempty and the remainder is padding.
 */
bool TrustedIdentity(const SimIccidRecords &records);
} // namespace OHOS::Telephony::MultiSim
#endif
