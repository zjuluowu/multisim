#pragma once
#include "primary_environment.h"
namespace Sim028Host {
/**
 * @brief RAII composition of one real Legacy card subgraph for lifetime evidence.
 *
 * Stop unregisters only through public APIs while all owners remain valid. This
 * is deliberately not a substitute Stop implementation for the opaque
 * SimManager graph and must not be used to infer complete device drain.
 */
class OwnedCardGraph {
public:
    std::shared_ptr<SimStateManager> simState_;
    std::shared_ptr<SimFileManager> simFiles_;
    std::shared_ptr<IccFile> simRecords_;
    std::shared_ptr<MockTelRilManager> simRil_;
    bool simStopped_ = false;
    int simSlot_ = 0;
    explicit OwnedCardGraph(const std::shared_ptr<MockTelRilManager> &radio, int slotId = 0)
        : simRil_(radio), simSlot_(slotId)
    {
        simState_ = std::make_shared<SimStateManager>(simRil_); simState_->Init(simSlot_);
        simFiles_ = SimFileManager::CreateInstance(simRil_, simState_); simFiles_->Init(simSlot_);
        simRecords_ = simFiles_->GetIccFile();
    }
    void Stop()
    {
        if (simStopped_) return;
        simStopped_ = true;
        std::cout << "CARD_LIFE before_detach state=" << simState_.get() << " refs=" << simState_.use_count()
            << " files=" << simFiles_.get() << " refs=" << simFiles_.use_count()
            << " records=" << simRecords_.get() << " refs=" << simRecords_.use_count() << '\n';
        if (simRecords_) {
            simRecords_->UnInit();
            simRecords_->UnRegisterCoreNotify(simFiles_, RadioEvent::RADIO_SIM_RECORDS_LOADED);
        }
        simState_->UnRegisterCoreNotify(simFiles_, RadioEvent::RADIO_CARD_TYPE_CHANGE);
        simState_->UnRegisterCoreNotify(simFiles_, RadioEvent::RADIO_SIM_ICCID_LOADED);
        simRil_->UnRegisterCoreNotify(simSlot_, simFiles_, RadioEvent::RADIO_VOICE_TECH_CHANGED);
        simRil_->UnRegisterCoreNotify(simSlot_, simFiles_, RadioEvent::RADIO_ICC_REFRESH);
        std::cout << "CARD_LIFE after_public_detach state_refs=" << simState_.use_count()
            << " files_refs=" << simFiles_.use_count() << " records_refs=" << simRecords_.use_count() << '\n';
        simFiles_.reset(); simRecords_.reset(); simState_.reset(); simRil_.reset();
    }
    ~OwnedCardGraph() { Stop(); }
};
}
