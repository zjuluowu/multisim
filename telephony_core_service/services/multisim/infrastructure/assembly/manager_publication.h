/*
 * Copyright (c) 2026 multisim contributors.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// PROPOSED: H的发布顺序/对象身份逻辑；不创建生产对象、不执行OnInit、不发布CMI。
#ifndef OHOS_TELEPHONY_MULTISIM_ASSEMBLY_MANAGER_PUBLICATION_H
#define OHOS_TELEPHONY_MULTISIM_ASSEMBLY_MANAGER_PUBLICATION_H

#include <memory>

namespace OHOS::Telephony { class ISimManager; class IEsimManager; }
namespace OHOS::Telephony::MultiSim {
struct SimEsimManagerInitialization { std::shared_ptr<IEsimManager> simManager_; bool simLegacyOnInitResult_; };
struct SimManagerInitialization { std::shared_ptr<ISimManager> simManager_; bool simLegacyOnInitResult_; };
enum class SimPublicationStage { BeforeEsim, EsimInitialized, EsimPublished, SimInitialized, SimPublished };

// 最终SIM侧工厂的私有成员。先原eSIM初始化/宿主发布，再原SIM初始化/宿主发布。
// bool只记录原OnInit返回；原Core不检查它，结构迁移不能据此新增强制失败。
class SimManagerPublicationSequence final {
public:
    explicit SimManagerPublicationSequence(bool hasEsim)
        : simStage_(hasEsim ? SimPublicationStage::BeforeEsim : SimPublicationStage::EsimPublished) {}
    bool RecordEsimInitialization(const SimEsimManagerInitialization &observation)
    {
        if (simStage_ != SimPublicationStage::BeforeEsim || !observation.simManager_) {
            return false;
        }
        simEsim_ = observation;
        simStage_ = SimPublicationStage::EsimInitialized;
        return true;
    }
    bool ConfirmEsimPublished(const std::shared_ptr<IEsimManager> &published)
    {
        if (simStage_ != SimPublicationStage::EsimInitialized || !SameControlBlock(simEsim_.simManager_, published)) {
            return false;
        }
        simStage_ = SimPublicationStage::EsimPublished;
        return true;
    }
    bool RecordSimInitialization(const SimManagerInitialization &observation)
    {
        if (simStage_ != SimPublicationStage::EsimPublished || !observation.simManager_) {
            return false;
        }
        sim_ = observation;
        simStage_ = SimPublicationStage::SimInitialized;
        return true;
    }
    bool ConfirmSimPublished(const std::shared_ptr<ISimManager> &published)
    {
        if (simStage_ != SimPublicationStage::SimInitialized || !SameControlBlock(sim_.simManager_, published)) {
            return false;
        }
        simStage_ = SimPublicationStage::SimPublished;
        return true;
    }
    SimPublicationStage Stage() const { return simStage_; }
    const SimEsimManagerInitialization &Esim() const { return simEsim_; }
    const SimManagerInitialization &Sim() const { return sim_; }
private:
    template<class Manager>
    static bool SameControlBlock(const std::shared_ptr<Manager> &original, const std::shared_ptr<Manager> &published)
    {
        return original && original.get() == published.get() &&
            !original.owner_before(published) && !published.owner_before(original);
    }
    SimPublicationStage simStage_;
    SimEsimManagerInitialization simEsim_ {};
    SimManagerInitialization sim_ {};
};
} // namespace OHOS::Telephony::MultiSim
#endif // OHOS_TELEPHONY_MULTISIM_ASSEMBLY_MANAGER_PUBLICATION_H
