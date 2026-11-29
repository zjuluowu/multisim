# D05 独立演练 B · IMSI EF

独立工作树从 `dbc15f72087ffbc3d9a84d09a4d7319215f8ae68` 启动。正式 Target 模块以原卡应用
会话发出透明 EF `6F07` 的 GET RESPONSE 和 READ BINARY。两个步骤沿用同一原请求、原路由版本和设备
资源契约。IMSI 记录按自身 `LoadSession` 成员和局部代次接纳。读取回包失败清除本字段，作用域
失效后原设备证据仍按原票结清。IMSI 成功接纳的账户发现匹配和写入均为零。

## 源码和规范依据

Legacy `SimFile::LoadSimFiles` 和 `ProcessReloadImsi` 发出 RIL `GetImsi`。原 RIL
`GetImsiResponse` 把 HDI 的字符串交给 `ProcessObtainIMSIDone`，而 `IccFile::ObtainIMSI`
返回该缓存。仓内未找到 SIM/USIM IMSI EF 原始字节解码。既有 ICCID、PLMN 和电话号码 BCD
分别有不同的填充、数字顺序或头部语义。Target 复用透明 EF 的传输和十六进制校验，IMSI 专有解码
依据以下标准的字段布局。[Legacy SimFile](../../../../../sim/src/sim_file.cpp#L1019) ·
[Legacy RIL 回调](../../../../../tel_ril/src/tel_ril_sim.cpp#L166) ·
[Legacy Records 读取](../../../../../sim/src/icc_file.cpp#L132)

- USIM 文件大小 9 字节，首字节是后续有效字节数，未使用的半字节为 `F`。
  [ETSI TS 131 102 V16.14.0 §4.2.2](https://www.etsi.org/deliver/etsi_ts/131100_131199/131102/16.14.00_60/ts_131102v161400p.pdf#page=25)
- 移动身份头部含首位数字、奇偶位及 IMSI 类型。后续 BCD 低半字节先行，偶数位数时最后半字节为 `F`。
  [ETSI TS 124 008 V16.6.0 §10.5.1.4 图和表 10.5.4](https://www.etsi.org/deliver/etsi_ts/124000_124099/124008/16.06.00_60/ts_124008v160600p.pdf#page=497)
- 传统 SIM 透明 EF 的文件 ID、大小和相应编码见
  [ETSI TS 151 011 V4.10.0 §10.3.2](https://www.etsi.org/deliver/etsi_ts/151000_151099/151011/04.10.00_60/ts_151011v041000p.pdf)。

共同用例使用相同测试体比较加载前空值、15 位和 14 位的前导零以及带填充的短值。
Legacy 用例执行真实 `GetImsi` Reload 入口并给原 `SimFile` 投递对应字符串结果。Target 用例
从 9 字节 EF 的十六进制传输表示出发。Target 独立用例覆盖报错、局部 Refresh、邻卡、换卡、停止和重复回包。
本演练观察 Records 值。产品调用方、MCC/MNC 更新、Legacy IMSI 通知、LOADED、RIL/HDI 真机和 GUI
需要对应产品门禁证据。

## 复跑入口

在仓库根目录使用独立构建根和报告目录。依赖路径按 [Host 使用说明](../../Host_Usage.md) 及
[测试说明](../../../README.md) 准备。

```sh
TEST=telephony_core_service/services/multisim/test
python3 -B "$TEST/scripts/test.py" build --backend both \
  --target sim_test_target_host sim_primary_slot_real_test --out "$SIM_BUILD" \
  --openssl-root "$SIM_OPENSSL_ROOT" --runtime-root "$SIM_RUNTIME_ROOT"
python3 -B "$TEST/scripts/test.py" list --backend target --out "$SIM_BUILD" --filter 'AF2Imsi.*'
python3 -B "$TEST/scripts/test.py" run --backend legacy --out "$SIM_BUILD" \
  --filter RealSimPrimary.ImsiRecordsValueContract
python3 -B "$TEST/scripts/test.py" run --backend target --out "$SIM_BUILD" \
  --filter 'AF2Imsi.*:AF2Iccid.*:AF2EfRecords.*'
python3 -B "$TEST/scripts/test.py" debug --backend target --out "$SIM_BUILD" \
  --filter AF2Imsi.ImsiRecordsValueContract \
  --breakpoint 'OHOS::Telephony::MultiSim::EfRecordsRuntime::AcceptRead'
python3 -B "$TEST/scripts/run_architecture.py" --with-gn --migration --output "$SIM_ARCH"
```

恢复后 Target 正式专项 4/4。首次 Legacy 用例缺 Host identity 环境，安装现有 PrimaryEnvironment 后 1/1。
[Legacy 基线](legacy-fixture-baseline.json.gz) · [Legacy](legacy.json.gz) · [Target](target.json.gz)
