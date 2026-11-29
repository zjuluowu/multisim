# D05 独立扩展演练 UnlockPuk

独立工作树输入为 `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68`。正式
`CreateCoreSimModule` 装配中的 `SimModule::UnlockPuk` 沿用 PIN 的权限顺序、队列、
当前应用会话和原异步出口。公开入口收 `newPin, puk`，设备端口收到 `puk, newPin`。
原票包含 `UnlockPuk` 类型，进入同一卡请求台账及物理资源屏障。错误密码按成功 API
交付错误密码结果和设备剩余次数。成功按原会话将 LOCKED 推进到 NOT_READY，后续
READY 由设备状态观察交付。[Target 安全实现](../../../../card/security/pin_unlock_runtime.cpp) ·
[Legacy PUK 实现](../../../../../sim/src/sim_state_manager.cpp)

两端复用错 PUK 到成功的输入及断言。Target 通过真实模块入口核对 PUK 与新 PIN 各自
到达设备端口，命令可在建立 Binding 前执行。Target 专项核对原 RIL 失败码、等待结束码、
错种原票和同卡 PIN 资源竞争。Stop 保留原 PUK 设备责任，收到证明结束及复用的原票后
完成排空。迟到成功不重复交付结果或状态变化。[共用场景](../../../cases/shared/unlock_puk_scenario.h)

按 [Host 指导](../../Host_Usage.md) 设置依赖和仓外输出。Legacy 的精确过滤为
`SessionLifecycle.PUK_002_WrongThenSuccessfulUnlock`。Target 的共用场景为
`AF2UnlockPuk.WrongThenSuccessfulUsesOriginalApiContract`，原票和 Stop 专项为
`AF2UnlockPuk.ConfirmsOnlyOriginalCommandAndRetainsSharedResourceUntilDeviceEnd`。
Target 单步可在 `SimModule::UnlockPuk`、`PinUnlockRuntime::UnlockPuk`、
`CardCommandTransport::Submit`、`LegacyCompletion::CompletePin` 设置断点。

WSL 中断前的仓外构建及原始日志丢失。`875c9be7a40f3fd38325c6fd683765117417b57e`
保存从既有修改恢复的独立 PUK 源码和用例。以下验收使用 E 盘恢复工作树重新取证。

Target Host 设备端口提供原回包、结束和资源复用证据。产品接入、原生 RIL、
真实设备等待、厂商 `PIN_ALTER` 缓存和 Windows Remote WSL GUI 属于 Target 尚未实测范围。
