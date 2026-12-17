// SPDX-License-Identifier: Apache-2.0
// Generated Host-only fallback from the current ISimManager.
#pragma once
#include <cstdio>
#include <cstdlib>
#include "i_sim_manager.h"
namespace OHOS::Telephony::MultiSim::Test {
/** @brief Terminates any call to an operation outside this Host replacement slice. */
class UnmigratedSimManager : public ISimManager {
public:
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool OnInit(int32_t slotCount) override
    {
        Reject("OnInit");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t InitTelExtraModule(int32_t slotId) override
    {
        Reject("InitTelExtraModule");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t HasSimCard(int32_t slotId, bool &hasSimCard) override
    {
        Reject("HasSimCard");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimState(int32_t slotId, SimState &simState) override
    {
        Reject("GetSimState");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimIccStatus(int32_t slotId, IccSimStatus &iccStatus) override
    {
        Reject("GetSimIccStatus");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetCardType(int32_t slotId, CardType &cardType) override
    {
        Reject("GetCardType");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetModemInit(int32_t slotId, bool state) override
    {
        Reject("SetModemInit");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnlockPin(int32_t slotId, const std::string &pin, LockStatusResponse &response) override
    {
        Reject("UnlockPin");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnlockPuk(int32_t slotId, const std::string &newPin, const std::string &puk, LockStatusResponse &response)
        override
    {
        Reject("UnlockPuk");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t AlterPin(int32_t slotId, const std::string &newPin, const std::string &oldPin, LockStatusResponse &response)
        override
    {
        Reject("AlterPin");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetLockState(int32_t slotId, const LockInfo &options, LockStatusResponse &response) override
    {
        Reject("SetLockState");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetLockState(int32_t slotId, LockType lockType, LockState &lockState) override
    {
        Reject("GetLockState");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t RefreshSimState(int32_t slotId) override
    {
        Reject("RefreshSimState");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnlockPin2(int32_t slotId, const std::string &pin2, LockStatusResponse &response) override
    {
        Reject("UnlockPin2");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnlockPuk2(int32_t slotId, const std::string &newPin2, const std::string &puk2, LockStatusResponse
        &response) override
    {
        Reject("UnlockPuk2");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t AlterPin2(int32_t slotId, const std::string &newPin2, const std::string &oldPin2, LockStatusResponse
        &response) override
    {
        Reject("AlterPin2");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnlockSimLock(int32_t slotId, const PersoLockInfo &lockInfo, LockStatusResponse &response) override
    {
        Reject("UnlockSimLock");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsSimActive(int32_t slotId) override
    {
        Reject("IsSimActive");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetActiveSim(int32_t slotId, int32_t enable) override
    {
        Reject("SetActiveSim");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetActiveSimSatellite(int32_t slotId, int32_t enable) override
    {
        Reject("SetActiveSimSatellite");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t ResetSimLoadAccount(int32_t slotId) override
    {
        Reject("ResetSimLoadAccount");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimAccountInfo(int32_t slotId, bool denied, IccAccountInfo &info) override
    {
        Reject("GetSimAccountInfo");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetDefaultVoiceSlotId(int32_t slotId) override
    {
        Reject("SetDefaultVoiceSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetDefaultSmsSlotId(int32_t slotId) override
    {
        Reject("SetDefaultSmsSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetDefaultCellularDataSlotId(int32_t slotId) override
    {
        Reject("SetDefaultCellularDataSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetPrimarySlotId(int32_t slotId, bool isUserSet) override
    {
        Reject("SetPrimarySlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetShowNumber(int32_t slotId, const std::u16string &number) override
    {
        Reject("SetShowNumber");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetShowName(int32_t slotId, const std::u16string &name) override
    {
        Reject("SetShowName");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultVoiceSlotId() override
    {
        Reject("GetDefaultVoiceSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultVoiceSimId(int32_t &simId) override
    {
        Reject("GetDefaultVoiceSimId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultSmsSlotId() override
    {
        Reject("GetDefaultSmsSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultSmsSimId(int32_t &simId) override
    {
        Reject("GetDefaultSmsSimId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultCellularDataSlotId() override
    {
        Reject("GetDefaultCellularDataSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultCellularDataSimId(int32_t &simId) override
    {
        Reject("GetDefaultCellularDataSimId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t RegisterSimAccountCallback(const int32_t tokenId, const sptr<SimAccountCallback> &callback) override
    {
        Reject("RegisterSimAccountCallback");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UnregisterSimAccountCallback(const sptr<SimAccountCallback> &callback) override
    {
        Reject("UnregisterSimAccountCallback");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetPrimarySlotId(int32_t &slotId) override
    {
        Reject("GetPrimarySlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetShowNumber(int32_t slotId, std::u16string &showNumber) override
    {
        Reject("GetShowNumber");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetShowName(int32_t slotId, std::u16string &showName) override
    {
        Reject("GetShowName");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetActiveSimAccountInfoList(bool denied, std::vector<IccAccountInfo> &iccAccountInfoList) override
    {
        Reject("GetActiveSimAccountInfoList");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetOperatorConfigs(int slotId, OperatorConfig &poc) override
    {
        Reject("GetOperatorConfigs");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateOperatorConfigs(int32_t slotId) override
    {
        Reject("UpdateOperatorConfigs");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t HasOperatorPrivileges(const int32_t slotId, bool &hasOperatorPrivileges) override
    {
        Reject("HasOperatorPrivileges");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SimAuthentication(int32_t slotId, AuthType authType, const std::string &authData, SimAuthenticationResponse
        &response) override
    {
        Reject("SimAuthentication");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetRadioProtocolTech(int32_t slotId) override
    {
        Reject("GetRadioProtocolTech");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void GetRadioProtocol(int32_t slotId) override
    {
        Reject("GetRadioProtocol");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetRadioProtocolSlotIdByModemId(int32_t modemId) override
    {
        Reject("GetRadioProtocolSlotIdByModemId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDsdsMode(int32_t &dsdsMode) override
    {
        Reject("GetDsdsMode");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetDsdsMode(int32_t dsdsMode) override
    {
        Reject("SetDsdsMode");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SendSimMatchedOperatorInfo(int32_t slotId, int32_t state, const std::string &operName, const std::string
        &operKey) override
    {
        Reject("SendSimMatchedOperatorInfo");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SendEnvelopeCmd(int32_t slotId, const std::string &cmd) override
    {
        Reject("SendEnvelopeCmd");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SendTerminalResponseCmd(int32_t slotId, const std::string &cmd) override
    {
        Reject("SendTerminalResponseCmd");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SendCallSetupRequestResult(int32_t slotId, bool accept) override
    {
        Reject("SendCallSetupRequestResult");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimOperatorNumeric(int32_t slotId, std::u16string &operatorNumeric) override
    {
        Reject("GetSimOperatorNumeric");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetISOCountryCodeForSim(int32_t slotId, std::u16string &countryCode) override
    {
        Reject("GetISOCountryCodeForSim");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimSpn(int32_t slotId, std::u16string &spn) override
    {
        Reject("GetSimSpn");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimIccId(int32_t slotId, std::u16string &iccId) override
    {
        Reject("GetSimIccId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetIMSI(int32_t slotId, std::u16string &imsi) override
    {
        Reject("GetIMSI");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSpdiPlmns(int32_t slotId, std::set<std::string> &spdiPlmns) override
    {
        Reject("GetSpdiPlmns");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetEhPlmns(int32_t slotId, std::set<std::string> &ehPlmns) override
    {
        Reject("GetEhPlmns");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::u16string GetLocaleFromDefaultSim(int32_t slotId) override
    {
        Reject("GetLocaleFromDefaultSim");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSlotId(int32_t simId) override
    {
        Reject("GetSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimId(int32_t slotId) override
    {
        Reject("GetSimId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimGid1(int32_t slotId, std::u16string &gid1) override
    {
        Reject("GetSimGid1");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::u16string GetSimGid2(int32_t slotId) override
    {
        Reject("GetSimGid2");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetOpName(int32_t slotId, std::u16string &opname) override
    {
        Reject("GetOpName");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetOpKey(int32_t slotId, std::u16string &opkey) override
    {
        Reject("GetOpKey");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetOpKeyExt(int32_t slotId, std::u16string &opkeyExt) override
    {
        Reject("GetOpKeyExt");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimTelephoneNumber(int32_t slotId, std::u16string &telephoneNumber) override
    {
        Reject("GetSimTelephoneNumber");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::u16string GetSimTeleNumberIdentifier(const int32_t slotId) override
    {
        Reject("GetSimTeleNumberIdentifier");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetVoiceMailIdentifier(int32_t slotId, std::u16string &voiceMailIdentifier) override
    {
        Reject("GetVoiceMailIdentifier");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetVoiceMailNumber(int32_t slotId, std::u16string &voiceMailNumber) override
    {
        Reject("GetVoiceMailNumber");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetVoiceMailCount(int32_t slotId, int32_t &voiceMailCount) override
    {
        Reject("GetVoiceMailCount");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetVoiceMailCount(int32_t slotId, int32_t voiceMailCount) override
    {
        Reject("SetVoiceMailCount");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetVoiceCallForwarding(int32_t slotId, bool enable, const std::string &number) override
    {
        Reject("SetVoiceCallForwarding");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::u16string GetSimIst(int32_t slotId) override
    {
        Reject("GetSimIst");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int ObtainSpnCondition(int32_t slotId, bool roaming, std::string operatorNum) override
    {
        Reject("ObtainSpnCondition");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetVoiceMailInfo(int32_t slotId, const std::u16string &mailName, const std::u16string &mailNumber) override
    {
        Reject("SetVoiceMailInfo");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::u16string GetSimEons(int32_t slotId, const std::string &plmn, int32_t lac, bool longNameRequired) override
    {
        Reject("GetSimEons");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t IsCTSimCard(int32_t slotId, bool &isCTSimCard) override
    {
        Reject("IsCTSimCard");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t AddSmsToIcc(int32_t slotId, int status, std::string &pdu, std::string &smsc) override
    {
        Reject("AddSmsToIcc");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateSmsIcc(int32_t slotId, int index, int status, std::string &pduData, std::string &smsc) override
    {
        Reject("UpdateSmsIcc");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t DelSmsIcc(int32_t slotId, int index) override
    {
        Reject("DelSmsIcc");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::vector<std::string> ObtainAllSmsOfIcc(int32_t slotId) override
    {
        Reject("ObtainAllSmsOfIcc");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t QueryIccDiallingNumbers(int slotId, int type, std::vector<std::shared_ptr<DiallingNumbersInfo>> &result)
        override
    {
        Reject("QueryIccDiallingNumbers");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t AddIccDiallingNumbers(int slotId, int type, const std::shared_ptr<DiallingNumbersInfo> &diallingNumber)
        override
    {
        Reject("AddIccDiallingNumbers");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t DelIccDiallingNumbers(int slotId, int type, const std::shared_ptr<DiallingNumbersInfo> &diallingNumber)
        override
    {
        Reject("DelIccDiallingNumbers");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateIccDiallingNumbers(int slotId, int type, const std::shared_ptr<DiallingNumbersInfo> &diallingNumber)
        override
    {
        Reject("UpdateIccDiallingNumbers");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void RegisterCoreNotify(int32_t slotId, const HANDLE &handler, int what) override
    {
        Reject("RegisterCoreNotify");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void UnRegisterCoreNotify(int32_t slotId, const HANDLE &observerCallBack, int what) override
    {
        Reject("UnRegisterCoreNotify");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SaveImsSwitch(int32_t slotId, int32_t imsSwitchValue) override
    {
        Reject("SaveImsSwitch");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t QueryImsSwitch(int32_t slotId, int32_t &imsSwitchValue) override
    {
        Reject("QueryImsSwitch");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsSetActiveSimInProgress(int32_t slotId) override
    {
        Reject("IsSetActiveSimInProgress");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsSetPrimarySlotIdInProgress() override
    {
        Reject("IsSetPrimarySlotIdInProgress");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimIO(int32_t slotId, int32_t command, int32_t fileId, const std::string &data, const std::string &path,
        SimAuthenticationResponse &response) override
    {
        Reject("GetSimIO");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SavePrimarySlotId(int32_t slotId) override
    {
        Reject("SavePrimarySlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsDataShareError() override
    {
        Reject("IsDataShareError");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void ResetDataShareError() override
    {
        Reject("ResetDataShareError");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void UpdateImsCapFromChip(int32_t slotId, const ImsCapFromChip &imsCapFromChip) override
    {
        Reject("UpdateImsCapFromChip");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetDefaultMainSlotByIccId() override
    {
        Reject("GetDefaultMainSlotByIccId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetAllSimAccountInfoList(bool denied, std::vector<IccAccountInfo> &iccAccountInfoList) override
    {
        Reject("GetAllSimAccountInfoList");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetSimLabel(int32_t slotId, SimLabel &simLabel) override
    {
        Reject("GetSimLabel");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetSimLabelIndex(int32_t simId, int32_t simLabelIndex) override
    {
        Reject("SetSimLabelIndex");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetSimLabelIndexByIccId(const std::string &iccId, int32_t labelIndex) override
    {
        Reject("SetSimLabelIndexByIccId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t NotifySimSlotsMapping(int32_t slotId) override
    {
        Reject("NotifySimSlotsMapping");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t InsertEsimData(const std::string &iccId, int32_t esimLabel, const std::string &operatorName) override
    {
        Reject("InsertEsimData");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsEsim(int32_t slotId) override
    {
        Reject("IsEsim");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t ClearSimLabel(SimType simType) override
    {
        Reject("ClearSimLabel");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateSimPresent(int32_t slotId, bool isShowPresent) override
    {
        Reject("UpdateSimPresent");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateEsimOpName(const std::string &iccId, const std::string &operatorName) override
    {
        Reject("UpdateEsimOpName");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void CheckIfNeedSwitchMainSlotId(bool isUserSet) override
    {
        Reject("CheckIfNeedSwitchMainSlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetIccCardState(int32_t slotId, int32_t simStatus) override
    {
        Reject("SetIccCardState");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SetTargetPrimarySlotId(bool isDualCard, int32_t primarySlotId) override
    {
        Reject("SetTargetPrimarySlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    bool IsModemInitDone(int32_t slotId) override
    {
        Reject("IsModemInitDone");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetMaxSimCount() override
    {
        Reject("GetMaxSimCount");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetRealSimCount() override
    {
        Reject("GetRealSimCount");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void SetMatchSimStateTracker(int8_t matchSimStateTracker, int32_t slotId) override
    {
        Reject("SetMatchSimStateTracker");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SwapM0M2SimCards(int32_t slotId) override
    {
        Reject("SwapM0M2SimCards");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    std::string GetOverseasCarrierBySimInfo(const SimCardInfo &simCardInfo) override
    {
        Reject("GetOverseasCarrierBySimInfo");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t SaveCardFileDetectData(const CardFileDetectData &data) override
    {
        Reject("SaveCardFileDetectData");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t GetAllSimCardInfo(std::vector<SimCardInfo> &results) override
    {
        Reject("GetAllSimCardInfo");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    void SetSpecifiedIccidBySlotId(int32_t slotId, std::string &iccid) override
    {
        Reject("SetSpecifiedIccidBySlotId");
    }
    /** @brief Rejects the unmapped call without changing caller outputs. */
    int32_t UpdateDBActiveByIccId(const std::string iccId, int32_t enable) override
    {
        Reject("UpdateDBActiveByIccId");
    }
private:
    /** @brief Writes the unmapped method before aborting.
     * @param[in] method Method name from the current interface.
     */
    [[noreturn]] static void Reject(const char *method)
    {
        std::fprintf(stderr, "Unmigrated ISimManager method: %s\n", method);
        std::abort();
    }
};
}
