# MultiSIM C++ 审计资产与覆盖索引

基线 `968eaf09decc9b2cc07e3a3e9bdff105729b3251`。根路径为 `telephony_core_service/services/multisim/`。清单先于问题分类建立。各项的 Git blob 与基线一致。[审计报告](MultiSIM%20全仓%20C%2B%2B%20编码规范符合性审计报告.md) · [问题清单](MultiSIM%20全仓编码规范问题明细与整改任务清单.md)

## 计数口径

- C++ 文件由 `git ls-tree -r` 跟踪路径确定。Target 指五个业务目录下的源码。测试包括活动测试、框架、替身、探针以及 `test/docs` 中归档或证据程序。另统计 `BUILD.gn`、`BUILDCONFIG.gn`、`.gni` 和 dotfile。仓库根导航和 `tools/check_sim_refactor_recovery.py` 是支撑入口，无 C++ 资产。其他测试日志、数据和配置不计入代码分母。
- 物理行含空行与注释。代码行为词法近似，剔除空行和纯注释行，保留预处理与混合代码行。符号用 Tree-sitter 0.25.2 与 tree-sitter-cpp 0.23.4 统计，类型计具名或匿名 class、struct、union 定义，接口类计包含纯虚声明的类型，函数计有函数体的语法节点，头声明不含已计入的定义。GoogleTest 是宏调用单独计数，有可能与函数体节点重叠。数字按源码出现次数统计，含测试替身、平台头或归档副本，未对模板实例、链接符号或跨文件声明去重。
- 语法树未展开预处理。厂商/平台宏密集的测试头出现解析恢复节点，因此头声明和定义是可重复取得的源码计数。语义标签、可达性、实际运行用例和 ABI 不能由这些数字推导。

## C++ 资产

| 分组 | CPP | H | 物理行 | 代码行≈ | 类/结构体/联合体 | 抽象端口类 | 函数体≈ | 头声明≈ | 测试宏 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| account | 11 | 22 | 3938 | 2997 | 88 | 12 | 165 | 187 | 0 |
| role_assignment | 4 | 15 | 3743 | 3160 | 65 | 10 | 156 | 135 | 0 |
| card | 10 | 15 | 2235 | 1687 | 48 | 5 | 94 | 118 | 0 |
| device | 2 | 2 | 1314 | 1187 | 17 | 0 | 57 | 47 | 0 |
| infrastructure | 10 | 18 | 2965 | 2235 | 66 | 13 | 177 | 185 | 0 |
| Target 合计 | 37 | 72 | 14195 | 11266 | 284 | 40 | 649 | 672 | 0 |
| test/cases/Common | 11 | 0 | 943 | 911 | 2 | 0 | 48 | 0 | 41 |
| test/cases/architecture | 5 | 0 | 921 | 808 | 4 | 0 | 40 | 0 | 0 |
| test/cases/internal | 14 | 1 | 2750 | 2618 | 19 | 0 | 136 | 0 | 110 |
| test/cases/shared | 0 | 12 | 588 | 480 | 7 | 0 | 18 | 0 | 0 |
| test/cases/target | 10 | 2 | 15320 | 10408 | 74 | 3 | 570 | 8 | 287 |
| test/framework/internal/common | 3 | 10 | 565 | 535 | 16 | 0 | 81 | 29 | 2 |
| test/framework/internal/device | 1 | 0 | 491 | 486 | 4 | 1 | 33 | 0 | 0 |
| test/framework/internal/host | 21 | 92 | 12901 | 9525 | 159 | 13 | 674 | 636 | 0 |
| test/framework/public | 0 | 2 | 173 | 160 | 6 | 0 | 3 | 71 | 0 |
| 活动测试小计 | 65 | 119 | 34652 | 25931 | 291 | 17 | 1603 | 744 | 440 |
| 归档/证据 C++ 小计 | 8 | 9 | 2940 | 2755 | 44 | 4 | 283 | 52 | 0 |
| 测试总计 | 73 | 128 | 37592 | 28686 | 335 | 21 | 1886 | 796 | 440 |

## 接口与构建资产

Target 架构 GN 的 25 个 `source_set`、1 个聚合 `group` 在模块根声明。架构测试另有 1 个入口 `group`，实际 `gn desc` 共返回 27 个节点。根配置和工具链按 GN 元数据另计。按源码归属统计下表，跨目录目标可能多次计入。文件是否出现在 `public` 由逻辑 target 的实际 GN 描述确定。所有 72 个 Target 头均至少在一个内部 target 的 `public` 中，受 `visibility`、`testonly` 和构建上下文限制。

头文件声明的语法级分类中，Target 有 578 个 public 成员声明、80 个非 public 成员声明和 14 个非成员声明。活动测试分别为 469、31 和 244。该分布只统计没有函数体的头声明，public 成员也不等同于产品公共 API。测试稳定入口是 `framework/sim_test.h`、`framework/sim_protocol_test.h`，承载共同业务场景与协议控制。正式产品仍使用部件 Legacy 链路。

| 一级业务目录 | 实际来源目标数 | GN target |
| --- | --- | --- |
| account | 6 | topology_adapters、topology_cases、topology_contracts、topology_domain、topology_protocols、topology_types |
| role_assignment | 6 | assignment_adapters、assignment_cases、assignment_contracts、assignment_domain、assignment_protocols、assignment_types |
| card | 5 | compatibility_core、runtime_cases、runtime_contracts、runtime_core、runtime_mechanisms |
| device | 1 | runtime_mechanisms |
| infrastructure | 9 | assembly_contracts、assembly_core、compatibility_contracts、compatibility_core、readonly_query、repository_exports、request_mechanism、request_protocol、sim_values |

| GN 入口 | 文件/目标证据 |
| --- | --- |
| Target 根 | 1 个 GN 文件，25 个 source_set 和 1 个聚合 group。 |
| 活动测试 | 11 个 GN/GNI/dotfile。Host 测试 BUILD 声明 32 个普通编译目标，单独的架构检查入口有 1 个 group。原生测试入口源码中有 2 个直接 unittest、6 个同模板展开的组件 unittest、1 个 vendor 替身库。本次未生成产品 GN 图。 |
| 历史测试 | 13 个独立归档 GN 输入，其中包含 11 个静态库和 3 个 group 声明。保留历史参考属性，本轮未构建或修改。 |
| 部件交叉证据 | 只读参照部件 `BUILD.gn`、`sim_target_sources.gni` 与 Legacy 源位置来划清 Target Host 与部件产品的执行边界。 |

## 逐文件覆盖清单

以下路径覆盖 310 个源码文件和 25 个构建输入。各 C++ 文件均进入结构索引，结合模块职责和实际调用点作主题检审。列中为结构统计，不是逐文件 PASS 标签。具体确认到的语义偏差与需后续审查的维度见报告和清单。

### account

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [account/account_registry.cpp](../../../services/multisim/account/account_registry.cpp) | 614 | 566 | 0 | 21 | 0 | topology_domain |
| [account/account_registry.h](../../../services/multisim/account/account_registry.h) | 149 | 123 | 11 | 2 | 18 | topology_domain |
| [account/account_role_planning_port.h](../../../services/multisim/account/account_role_planning_port.h) | 43 | 19 | 1 | 1 | 7 | topology_contracts |
| [account/account_store.h](../../../services/multisim/account/account_store.h) | 140 | 117 | 14 | 12 | 9 | topology_contracts |
| [account/account_store_adapter.cpp](../../../services/multisim/account/account_store_adapter.cpp) | 103 | 59 | 0 | 15 | 0 | topology_adapters |
| [account/account_store_adapter.h](../../../services/multisim/account/account_store_adapter.h) | 93 | 67 | 3 | 8 | 21 | topology_adapters |
| [account/account_types.h](../../../services/multisim/account/account_types.h) | 56 | 35 | 3 | 1 | 0 | topology_types |
| [account/activation/activate_sim_use_case.cpp](../../../services/multisim/account/activation/activate_sim_use_case.cpp) | 55 | 10 | 0 | 2 | 0 | topology_cases |
| [account/activation/activate_sim_use_case.h](../../../services/multisim/account/activation/activate_sim_use_case.h) | 48 | 25 | 1 | 0 | 5 | topology_cases |
| [account/activation/activation_assignment_port.h](../../../services/multisim/account/activation/activation_assignment_port.h) | 42 | 19 | 1 | 0 | 7 | topology_contracts |
| [account/activation/activation_hook_adapter.h](../../../services/multisim/account/activation/activation_hook_adapter.h) | 35 | 11 | 1 | 0 | 2 | topology_adapters |
| [account/activation/activation_progress.cpp](../../../services/multisim/account/activation/activation_progress.cpp) | 85 | 61 | 0 | 5 | 0 | topology_protocols |
| [account/activation/activation_progress.h](../../../services/multisim/account/activation/activation_progress.h) | 51 | 29 | 2 | 1 | 4 | topology_protocols |
| [account/activation/activation_runtime_port.h](../../../services/multisim/account/activation/activation_runtime_port.h) | 49 | 24 | 5 | 0 | 7 | topology_contracts |
| [account/binding_index.cpp](../../../services/multisim/account/binding_index.cpp) | 142 | 111 | 0 | 13 | 0 | topology_domain |
| [account/binding_index.h](../../../services/multisim/account/binding_index.h) | 58 | 35 | 2 | 0 | 13 | topology_domain |
| [account/discovery/card_observation_port.h](../../../services/multisim/account/discovery/card_observation_port.h) | 39 | 16 | 1 | 0 | 7 | topology_contracts |
| [account/discovery/discovery_observation_ledger.cpp](../../../services/multisim/account/discovery/discovery_observation_ledger.cpp) | 198 | 170 | 0 | 13 | 0 | topology_protocols |
| [account/discovery/discovery_observation_ledger.h](../../../services/multisim/account/discovery/discovery_observation_ledger.h) | 72 | 50 | 4 | 2 | 12 | topology_protocols |
| [account/legacy_entry.h](../../../services/multisim/account/legacy_entry.h) | 33 | 10 | 0 | 0 | 1 | topology_contracts |
| [account/number/number_query_host_port.h](../../../services/multisim/account/number/number_query_host_port.h) | 43 | 20 | 3 | 0 | 2 | topology_contracts |
| [account/number/set_show_number_use_case.cpp](../../../services/multisim/account/number/set_show_number_use_case.cpp) | 97 | 75 | 0 | 4 | 0 | topology_cases |
| [account/number/set_show_number_use_case.h](../../../services/multisim/account/number/set_show_number_use_case.h) | 58 | 31 | 2 | 0 | 4 | topology_cases |
| [account/number/show_number_completion_port.h](../../../services/multisim/account/number/show_number_completion_port.h) | 40 | 18 | 2 | 0 | 2 | topology_contracts |
| [account/number/show_number_plan.cpp](../../../services/multisim/account/number/show_number_plan.cpp) | 27 | 8 | 0 | 1 | 0 | topology_protocols |
| [account/number/show_number_plan.h](../../../services/multisim/account/number/show_number_plan.h) | 36 | 13 | 1 | 0 | 1 | topology_protocols |
| [account/number/show_number_query.cpp](../../../services/multisim/account/number/show_number_query.cpp) | 60 | 40 | 0 | 3 | 0 | topology_cases |
| [account/number/show_number_query.h](../../../services/multisim/account/number/show_number_query.h) | 41 | 19 | 1 | 0 | 3 | topology_cases |
| [account/number/show_number_runtime_port.h](../../../services/multisim/account/number/show_number_runtime_port.h) | 62 | 37 | 5 | 0 | 6 | topology_contracts |
| [account/topology_metadata.cpp](../../../services/multisim/account/topology_metadata.cpp) | 352 | 312 | 0 | 19 | 0 | topology_cases |
| [account/topology_requests.h](../../../services/multisim/account/topology_requests.h) | 137 | 115 | 16 | 4 | 0 | topology_contracts |
| [account/topology_service.cpp](../../../services/multisim/account/topology_service.cpp) | 688 | 587 | 0 | 37 | 0 | topology_cases |
| [account/topology_service.h](../../../services/multisim/account/topology_service.h) | 192 | 165 | 9 | 1 | 56 | topology_cases |

### role_assignment

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [role_assignment/account_role_protocol.h](../../../services/multisim/role_assignment/account_role_protocol.h) | 231 | 211 | 4 | 19 | 0 | assignment_protocols |
| [role_assignment/assignment_aggregate.cpp](../../../services/multisim/role_assignment/assignment_aggregate.cpp) | 135 | 105 | 0 | 12 | 0 | assignment_domain |
| [role_assignment/assignment_aggregate.h](../../../services/multisim/role_assignment/assignment_aggregate.h) | 89 | 67 | 2 | 4 | 12 | assignment_domain |
| [role_assignment/assignment_output_adapter.h](../../../services/multisim/role_assignment/assignment_output_adapter.h) | 38 | 13 | 1 | 0 | 4 | assignment_adapters |
| [role_assignment/assignment_requests.h](../../../services/multisim/role_assignment/assignment_requests.h) | 155 | 134 | 16 | 6 | 0 | assignment_contracts |
| [role_assignment/assignment_service.cpp](../../../services/multisim/role_assignment/assignment_service.cpp) | 2014 | 1855 | 0 | 74 | 0 | assignment_cases |
| [role_assignment/assignment_service.h](../../../services/multisim/role_assignment/assignment_service.h) | 237 | 212 | 8 | 1 | 65 | assignment_cases |
| [role_assignment/assignment_store.h](../../../services/multisim/role_assignment/assignment_store.h) | 100 | 77 | 10 | 12 | 7 | assignment_contracts |
| [role_assignment/assignment_store_adapter.cpp](../../../services/multisim/role_assignment/assignment_store_adapter.cpp) | 185 | 155 | 0 | 14 | 0 | assignment_adapters |
| [role_assignment/assignment_store_adapter.h](../../../services/multisim/role_assignment/assignment_store_adapter.h) | 77 | 54 | 3 | 5 | 19 | assignment_adapters |
| [role_assignment/assignment_types.h](../../../services/multisim/role_assignment/assignment_types.h) | 27 | 6 | 0 | 0 | 0 | assignment_types |
| [role_assignment/legacy_entry.h](../../../services/multisim/role_assignment/legacy_entry.h) | 33 | 11 | 0 | 0 | 3 | assignment_contracts |
| [role_assignment/primary/primary_execution.h](../../../services/multisim/role_assignment/primary/primary_execution.h) | 37 | 19 | 1 | 0 | 0 | assignment_types |
| [role_assignment/primary/primary_switch_plan.cpp](../../../services/multisim/role_assignment/primary/primary_switch_plan.cpp) | 51 | 33 | 0 | 1 | 0 | assignment_protocols |
| [role_assignment/primary/primary_switch_plan.h](../../../services/multisim/role_assignment/primary/primary_switch_plan.h) | 45 | 26 | 1 | 0 | 1 | assignment_protocols |
| [role_assignment/primary/primary_topology_port.h](../../../services/multisim/role_assignment/primary/primary_topology_port.h) | 41 | 18 | 2 | 1 | 3 | assignment_contracts |
| [role_assignment/primary/radio_execution_port.h](../../../services/multisim/role_assignment/primary/radio_execution_port.h) | 179 | 140 | 15 | 7 | 19 | assignment_contracts |
| [role_assignment/profile_preference_port.h](../../../services/multisim/role_assignment/profile_preference_port.h) | 33 | 11 | 1 | 0 | 2 | assignment_contracts |
| [role_assignment/role_selection.h](../../../services/multisim/role_assignment/role_selection.h) | 36 | 13 | 1 | 0 | 0 | assignment_domain |

### card

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [card/esim/legacy_profile_result.h](../../../services/multisim/card/esim/legacy_profile_result.h) | 28 | 11 | 0 | 1 | 0 | compatibility_core |
| [card/esim/local_card_requests.cpp](../../../services/multisim/card/esim/local_card_requests.cpp) | 49 | 15 | 0 | 2 | 0 | runtime_cases |
| [card/esim/local_card_requests.h](../../../services/multisim/card/esim/local_card_requests.h) | 57 | 29 | 2 | 0 | 10 | runtime_contracts |
| [card/esim/profile_requests.h](../../../services/multisim/card/esim/profile_requests.h) | 51 | 29 | 5 | 0 | 0 | runtime_contracts |
| [card/records/ef_records_runtime.cpp](../../../services/multisim/card/records/ef_records_runtime.cpp) | 276 | 242 | 1 | 17 | 0 | runtime_core |
| [card/records/ef_records_runtime.h](../../../services/multisim/card/records/ef_records_runtime.h) | 79 | 67 | 5 | 0 | 17 | runtime_core |
| [card/records/ef_requests.h](../../../services/multisim/card/records/ef_requests.h) | 29 | 8 | 1 | 0 | 0 | runtime_contracts |
| [card/records/iccid_records_runtime.cpp](../../../services/multisim/card/records/iccid_records_runtime.cpp) | 41 | 34 | 0 | 2 | 0 | runtime_core |
| [card/records/iccid_records_runtime.h](../../../services/multisim/card/records/iccid_records_runtime.h) | 19 | 12 | 1 | 0 | 2 | runtime_core |
| [card/records/load_session.cpp](../../../services/multisim/card/records/load_session.cpp) | 62 | 39 | 0 | 4 | 0 | runtime_mechanisms |
| [card/records/load_session.h](../../../services/multisim/card/records/load_session.h) | 61 | 36 | 3 | 0 | 4 | runtime_mechanisms |
| [card/runtime/card_command_transport.cpp](../../../services/multisim/card/runtime/card_command_transport.cpp) | 238 | 217 | 0 | 10 | 0 | runtime_core |
| [card/runtime/card_command_transport.h](../../../services/multisim/card/runtime/card_command_transport.h) | 102 | 89 | 7 | 1 | 10 | runtime_core |
| [card/runtime/card_observation_runtime.cpp](../../../services/multisim/card/runtime/card_observation_runtime.cpp) | 152 | 132 | 0 | 14 | 0 | runtime_core |
| [card/runtime/card_observation_runtime.h](../../../services/multisim/card/runtime/card_observation_runtime.h) | 46 | 38 | 1 | 0 | 14 | runtime_core |
| [card/runtime/card_runtime.cpp](../../../services/multisim/card/runtime/card_runtime.cpp) | 105 | 38 | 0 | 5 | 0 | runtime_core |
| [card/runtime/card_runtime.h](../../../services/multisim/card/runtime/card_runtime.h) | 111 | 78 | 4 | 0 | 20 | runtime_core |
| [card/runtime/msisdn_runtime.cpp](../../../services/multisim/card/runtime/msisdn_runtime.cpp) | 49 | 41 | 0 | 3 | 0 | runtime_core |
| [card/runtime/msisdn_runtime.h](../../../services/multisim/card/runtime/msisdn_runtime.h) | 43 | 30 | 2 | 1 | 8 | runtime_core |
| [card/runtime/result_sinks.h](../../../services/multisim/card/runtime/result_sinks.h) | 47 | 29 | 1 | 3 | 0 | runtime_core |
| [card/security/pin_requests.h](../../../services/multisim/card/security/pin_requests.h) | 44 | 23 | 3 | 1 | 4 | runtime_contracts |
| [card/security/pin_unlock_runtime.cpp](../../../services/multisim/card/security/pin_unlock_runtime.cpp) | 86 | 76 | 0 | 4 | 0 | runtime_core |
| [card/security/pin_unlock_runtime.h](../../../services/multisim/card/security/pin_unlock_runtime.h) | 47 | 37 | 3 | 0 | 9 | runtime_core |
| [card/state/session_registry.cpp](../../../services/multisim/card/state/session_registry.cpp) | 280 | 242 | 0 | 23 | 0 | runtime_mechanisms |
| [card/state/session_registry.h](../../../services/multisim/card/state/session_registry.h) | 133 | 95 | 9 | 3 | 20 | runtime_mechanisms |

### device

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [device/resource/resource_barrier.cpp](../../../services/multisim/device/resource/resource_barrier.cpp) | 213 | 184 | 0 | 12 | 0 | runtime_mechanisms |
| [device/resource/resource_barrier.h](../../../services/multisim/device/resource/resource_barrier.h) | 96 | 71 | 7 | 2 | 11 | runtime_mechanisms |
| [device/resource/resource_radio_runtime.cpp](../../../services/multisim/device/resource/resource_radio_runtime.cpp) | 838 | 778 | 0 | 39 | 0 | runtime_mechanisms |
| [device/resource/resource_radio_runtime.h](../../../services/multisim/device/resource/resource_radio_runtime.h) | 167 | 154 | 10 | 4 | 36 | runtime_mechanisms |

### infrastructure

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [infrastructure/assembly/exports/sim_host_ports.h](../../../services/multisim/infrastructure/assembly/exports/sim_host_ports.h) | 21 | 4 | 0 | 0 | 0 | repository_exports |
| [infrastructure/assembly/exports/sim_module_factory.h](../../../services/multisim/infrastructure/assembly/exports/sim_module_factory.h) | 21 | 4 | 0 | 0 | 0 | repository_exports |
| [infrastructure/assembly/host_ports.h](../../../services/multisim/infrastructure/assembly/host_ports.h) | 48 | 21 | 2 | 0 | 3 | assembly_contracts |
| [infrastructure/assembly/manager_publication.h](../../../services/multisim/infrastructure/assembly/manager_publication.h) | 82 | 62 | 3 | 9 | 0 | assembly_contracts |
| [infrastructure/assembly/primary_host_lifecycle.cpp](../../../services/multisim/infrastructure/assembly/primary_host_lifecycle.cpp) | 147 | 132 | 0 | 5 | 0 | assembly_core |
| [infrastructure/assembly/primary_host_lifecycle.h](../../../services/multisim/infrastructure/assembly/primary_host_lifecycle.h) | 51 | 41 | 3 | 0 | 5 | assembly_core |
| [infrastructure/assembly/sim_module.h](../../../services/multisim/infrastructure/assembly/sim_module.h) | 208 | 179 | 5 | 4 | 79 | assembly_core |
| [infrastructure/assembly/sim_module_factory.cpp](../../../services/multisim/infrastructure/assembly/sim_module_factory.cpp) | 825 | 727 | 0 | 79 | 0 | assembly_core |
| [infrastructure/assembly/sim_module_factory.h](../../../services/multisim/infrastructure/assembly/sim_module_factory.h) | 88 | 52 | 5 | 4 | 6 | assembly_contracts |
| [infrastructure/assembly/slot_catalog.cpp](../../../services/multisim/infrastructure/assembly/slot_catalog.cpp) | 35 | 15 | 0 | 2 | 0 | sim_values |
| [infrastructure/assembly/slot_catalog.h](../../../services/multisim/infrastructure/assembly/slot_catalog.h) | 59 | 35 | 3 | 2 | 2 | sim_values |
| [infrastructure/compatibility/api/legacy_account_entry.cpp](../../../services/multisim/infrastructure/compatibility/api/legacy_account_entry.cpp) | 120 | 94 | 0 | 9 | 0 | compatibility_core |
| [infrastructure/compatibility/api/legacy_boundary_ports.h](../../../services/multisim/infrastructure/compatibility/api/legacy_boundary_ports.h) | 105 | 77 | 10 | 2 | 34 | compatibility_contracts |
| [infrastructure/compatibility/api/legacy_primary_entry.cpp](../../../services/multisim/infrastructure/compatibility/api/legacy_primary_entry.cpp) | 100 | 86 | 0 | 3 | 0 | compatibility_core |
| [infrastructure/compatibility/api/legacy_sim_facade.cpp](../../../services/multisim/infrastructure/compatibility/api/legacy_sim_facade.cpp) | 66 | 27 | 0 | 4 | 0 | compatibility_core |
| [infrastructure/compatibility/api/legacy_sim_facade.h](../../../services/multisim/infrastructure/compatibility/api/legacy_sim_facade.h) | 90 | 67 | 2 | 0 | 19 | compatibility_core |
| [infrastructure/compatibility/api/real_sim_count_query.cpp](../../../services/multisim/infrastructure/compatibility/api/real_sim_count_query.cpp) | 30 | 13 | 0 | 2 | 0 | readonly_query |
| [infrastructure/compatibility/api/real_sim_count_query.h](../../../services/multisim/infrastructure/compatibility/api/real_sim_count_query.h) | 42 | 19 | 2 | 1 | 4 | readonly_query |
| [infrastructure/compatibility/events/completion_cell.h](../../../services/multisim/infrastructure/compatibility/events/completion_cell.h) | 51 | 30 | 1 | 4 | 0 | compatibility_core |
| [infrastructure/compatibility/events/legacy_completion.cpp](../../../services/multisim/infrastructure/compatibility/events/legacy_completion.cpp) | 165 | 133 | 0 | 10 | 0 | compatibility_core |
| [infrastructure/compatibility/events/legacy_completion.h](../../../services/multisim/infrastructure/compatibility/events/legacy_completion.h) | 65 | 43 | 2 | 2 | 10 | compatibility_core |
| [infrastructure/compatibility/events/legacy_output_adapter.cpp](../../../services/multisim/infrastructure/compatibility/events/legacy_output_adapter.cpp) | 32 | 3 | 0 | 0 | 0 | compatibility_core |
| [infrastructure/compatibility/events/legacy_output_adapter.h](../../../services/multisim/infrastructure/compatibility/events/legacy_output_adapter.h) | 39 | 18 | 1 | 1 | 3 | compatibility_core |
| [infrastructure/request/request_context.h](../../../services/multisim/infrastructure/request/request_context.h) | 69 | 45 | 10 | 1 | 2 | request_protocol |
| [infrastructure/request/request_ref.h](../../../services/multisim/infrastructure/request/request_ref.h) | 59 | 38 | 3 | 5 | 0 | sim_values |
| [infrastructure/request/runtime_operation_store.cpp](../../../services/multisim/infrastructure/request/runtime_operation_store.cpp) | 90 | 70 | 0 | 6 | 0 | request_mechanism |
| [infrastructure/request/runtime_operation_store.h](../../../services/multisim/infrastructure/request/runtime_operation_store.h) | 176 | 145 | 5 | 13 | 18 | request_mechanism |
| [infrastructure/sim_identity.h](../../../services/multisim/infrastructure/sim_identity.h) | 81 | 55 | 9 | 9 | 0 | sim_values |

### test/cases/Common

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/cases/capacity_test.cpp](../../../services/multisim/test/cases/capacity_test.cpp) | 33 | 32 | 0 | 1 | 0 | — |
| [test/cases/developer_copy_test.cpp](../../../services/multisim/test/cases/developer_copy_test.cpp) | 16 | 15 | 0 | 1 | 0 | — |
| [test/cases/lifecycle_test.cpp](../../../services/multisim/test/cases/lifecycle_test.cpp) | 177 | 172 | 2 | 18 | 0 | — |
| [test/cases/pin_failure_isolation_test.cpp](../../../services/multisim/test/cases/pin_failure_isolation_test.cpp) | 17 | 17 | 0 | 1 | 0 | — |
| [test/cases/pin_independence_test.cpp](../../../services/multisim/test/cases/pin_independence_test.cpp) | 16 | 16 | 0 | 1 | 0 | — |
| [test/cases/primary_protocol_test.cpp](../../../services/multisim/test/cases/primary_protocol_test.cpp) | 127 | 127 | 0 | 5 | 0 | — |
| [test/cases/primary_test.cpp](../../../services/multisim/test/cases/primary_test.cpp) | 14 | 14 | 0 | 1 | 0 | — |
| [test/cases/puk_test.cpp](../../../services/multisim/test/cases/puk_test.cpp) | 16 | 16 | 0 | 1 | 0 | — |
| [test/cases/query_test.cpp](../../../services/multisim/test/cases/query_test.cpp) | 9 | 9 | 0 | 1 | 0 | — |
| [test/cases/response_test.cpp](../../../services/multisim/test/cases/response_test.cpp) | 455 | 432 | 0 | 14 | 0 | — |
| [test/cases/sim_card_test.cpp](../../../services/multisim/test/cases/sim_card_test.cpp) | 63 | 61 | 0 | 4 | 0 | — |

### test/cases/architecture

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/cases/architecture/assignment_rules.cpp](../../../services/multisim/test/cases/architecture/assignment_rules.cpp) | 266 | 248 | 2 | 16 | 0 | — |
| [test/cases/architecture/open_closed_contract_rules.cpp](../../../services/multisim/test/cases/architecture/open_closed_contract_rules.cpp) | 85 | 64 | 0 | 0 | 0 | — |
| [test/cases/architecture/resource_rules.cpp](../../../services/multisim/test/cases/architecture/resource_rules.cpp) | 145 | 128 | 0 | 5 | 0 | — |
| [test/cases/architecture/runtime_protocol_rules.cpp](../../../services/multisim/test/cases/architecture/runtime_protocol_rules.cpp) | 196 | 167 | 2 | 18 | 0 | — |
| [test/cases/architecture/topology_rules.cpp](../../../services/multisim/test/cases/architecture/topology_rules.cpp) | 229 | 201 | 0 | 1 | 0 | — |

### test/cases/internal

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/cases/internal/bootstrap_test.cpp](../../../services/multisim/test/cases/internal/bootstrap_test.cpp) | 19 | 18 | 0 | 1 | 0 | — |
| [test/cases/internal/lifecycle_test.cpp](../../../services/multisim/test/cases/internal/lifecycle_test.cpp) | 135 | 129 | 1 | 10 | 0 | — |
| [test/cases/internal/platform/event_adapter_test.cpp](../../../services/multisim/test/cases/internal/platform/event_adapter_test.cpp) | 47 | 44 | 0 | 3 | 0 | — |
| [test/cases/internal/platform/event_transport_test.cpp](../../../services/multisim/test/cases/internal/platform/event_transport_test.cpp) | 305 | 289 | 4 | 17 | 0 | — |
| [test/cases/internal/platform/external_services_test.cpp](../../../services/multisim/test/cases/internal/platform/external_services_test.cpp) | 117 | 112 | 0 | 5 | 0 | — |
| [test/cases/internal/platform/native_pointer_test.cpp](../../../services/multisim/test/cases/internal/platform/native_pointer_test.cpp) | 67 | 63 | 4 | 5 | 0 | — |
| [test/cases/internal/platform/resource_catalog_test.cpp](../../../services/multisim/test/cases/internal/platform/resource_catalog_test.cpp) | 21 | 21 | 0 | 1 | 0 | — |
| [test/cases/internal/platform/ril_adapter_test.cpp](../../../services/multisim/test/cases/internal/platform/ril_adapter_test.cpp) | 31 | 31 | 0 | 1 | 0 | — |
| [test/cases/internal/primary_entry_test.cpp](../../../services/multisim/test/cases/internal/primary_entry_test.cpp) | 216 | 207 | 1 | 19 | 0 | — |
| [test/cases/internal/primary_initialization_test.cpp](../../../services/multisim/test/cases/internal/primary_initialization_test.cpp) | 858 | 818 | 1 | 21 | 0 | — |
| [test/cases/internal/protocol/pin_memory_test.cpp](../../../services/multisim/test/cases/internal/protocol/pin_memory_test.cpp) | 76 | 68 | 1 | 6 | 0 | — |
| [test/cases/internal/query/g2a_query_test.cpp](../../../services/multisim/test/cases/internal/query/g2a_query_test.cpp) | 65 | 63 | 1 | 1 | 0 | — |
| [test/cases/internal/query/g2a_upstream_test.cpp](../../../services/multisim/test/cases/internal/query/g2a_upstream_test.cpp) | 37 | 35 | 1 | 1 | 0 | — |
| [test/cases/internal/query/query_inputs.h](../../../services/multisim/test/cases/internal/query/query_inputs.h) | 8 | 7 | 0 | 0 | 0 | — |
| [test/cases/internal/shutdown_test.cpp](../../../services/multisim/test/cases/internal/shutdown_test.cpp) | 748 | 713 | 5 | 45 | 0 | — |

### test/cases/shared

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/cases/shared/account_metadata_scenario.h](../../../services/multisim/test/cases/shared/account_metadata_scenario.h) | 35 | 28 | 0 | 1 | 0 | — |
| [test/cases/shared/account_reload_scenario.h](../../../services/multisim/test/cases/shared/account_reload_scenario.h) | 126 | 105 | 1 | 3 | 0 | — |
| [test/cases/shared/cellular_selection_scenario.h](../../../services/multisim/test/cases/shared/cellular_selection_scenario.h) | 38 | 29 | 0 | 2 | 0 | — |
| [test/cases/shared/default_call_message_scenario.h](../../../services/multisim/test/cases/shared/default_call_message_scenario.h) | 48 | 39 | 1 | 2 | 0 | — |
| [test/cases/shared/ims_preference_scenario.h](../../../services/multisim/test/cases/shared/ims_preference_scenario.h) | 68 | 59 | 1 | 1 | 0 | — |
| [test/cases/shared/imsi_records_scenario.h](../../../services/multisim/test/cases/shared/imsi_records_scenario.h) | 36 | 28 | 1 | 1 | 0 | — |
| [test/cases/shared/physical_card_state_scenario.h](../../../services/multisim/test/cases/shared/physical_card_state_scenario.h) | 73 | 65 | 1 | 1 | 0 | — |
| [test/cases/shared/primary_b_c1_iccid_scenario.h](../../../services/multisim/test/cases/shared/primary_b_c1_iccid_scenario.h) | 46 | 35 | 1 | 3 | 0 | — |
| [test/cases/shared/real_sim_count_scenario.h](../../../services/multisim/test/cases/shared/real_sim_count_scenario.h) | 28 | 25 | 0 | 1 | 0 | — |
| [test/cases/shared/show_number_scenario.h](../../../services/multisim/test/cases/shared/show_number_scenario.h) | 37 | 28 | 1 | 1 | 0 | — |
| [test/cases/shared/unlock_pin_scenario.h](../../../services/multisim/test/cases/shared/unlock_pin_scenario.h) | 26 | 19 | 0 | 1 | 0 | — |
| [test/cases/shared/unlock_puk_scenario.h](../../../services/multisim/test/cases/shared/unlock_puk_scenario.h) | 27 | 20 | 0 | 1 | 0 | — |

### test/cases/target

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/cases/target/account/discovery/topology_service_test.cpp](../../../services/multisim/test/cases/target/account/discovery/topology_service_test.cpp) | 1206 | 671 | 1 | 40 | 0 | — |
| [test/cases/target/account/discovery/topology_test_ports.h](../../../services/multisim/test/cases/target/account/discovery/topology_test_ports.h) | 344 | 330 | 9 | 45 | 7 | — |
| [test/cases/target/card/records/ef_module_fixture.h](../../../services/multisim/test/cases/target/card/records/ef_module_fixture.h) | 87 | 71 | 2 | 5 | 1 | — |
| [test/cases/target/card/records/imsi_records_test.cpp](../../../services/multisim/test/cases/target/card/records/imsi_records_test.cpp) | 247 | 169 | 1 | 6 | 0 | — |
| [test/cases/target/card/runtime/physical_card_state_test.cpp](../../../services/multisim/test/cases/target/card/runtime/physical_card_state_test.cpp) | 197 | 159 | 1 | 3 | 0 | — |
| [test/cases/target/compatibility/real_sim_count_test.cpp](../../../services/multisim/test/cases/target/compatibility/real_sim_count_test.cpp) | 50 | 30 | 1 | 2 | 0 | — |
| [test/cases/target/device/radio_receipt_test.cpp](../../../services/multisim/test/cases/target/device/radio_receipt_test.cpp) | 405 | 301 | 4 | 17 | 0 | — |
| [test/cases/target/infrastructure/sim_module_integration_test.cpp](../../../services/multisim/test/cases/target/infrastructure/sim_module_integration_test.cpp) | 7339 | 5125 | 25 | 220 | 0 | — |
| [test/cases/target/role_assignment/primary/b_async_primary_test.cpp](../../../services/multisim/test/cases/target/role_assignment/primary/b_async_primary_test.cpp) | 4471 | 2863 | 15 | 176 | 0 | — |
| [test/cases/target/role_assignment/primary/c0_assignment_service_test.cpp](../../../services/multisim/test/cases/target/role_assignment/primary/c0_assignment_service_test.cpp) | 674 | 476 | 8 | 36 | 0 | — |
| [test/cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp](../../../services/multisim/test/cases/target/role_assignment/primary/c0_store_adapter_integration_test.cpp) | 262 | 193 | 7 | 19 | 0 | — |
| [test/cases/target/role_assignment/primary/primary_plan_test.cpp](../../../services/multisim/test/cases/target/role_assignment/primary/primary_plan_test.cpp) | 38 | 20 | 0 | 1 | 0 | — |

### test/framework/internal/common

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/framework/internal/common/capability.h](../../../services/multisim/test/framework/internal/common/capability.h) | 16 | 12 | 0 | 1 | 0 | — |
| [test/framework/internal/common/capability_probe.cpp](../../../services/multisim/test/framework/internal/common/capability_probe.cpp) | 21 | 20 | 1 | 4 | 0 | — |
| [test/framework/internal/common/lifecycle_fixture.h](../../../services/multisim/test/framework/internal/common/lifecycle_fixture.h) | 5 | 4 | 0 | 0 | 0 | — |
| [test/framework/internal/common/main.cpp](../../../services/multisim/test/framework/internal/common/main.cpp) | 48 | 43 | 0 | 1 | 0 | — |
| [test/framework/internal/common/observations.h](../../../services/multisim/test/framework/internal/common/observations.h) | 33 | 32 | 4 | 0 | 0 | — |
| [test/framework/internal/common/primary_observation.h](../../../services/multisim/test/framework/internal/common/primary_observation.h) | 63 | 60 | 2 | 5 | 3 | — |
| [test/framework/internal/common/query_fixture.h](../../../services/multisim/test/framework/internal/common/query_fixture.h) | 20 | 19 | 2 | 2 | 0 | — |
| [test/framework/internal/common/resource_catalog.h](../../../services/multisim/test/framework/internal/common/resource_catalog.h) | 55 | 51 | 3 | 3 | 0 | — |
| [test/framework/internal/common/ril_device.h](../../../services/multisim/test/framework/internal/common/ril_device.h) | 113 | 108 | 2 | 15 | 14 | — |
| [test/framework/internal/common/ril_fault_controls.h](../../../services/multisim/test/framework/internal/common/ril_fault_controls.h) | 72 | 70 | 1 | 12 | 12 | — |
| [test/framework/internal/common/sim_types.h](../../../services/multisim/test/framework/internal/common/sim_types.h) | 41 | 39 | 1 | 0 | 0 | — |
| [test/framework/internal/common/state_assertions.h](../../../services/multisim/test/framework/internal/common/state_assertions.h) | 41 | 40 | 0 | 5 | 0 | — |
| [test/framework/internal/common/unsupported_state_protocol.cpp](../../../services/multisim/test/framework/internal/common/unsupported_state_protocol.cpp) | 37 | 37 | 0 | 33 | 0 | — |

### test/framework/internal/device

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/framework/internal/device/sim_test.cpp](../../../services/multisim/test/framework/internal/device/sim_test.cpp) | 491 | 486 | 4 | 33 | 0 | — |

### test/framework/internal/host

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/framework/internal/host/capacity_api.cpp](../../../services/multisim/test/framework/internal/host/capacity_api.cpp) | 95 | 92 | 1 | 22 | 0 | — |
| [test/framework/internal/host/g2a_reference/core_service_sim.cpp](../../../services/multisim/test/framework/internal/host/g2a_reference/core_service_sim.cpp) | 1613 | 1524 | 0 | 71 | 0 | — |
| [test/framework/internal/host/g2a_reference/core_service_sim.h](../../../services/multisim/test/framework/internal/host/g2a_reference/core_service_sim.h) | 156 | 104 | 1 | 0 | 73 | — |
| [test/framework/internal/host/g2a_reference/legacy_sim_query_binding.cpp](../../../services/multisim/test/framework/internal/host/g2a_reference/legacy_sim_query_binding.cpp) | 62 | 40 | 0 | 7 | 0 | — |
| [test/framework/internal/host/g2a_reference/legacy_sim_query_binding.h](../../../services/multisim/test/framework/internal/host/g2a_reference/legacy_sim_query_binding.h) | 52 | 30 | 1 | 2 | 10 | — |
| [test/framework/internal/host/pin_memory_spy.h](../../../services/multisim/test/framework/internal/host/pin_memory_spy.h) | 71 | 67 | 1 | 5 | 2 | — |
| [test/framework/internal/host/primary/core_legacy_host.h](../../../services/multisim/test/framework/internal/host/primary/core_legacy_host.h) | 62 | 56 | 1 | 4 | 3 | — |
| [test/framework/internal/host/primary/include/accesstoken_kit.h](../../../services/multisim/test/framework/internal/host/primary/include/accesstoken_kit.h) | 14 | 13 | 1 | 0 | 2 | — |
| [test/framework/internal/host/primary/include/bundle_mgr_interface.h](../../../services/multisim/test/framework/internal/host/primary/include/bundle_mgr_interface.h) | 12 | 11 | 3 | 0 | 2 | — |
| [test/framework/internal/host/primary/include/ipc_skeleton.h](../../../services/multisim/test/framework/internal/host/primary/include/ipc_skeleton.h) | 15 | 15 | 1 | 0 | 7 | — |
| [test/framework/internal/host/primary/include/privacy_kit.h](../../../services/multisim/test/framework/internal/host/primary/include/privacy_kit.h) | 10 | 10 | 1 | 0 | 1 | — |
| [test/framework/internal/host/primary/include/tokenid_kit.h](../../../services/multisim/test/framework/internal/host/primary/include/tokenid_kit.h) | 8 | 8 | 1 | 0 | 1 | — |
| [test/framework/internal/host/primary/initialization_trace.h](../../../services/multisim/test/framework/internal/host/primary/initialization_trace.h) | 29 | 26 | 0 | 2 | 3 | — |
| [test/framework/internal/host/primary/legacy_account_store_provider.cpp](../../../services/multisim/test/framework/internal/host/primary/legacy_account_store_provider.cpp) | 106 | 98 | 0 | 5 | 0 | — |
| [test/framework/internal/host/primary/lifecycle/external_runner.h](../../../services/multisim/test/framework/internal/host/primary/lifecycle/external_runner.h) | 8 | 7 | 0 | 0 | 3 | — |
| [test/framework/internal/host/primary/lifecycle/lifecycle_diagnostics.h](../../../services/multisim/test/framework/internal/host/primary/lifecycle/lifecycle_diagnostics.h) | 39 | 37 | 3 | 4 | 1 | — |
| [test/framework/internal/host/primary/lifecycle/owned_card_graph.h](../../../services/multisim/test/framework/internal/host/primary/lifecycle/owned_card_graph.h) | 41 | 39 | 1 | 3 | 0 | — |
| [test/framework/internal/host/primary/lifecycle/shutdown_contract.h](../../../services/multisim/test/framework/internal/host/primary/lifecycle/shutdown_contract.h) | 83 | 79 | 3 | 4 | 0 | — |
| [test/framework/internal/host/primary/primary_api.cpp](../../../services/multisim/test/framework/internal/host/primary/primary_api.cpp) | 424 | 419 | 2 | 38 | 0 | — |
| [test/framework/internal/host/primary/primary_environment.h](../../../services/multisim/test/framework/internal/host/primary/primary_environment.h) | 613 | 594 | 6 | 21 | 16 | — |
| [test/framework/internal/host/primary/provider/include/data_storage_errors.h](../../../services/multisim/test/framework/internal/host/primary/provider/include/data_storage_errors.h) | 56 | 36 | 0 | 0 | 0 | — |
| [test/framework/internal/host/primary/provider/include/sim_data.h](../../../services/multisim/test/framework/internal/host/primary/provider/include/sim_data.h) | 149 | 42 | 1 | 0 | 0 | — |
| [test/framework/internal/host/primary/real_runtime.cpp](../../../services/multisim/test/framework/internal/host/primary/real_runtime.cpp) | 311 | 296 | 3 | 54 | 0 | — |
| [test/framework/internal/host/primary/runtime_include/hisysevent.h](../../../services/multisim/test/framework/internal/host/primary/runtime_include/hisysevent.h) | 16 | 15 | 0 | 1 | 2 | — |
| [test/framework/internal/host/primary/security_boundary.cpp](../../../services/multisim/test/framework/internal/host/primary/security_boundary.cpp) | 39 | 39 | 0 | 10 | 0 | — |
| [test/framework/internal/host/primary/security_boundary.h](../../../services/multisim/test/framework/internal/host/primary/security_boundary.h) | 18 | 18 | 2 | 0 | 6 | — |
| [test/framework/internal/host/primary/unscripted_sim_manager.h](../../../services/multisim/test/framework/internal/host/primary/unscripted_sim_manager.h) | 258 | 256 | 1 | 123 | 0 | — |
| [test/framework/internal/host/primary/watcher_boundary.h](../../../services/multisim/test/framework/internal/host/primary/watcher_boundary.h) | 16 | 16 | 2 | 2 | 5 | — |
| [test/framework/internal/host/primary_entry_fixture.h](../../../services/multisim/test/framework/internal/host/primary_entry_fixture.h) | 55 | 54 | 2 | 4 | 4 | — |
| [test/framework/internal/host/probes/bootstrap_probe.cpp](../../../services/multisim/test/framework/internal/host/probes/bootstrap_probe.cpp) | 19 | 19 | 0 | 1 | 0 | — |
| [test/framework/internal/host/probes/bootstrap_probe.h](../../../services/multisim/test/framework/internal/host/probes/bootstrap_probe.h) | 13 | 13 | 1 | 0 | 1 | — |
| [test/framework/internal/host/probes/capacity_probe.cpp](../../../services/multisim/test/framework/internal/host/probes/capacity_probe.cpp) | 11 | 10 | 0 | 1 | 0 | — |
| [test/framework/internal/host/probes/capacity_probe.h](../../../services/multisim/test/framework/internal/host/probes/capacity_probe.h) | 2 | 2 | 0 | 0 | 1 | — |
| [test/framework/internal/host/probes/g2a_query_probe.cpp](../../../services/multisim/test/framework/internal/host/probes/g2a_query_probe.cpp) | 98 | 93 | 0 | 1 | 0 | — |
| [test/framework/internal/host/probes/g2a_query_probe.h](../../../services/multisim/test/framework/internal/host/probes/g2a_query_probe.h) | 31 | 30 | 1 | 0 | 1 | — |
| [test/framework/internal/host/probes/initialization_link_probe.cpp](../../../services/multisim/test/framework/internal/host/probes/initialization_link_probe.cpp) | 10 | 9 | 0 | 1 | 0 | — |
| [test/framework/internal/host/profile_startup.cpp](../../../services/multisim/test/framework/internal/host/profile_startup.cpp) | 22 | 17 | 0 | 1 | 0 | — |
| [test/framework/internal/host/sim_test.cpp](../../../services/multisim/test/framework/internal/host/sim_test.cpp) | 490 | 472 | 2 | 75 | 0 | — |
| [test/framework/internal/host/state_platform_spy.cpp](../../../services/multisim/test/framework/internal/host/state_platform_spy.cpp) | 74 | 69 | 0 | 9 | 0 | — |
| [test/framework/internal/host/state_platform_spy.h](../../../services/multisim/test/framework/internal/host/state_platform_spy.h) | 22 | 21 | 2 | 2 | 5 | — |
| [test/framework/internal/host/stubs/detached_threads.cpp](../../../services/multisim/test/framework/internal/host/stubs/detached_threads.cpp) | 123 | 114 | 3 | 8 | 0 | — |
| [test/framework/internal/host/stubs/event_handler_runtime.cpp](../../../services/multisim/test/framework/internal/host/stubs/event_handler_runtime.cpp) | 14 | 12 | 0 | 4 | 0 | — |
| [test/framework/internal/host/stubs/external_services.cpp](../../../services/multisim/test/framework/internal/host/stubs/external_services.cpp) | 37 | 36 | 0 | 5 | 0 | — |
| [test/framework/internal/host/stubs/external_services_mock.h](../../../services/multisim/test/framework/internal/host/stubs/external_services_mock.h) | 40 | 40 | 3 | 1 | 12 | — |
| [test/framework/internal/host/stubs/ffrt_runtime.cpp](../../../services/multisim/test/framework/internal/host/stubs/ffrt_runtime.cpp) | 389 | 365 | 2 | 32 | 0 | — |
| [test/framework/internal/host/stubs/ffrt_runtime.h](../../../services/multisim/test/framework/internal/host/stubs/ffrt_runtime.h) | 35 | 27 | 3 | 0 | 12 | — |
| [test/framework/internal/host/stubs/g2a_vendor_boundary.cpp](../../../services/multisim/test/framework/internal/host/stubs/g2a_vendor_boundary.cpp) | 13 | 12 | 0 | 3 | 0 | — |
| [test/framework/internal/host/stubs/include/ability_manager_client.h](../../../services/multisim/test/framework/internal/host/stubs/include/ability_manager_client.h) | 11 | 10 | 1 | 0 | 2 | — |
| [test/framework/internal/host/stubs/include/app_mgr_client.h](../../../services/multisim/test/framework/internal/host/stubs/include/app_mgr_client.h) | 2 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/bundle_mgr_proxy.h](../../../services/multisim/test/framework/internal/host/stubs/include/bundle_mgr_proxy.h) | 13 | 12 | 3 | 0 | 1 | — |
| [test/framework/internal/host/stubs/include/cJSON.h](../../../services/multisim/test/framework/internal/host/stubs/include/cJSON.h) | 306 | 185 | 2 | 0 | 2 | — |
| [test/framework/internal/host/stubs/include/cellular_data_client.h](../../../services/multisim/test/framework/internal/host/stubs/include/cellular_data_client.h) | 11 | 10 | 1 | 0 | 3 | — |
| [test/framework/internal/host/stubs/include/common_event.h](../../../services/multisim/test/framework/internal/host/stubs/include/common_event.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/common_event_data.h](../../../services/multisim/test/framework/internal/host/stubs/include/common_event_data.h) | 2 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/common_event_manager.h](../../../services/multisim/test/framework/internal/host/stubs/include/common_event_manager.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/common_event_publish_info.h](../../../services/multisim/test/framework/internal/host/stubs/include/common_event_publish_info.h) | 2 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/common_event_support.h](../../../services/multisim/test/framework/internal/host/stubs/include/common_event_support.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/compile_declarations.h](../../../services/multisim/test/framework/internal/host/stubs/include/compile_declarations.h) | 299 | 293 | 29 | 42 | 80 | — |
| [test/framework/internal/host/stubs/include/config_policy_utils.h](../../../services/multisim/test/framework/internal/host/stubs/include/config_policy_utils.h) | 116 | 37 | 2 | 0 | 7 | — |
| [test/framework/internal/host/stubs/include/configuration.h](../../../services/multisim/test/framework/internal/host/stubs/include/configuration.h) | 2 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/datashare_errno.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_errno.h) | 300 | 63 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/datashare_helper.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_helper.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/datashare_predicates.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_predicates.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/datashare_result_set.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_result_set.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/datashare_value_object.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_value_object.h) | 187 | 101 | 1 | 12 | 2 | — |
| [test/framework/internal/host/stubs/include/datashare_values_bucket.h](../../../services/multisim/test/framework/internal/host/stubs/include/datashare_values_bucket.h) | 89 | 40 | 1 | 5 | 2 | — |
| [test/framework/internal/host/stubs/include/errors.h](../../../services/multisim/test/framework/internal/host/stubs/include/errors.h) | 150 | 83 | 0 | 1 | 0 | — |
| [test/framework/internal/host/stubs/include/event_handler.h](../../../services/multisim/test/framework/internal/host/stubs/include/event_handler.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/event_runner.h](../../../services/multisim/test/framework/internal/host/stubs/include/event_runner.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/extension_ability_info.h](../../../services/multisim/test/framework/internal/host/stubs/include/extension_ability_info.h) | 5 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/ffrt.h](../../../services/multisim/test/framework/internal/host/stubs/include/ffrt.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/ffrt_inner.h](../../../services/multisim/test/framework/internal/host/stubs/include/ffrt_inner.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/global_configuration_key.h](../../../services/multisim/test/framework/internal/host/stubs/include/global_configuration_key.h) | 73 | 39 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/hilog/log.h](../../../services/multisim/test/framework/internal/host/stubs/include/hilog/log.h) | 8 | 5 | 0 | 3 | 0 | — |
| [test/framework/internal/host/stubs/include/hisysevent.h](../../../services/multisim/test/framework/internal/host/stubs/include/hisysevent.h) | 16 | 14 | 2 | 0 | 1 | — |
| [test/framework/internal/host/stubs/include/hks_api.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_api.h) | 556 | 103 | 0 | 0 | 52 | — |
| [test/framework/internal/host/stubs/include/hks_error_code.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_error_code.h) | 397 | 344 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/hks_param.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_param.h) | 179 | 39 | 0 | 0 | 17 | — |
| [test/framework/internal/host/stubs/include/hks_tag.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_tag.h) | 257 | 190 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/hks_type.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_type.h) | 479 | 315 | 38 | 3 | 0 | — |
| [test/framework/internal/host/stubs/include/hks_type_enum.h](../../../services/multisim/test/framework/internal/host/stubs/include/hks_type_enum.h) | 550 | 313 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/host_refptr.h](../../../services/multisim/test/framework/internal/host/stubs/include/host_refptr.h) | 43 | 37 | 2 | 15 | 2 | — |
| [test/framework/internal/host/stubs/include/host_standard_prelude.h](../../../services/multisim/test/framework/internal/host/stubs/include/host_standard_prelude.h) | 12 | 11 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/if_system_ability_manager.h](../../../services/multisim/test/framework/internal/host/stubs/include/if_system_ability_manager.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/inner_event.h](../../../services/multisim/test/framework/internal/host/stubs/include/inner_event.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/iremote_broker.h](../../../services/multisim/test/framework/internal/host/stubs/include/iremote_broker.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/iremote_object.h](../../../services/multisim/test/framework/internal/host/stubs/include/iremote_object.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/iremote_proxy.h](../../../services/multisim/test/framework/internal/host/stubs/include/iremote_proxy.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/iremote_stub.h](../../../services/multisim/test/framework/internal/host/stubs/include/iremote_stub.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/iservice_registry.h](../../../services/multisim/test/framework/internal/host/stubs/include/iservice_registry.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/linux_platform_types.h](../../../services/multisim/test/framework/internal/host/stubs/include/linux_platform_types.h) | 223 | 220 | 16 | 54 | 20 | — |
| [test/framework/internal/host/stubs/include/matching_skills.h](../../../services/multisim/test/framework/internal/host/stubs/include/matching_skills.h) | 2 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/message_parcel.h](../../../services/multisim/test/framework/internal/host/stubs/include/message_parcel.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/nocopyable.h](../../../services/multisim/test/framework/internal/host/stubs/include/nocopyable.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/os_account_manager_wrapper.h](../../../services/multisim/test/framework/internal/host/stubs/include/os_account_manager_wrapper.h) | 100 | 24 | 1 | 0 | 10 | — |
| [test/framework/internal/host/stubs/include/parameter.h](../../../services/multisim/test/framework/internal/host/stubs/include/parameter.h) | 229 | 95 | 0 | 0 | 63 | — |
| [test/framework/internal/host/stubs/include/parameters.h](../../../services/multisim/test/framework/internal/host/stubs/include/parameters.h) | 68 | 18 | 0 | 0 | 6 | — |
| [test/framework/internal/host/stubs/include/parcel.h](../../../services/multisim/test/framework/internal/host/stubs/include/parcel.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/refbase.h](../../../services/multisim/test/framework/internal/host/stubs/include/refbase.h) | 10 | 8 | 1 | 0 | 2 | — |
| [test/framework/internal/host/stubs/include/result_set.h](../../../services/multisim/test/framework/internal/host/stubs/include/result_set.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/securec.h](../../../services/multisim/test/framework/internal/host/stubs/include/securec.h) | 637 | 232 | 0 | 0 | 37 | — |
| [test/framework/internal/host/stubs/include/securectype.h](../../../services/multisim/test/framework/internal/host/stubs/include/securectype.h) | 585 | 471 | 0 | 0 | 1 | — |
| [test/framework/internal/host/stubs/include/sim_data.h](../../../services/multisim/test/framework/internal/host/stubs/include/sim_data.h) | 45 | 28 | 1 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/singleton.h](../../../services/multisim/test/framework/internal/host/stubs/include/singleton.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/string_ex.h](../../../services/multisim/test/framework/internal/host/stubs/include/string_ex.h) | 271 | 37 | 0 | 1 | 20 | — |
| [test/framework/internal/host/stubs/include/system_ability_definition.h](../../../services/multisim/test/framework/internal/host/stubs/include/system_ability_definition.h) | 354 | 332 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/system_ability_status_change_stub.h](../../../services/multisim/test/framework/internal/host/stubs/include/system_ability_status_change_stub.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/uri.h](../../../services/multisim/test/framework/internal/host/stubs/include/uri.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/include/want.h](../../../services/multisim/test/framework/internal/host/stubs/include/want.h) | 3 | 2 | 0 | 0 | 0 | — |
| [test/framework/internal/host/stubs/mock_tel_ril_manager.h](../../../services/multisim/test/framework/internal/host/stubs/mock_tel_ril_manager.h) | 268 | 266 | 1 | 1 | 127 | — |
| [test/framework/internal/host/stubs/parameter_mock.h](../../../services/multisim/test/framework/internal/host/stubs/parameter_mock.h) | 20 | 18 | 2 | 0 | 6 | — |
| [test/framework/internal/host/stubs/parameter_service.cpp](../../../services/multisim/test/framework/internal/host/stubs/parameter_service.cpp) | 50 | 47 | 0 | 5 | 0 | — |
| [test/framework/internal/host/stubs/uninitialized_sim_graph.cpp](../../../services/multisim/test/framework/internal/host/stubs/uninitialized_sim_graph.cpp) | 25 | 21 | 0 | 6 | 0 | — |

### test/framework/public

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/framework/sim_protocol_test.h](../../../services/multisim/test/framework/sim_protocol_test.h) | 108 | 102 | 4 | 2 | 47 | — |
| [test/framework/sim_test.h](../../../services/multisim/test/framework/sim_test.h) | 65 | 58 | 2 | 1 | 24 | — |

### test/docs/archive+evidence

| 文件 | 物理行 | 代码行≈ | 类/结构/联合 | 函数体≈ | 头声明≈ | Target GN 归属 |
| --- | --- | --- | --- | --- | --- | --- |
| [test/docs/archive/linux_sim_guard/env/compat/linux/ashmem.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/compat/linux/ashmem.h) | 50 | 26 | 1 | 0 | 0 | — |
| [test/docs/archive/linux_sim_guard/env/compat/ohos_libc_compat.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/compat/ohos_libc_compat.h) | 41 | 18 | 0 | 0 | 4 | — |
| [test/docs/archive/linux_sim_guard/env/compat/prelude.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/compat/prelude.h) | 41 | 18 | 0 | 0 | 0 | — |
| [test/docs/archive/linux_sim_guard/env/gen/unscripted_samgr.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/gen/unscripted_samgr.h) | 201 | 180 | 1 | 42 | 0 | — |
| [test/docs/archive/linux_sim_guard/env/gen/unscripted_tel_ril_manager.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/gen/unscripted_tel_ril_manager.h) | 541 | 519 | 1 | 126 | 1 | — |
| [test/docs/archive/linux_sim_guard/env/include/lsg/unscripted.h](../../../services/multisim/test/docs/archive/linux_sim_guard/env/include/lsg/unscripted.h) | 38 | 16 | 1 | 0 | 3 | — |
| [test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/attr-detached-probe.cpp](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/attr-detached-probe.cpp) | 20 | 20 | 1 | 2 | 0 | — |
| [test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/coordinated-v1-detached-threads.cpp](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/coordinated-v1-detached-threads.cpp) | 99 | 93 | 3 | 8 | 0 | — |
| [test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/coordinated-v1-real-scenario.h](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/coordinated-v1-real-scenario.h) | 528 | 518 | 6 | 17 | 15 | — |
| [test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/final-run-detached-threads.cpp](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/final-run-detached-threads.cpp) | 109 | 101 | 3 | 8 | 0 | — |
| [test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/final-run-real-scenario.h](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_dual_prestate_20261112/final-run-real-scenario.h) | 528 | 518 | 6 | 17 | 15 | — |
| [test/docs/archive/systemtest/configs/sim028_initialization_stability_20261112/controlled/real_scenario-stress.h](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_initialization_stability_20261112/controlled/real_scenario-stress.h) | 392 | 385 | 5 | 14 | 14 | — |
| [test/docs/archive/systemtest/configs/sim028_stop_implementation_20261112/native-api-check.cpp](../../../services/multisim/test/docs/archive/systemtest/configs/sim028_stop_implementation_20261112/native-api-check.cpp) | 2 | 2 | 0 | 1 | 0 | — |
| [test/docs/evidence/af2_m9_20261126/af203-probe.cpp](../../../services/multisim/test/docs/evidence/af2_m9_20261126/af203-probe.cpp) | 101 | 101 | 4 | 11 | 0 | — |
| [test/docs/evidence/af2_m9_20261126/c1-inline-owner-probe.cpp](../../../services/multisim/test/docs/evidence/af2_m9_20261126/c1-inline-owner-probe.cpp) | 76 | 75 | 6 | 19 | 0 | — |
| [test/docs/evidence/af2_m9_20261126/radio-receipt-probe.cpp](../../../services/multisim/test/docs/evidence/af2_m9_20261126/radio-receipt-probe.cpp) | 95 | 95 | 3 | 10 | 0 | — |
| [test/docs/evidence/af2_m9_20261126/submit-reentrant-probe.cpp](../../../services/multisim/test/docs/evidence/af2_m9_20261126/submit-reentrant-probe.cpp) | 78 | 70 | 3 | 8 | 0 | — |

### 构建输入

| 文件 | 用途 | 目标与配置声明 |
| --- | --- | --- |
| [BUILD.gn](../../../services/multisim/BUILD.gn) | 活动 | `skeleton_includes`、`assembly_contracts`、`assembly_core`、`assignment_adapters`、`assignment_cases`、`assignment_contracts`、`assignment_domain`、`assignment_protocols`、`assignment_types`、`compatibility_contracts`、`compatibility_core`、`repository_exports`、`request_mechanism`、`request_protocol`、`runtime_cases`、`runtime_contracts`、`runtime_core`、`runtime_mechanisms`、`sim_values`、`topology_adapters`、`topology_cases`、`topology_contracts`、`topology_domain`、`topology_protocols`、`topology_types`、`readonly_query`、`skeleton` |
| [test/BUILD.gn](../../../services/multisim/test/BUILD.gn) | 活动 | `component_headers`、`sim_test_device_component`、`sim_test_device`、`sim_native_component`、`sim_test_device_query_vendor` |
| [test/cases/architecture/BUILD.gn](../../../services/multisim/test/cases/architecture/BUILD.gn) | 活动 | `all` |
| [test/cases/architecture/gn/.gn](../../../services/multisim/test/cases/architecture/gn/.gn) | 活动 | 入口、工具链配置或模板驱动 |
| [test/cases/architecture/gn/BUILD.gn](../../../services/multisim/test/cases/architecture/gn/BUILD.gn) | 活动 | `compiler`、`host` |
| [test/cases/architecture/gn/BUILDCONFIG.gn](../../../services/multisim/test/cases/architecture/gn/BUILDCONFIG.gn) | 活动 | 入口、工具链配置或模板驱动 |
| [test/cases/sources.gni](../../../services/multisim/test/cases/sources.gni) | 活动 | 源清单或工具链配置 |
| [test/docs/archive/linux_sim_guard/.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/.gn) | 历史 | 入口、工具链配置或模板驱动 |
| [test/docs/archive/linux_sim_guard/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/BUILD.gn) | 历史 | `all` |
| [test/docs/archive/linux_sim_guard/build/BUILDCONFIG.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/build/BUILDCONFIG.gn) | 历史 | 入口、工具链配置或模板驱动 |
| [test/docs/archive/linux_sim_guard/build/config/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/build/config/BUILD.gn) | 历史 | `compiler`、`host_compat`、`third_party_warnings`、`no_rtti`、`coverage` |
| [test/docs/archive/linux_sim_guard/build/lsg.gni](../../../services/multisim/test/docs/archive/linux_sim_guard/build/lsg.gni) | 历史 | 源清单或工具链配置 |
| [test/docs/archive/linux_sim_guard/build/platform.gni](../../../services/multisim/test/docs/archive/linux_sim_guard/build/platform.gni) | 历史 | 源清单或工具链配置 |
| [test/docs/archive/linux_sim_guard/build/toolchain/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/build/toolchain/BUILD.gn) | 历史 | `clang_x64` |
| [test/docs/archive/linux_sim_guard/production/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/production/BUILD.gn) | 历史 | `production_headers`、`production_defines`、`sim_production` |
| [test/docs/archive/linux_sim_guard/production/sources.gni](../../../services/multisim/test/docs/archive/linux_sim_guard/production/sources.gni) | 历史 | 源清单或工具链配置 |
| [test/docs/archive/linux_sim_guard/suites/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/suites/BUILD.gn) | 历史 | `all` |
| [test/docs/archive/linux_sim_guard/third_party/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/third_party/BUILD.gn) | 历史 | `platform_headers`、`securec`、`c_utils`、`ffrt`、`eventhandler`、`cjson`、`jsoncpp`、`ability_base`、`common_event_types`、`ipc_broker`、`platform` |
| [test/docs/archive/linux_sim_guard/third_party/ffrt_sources.gni](../../../services/multisim/test/docs/archive/linux_sim_guard/third_party/ffrt_sources.gni) | 历史 | 源清单或工具链配置 |
| [test/docs/archive/linux_sim_guard/third_party/googletest/BUILD.gn](../../../services/multisim/test/docs/archive/linux_sim_guard/third_party/googletest/BUILD.gn) | 历史 | `gtest_config`、`gtest` |
| [test/framework/component_sources.gni](../../../services/multisim/test/framework/component_sources.gni) | 活动 | 源清单或工具链配置 |
| [test/framework/internal/host/.gn](../../../services/multisim/test/framework/internal/host/.gn) | 活动 | 入口、工具链配置或模板驱动 |
| [test/framework/internal/host/BUILD.gn](../../../services/multisim/test/framework/internal/host/BUILD.gn) | 活动 | `production_headers`、`production_execution_evidence`、`target_production_headers`、`sim_target_production_host`、`sim_test_target_host`、`primary_slot_headers`、`primary_slot_entry_production`、`sim_primary_slot_entry_test`、`primary_real_support`、`sim_primary_slot_real_test`、`sim_wrapper_production_host`、`sim_production_host`、`platform_boundaries`、`external_service_boundaries`、`event_transport_production_host`、`tracked_host_threads`、`scheduler_boundaries`、`component_launcher`、`googletest`、`googlemock`、`uninitialized_sim_graph_boundary`、`sim_component_test`、`initialization_standard_headers`、`sim_legacy_production_host`、`sim_initialization_link_probe`、`bootstrap_launcher`、`sim_bootstrap_characterization`、`g2a_readonly_production_host`、`g2a_query_launcher`、`sim_g2a_query_test`、`sim_state_production`、`upstream_query_core`、`sim_upstream_query_test`、`sim_test_host`、`query_vendor_boundary`、`sim_capability_probe`、`test_entry`、`unsupported_state_protocol` |
| [test/framework/internal/host/gn/BUILD.gn](../../../services/multisim/test/framework/internal/host/gn/BUILD.gn) | 活动 | `host`、`linux` |
| [test/framework/internal/host/gn/BUILDCONFIG.gn](../../../services/multisim/test/framework/internal/host/gn/BUILDCONFIG.gn) | 活动 | 入口、工具链配置或模板驱动 |
