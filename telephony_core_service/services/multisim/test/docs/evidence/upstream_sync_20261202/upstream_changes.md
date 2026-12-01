# 上游来源和文件清单

GitCode `openharmony/telephony_core_service` 的 `master` 本轮固定到
`26ab42bff524c23a080609d730ac750e97a47fae`。最近生产导入 `877162ff1` 的上游快照为
`43ac8ae7df5b9c17c4efb3433415693d925b98c7`。工作仓起点为
`8fa96905403412d1a764382c9b9148a9ebd201a3`。

初次移动子目录的提交为 `16769f38`。其父提交 `78e470daf` 与
GitCode `ef3ac7c61` 的树一致。之后 `db876e551` 同步 GitHub 镜像
`b2ddf49ab0fc21f0d7f3628c702913c5d18e7977`，与 GitCode
`cc89f7c464fb4954088f99c23b48add76d644c88` 的树一致。
GitHub 镜像本轮仍指向该旧快照。Gitee 候选 `master` 返回
`8ab327afe2157eb679d0ebe1606ca43f22333e4a`。工作仓和 GitCode 可达的
共同祖先为初始提交 `ebb48bbf5700f42ddc9b36d9ed9df1d0c1999fe4`。
镜像提交图不同且工作仓使用子目录。本轮按官方已导入树与最新树逐文件三方合并，
路径映射为上游根 → `telephony_core_service/`。

自 GitHub 镜像已登记快照至本轮 GitCode 共 143 个提交，125 个文件
（106 修改、19 新增）。其中文件的较早演进已进入 `877162ff1`。
自最近快照起共 51 个提交，12 个主线合并，51 个净变更文件
（43 修改、8 新增、0 删除、0 重命名）。

## 主线合并

| Change ID | GitCode 提交 | 合并说明 |
| --- | --- | --- |
| U01 | [`ec74b9038`](https://gitcode.com/openharmony/telephony_core_service/commit/ec74b90387e743daf85e9ea500d6b28c99783fff) | !3887 optimise hidden camera detection error code |
| U02 | [`6d83cfbe4`](https://gitcode.com/openharmony/telephony_core_service/commit/6d83cfbe4e631f751445045b1d5e5e16af924312) | !3921 【轻量级 PR】simdb for userId |
| U03 | [`68bf19507`](https://gitcode.com/openharmony/telephony_core_service/commit/68bf19507023d3ac67757817965fdbb5c71056ca) | !3901 【轻量级 PR】update: 更新文件 core_service_sim.cpp |
| U04 | [`495c92775`](https://gitcode.com/openharmony/telephony_core_service/commit/495c927756abce2f5d974d20e346642666ff8d6b) | !3925 测试套修改断言 |
| U05 | [`fee1a1c13`](https://gitcode.com/openharmony/telephony_core_service/commit/fee1a1c132502775dc7477d940c46dc7adc14667) | !3924 dt |
| U06 | [`03af1632c`](https://gitcode.com/openharmony/telephony_core_service/commit/03af1632c2c2c8a6ae0c6f3d7cf8d706d97ef8a9) | !3927 【轻量级 PR】修复xts |
| U07 | [`a12c4fd5c`](https://gitcode.com/openharmony/telephony_core_service/commit/a12c4fd5cdf85d94715477fa46ab9d28df54aa15) | !3928 【轻量级 PR】修复虚假唤醒 |
| U08 | [`ff4b1ff6d`](https://gitcode.com/openharmony/telephony_core_service/commit/ff4b1ff6d8e0cb5a06b588dd9bca79897b5e3fdc) | !3926 bugfix |
| U09 | [`e77df89df`](https://gitcode.com/openharmony/telephony_core_service/commit/e77df89df6aa8df0eae9e8e9f18cbaa3b282a546) | !3929 bugfix |
| U10 | [`886e1f4f9`](https://gitcode.com/openharmony/telephony_core_service/commit/886e1f4f95d16485adcc8b1f78c079cb14870271) | !3933 appid change |
| U11 | [`1ab2608f6`](https://gitcode.com/openharmony/telephony_core_service/commit/1ab2608f6be9e94cc132a5addeab81ddd78a7f65) | !3934 错误码转换 |
| U12 | [`26ab42bff`](https://gitcode.com/openharmony/telephony_core_service/commit/26ab42bff524c23a080609d730ac750e97a47fae) | !3932 运营商名称显示多余的@符号 |

## 净变更逐文件处理

业务语义、Target Owner、测试及风险由同一 Change ID 追踪。
[适配矩阵](adaptation_matrix.md)

| 上游路径 | 类型 | Change ID | 本仓处理 |
| --- | --- | --- | --- |
| `BUILD.gn` | M | U08 | 上游新增源写入共享 `sim_legacy_sources.gni`，根 GN 与 Host 共用。 |
| `frameworks/ets/ani/esim/src/cxx/ani_esim.cpp` | M | U06 | 上游原字节 |
| `frameworks/js/napi/napi_util.cpp` | M | U11 | 上游原字节 |
| `frameworks/js/sense/include/napi_sense.h` | M | U01 | 上游原字节 |
| `frameworks/js/sense/src/napi_sense.cpp` | M | U01 | 上游原字节 |
| `interfaces/innerkits/include/i_hidden_camera_detection_callback.h` | M | U01 | 上游原字节 |
| `interfaces/innerkits/include/i_icc_file.h` | M | U08 | 上游原字节 |
| `interfaces/innerkits/include/i_tel_ril_manager.h` | M | U08 | 上游原字节 |
| `interfaces/kits/js/@ohos.telephony.sense.d.ts` | M | U01 | 上游原字节 |
| `services/core/src/core_service_sim.cpp` | M | U03 | 导入调用方投影，保留 Core 本地关闭机制。 |
| `services/sim/include/esim_file.h` | M | U07 | 上游原字节 |
| `services/sim/include/icc_file.h` | M | U08 | 导入 serial 读取，保留生命周期成员。 |
| `services/sim/include/sim_data_type.h` | M | U08 | 上游原字节 |
| `services/sim/include/sim_file.h` | M | U08 | 导入语音邮箱拆分，保留本地参数监听与关闭。 |
| `services/sim/include/sim_file_voicemail.h` | A | U08 | 上游原字节 |
| `services/sim/include/sim_utils.h` | M | U12 | 上游原字节 |
| `services/sim/include/telephony_data_helper.h` | M | U02 | 上游原字节 |
| `services/sim/src/esim_file.cpp` | M | U07 | 上游原字节 |
| `services/sim/src/icc_file.cpp` | M | U08 | 导入 serial 读取，保留本地生命周期实现。 |
| `services/sim/src/multi_sim_monitor.cpp` | M | U02 | 导入新用户条件，保留回调租约。 |
| `services/sim/src/sim_file.cpp` | M | U08 | 导入 Records 与邮箱实现，保留本地注销与排空。 |
| `services/sim/src/sim_file_voicemail.cpp` | A | U08 | 上游原字节 |
| `services/sim/src/sim_utils.cpp` | M | U12 | 上游原字节 |
| `services/tel_ril/include/tel_ril_base.h` | M | U08 | 导入 serial 读取，保留本地请求退休机制。 |
| `services/tel_ril/include/tel_ril_manager.h` | M | U08 | 上游原字节 |
| `services/tel_ril/include/tel_ril_sim.h` | M | U08 | 上游原字节 |
| `services/tel_ril/src/tel_ril_base.cpp` | M | U08 | 导入 serial 读取，保留本地请求退休机制。 |
| `services/tel_ril/src/tel_ril_manager.cpp` | M | U08 | 上游原字节 |
| `services/tel_ril/src/tel_ril_sim.cpp` | M | U08 | 上游原字节 |
| `test/BUILD.gn` | M | U01, U08 | 上游原字节 |
| `test/core_service_test.gni` | M | U08 | 上游原字节 |
| `test/mock/mock_tel_ril_manager.h` | M | U08 | 上游原字节 |
| `test/unittest/core_service_gtest/BUILD.gn` | M | U05 | 上游原字节 |
| `test/unittest/core_service_gtest/network_search_coverage_test.cpp` | A | U05 | 上游原字节 |
| `test/unittest/core_service_gtest/zero_branch_test.cpp` | M | U08, U12 | 上游原字节 |
| `test/unittest/core_service_gtest/zero_branch_test_sim_ril.cpp` | M | U08 | 上游原字节 |
| `test/unittest/core_service_gtest/zero_branch_test_sim_ril2.cpp` | M | U08 | 上游原字节 |
| `test/unittest/esim_gtest/mock/include/mock_tel_ril_manager.h` | M | U08 | 上游原字节 |
| `test/unittest/sense_gtest/BUILD.gn` | A | U01 | 上游原字节 |
| `test/unittest/sense_gtest/sense_gtest.cpp` | A | U01, U04 | 上游原字节 |
| `test/unittest/sim_gtest/BUILD.gn` | M | U05 | 上游原字节 |
| `test/unittest/sim_gtest/card_file_detect_manager_coverage_test.cpp` | A | U05 | 上游原字节 |
| `test/unittest/sim_gtest/sim_file_gtest.cpp` | M | U08 | 上游原字节 |
| `test/unittest/tel_ril_gtest/tel_ril_common_test.cpp` | M | U08 | 上游原字节 |
| `test/unittest/utils_vcard_gtest/BUILD.gn` | M | U05 | 上游原字节 |
| `test/unittest/utils_vcard_gtest/contact_data_extra_test.cpp` | A | U05 | 上游原字节 |
| `test/unittest/utils_vcard_gtest/vcard_coverage_test.cpp` | A | U05 | 上游原字节 |
| `utils/codec/src/asn1_decoder.cpp` | M | U09 | 上游原字节 |
| `utils/common/include/telephony_permission.h` | M | U10 | 上游原字节 |
| `utils/common/src/telephony_common_utils.cpp` | M | U10 | 上游原字节 |
| `utils/common/src/telephony_permission.cpp` | M | U10 | 上游原字节 |

从 Git 获取完整提交和 diff。命令在工作仓根目录执行。

```sh
git fetch --no-tags https://gitcode.com/openharmony/telephony_core_service.git 26ab42bff524c23a080609d730ac750e97a47fae
git log --oneline 43ac8ae7df5b9c17c4efb3433415693d925b98c7..26ab42bff524c23a080609d730ac750e97a47fae
git diff --stat 43ac8ae7df5b9c17c4efb3433415693d925b98c7 26ab42bff524c23a080609d730ac750e97a47fae
git diff --name-status -M 43ac8ae7df5b9c17c4efb3433415693d925b98c7 26ab42bff524c23a080609d730ac750e97a47fae
git diff 43ac8ae7df5b9c17c4efb3433415693d925b98c7 26ab42bff524c23a080609d730ac750e97a47fae
```
