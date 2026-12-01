# Legacy 与 Target 行为映射

| Change ID / 上游提交 | 入口、旧行为 → 新 Legacy 行为 | Target Owner / 状态 | 适配、覆盖及风险 |
| --- | --- | --- | --- |
| U01 `ec74b9038` / U04 `495c92775` | Sense JS start/stop/keep、回调与 TS 声明。区分权限、能力和异步工作创建失败的结果。原生测试修订断言。 | SIM 外 | 随上游同步，原生 Sense 测试待产品工具链。 |
| U02 `6d83cfbe4` | `MultiSimMonitor::OnDataShareReady/OnUserSwitched` 放开受理用户到所有非 -1。保持原注册、错误恢复、重启检查和后续数据更新顺序。`TelephonyDataHelper` 的 SIM 和 OPKEY 创建 URI 固定 `?user=100`，业务表操作 URI 保持原值。 | Account / P1、Infrastructure / P6 | Legacy Host 对真实 Provider helper 创建边界使用新 URI，原账户资料、角色、Reload 的谓词与写操作继续实测。Target 的 AccountStore 通过既有 Provider 端口，产品创建及系统用户事件接线待 P1/P6。验证多用户切换时只保留一个账户写入者。 |
| U03 `68bf19507` | `CoreServiceStub::OnGetRealSimCount → CoreService::GetRealSimCount → CoreServiceSim::GetRealSimCount`。旧版传回配置或 Manager/EXT 原值。现在仅原值 3 时检查调用方槽 3 能力，无能力返回 2。Manager 未发布时对配置值应用同一规则。 | Infrastructure / 已实现 Host 投影 | `RealSimCountQuery::ReadForCaller` 对每次原值和授权投影，仅调用一次读源。生产接线属 P6。Legacy Core 与 Target 独立运行 `SIM-GET-REAL-COUNT-CALLER-VISIBILITY`，验证授权、拒绝、调用方切换、0、2 及厂商原值。 |
| U05 `fee1a1c13` | 新网络搜网、SIM Card File Detect 和 vCard 原生覆盖，更新对应 GN。 | Card / P2、P4 及 SIM 外 | 保留上游测试及构建入口，Host EF/Records 测试继续独立。原生项目必须在完整产品树执行。 |
| U06 `03af1632c` | ArkTS eSIM `isSupported` 的特定计算分支设置成功再做错误转换。 | Card / P5、Infrastructure / P6 | 保留 ANI 接口修复。Target Host 没有 ArkTS/ANI 入口，后续测试布尔输出与原错误转换。 |
| U07 `a12c4fd5c` | `EsimFile::ObtainChannelSuccess*` 等待开通道完成标志，失败通道和迟到后清理也可结清等待。通道是否有效继续由原逻辑判定。 | Card / P5、Device / P2 | 真正设备完成与客户端等待分开，后续 channel ticket、重入、失败与迟到结果由原请求收敛。此轮无 Target 产品通道接线。 |
| U08 `ff4b1ff6d` Records | READY 清理卡缓存与运营商缓存，开始加载捕获 RIL serial 边界。ICC I/O 响应由 RIL 填 serial、controller 传递、`SimFile::ProcessEvent` 在业务分发前拒绝旧正数 serial，保留回绕和无 serial 分支。 | Card / 现有 EF Host 已有等价迟到防护；Device / P2 | 保留 Target 的 Session、LoadToken 和原请求结束凭据。Legacy `ReopenedRecordsRejectPriorGid1Responses` 验证过期/当前报文。Target `AF2EfRecords.*`、`AF2Iccid.Refresh*`、`AF2Imsi.*` 验证旧会话结果、资源保留及邻域隔离。全卡 READY/运营商缓存和原生 RIL 桥在 P2/P4/P6。 |
| U08 `ff4b1ff6d` Voicemail / IMSI | 将 MBDN、CPHS 邮箱、MWI、CFIS/CFF 处理移至 `SimFileVoiceMail` 并更新构建。共享 IMSI 回包仍保存国家码、有有效 IMSI 时通知和扩展回调，空结果走一期延迟重取。 | Card / P2、P4 | Legacy 同步并编译新实现及 mock 接口。Target 仅有原始 EF IMSI 读取样板，此轮保持其会话约束。RIL IMSI 重取、邮箱和呼转完整流程待 P2/P4。 |
| U09 `e77df89df` | ASN.1 不完整输入仍返回空。诊断用终点替代差值，避免在错误分支记录无符号下溢值。 | Card / P5 | 同步共享 codec 原代码。Target 现有 Host 不执行 eSIM ASN.1 原生路径。 |
| U10 `886e1f4f9` | `GetBundleName` 查找和 UID/PID 回退改用 IPC 调用应用 UID。 | Infrastructure / P6 | 同步平台 API 与 Host 声明。需产品验证代理调用和真实应用 UID。 |
| U11 `1ab2608f6` | JS State Registry 错槽错误映射到参数类错误。 | Infrastructure / P6 | 同步外部 JS 适配。Host 没有 NAPI 执行入口。 |
| U12 `26ab42bff` | EF CPHS/短 CPHS 通往运营商名展示。遇首个 FF 停止，保留扩展转义、重复 ESC 和奇数输入处理。 | Card / P4 | Legacy `SimRecordsCodec.CphsNameTerminatesAtFirstPaddingByte` 覆盖纯解码和边界。Target 现有 EF 字段不含 CPHS 名称，待同一 Records Owner 引入。 |

CD-01～CD-04 涉及标签、无 Binding 的 IMS、号码晚到和稀疏 simId。净增量没有变更这些接口的批准语义。历史冻结的 G2a 原始读入口继续用于原附件验证，新的调用方投影在 Target Host 独立链接。生产主卡及默认角色业务仍由 Legacy 执行。
