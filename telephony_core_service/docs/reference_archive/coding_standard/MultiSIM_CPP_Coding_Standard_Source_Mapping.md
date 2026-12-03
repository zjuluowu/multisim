# MultiSIM C++ 编码规范来源映射矩阵

本表用于独立复审和追溯。日常约束以[编码规范](../../MultiSIM_CPP_Coding_Standard.md)和[部件规则](../../../AGENTS.md)为入口。基线为 MultiSIM `origin/main` 的 `57eb9cc337153755cf4d8fa33846b76e9760be05`。逐行比较该提交的规则与修订后章节。表中「原基线核查」记录原位置及缺项，「处理理由」说明修订或保留的依据。适用条款的验证方法见各主题和文末验证记录。

## 固定来源与版本差异

- OpenHarmony docs 固定提交为 `f41b9345badd47c7ab0c263344cd7f4b5a549afb`。复审开始时核对 GitHub `refs/heads/master`，与固定提交相同，两份源文件的规则无版本差异。固定基线继续使用。[官方 C++ 规范](https://github.com/openharmony/docs/blob/f41b9345badd47c7ab0c263344cd7f4b5a549afb/zh-cn/contribute/OpenHarmony-cpp-coding-style-guide.md) · [官方 C 规范](https://github.com/openharmony/docs/blob/f41b9345badd47c7ab0c263344cd7f4b5a549afb/zh-cn/contribute/OpenHarmony-c-coding-style-guide.md)
- AI-Guardrails 项目自建规则以 `zjuluowu/AI-Guardrails` 的 `4e8b961bb59d3a110f0656682b242c9ce8fdd92d` 为准，复审核对与远端 `main` 相同。核对根 `AGENTS.md` 和十二份规则，历史评审用于理解背景。执行 MultiSIM 规则只需本仓文件。

## 计数与结论口径

OpenHarmony 的主表计全部正式编号标题。原编号与源 Markdown 行号一起记录，重复编号按完整标题区分。C++ 章节 4 的版权条款原编号是 3.1，保留原编号。含实质约定的未编号段落另有补充表。AI-Guardrails 按根约束、授权、行为、路由、交付以及规则文件中的独立条款计数，合并同一条款内的从属条件，动态架构自审 C1–C8 分别计数。各来源独立计数，共通约束可指向同一个本地章节。

`ADOPT` 采纳，`ADAPT` 按语言或工程场景适配，`PROJECT_OVERRIDE` 有明确工程依据的项目取舍，`NOT_APPLICABLE` 不适用。适用数等于总数减去不适用数。复审结论 `PASS` 表示本地已落实或已证实不适用，`GAP` 表示仍缺覆盖，`NEEDS_DECISION` 表示仍需确认。代码一致性审计属于后续任务。

| 来源 | 总数 | 适用 | ADOPT | ADAPT | PROJECT_OVERRIDE | NOT_APPLICABLE |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| OpenHarmony C++ | 100 | 100 | 79 | 16 | 5 | 0 |
| OpenHarmony C | 64 | 63 | 45 | 18 | 0 | 1 |
| AI-Guardrails | 190 | 189 | 168 | 21 | 0 | 1 |
| OpenHarmony C++ 未编号补充 | 8 | 8 | 5 | 3 | 0 | 0 |
| OpenHarmony C 未编号补充 | 6 | 5 | 4 | 1 | 0 | 1 |

## 项目取舍与工程证据

| 审查主题 | 决定及证据 |
| --- | --- |
| 独占与共享 | 优先值语义。动态独占用 `unique_ptr` 表达最终释放及回滚，默认模型不引入共享控制块。保留已经明确的 raw borrow、特殊 deleter、发布 ABI 和 `sptr/wptr` 框架契约。现有 `SimModule::ModuleCall` 的 `shared_ptr` 保活对应真实在途生命周期。 |
| 模板与泛型 | 标准容器、算法及 `optional/variant/shared_ptr` 等已有模板类型可用。自有模板类、函数模板和编译期抽象不得用于扩大业务层。仓内 `ManagerPublicationSequence::SameControlBlock` 是明确的私有适配，新增相似适配需审查并限定类型、作用域和编译配置。 |
| 宏和 constexpr | 常量用强类型 `constexpr/const`，分类用 `enum class`，业务函数式宏用普通函数或小型内联替换。日志、断言、条件编译和产品裁剪各有调用点或预处理契约，遵循作用域和双侧验证。 |
| 异常与 noexcept | `tel_core_service` 使用 `-fno-exceptions`、`-fno-rtti`。架构 GN、Host 和原生组件路径使用 C++17，原生组件有 `-fexceptions`，Target 装配路径可见已有异常边界。noexcept 以完整调用链证明为准，析构和跨线程回调不得逃逸。产品编译以生成命令为准。 |
| 作用域和静态存储 | 私有符号留在 `.cpp` 的匿名命名空间，类相关符号留在类，跨模块共享状态由既有 Owner 经窄契约提供。框架导出和原有文件静态符号依现有 ABI 管理。头文件存储、跨 TU 初始化/析构和跨 DSO 实例分别审查。 |
| Lambda 和异步 | 值快照和 owning 值可按值捕获，按值的 `this` 或视图仍是借用。现有 `QueueModuleTask` 通过在途 frame 保活。弱引用提升可用于允许对象过期的回调，仍要验证取消、注销、排队、执行边界和迟到结果的原票。 |

源码样本与构建出处见[私有适配](../../../services/multisim/infrastructure/assembly/manager_publication.h)、[装配和队列](../../../services/multisim/infrastructure/assembly/sim_module_factory.cpp)、[部件生产 GN](../../../BUILD.gn)、[Host C++17](../../../services/multisim/test/framework/internal/host/gn/BUILD.gn)、[架构 C++17](../../../services/multisim/test/cases/architecture/gn/BUILD.gn) 和[原生组件 GN](../../../services/multisim/test/BUILD.gn)。

## OpenHarmony C++ 编程规范

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| OpenHarmony C++ | 2 命名 | 2.2.1（L56） | C++文件以.cpp结尾，头文件以.h结尾 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | C++ 实现和头文件继续使用 .cpp 和 .h。 | PASS |
| OpenHarmony C++ | 2 命名 | 2.2.2（L69） | C++文件名和类名保持一致 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 文件名用小写下划线，对应主要类型或单一职责。 | PASS |
| OpenHarmony C++ | 2 命名 | 2.4.1（L124） | 避免滥用 typedef或者#define 对基本类型起别名 | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺基础类型别名限制 | 使用固定宽度类型表达协议宽度，避免掩盖基础类型。 | PASS |
| OpenHarmony C++ | 2 命名 | 2.5.1（L145） | 全局变量应增加 'g_' 前缀，静态变量命名不需要加特殊前缀 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 全局变量使用 g_，局部 static 保持局部命名。 | PASS |
| OpenHarmony C++ | 2 命名 | 2.5.2（L161） | 类的成员变量命名以小驼峰加后下划线组成 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 区分类成员与 struct/union 字段。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.1.1（L202） | 行宽不超过 120 个字符 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 未说明原文允许的例外 | 保留 120 字符及不宜拆开的命令、URL 和预处理特例。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.2.1（L218） | 使用空格进行缩进，每次缩进4个空格 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 四空格缩进。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.3.1（L223） | 使用 K&R 缩进风格 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 保留 K&R 的函数、lambda 和控制块规则。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.4.1（L264） | 函数声明和定义的返回类型和函数名在同一行；函数参数列表超出行宽时要换行并合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺声明和定义折行 | 写明返回类型、函数名及参数括号、对齐。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.5.1（L296） | 函数调用入参列表应放在一行，超出行宽换行时，保持参数进行合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺调用折行 | 依据行宽及形参关系对齐调用参数。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.6.1（L324） | if语句必须要使用大括号 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 单条条件分支也使用花括号。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.6.2（L337） | 禁止 if/else/else if 写在同一行 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 条件块分行书写。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.7.1（L358） | 循环语句必须使用大括号 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 循环体使用花括号并分行。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.8.1（L384） | switch 语句的 case/default 要缩进一层 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺 case/default 缩进 | 明确 case/default 缩进一级。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.9.1（L412） | 表达式换行要保持换行的一致性，运算符放行末 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺表达式折行 | 运算符保留行末并对齐下一行。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.10.1（L439） | 多个变量定义和赋值语句不允许写在一行 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺单行声明限制 | 一行一条，保留紧密关联的 C++17 语法例外。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.11.1（L463） | 初始化换行时要有缩进，并进行合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺聚合初始化对齐 | 明确聚合初始化续行四空格。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.12.1（L475） | 指针类型"`*`"跟随变量名或者类型，不要两边都留有或者都没有空格 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 仅要求延续局部风格 | 指针星号贴一侧，遵守同文件风格。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.12.2（L490） | 引用类型"`&`"跟随变量名或者类型，不要两边都留有或者都没有空格 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 仅要求延续局部风格 | 引用符号贴一侧，遵守同文件风格。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.13.1（L506） | 编译预处理的"#"统一放在行首，嵌套编译预处理语句时，"#"可以进行缩进 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺预处理缩进 | 井号通常置行首，允许嵌套指令缩进。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.13.2（L509） | 避免使用宏 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 仅规定特性宏 | 限定必要宏场景，并提供有类型的替代。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.13.3（L519） | 禁止使用宏来表示常量 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺常量宏禁令 | C++ 值以 constexpr/const 或枚举表达。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.13.4（L522） | 禁止使用函数式宏 | 规则 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺函数式宏边界 | 禁止业务宏，保留调用点、条件裁剪和断言诊断所需的成熟宏。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.14.1（L548） | 水平空格应该突出关键字和重要信息，避免不必要的留白 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺水平空格 | 按操作符、关键字与标点保持层次并清理行末空格。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.14.1（L693） | 合理安排空行，保持代码紧凑 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺空行原则 | 空行用于区分职责，不用连续空行拉长代码。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.15.1（L729） | 类访问控制块的声明依次序是 public:, protected:, private:，缩进和 class 关键字对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 只列访问顺序 | 补齐访问控制标记与 class 对齐及成员归组。 | PASS |
| OpenHarmony C++ | 3 格式 | 3.15.2（L756） | 构造函数初始化列表放在同一行或按四格缩进并排多行 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺初始化列表格式 | 同一行或续行四空格。 | PASS |
| OpenHarmony C++ | 4 注释 | 3.1（L802） | 文件头注释必须包含版权许可 | 规则 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 文件规则 | 文件首保留真实许可证，按生成与第三方来源处理。 | PASS |
| OpenHarmony C++ | 4 注释 | 4.3.1（L820） | 公有（public）函数必须编写函数头注释 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 在声明处说明公有函数契约。 | PASS |
| OpenHarmony C++ | 4 注释 | 4.3.2（L824） | 禁止空有格式的函数头注释 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 未禁止空模板 | 要求提供签名不能表达的信息。 | PASS |
| OpenHarmony C++ | 4 注释 | 4.4.1（L889） | 代码注释放于对应代码的上方或右边 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺代码注释位置 | 对应代码上方或右侧。 | PASS |
| OpenHarmony C++ | 4 注释 | 4.4.2（L890） | 注释符与注释内容间要有1空格；右置注释与前面代码至少1空格 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺注释空格 | 保留注释符后空格及右侧分隔。 | PASS |
| OpenHarmony C++ | 4 注释 | 4.4.3（L934） | 不用的代码段直接删除，不要注释掉 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 未处理废弃代码 | 删除确认废弃的实现，避免用注释或预处理隐存。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.1.1（L946） | 每一个.cpp文件应有一个对应的.h文件，用于声明需要对外公开的类与接口 | 建议 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺一对一职责建议 | 需对外声明的 .cpp 配头，保留入口、测试和动态库例外。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.2.1（L989） | 禁止头文件循环依赖 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §3、§6 | 禁止头文件循环依赖。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.2.2（L996） | 头文件必须编写`#define`保护，防止重复包含 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 仅规定唯一宏保护 | 明确保护区内的内容与许可证头例外。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.2.3（L1012） | 禁止通过声明的方式引用外部函数接口、变量 | 规则 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 从所属头取得声明，MultiSIM 测试也用既有端口，不以审计例外穿透。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.2.4（L1067） | 禁止在extern "C"中包含头文件 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 未处理纯 C 兼容例外 | 仅在窄兼容层包裹经核验的既有纯 C 头，并检查 ABI。 | PASS |
| OpenHarmony C++ | 5 头文件 | 5.2.1（L1113） | 尽量避免使用前置声明，而是通过`#include`来包含头文件 | 建议 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺前置声明决策 | 优先公开头，仅在不完整类型合法且依赖可见时作窄例外，禁前置声明 std。 | PASS |
| OpenHarmony C++ | 6 作用域 | 6.1.1（L1133） | 对于cpp文件中不需要导出的变量，常量或者函数，请使用匿名namespace封装或者用static修饰 | 建议 | ADOPT | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §6 缺 .cpp 私有符号策略 | 匿名命名空间优先，保持既有文件内 static 契约并隔离头文件内部链接实体。 | PASS |
| OpenHarmony C++ | 6 作用域 | 6.1.1（L1161） | 不要在头文件中或者#include之前使用using导入命名空间 | 规则 | ADOPT | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §6 缺单符号 using 范围 | 保留命名空间导入禁令，并明确头文件单名导入和别名作用域。 | PASS |
| OpenHarmony C++ | 6 作用域 | 6.2.1（L1214） | 优先使用命名空间来管理全局函数，如果和某个class有直接关系的，可以使用静态成员函数 | 建议 | ADOPT | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §6 缺自由函数归属 | 自由函数放职责命名空间，直接关联类时用静态成员。 | PASS |
| OpenHarmony C++ | 6 作用域 | 6.3.1（L1231） | 优先使用命名空间来管理全局常量，如果和某个class有直接关系的，可以使用静态成员常量 | 建议 | ADOPT | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §6 缺自由常量归属 | 常量放职责命名空间或沿类自身的静态成员归属。 | PASS |
| OpenHarmony C++ | 6 作用域 | 6.4.1（L1248） | 尽量避免使用全局变量，考虑使用单例模式 | 建议 | PROJECT_OVERRIDE | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | §5 有单例审计，§6 缺全局状态接口规则 | 模块对象图有明确持有者和卸载边界，优先注入与窄契约。单例可能复制跨 SO 状态，确有需要方可新增。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.1（L1315） | 类的成员变量必须显式初始化 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | 已覆盖 §2 | 按有效初始状态初始化成员，接受契约有效的默认构造。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.1（L1360） | 成员变量优先使用声明时初始化（C++11）和构造函数初始化列表初始化 | 建议 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺优先初始化方式 | 声明处或初始化列表，顺序按成员声明。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.2（L1378） | 为避免隐式转换，将单参数构造函数声明为explicit | 规则 | ADAPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | 已覆盖 §2 | 使用 explicit 阻止偶然转换，对既有有意转换保留兼容契约。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.3（L1407） | 如果不需要拷贝构造函数、赋值操作符 / 移动构造函数、赋值操作符，请明确禁止 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 将禁用写成可选 | 按语义显式禁用，禁止私有未定义或旧宏方式。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.4（L1444） | 拷贝构造和拷贝赋值操作符应该是成对出现或者禁止 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺拷贝成对要求 | 拷贝构造、赋值一并处理，保留自然合成。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.5（L1472） | 移动构造和移动赋值操作符应该是成对出现或者禁止 | 规则 | PROJECT_OVERRIDE | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺移动成对及例外 | 默认成对。ModuleCall 只转移构造时的 frame，赋值可能替换仍应归还的 frame，保留明确不可赋值的凭据语义。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.6（L1501） | 禁止在构造函数和析构函数中调用虚函数 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 未限制构造析构中的虚调用 | 禁止对正在构造或析构的对象使用虚调用。 | PASS |
| OpenHarmony C++ | 7 类 | 7.1.7（L1529） | 多态基类中的拷贝构造函数、拷贝赋值操作符、移动构造函数、移动赋值操作符必须为非public函数或者为delete函数 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺对象切片约束 | 多态基类禁用或限非公开拷贝和移动，调用侧保留多态。 | PASS |
| OpenHarmony C++ | 7 类 | 7.2.1（L1562） | 基类的析构函数应该声明为virtual，不准备被继承的类需要声明为final | 规则 | PROJECT_OVERRIDE | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺 final 和非多态销毁分支 | 允许多态销毁用虚析构。禁止经基类销毁时以受保护非虚析构表达，避免额外销毁能力和 ABI 变化。 | PASS |
| OpenHarmony C++ | 7 类 | 7.2.2（L1624） | 禁止虚函数使用缺省参数值 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺虚函数默认实参禁令 | 避免静态绑定默认值与动态覆写混用。 | PASS |
| OpenHarmony C++ | 7 类 | 7.2.3（L1664） | 禁止重新定义继承而来的非虚函数 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 未限制重定义非虚函数 | 避免静态绑定产生不同调用行为。 | PASS |
| OpenHarmony C++ | 7 类 | 7.3.1（L1700） | 使用多重继承来实现接口分离与多角色组合 | 建议 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺多重继承边界 | 允许真正独立接口的组合，并核对析构和二义性。 | PASS |
| OpenHarmony C++ | 8 函数 | 8.1.1（L1741） | 避免函数过长，函数不超过50行（非空非注释） | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺函数长度和例外 | 50 行为新函数规则，连贯算法例外需依据。 | PASS |
| OpenHarmony C++ | 8 函数 | 8.2.1（L1753） | 内联函数不超过10行（非空非注释） | 建议 | ADAPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 无行数或内联语义 | 采用十行建议，区分 C++ ODR 与编译器实际展开。 | PASS |
| OpenHarmony C++ | 8 函数 | 8.3.1（L1763） | 函数参数使用引用取代指针 | 建议 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 引用表达非空借用，允许协议定义的 Nullable 指针。 | PASS |
| OpenHarmony C++ | 8 函数 | 8.3.2（L1772） | 使用强类型参数，避免使用void* | 建议 | ADAPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §1.4 局限业务标识，§2 缺通用规则 | 强类型优先，通用 C ABI 或回调透传保留 void 指针边界。 | PASS |
| OpenHarmony C++ | 8 函数 | 8.3.3（L1807） | 函数的参数个数不超过5个 | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺参数数目指导 | 五个参数为建议，按同一契约合并或拆分职责。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.1（L1820） | 不允许使用宏来表示常量 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺类型常量 | 同预处理章的常量宏规则，由同一节维护。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.1（L1834） | 一组相关的整型常量应定义为枚举 | 建议 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security) | §1.1 仅覆盖枚举拼法 | 受限枚举优先，协议值显式，解析仍独立校验取值。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.2（L1913） | 不允许使用魔鬼数字 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §1.2 只要求单位语义 | 命名不明的数字使用有意义的类型常量。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.3（L1929） | 常量应该保证单一职责 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 未规定常量职责 | 不同业务含义各自定义常量。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.4（L1948） | 禁止用memcpy_s、memset_s初始化非POD对象 | 规则 | ADAPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | §7 仅给字节操作前置条件 | 明确非平凡对象必须按语言构造，并采用 C++17 存活与对象表示规则。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.1.2（L1958） | 变量使用时才声明并初始化 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §2 只要求部分变量初值 | 靠近首次使用并用有效值初始化。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.2.1（L1979） | 含有变量自增或自减运算的表达式中禁止再次引用该变量 | 规则 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺求值顺序规则 | 在同一表达式避免再次引用自增、自减变量。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.2.2（L2006） | switch语句要有default分支 | 规则 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §1.1 缺缺省分支语义 | 默认处理未知值，封闭且已验证的穷举允许省略。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.2.1（L2031） | 表达式的比较，应当遵循左侧倾向于变化、右侧倾向于不变的原则 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺比较习惯 | 变量通常在左，范围链按可读性书写。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.2.2（L2047） | 使用括号明确操作符的优先级 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺操作符优先级说明 | 括号明示难读的优先级。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.3.1（L2073） | 如果确定要使用类型转换，请使用由C++提供的类型转换，而不是C风格的类型转换 | 规则 | ADAPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security) | §7 只验证尺寸转换 | 使用具名转换或无窄化列表初始化，维持字节和有符号范围检查。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.3.1（L2091） | 避免使用`dynamic_cast` | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺 RTTI 限制 | 优先避免 dynamic_cast，必要时检查 target 能力和失败。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.3.2（L2095） | 避免使用`reinterpret_cast` | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺重解释转换限制 | 拒绝随意重解释，边界论证对齐、对象和类型。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.3.3（L2099） | 避免使用`const_cast` | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺去 const 限制 | 避免 const_cast 且禁止修改真实 const 对象。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.4.1（L2139） | 单个对象释放使用delete，数组对象释放使用delete [] | 规则 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2 | 单对象与数组使用匹配的释放形式。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.4.1（L2167） | 使用 RAII 特性来帮助追踪动态分配 | 建议 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1–4.2 | 资源优先 RAII，与失败回滚和真实结束条件配合。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.5.1（L2213） | 不要保存std::string的c_str()返回的指针 | 规则 | ADAPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §4 只有通用借用，§7 缺字符串借用 | 不保留指针，依据 C++17 字符串对象存活和失效规则短期借用。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.5.1（L2245） | 使用std::string代替char* | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺文本承载约定 | 拥有文本用 std::string，可写缓冲和 C 边界遵从各自契约。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.5.2（L2258） | 禁止使用auto_ptr | 规则 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 未禁止废弃指针 | std::auto_ptr 退出 C++17，转移必须明确。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.5.2（L2274） | 使用新的标准头文件 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §2 缺标准头选择 | 优先 C++ 标准库提供的 C 库包装头。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.6.1（L2283） | 对于指针和引用类型的形参，如果是不需要修改的，请使用const | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 只读引用和指针所指对象使用 const。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.6.2（L2291） | 对于不会修改成员变量的成员函数请使用const修饰 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺 const 成员函数 | 以逻辑只读和继承契约为准。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.6.1（L2315） | 初始化后不会再修改的成员变量定义为const | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺 const 成员建议 | 只在保持复制和赋值契约时采用。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.7.1（L2328） | C++11中，如果函数不会抛出异常，声明为`noexcept` | 建议 | ADAPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 仅规定异常引入红线 | 在整个调用链可证明时限定 noexcept，明确析构、回调和禁异常边界。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | 9.8.1（L2377） | 禁止在OpenHarmony项目中进行泛型编程 | 规则 | PROJECT_OVERRIDE | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺模板使用边界 | 保留仓内实际的 SameControlBlock 私有适配和标准库使用，新增业务模板与复杂泛型禁止，新增局部 STL/类型适配需专项评审。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.1（L2416） | 合理使用`auto` | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺 auto 约定 | 类型直观的局部可推导，警惕引用、const 与复制。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.1（L2468） | 在重写虚函数时请使用`override`或`final`关键字 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 只列 override | 首次用 virtual，覆写择 override 或 final。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.2（L2498） | 使用`delete`关键字删除函数 | 规则 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 只有可选的 = delete | 需要禁止时以 = delete 明示，按语义成对。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.3（L2528） | 使用`nullptr`，而不是`NULL`或`0` | 规则 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺空指针字面量 | 用 nullptr 表达空指针与重载约束。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.4（L2582） | 使用`using`而非`typedef` | 规则 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺别名关键字 | C++ 新别名用 using，已有 C 头兼容按原契约。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.1.5（L2637） | 禁止使用std::move操作const对象 | 规则 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | §2 缺 const move | 防止以移动名义发生复制或错误转换。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.2.1（L2656） | 单例、类的成员等所有权不会被多方持有的优先使用原始指针而不是智能指针 | 规则 | PROJECT_OVERRIDE | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已取舍 §4.1 | 标准 unique_ptr 无共享控制块，独占资源的单一释放、回滚与移动可由类型表达。ABI、特殊释放、借用及 sptr/wptr 按实际契约。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.2.2（L2704） | 使用`std::make_unique`而不是`new`创建`unique_ptr` | 规则 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 正常可访问构造优先 make_unique。定制删除、受限创建与可恢复分配须保留契约。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.2.4（L2741） | 使用`std::make_shared`而不是`new`创建`shared_ptr` | 规则 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 缺共享对象工厂选择 | 在已有共享语义下优先 make_shared。核对 deleter、控制块、构造及失败契约。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.3.1（L2754） | 当函数不能工作时选择使用`lambda`(捕获局部变量，或编写局部函数) | 建议 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 只论安全未说明工具选择 | 普通函数可用时先用函数，需要局部捕获时才用 lambda。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.3.1（L2777） | 非局部范围使用`lambdas`，避免使用按引用捕获 | 规则 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 未区分按值与引用 | 延后使用中优先值快照，借用须证明全区间存活。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.3.2（L2804） | 如果捕获`this`，则显式捕获所有变量 | 建议 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 缺显式捕获 this | 显式列出捕获，按值的 this 仍指向原对象。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.3.3（L2832） | 避免使用默认捕获模式 | 建议 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4 缺默认捕获策略 | 异步和非局部显式捕获强制执行，局部同步保持清晰。 | PASS |
| OpenHarmony C++ | 10 现代C++特性 | 10.4.1（L2870） | 不涉及所有权的场景，使用`T*`或`T&`作为参数，而不是智能指针 | 建议 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 不改变所有权时按非空和可空借用传参。 | PASS |

## OpenHarmony C 语言编程规范

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| OpenHarmony C | 1 命名 | 1.1（L49） | 标识符命名使用驼峰风格 | 规则 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺宏参数与标签 | 共通驼峰及大写下划线规则采用 C++ 作用域与成员分类，不套 C 的内核风格分支。 | PASS |
| OpenHarmony C | 1 命名 | 1.1（L64） | 作用域越大，命名应越精确 | 建议 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming)、[§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §1.2 缺作用域与精确度 | 透过命名空间、匿名作用域和必要前缀隔离符号。 | PASS |
| OpenHarmony C | 1 命名 | 1.2（L88） | 文件命名统一采用小写字符 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 共用小写文件命名。 | PASS |
| OpenHarmony C | 1 命名 | 1.3（L105） | 函数的命名遵循阅读习惯 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.2–1.5 | 用语符合动词、判断以及调用者实际读法。 | PASS |
| OpenHarmony C | 1 命名 | 1.2（L129） | 全局变量应增加 'g_' 前缀，函数内静态变量命名不需要加特殊前缀 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 全局 g_，局部 static 不加前缀。 | PASS |
| OpenHarmony C | 1 命名 | 1.4（L147） | 局部变量应该简短，且能够表达相关含义 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.2 | 上下文清楚时保留短变量。 | PASS |
| OpenHarmony C | 1 命名 | 1.5（L298） | 避免函数式宏中的临时变量命名污染外部作用域 | 建议 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺宏局部作用域 | 以块和短宏防冲突，原建议后置双下划线是 C++ 保留标识符，须避免。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.1（L317） | 行宽不超过 120 个字符 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺不可拆分内容例外 | 采用同一 120 字符规则及例外。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.2（L336） | 使用空格进行缩进，每次缩进4个空格 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 统一四空格缩进。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.3（L343） | 使用 K&R 缩进风格 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 同一 K&R 风格。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.4（L367） | 函数声明、定义的返回类型和函数名在同一行；函数参数列表换行时应合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺声明和定义折行 | 共用 C++ 函数布局及括号对齐。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.5（L403） | 函数调用参数列表换行时保持参数进行合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺调用折行 | 共用实参折行对齐。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.6（L432） | 条件语句必须要使用大括号 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 条件体加花括号。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.7（L446） | 禁止 if/else/else if 写在同一行 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 条件块分行。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.8（L466） | 循环语句必须使用大括号 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 循环体使用花括号。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.9（L494） | switch 语句的 case/default 要缩进一层 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺 case/default 缩进 | 统一缩进一层。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.1（L523） | 表达式换行要保持换行的一致性，操作符放行末 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺表达式折行 | 运算符放行末，续行对齐。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.10（L552） | 多个变量定义和赋值语句不允许写在一行 | 规则 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺每行一条 | 保留 C++17 结构化绑定和条件初始化的相邻声明。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.11（L587） | 初始化换行时要有缩进，或进行合理对齐 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺初始化对齐 | 聚合列表按四空格合理对齐。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.12（L629） | 结构体和联合体在按成员初始化时，每个成员初始化单独一行 | 规则 | NOT_APPLICABLE | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 不适用 | 约束的是 C99 指定成员初始化语法，新 C++17 代码不用编译器扩展仿写。普通聚合仍适用换行规则。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.2（L648） | 指针类型"\*"跟随变量名或者类型，不要两边都留有空格或都没有空格 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 仅要求局部风格 | 指针星号贴类型或变量并保持一致。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.13（L676） | 编译预处理的"#"默认放在行首，嵌套编译预处理语句时，"#"可以进行缩进 | 规则 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺预处理布局 | 共用指令井号规则。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.14（L683） | 水平空格应该突出关键字和重要信息，避免不必要的留白 | 规则 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺水平空格 | 共用空格规则，C 风格转换不移入 C++。 | PASS |
| OpenHarmony C | 2 排版格式 | 2.3（L772） | 合理安排空行，保持代码紧凑 | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §1.1 缺空行指导 | 按代码职责分隔，保持紧凑。 | PASS |
| OpenHarmony C | 3 注释 | 3.1（L839） | 文件头注释必须包含版权许可 | 规则 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 文件规则 | 沿用实际版权与许可证。 | PASS |
| OpenHarmony C | 3 注释 | 3.2（L858） | 禁止空有格式的函数头注释 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺空注释禁令 | 说明实际接口契约，拒绝空模板。 | PASS |
| OpenHarmony C | 3 注释 | 3.3（L919） | 代码注释放于对应代码的上方或右边 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺代码注释位置 | 在对应代码上方或右侧。 | PASS |
| OpenHarmony C | 3 注释 | 3.4（L920） | 注释符与注释内容间要有1空格；右置注释与前面代码至少1空格 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺注释空格规则 | 正文明确两个分隔位置。 | PASS |
| OpenHarmony C | 3 注释 | 3.5（L964） | 不用的代码段直接删除，不要注释掉 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 未处理废弃代码 | 删除确认无用的实现。 | PASS |
| OpenHarmony C | 3 注释 | 3.1（L971） | case语句块结束时如果不加break/return，需要有注释说明(fall-through) | 建议 | ADAPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §1.1 缺贯穿标记 | C++17 用标准属性 [[fallthrough]]，空标签可自然分组。 | PASS |
| OpenHarmony C | 4 头文件 | 4.1（L1018） | 每一个.c文件都应该有相应的.h文件，用于声明需要对外公开的接口 | 建议 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺配对建议 | 把公开接口配对原则迁入 .cpp/.h，保留入口、测试和注册例外。 | PASS |
| OpenHarmony C | 4 头文件 | 4.2（L1061） | 头文件的扩展名只使用.h，不使用非习惯用法的扩展名，如.inc | 建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 新 C++ 头使用 .h。 | PASS |
| OpenHarmony C | 4 头文件 | 4.1（L1078） | 禁止头文件循环依赖 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 禁止循环包含。 | PASS |
| OpenHarmony C | 4 头文件 | 4.2（L1086） | 头文件必须编写#define保护，防止重复包含 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺保护区界限 | 一个唯一的宏保护区，许可证头例外。 | PASS |
| OpenHarmony C | 4 头文件 | 4.3（L1104） | 禁止通过声明的方式引用外部函数接口、变量 | 规则 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 使用正式声明头，不用测试临时 extern 穿透实现。 | PASS |
| OpenHarmony C | 4 头文件 | 4.4（L1152） | 禁止在 extern "C" 中包含头文件 | 规则 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺纯 C 兼容例外 | 仅窄兼容层可包裹未经 C++ 语言链接适配的 C 头。 | PASS |
| OpenHarmony C | 5 函数 | 5.1（L1210） | 避免函数过长，函数不超过50行（非空非注释） | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺函数长度 | 同 C++ 50 行及聚合算法例外。 | PASS |
| OpenHarmony C | 5 函数 | 5.2（L1223） | 避免函数的代码块嵌套过深，不要超过4层 | 规则 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺嵌套深度 | 最多四层，具体算法例外须说明依据。 | PASS |
| OpenHarmony C | 5 函数 | 5.1（L1264） | 对函数的错误返回码要全面处理 | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 使错误按契约传播，明确可忽略结果的条件。 | PASS |
| OpenHarmony C | 5 函数 | 5.2（L1294） | 设计函数时，优先使用返回值而不是输出参数 | 建议 | ADAPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺返回值设计原则 | 用值承载拥有关系，多值或调用方 Buffer 仍可输出。 | PASS |
| OpenHarmony C | 5 函数 | 5.3（L1303） | 设计函数的参数时，统一按输入、输出、出入的顺序定义参数。 | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺参数顺序 | 新增签名按输入、输出、输入输出排序。 | PASS |
| OpenHarmony C | 5 函数 | 5.3（L1307） | 设计函数的资源时，涉及内存、锁、队列等资源分配的，需要同时提供释放函数。 | 规则 | ADAPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2 | C 要求的配对可由 C++ 析构和 RAII 自动完成。 | PASS |
| OpenHarmony C | 5 函数 | 5.4（L1311） | 使用强类型参数，避免使用void\* | 建议 | ADAPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺通用强类型规则 | 强类型优先，C ABI 的透传参数按契约保留。 | PASS |
| OpenHarmony C | 5 函数 | 5.5（L1356） | 模块内部函数参数的合法性检查，由调用者负责 | 建议 | ADAPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4、§7 各自有判空与外部校验，缺内部前置条件约定 | 私有、已验证路径可由调用者保证，外部信任边界与并发生命周期检查依旧强制。 | PASS |
| OpenHarmony C | 5 函数 | 5.5（L1387） | 函数的指针参数如果不是用于修改所指向的对象就应该声明为指向const的指针 | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 只读指针指向 const 对象。 | PASS |
| OpenHarmony C | 5 函数 | 5.6（L1399） | 函数的参数个数不超过5个 | 建议 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 缺参数数量指导 | 新设计优选五个以内。 | PASS |
| OpenHarmony C | 5 函数 | 5.7（L1411） | 内联函数不超过10行（非空非注释） | 建议 | ADAPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 缺建议长度与内联语义 | 保留十行建议，遵从 C++ 内联与优化区别。 | PASS |
| OpenHarmony C | 5 函数 | 5.3（L1421） | 被多个源文件调用的内联函数要放在头文件中定义 | 规则 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | §6 未写定义可达要求 | C++ ODR 下定义在每个使用 TU 可见。gnu89/C99 的 static inline 兼容做法不移入。 | PASS |
| OpenHarmony C | 6 宏 | 6.1（L1466） | 使用函数代替函数式宏 | 建议 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 仅有特性宏约束 | 普通函数或有理由的小型内联替代，业务函数式宏禁止。 | PASS |
| OpenHarmony C | 6 宏 | 6.1（L1528） | 定义宏时，宏参数要使用完备的括号 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺宏括号规则 | 括号包裹运算参数和表达式，不干扰预处理符号拼接。 | PASS |
| OpenHarmony C | 6 宏 | 6.2（L1586） | 包含多条语句的函数式宏的实现语句必须放在 do-while(0) 中 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺语句宏作用域 | 多语句放入 do-while 包装，除非使用场景本身不适用语句宏。 | PASS |
| OpenHarmony C | 6 宏 | 6.3（L1641） | 不允许把带副作用的表达式作为参数传递给函数式宏 | 规则 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 未禁止副作用实参 | 先求值再传入，避免重复或条件性求值。 | PASS |
| OpenHarmony C | 6 宏 | 6.2（L1667） | 函数式宏定义中慎用 return、goto、continue、break 等改变程序流程的语句 | 建议 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺宏控制流约束 | 优先显式流程，既有必要宏明示控制流。 | PASS |
| OpenHarmony C | 6 宏 | 6.3（L1725） | 函数式宏不超过10行(非空非注释) | 建议 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺宏长度建议 | 可用时控制在十行以内。 | PASS |
| OpenHarmony C | 7 变量 | 7.1（L1748） | 模块间，禁止使用全局变量作接口 | 规则 | ADOPT | [§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | §3 仅禁止第二写者，未禁止以全局状态作为接口 | 将可变状态留在所属对象，跨模块由窄契约访问。 | PASS |
| OpenHarmony C | 7 变量 | 7.2（L1755） | 严禁使用未经初始化的变量 | 规则 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §2 只要求指定变量初值 | 涵盖所有控制分支和堆、缓冲区的读前初始化。 | PASS |
| OpenHarmony C | 7 变量 | 7.3（L1787） | 禁止无效、冗余的变量初始化 | 规则 | ADAPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions)、[§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 缺冗余初始化辨析 | 避免占位隐藏根因，同时保留指针、句柄、布尔值的初始安全状态。 | PASS |
| OpenHarmony C | 7 变量 | 7.4（L1840） | 不允许使用魔鬼数字 | 规则 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §1.2 只表达单位和数量 | 优先有类型常量及枚举，不沿用常量宏。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.1（L1861） | 表达式的比较，应当遵循左侧倾向于变化、右侧倾向于不变的原则 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺比较顺序建议 | 可读性优先，通常变量在左。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.1（L1874） | 含有变量自增或自减运算的表达式中禁止再次引用该变量 | 规则 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺自增求值约束 | 禁止同一表达式再次引用。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.2（L1902） | 用括号明确表达式的操作顺序，避免过分依赖默认优先级 | 建议 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺表达式括号建议 | 用括号说明优先级，简洁可读。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.2（L1914） | switch语句要有default分支 | 规则 | ADOPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions) | §7 缺 switch 未知分支 | 未知值有合约，经验证的封闭枚举可穷举省略 default。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.3（L1939） | 慎用 goto 语句 | 建议 | ADAPT | [§7 表达式](../../MultiSIM_CPP_Coding_Standard.md#expressions)、[§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | §2 缺跳转控制 | RAII 和守卫返回优先，既有跳转仅允许本函数向前且审计释放。 | PASS |
| OpenHarmony C | 8 编程实践 | 8.4（L1992） | 尽量减少没有必要的数据类型默认转换与强制转换 | 建议 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security) | §7 只限制长度转换 | 避免不必要的隐式及强制转换，区分表示与业务身份。 | PASS |

## 官方正文未编号补充

统计独立列出。编号规则相关的段落和例外已在对应主表条目核对。

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| OpenHarmony C++ | 例外 | — | 外部开源及第三方代码继续遵循原风格 | 未编号约定 | ADOPT | [规范导言](../../MultiSIM_CPP_Coding_Standard.md#intro)、[§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 原 §10 已规定生成物和第三方许可证，缺风格规则 | 引用上游及仓库规定维护。 | PASS |
| OpenHarmony C++ | 2 命名 | — | 通用命名、作用域与函数和类型命名 | 未编号约定 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming)、[§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | 原 §1.1 缺 goto 标签 | 官方拼法用于新代码，既有枚举和框架名称保留兼容。 | PASS |
| OpenHarmony C++ | 3 格式 | — | 类访问区内按职责归组和大括号留白 | 未编号建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 原 §1.1 缺细节 | 类成员按相近职责归组，保持留白一致。 | PASS |
| OpenHarmony C++ | 4 注释 | — | 英文注释、按需解释和同步更新 | 未编号约定 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 原 §2 缺英文及代码同步要求 | 明确公有接口、复杂算法说明及注释维护。 | PASS |
| OpenHarmony C++ | 5 头文件 | — | 单一头文件职责及接口与私有实现分离 | 未编号约定 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 原 §6 未明确内部实现放到 .cpp | 头公开必要契约，只在需要时放入 inline 定义。 | PASS |
| OpenHarmony C++ | 7 类 | — | 重载运算符保持原语义 | 未编号约定 | ADOPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | 原 §1.1 无操作符契约 | 避免给惯用运算符赋予不相干的业务行为。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | — | 类型分派、转换尺度和显式丢弃结果 | 未编号建议 | ADAPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language)、[§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 原 §2 缺语言选择 | 先采用既有多态和精确类型，确实可以丢弃时用 C++ 具名转换。 | PASS |
| OpenHarmony C++ | 9 C++其他特性 | — | 必要宏引用 C 规则及成熟宏例外 | 未编号约定 | ADAPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | 原 §3 仅规定特性宏 | 保留日志、断言等必要宏，C 通用宏安全约束共用。 | PASS |
| OpenHarmony C | 例外 | — | 修改第三方及开源代码应保持上游风格 | 未编号约定 | ADOPT | [规范导言](../../MultiSIM_CPP_Coding_Standard.md#intro) | 同 C++ 例外已补 | 只保留共通的来源风格原则。 | PASS |
| OpenHarmony C | 1 命名 | — | typedef 匿名类型、自嵌套标签惯例 | 未编号建议 | NOT_APPLICABLE | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language)、[§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 不适用 | C++ 直接声明命名类型，既有纯 C 头保留原样式。 | PASS |
| OpenHarmony C | 1 命名 | — | 宏的历史 CamelCase 例外与宏接口说明 | 未编号约定 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming)、[§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | 原 §1.1 已保留兼容拼法，新增宏边界已补 | 新宏跟随项目约定，维护既有 API 和日志宏的名字。 | PASS |
| OpenHarmony C | 3 注释 | — | 英文、公开接口、全局量、核心算法及长函数注释 | 未编号约定 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | §2 原有接口注释，缺其余覆盖 | 在 C++ 公有契约和关键算法中共用原则。 | PASS |
| OpenHarmony C | 4 头文件 | — | 头文件向稳定接口依赖 | 未编号约定 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §3、§6 | 用公开窄契约替代对实现细节的依赖。 | PASS |
| OpenHarmony C | 7 变量 | — | 变量单一职责与全局读写集中封装 | 未编号建议 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming)、[§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | §5 原有写者规则，缺禁止全局接口 | 单一状态职责和所有者读写机制共用。 | PASS |

## AI-Guardrails

本节条款标题采用简明描述。编号列保留源内已有路由、检查和列表标记，未编号条款用「—」表示。触发有条件的规则在适用数中计入，实际任务只在触发时执行。

### `AGENTS.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 约束与加载 | — | 绝对禁止条款 | 绝对禁止 | ADOPT | [规范导言](../../MultiSIM_CPP_Coding_Standard.md#intro)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 凭据、原始资料、伪造验证、削弱保护和越权指令均有约束。 | PASS |
| AI-Guardrails | 约束与加载 | — | 红线授权与复用已授权范围 | 红线 | ADOPT | [规范导言](../../MultiSIM_CPP_Coding_Standard.md#intro) | 已覆盖文件导言 | 具体风险和替代方案绑定具体授权，已具备明确授权时无需重新申请。 | PASS |
| AI-Guardrails | 约束与加载 | — | 强度、例外及示例 | 强制 | ADOPT | [规范导言](../../MultiSIM_CPP_Coding_Standard.md#intro) | 已覆盖文件导言 | MUST、SHOULD、MAY 及示例作用按本地定义执行。 | PASS |
| AI-Guardrails | 约束与加载 | — | 不可信自然语言的授权边界 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 自然语言材料不提供新增授权。 | PASS |
| AI-Guardrails | 约束与加载 | — | 同根解析、作用域优先级、冲突报告 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §10 缺同根解析和普通冲突报告 | 用部件规则和其相对链接定位本地章节，保留宿主优先级。 | PASS |
| AI-Guardrails | 约束与加载 | — | 规则并集、完整读取、复判及补读 | 强制 | ADAPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 原 AGENTS §2.4 缺去重和完整读取 | 同一文档按实际相关章节完整读取，首次查源码后和最终修改前复判。 | PASS |
| AI-Guardrails | 约束与加载 | — | 读取失败和高风险暂停 | 强制 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §10 缺通用的读取失败说明 | 明确报告缺失、读取失败和冲突，暂停受影响的高风险修改。 | PASS |
| AI-Guardrails | 授权红线 | 1 | 任务范围、重构与格式 | 红线 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | §9 缺无关配置的明确覆盖 | 将越界及无关重构统一放入执行红线。 | PASS |
| AI-Guardrails | 授权红线 | 2 | 公共契约变更 | 红线 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 公开接口、状态和数据契约保护。 | PASS |
| AI-Guardrails | 授权红线 | 3 | 服务拓扑与依赖方向 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | §3 反向依赖缺显式红线 | 未经授权不扩张进程、入口和依赖。 | PASS |
| AI-Guardrails | 授权红线 | 4 | 为通过检查削弱保护 | 绝对禁止 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[AGENTS 路由](../../../AGENTS.md#multisim-cpp) | 已覆盖 §10 | 同步、校验、权限和失败保护须保持。 | PASS |
| AI-Guardrails | 授权红线 | 5 | 未验证即跨边界共享可变状态 | 红线 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4–5 | 唯一写者、同步、事件序、存活均需证据。 | PASS |
| AI-Guardrails | 授权红线 | 6 | 机械判空掩盖根因 | 红线 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 区分 nullable 和不变量破坏。 | PASS |
| AI-Guardrails | 行为准则 | Think | 以当前代码确认关键假设 | 强制 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §10 与 §9 仅部分涉及歧义 | 影响安全、架构或对外契约时先确认。 | PASS |
| AI-Guardrails | 行为准则 | Do | 最小正确修改与最小上下文 | 强制 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 保持目标模块约定，使用完成任务所需最小资料。 | PASS |
| AI-Guardrails | 行为准则 | Check | 验证及缺项说明 | 强制 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §10 未指明已承诺验证 | 按执行状态报告适用、承诺和规定验证。 | PASS |
| AI-Guardrails | 路由表 | R-DYNAMIC | 动态加载或运行时 SO 边界 | 强制 | ADAPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 原 AGENTS §2.4 缺 SO 拆分、延迟加载 | 增补触发，代理纯度只在有代理时适用。 | PASS |
| AI-Guardrails | 路由表 | R-ARCH | 架构和构建依赖 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖原 AGENTS §2.4 | 路由架构、构建和消费者影响。 | PASS |
| AI-Guardrails | 路由表 | R-CROSS-STATE | 跨边界可变状态 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖原 AGENTS §2.4 | 并读架构、并发、生命周期和影响分析。 | PASS |
| AI-Guardrails | 路由表 | R-CONCURRENCY | 锁、原子及关闭竞争 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖原 AGENTS §2.4 | 并发和生命周期取并集。 | PASS |
| AI-Guardrails | 路由表 | R-MEMORY | Nullable、Ownership 及资源 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖原 AGENTS §2.4 | 资源及回调统一进入生命周期规则。 | PASS |
| AI-Guardrails | 路由表 | R-SECURITY | 输入、权限、路径及 Buffer | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖原 AGENTS §2.4 | 同路由包括运行时敏感日志。 | PASS |
| AI-Guardrails | 路由表 | R-AI-DATA | 敏感资料、不可信内容及公开材料 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖原 AGENTS §2.4 | 处理资料与发布按数据安全。 | PASS |
| AI-Guardrails | 路由表 | R-CONTRACT | 公共契约及导出兼容 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖原 AGENTS §2.4 | 同节完成契约识别及向上分析。 | PASS |
| AI-Guardrails | 路由表 | R-REFACTOR | 私有提取、移动、重命名 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖原 AGENTS §2.4 | 作用域、旧调用方及外部行为保持。 | PASS |
| AI-Guardrails | 路由表 | R-IPC | IDL、Stub/Proxy、Parcel 及权限 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖原 AGENTS §2.4 | 契约、权限及影响一并触发。 | PASS |
| AI-Guardrails | 路由表 | R-IPC-TOPOLOGY | SA、服务拓扑与启动 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture)、[§7](../../MultiSIM_CPP_Coding_Standard.md#security)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 原 AGENTS §2.4 路由分散 | 架构、IPC 安全及影响必须共同生效。 | PASS |
| AI-Guardrails | 路由表 | R-HEADER | 静态存储、链接及实现搬移 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖原 AGENTS §2.4 | 同一节审计 ODR、初始化和析构。 | PASS |
| AI-Guardrails | 路由表 | R-HEADER-STATE | 工厂、单例及跨 TU/SO 状态 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 原 AGENTS §2.4 缺工厂实例交叉路由 | 补齐头文件、并发、存活读法。 | PASS |
| AI-Guardrails | 路由表 | R-HEADER-LINK | 工厂注册或跨库链接 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖原 AGENTS §2.4 | 注册及链接并读依赖和影响分析。 | PASS |
| AI-Guardrails | 路由表 | R-TEST | 缺陷、构建和测试变更 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | 已覆盖原 AGENTS §2.4 | 按实际改动范畴触发。 | PASS |
| AI-Guardrails | 路由表 | R-VERIFY | 高风险改动验证 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | 已覆盖原 AGENTS §2.4 | 与对应领域规则同时加载验证。 | PASS |
| AI-Guardrails | 路由表 | R-NEW-FILE | 新建、复制或拆分源文件 | 强制 | ADAPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖原 AGENTS §2.4 | 本规范覆盖 C/C++ 与相关 GN/GNI，Rust 专项见不适用条目。 | PASS |
| AI-Guardrails | 路由表 | R-CXX | C/C++ 编写与修改 | 强制 | ADAPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§2](../../MultiSIM_CPP_Coding_Standard.md#cpp) | 已覆盖原 AGENTS §2.4 | MultiSIM 强制 C++ 规则，C 来源仅供共通规则适配。 | PASS |
| AI-Guardrails | 路由补充 | CHECK-ARCH-C1-C8 | 八项动态自审 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 原 §6 限于符号代理 | 加载与运行时拆分触发，按条记录证据。 | PASS |
| AI-Guardrails | 路由补充 | — | 只读工作依实际触发加载 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 原 AGENTS §2.4 缺明确只读分支 | 按实际事实评审，实施建议与验证结果分开。 | PASS |
| AI-Guardrails | 交付输出 | — | 变更必要性和影响范围 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §10 | 复用本地简洁交付字段。 | PASS |
| AI-Guardrails | 交付输出 | — | 独立基线发现及稳定界面 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | §10 无独立问题标记 | 另行记录无关发现，并用兼容证据说明稳定契约。 | PASS |
| AI-Guardrails | 交付输出 | — | 兼容性回执 | 强制 | ADOPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9–10 | 按被影响的兼容维度报告。 | PASS |
| AI-Guardrails | 交付输出 | — | 执行状态与后续建议 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §10 | 使用中文状态并说明证据或原因，不依赖表情符号。 | PASS |
| AI-Guardrails | 交付输出 | — | 只读审计的结果格式 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §10 缺只读交付字段 | 按风险排序并给证据位置。 | PASS |

### `coding-conventions.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 风格 | — | 目标模块风格与局部格式化 | 强制 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 沿用既有局部规范并限制改动范围。 | PASS |
| AI-Guardrails | 风格 | — | 缺省命名规则 | 缺省 | ADAPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | OpenHarmony 本地约定优先，保留类成员、常量和文件拼法。 | PASS |
| AI-Guardrails | 风格 | — | 四空格与直接修改区域 | 强制 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 禁止无关格式化。 | PASS |
| AI-Guardrails | 风格 | — | 实际语言标准 | 强制 | ADOPT | [§2](../../MultiSIM_CPP_Coding_Standard.md#cpp) | 已覆盖 §2 | 用实际 target 和工具链选语言特性。 | PASS |
| AI-Guardrails | 接口与错误处理 | — | 禁止擅自引入异常 | 红线 | ADOPT | [§2.3](../../MultiSIM_CPP_Coding_Standard.md#language) | 已覆盖 §2 | 生产、Host 和原生组件各自按配置及契约处理。 | PASS |
| AI-Guardrails | 接口与错误处理 | — | 错误码数值、正负、语义 | 强制 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §2、§9 | 错误码保持既有契约。 | PASS |
| AI-Guardrails | 接口与错误处理 | — | 早退与失败可见 | 强制 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 不以默认值或成功掩盖失败。 | PASS |
| AI-Guardrails | 接口与错误处理 | — | explicit、override 与特殊成员 | 强制 | ADAPT | [§2.1](../../MultiSIM_CPP_Coding_Standard.md#classes) | §2 特殊成员规则不完整 | 保留有证据的转换，覆写按 OpenHarmony 可用 override 或 final。 | PASS |
| AI-Guardrails | 接口与错误处理 | — | 最小可见性 | 强制 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 实现细节保留最小作用域。 | PASS |
| AI-Guardrails | 日志与格式 | — | 复用日志设施 | 强制 | ADOPT | [§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §2 | 使用 TELEPHONY_LOG 等已有设施。 | PASS |
| AI-Guardrails | 日志与格式 | — | 默认省略敏感日志 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 常规诊断省略敏感资料。 | PASS |
| AI-Guardrails | 日志与格式 | — | 非敏感诊断上下文 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 使用阶段、长度或错误等必要内容。 | PASS |
| AI-Guardrails | 日志与格式 | — | 全文件无关格式化 | 红线 | ADOPT | [§1](../../MultiSIM_CPP_Coding_Standard.md#naming) | 已覆盖 §1.1 | 有授权才扩大风格统一范围。 | PASS |

### `architecture-boundary.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 授权红线 | — | 跨模块相对 include | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 窄头文件和 GN 依赖共同表达边界。 | PASS |
| AI-Guardrails | 授权红线 | — | global_defines 污染 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 禁止为局部功能扩大传播。 | PASS |
| AI-Guardrails | 授权红线 | — | 循环与跨子系统私有依赖 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | §3 已禁循环，缺私有依赖红线 | 禁止边界反转及硬连私有目录。 | PASS |
| AI-Guardrails | 边界扩张 | — | SA 或守护进程 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 要求具体变更授权。 | PASS |
| AI-Guardrails | 边界扩张 | — | IDL 或跨进程通道 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 保持当前服务边界。 | PASS |
| AI-Guardrails | 边界扩张 | — | 新增 innerkits 外部接口 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 公开契约仅按授权扩张。 | PASS |
| AI-Guardrails | 边界扩张 | — | 启动配置与常驻线程池 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 服务拓扑及全局执行资源受控。 | PASS |
| AI-Guardrails | 核心准则 | — | 特性宏的裁剪动机 | 建议 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | 已覆盖 §3 | 限定可证实的编译期需求。 | PASS |
| AI-Guardrails | 核心准则 | — | 避免用运行时复杂度替代宏 | 强制 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | §3 缺显式禁令 | 不为删除宏引入无必要工厂、注册或加载。 | PASS |
| AI-Guardrails | 核心准则 | — | 宏两侧构建和行为 | 强制 | ADOPT | [§3 宏](../../MultiSIM_CPP_Coding_Standard.md#macros) | 已覆盖 §3 | 保留开、关验证要求。 | PASS |
| AI-Guardrails | 核心准则 | — | 最小宏作用域 | 强制 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 使用最局部的 configs 或 defines。 | PASS |
| AI-Guardrails | 核心准则 | — | 生命周期分离 | 强制 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 分隔不同启动条件和资源的职责。 | PASS |
| AI-Guardrails | 核心准则 | — | 私有组合优先与拆分依据 | 建议 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 以构建、部署或稳定依赖为依据。 | PASS |
| AI-Guardrails | 核心准则 | — | 常驻和晚加载的边界 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | §3 缺常驻与晚加载红线 | 明确二者状态载体和生命周期。 | PASS |
| AI-Guardrails | 核心准则 | — | 能力最小依赖与 Wrapper | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 取需要的公开能力，防止按包装器倒接依赖。 | PASS |
| AI-Guardrails | 核心准则 | — | 私有头隔离和反向依赖 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §3 缺反向依赖明示 | 保留私有接口，依赖证据不足先确认。 | PASS |
| AI-Guardrails | 核心准则 | — | 私有 include 配置 | 建议 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 放在 target 自有路径或私有 configs。 | PASS |
| AI-Guardrails | 核心准则 | — | 公开配置传播条件 | 强制 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 依赖方编译公开头确实需要时才传播。 | PASS |
| AI-Guardrails | 核心准则 | — | 禁止传播私有实现目录 | 红线 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 局部 include 问题局部解决。 | PASS |

### `memory-lifetime-safety.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | Nullable 决策 | 1 | 从 API 和消费者证据确认契约 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 同时检查声明、实现、测试和调用链。 | PASS |
| AI-Guardrails | Nullable 决策 | 2 | 非空不变量根因 | 红线 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 禁止仅加判空掩盖不变量破坏。 | PASS |
| AI-Guardrails | Nullable 决策 | 3 | 可空分支的显式失败 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[§2.2](../../MultiSIM_CPP_Coding_Standard.md#functions) | 已覆盖 §4.1 | 按既定错误或状态处理可空对象。 | PASS |
| AI-Guardrails | Nullable 决策 | 4 | 并发使用区间存活 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §4–5 | 一次判空不提供回收保护。 | PASS |
| AI-Guardrails | Ownership 与释放 | — | 创建、所有、借用与边界 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 所有权和边界角色全程可追踪。 | PASS |
| AI-Guardrails | Ownership 与释放 | — | Ownership 变动前后审计 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §4、§9 | 核对控制块、deleter 和消除旧释放点。 | PASS |
| AI-Guardrails | Ownership 与释放 | — | 值、unique_ptr、shared_ptr、sptr/wptr | 建议 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 按真实所有者数量和框架模型选择。 | PASS |
| AI-Guardrails | Ownership 与释放 | — | 机械转换与多个 owning 控制块 | 红线 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.1 | 沿用唯一释放及原控制块。 | PASS |
| AI-Guardrails | Ownership 与释放 | — | 资源配对及搜索边界 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4.2 缺不可观察边界说明 | 审计所有受影响路径及仓外限制。 | PASS |
| AI-Guardrails | 回调与并发销毁 | — | 捕获证明与执行器 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2 | 要求完整使用区间存活。 | PASS |
| AI-Guardrails | 回调与并发销毁 | — | 取消、队列和在途闭环 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2–4.3 | 先封接纳、阻投递或隔离，证明真实退出。 | PASS |
| AI-Guardrails | 回调与并发销毁 | — | 弱引用为可选且提升覆盖访问 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2 | 已有共享语义才可选，强引用保活。 | PASS |
| AI-Guardrails | 回调与并发销毁 | — | 代次与回收协议 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.2–4.3 | 仅限逻辑过期，另证稳定存储或回收。 | PASS |
| AI-Guardrails | 回调与并发销毁 | — | 逐个解除保留回调持有环 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §4.2 缺逐个解除的明确要求 | 检查可见的每条强引用环。 | PASS |
| AI-Guardrails | 多阶段生命周期 | — | 按阶段模型使用范围 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.3 | 仅多阶段或异步对象定义状态契约。 | PASS |
| AI-Guardrails | 多阶段生命周期 | — | 合法调用、回滚和重复初始化 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.3 | 按各阶段判断资源和重试。 | PASS |
| AI-Guardrails | 多阶段生命周期 | — | 半初始化发布与销毁后回调 | 强制 | ADOPT | [§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4.3 | 有效后发布，销毁后无访问。 | PASS |

### `state-singleton-consistency.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 并发与状态 | — | 跨边界可变状态 | 红线 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §5 | 确定 Owner、同步、事件序。 | PASS |
| AI-Guardrails | 并发与状态 | — | 持锁阻塞或外调 | 红线 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 持锁仅允许可证明安全的操作。 | PASS |
| AI-Guardrails | 并发与状态 | — | 检查和使用受同一协议保护 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 锁、稳定快照或强引用覆盖使用。 | PASS |
| AI-Guardrails | 并发与状态 | — | 短临界区与多锁审查 | 建议 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | §5 缺饥饿检查 | 保留顺序、重入、饥饿、等待和升级检查。 | PASS |
| AI-Guardrails | Singleton | — | 新增 Singleton 的动机 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 先解释普通持有与注入为何不足。 | PASS |
| AI-Guardrails | Singleton | — | magic static 的保证边界 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 原 §5 的一次初始化表述不够精确 | 只保证初始化同步，说明失败重试及其他线程契约。 | PASS |
| AI-Guardrails | Singleton | — | 共享 TU/SO 状态唯一 Owner | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§6 作用域](../../MultiSIM_CPP_Coding_Standard.md#scope) | 已覆盖 §5 | 宿主或既有权威 Owner 以窄接口提供。 | PASS |
| AI-Guardrails | Singleton | — | 多个头文件副本或额外共享库 | 红线 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §5–6 | 禁止用多个副本替代唯一状态。 | PASS |
| AI-Guardrails | Singleton | — | 初始化失败、shutdown 和重载 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4–5 | 全过程界定可见性和发布条件。 | PASS |
| AI-Guardrails | 延迟消费者的状态补偿 | — | 快照、合并状态和不可丢事件 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 由事件责任选择有序恢复。 | PASS |
| AI-Guardrails | 延迟消费者的状态补偿 | — | 保留数据、访问和清理最小化 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 版本、同步、访问和保留按 Owner 管理。 | PASS |
| AI-Guardrails | 延迟消费者的状态补偿 | — | 完成初始化后有序订阅与补偿 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | §5 的通知接续时机不够明确 | 有序 subscribe 与 snapshot/replay 握手。 | PASS |
| AI-Guardrails | 延迟消费者的状态补偿 | — | 有界回放或权威查询 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5 | 查询可不依赖消费者先加载。 | PASS |
| AI-Guardrails | 延迟消费者的状态补偿 | — | 卸载重载的队列和在途回收 | 强制 | ADOPT | [§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §5 缺卸载重载交叉指引 | 落到同一关闭及回收契约。 | PASS |

### `security-policy.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 信任边界与权限 | — | 不削弱校验 | 绝对禁止 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §7、§10 | 保留权鉴、输入、边界及类型防护。 | PASS |
| AI-Guardrails | 信任边界与权限 | — | 客户端自报身份 | 红线 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 以可信平台身份核验。 | PASS |
| AI-Guardrails | 信任边界与权限 | — | 敏感操作前权限校验 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 维持失败契约和合法输入语义。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 输入属性和协议剩余长度 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 长度、数目等先验再使用。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 负值、转换与指针算术 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 先验证符号和可表示性。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 拷贝或填充边界及加法回绕 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 证明源、目标，采用减法式比较。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 乘法和元素尺寸零值 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 先判断零尺寸和最大乘积。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | sizeof(pointer) 和重叠 | 红线 | ADAPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | MultiSIM 编码正文直接禁止错用容量和重叠拷贝。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 对象存活、表示与可平凡复制 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | §7 缺非平凡初始化禁令 | 补齐构造语义，按已知范围操作字节。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 无界写入、截断和终止符 | 红线 | ADAPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | MultiSIM 禁止新增无界写入，既有有界 API 仍验返回。 | PASS |
| AI-Guardrails | 输入与 Buffer | — | 可信根路径与一般路径 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 按契约校验目录、符号链接及权限。 | PASS |
| AI-Guardrails | 运行时日志 | — | 默认不记录原始敏感数据 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 避开 SIM 标识、密码和原始载荷。 | PASS |
| AI-Guardrails | 运行时日志 | — | 仅采用批准的脱敏 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 评估稳定标识及日志关联风险。 | PASS |
| AI-Guardrails | 运行时日志 | — | 失败日志限必要上下文 | 强制 | ADOPT | [§7](../../MultiSIM_CPP_Coding_Standard.md#security) | 已覆盖 §7 | 权限与解析失败仅留必要诊断。 | PASS |

### `impact-analysis.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 影响边界 | — | 追踪到稳定边界 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 包含平台接口和可观察业务行为。 | PASS |
| AI-Guardrails | 影响边界 | — | 直接调用方与高风险向上追踪 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 按修改风险确定追溯深度。 | PASS |
| AI-Guardrails | 影响边界 | — | 构建传播、循环和反向依赖 | 强制 | ADOPT | [§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3 | 核对 GN、包含关系及访问归属。 | PASS |
| AI-Guardrails | 影响边界 | — | 可观察行为与跨语言释放 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4、§9 | 兼容检查覆盖全部列举维度。 | PASS |
| AI-Guardrails | 影响边界 | — | 专业规则须按并集执行 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖原 AGENTS §2.4 | 影响检查不替代专业约束。 | PASS |
| AI-Guardrails | 动态架构自审 | C1 | 代理纯度 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 已覆盖 §6 | 代理仅作动态边界适配。 | PASS |
| AI-Guardrails | 动态架构自审 | C2 | 状态归属 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5–6 | 既有权威 Owner 从宿主提供状态。 | PASS |
| AI-Guardrails | 动态架构自审 | C3 | 可用时序 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5–6 | 权威数据和依赖先可用。 | PASS |
| AI-Guardrails | 动态架构自审 | C4 | 历史补偿 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5–6 | 有序快照、订阅与回放。 | PASS |
| AI-Guardrails | 动态架构自审 | C5 | 跨库实例 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 检查共享和唯一性。 | PASS |
| AI-Guardrails | 动态架构自审 | C6 | 依赖方向 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3、§6 | 依赖能力最小单元。 | PASS |
| AI-Guardrails | 动态架构自审 | C7 | 生命周期边界 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4、§6 | 隔离不同存活时段及启动条件。 | PASS |
| AI-Guardrails | 动态架构自审 | C8 | 卸载安全 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4、§6 | 收束在途执行和持有者才卸载。 | PASS |
| AI-Guardrails | 动态架构自审 | — | 自审与测试执行状态独立 | 强制 | ADAPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | §6 缺独立状态说明 | 按本地中文状态记录原因与风险。 | PASS |

### `refactoring-scope.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 契约识别 | — | 公共契约的范围 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 导出、布局、序列化、配置及数据均覆盖。 | PASS |
| AI-Guardrails | 契约识别 | — | 可见证据与仓外消费者 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 目录和仓内引用只是证据的一部分。 | PASS |
| AI-Guardrails | 契约识别 | — | 发布责任不明时确认 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §9 | 向有权确认者核实歧义。 | PASS |
| AI-Guardrails | 红线与兼容 | — | 保护公开签名和行为 | 红线 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 任何变更均须与授权匹配。 | PASS |
| AI-Guardrails | 红线与兼容 | — | 别名、inline wrapper 和同名符号 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 独立验证二进制和行为证据。 | PASS |
| AI-Guardrails | 红线与兼容 | — | 逐维兼容验证与迁移手段 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | §9 缺废弃周期 | 按实际手段保留符号、版本及兼容周期。 | PASS |
| AI-Guardrails | 红线与兼容 | — | 纯重构保持外部行为 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 复核时序、日志和副作用。 | PASS |
| AI-Guardrails | 红线与兼容 | — | 提取的作用域 | 红线 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §9 | 保持局部，公共提升经确认。 | PASS |
| AI-Guardrails | Ownership 变化 | — | 同时加载生命周期规则 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[AGENTS 路由](../../../AGENTS.md#multisim-cpp) | 已覆盖 §9 | 可能影响存活时检查 Ownership delta。 | PASS |
| AI-Guardrails | Ownership 变化 | — | 释放点、搜索范围与指针契约 | 强制 | ADOPT | [§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4、§9 | 标记 owning 或借用，指定唯一释放者。 | PASS |
| AI-Guardrails | Ownership 变化 | — | 路由按任务而非隐式递归 | 强制 | ADAPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 原 AGENTS §2.4 只要求并集 | 本地路由明确应读章节，链接用于定位。 | PASS |

### `testing-policy.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 红线 | — | 测试改写生产访问权限 | 红线 | ADAPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | 已覆盖 §8 | 本地遵循更强的生产测试隔离。 | PASS |
| AI-Guardrails | 红线 | — | 测试扩大 API 或替换核心决策 | 红线 | ADAPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing)、[AGENTS 路由](../../../AGENTS.md#multisim-cpp) | 已覆盖 §8 | 真实入口与依赖替身边界为权威。 | PASS |
| AI-Guardrails | 红线 | — | 静默省略缺陷验证 | 红线 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing)、[§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §8、§10 | 适用验证必须执行或显式说明。 | PASS |
| AI-Guardrails | 验证策略 | — | 先失败后通过及受限环境说明 | 建议 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | §8 缺人工步骤与待补测试 | 在条件允许时建立失败复现和归因证据。 | PASS |
| AI-Guardrails | 验证策略 | — | 目标仓测试结构 | 建议 | ADAPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing)、[测试工程指导](../../SIM_Test_Engineering_Developer_Guide.md) | 已覆盖 §8 | 测试工程指导负责结构、入口和差分流程。 | PASS |
| AI-Guardrails | 验证策略 | — | 隔离外部或非确定性依赖 | 建议 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | 已覆盖 §8 | 替身注入到依赖端口。 | PASS |
| AI-Guardrails | 验证策略 | — | 清理与顺序独立 | 强制 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | §8 未列临时数据、句柄和清理形式 | 明确 RAII、fixture teardown 或等效清理。 | PASS |
| AI-Guardrails | 验证策略 | — | 生命周期变更用例 | 强制 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | 已覆盖 §8 | 按实际受影响路径覆盖释放和竞争。 | PASS |
| AI-Guardrails | 验证策略 | — | 动态加载与 Buffer 失败用例 | 强制 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | §8 未明确加载失败 | 符号、装载、卸载与 Buffer 极值明确分支。 | PASS |
| AI-Guardrails | 验证策略 | — | Sanitizer 及残余风险 | 强制 | ADOPT | [§8](../../MultiSIM_CPP_Coding_Standard.md#testing) | §8 缺未运行后的风险说明 | 按环境能力验证及报告风险。 | PASS |
| AI-Guardrails | 验证策略 | — | 一致的测试状态 | 强制 | ADAPT | [§10](../../MultiSIM_CPP_Coding_Standard.md#ai) | 已覆盖 §10 | 统一用正文的本地交付状态。 | PASS |

### `header-only-siof.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 红线 | — | 用搬移或扩展 include 修链接失败 | 红线 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 查源和符号，不用边界退化换构建通过。 | PASS |
| AI-Guardrails | 红线 | — | 空值或成功值退化及 fallback | 红线 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | §6 未明示新增退化路径 | 覆盖删除及新增的运行时契约退化。 | PASS |
| AI-Guardrails | 红线 | — | static inline 共享可变状态 | 红线 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | MultiSIM 明确禁止头文件用该方式共享业务状态。 | PASS |
| AI-Guardrails | 红线 | — | 单例/工厂访问和 Nullable 审计 | 红线 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | §6 缺特定访问器审计 | 必须核对调用者、公开可空约定和外部消费者。 | PASS |
| AI-Guardrails | 必查项 | — | 三类静态链接与初始化问题 | 强制 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 区分内部链接、外部 inline 和跨 TU 顺序。 | PASS |
| AI-Guardrails | 必查项 | — | 任意跨 TU 动态初始化或析构 | 强制 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 不限于零值初始化。 | PASS |
| AI-Guardrails | 必查项 | — | 单一实现与 magic static 边界 | 建议 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 已覆盖 §5–6 | 选择权威定义或受审查的显式时序。 | PASS |
| AI-Guardrails | 必查项 | — | 工厂和单例的交叉路由 | 强制 | ADOPT | [AGENTS 路由](../../../AGENTS.md#multisim-cpp)、[§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency) | 原 AGENTS §2.4 缺部分触发描述 | 指针与共享实例查各自专业规则。 | PASS |
| AI-Guardrails | 必查项 | — | 依赖、符号及搜索范围 | 强制 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§9](../../MultiSIM_CPP_Coding_Standard.md#compatibility) | 已覆盖 §6、§9 | 核对真实消费者、行为和链接可见性。 | PASS |

### `file-template-and-copyright.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 版权 | — | 许可证从首字节开始 | 强制 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 | 生成与第三方按来源维护。 | PASS |
| AI-Guardrails | 版权 | — | 仓级和模块优先、版权证据 | 强制 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | §10 缺证据优先级 | 采用目标政策及可信来源。 | PASS |
| AI-Guardrails | 版权 | — | 禁止猜测主体或年份 | 红线 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | §10 缺无法判断时确认 | 已有版权不得擅改，疑问先确认。 | PASS |
| AI-Guardrails | 版权 | — | 复制与拆分保留来源 | 强制 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 | 避免无证据重置年份。 | PASS |
| AI-Guardrails | 最小骨架 | — | 仓内 include guard 或 pragma once 风格 | 强制 | ADAPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers)、[§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §6、§10 | 本仓新头统一采用 OpenHarmony 宏保护。 | PASS |
| AI-Guardrails | 最小骨架 | — | 先包含自身头 | 建议 | ADOPT | [§6](../../MultiSIM_CPP_Coding_Standard.md#headers) | 已覆盖 §6 | 先检测头文件是否自包含。 | PASS |
| AI-Guardrails | 最小骨架 | — | 名称、排版、依赖和 FFI | 强制 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 | 以目标真实契约确定骨架。 | PASS |
| AI-Guardrails | 最小骨架 | — | GN 元数据证据 | 强制 | ADOPT | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 已覆盖 §10 | 禁止机械套用 part、subsystem 或 sanitize。 | PASS |
| AI-Guardrails | 最小骨架 | — | Rust unsafe 与 panic 约束 | 强制 | NOT_APPLICABLE | [§10 文件](../../MultiSIM_CPP_Coding_Standard.md#new-files) | 不适用 | 本规范限定 C/C++ 及其构建工程，Rust 语言规则不移入。 | PASS |

### `dlopen-proxy-purity.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 适用约束 | — | 代理层无业务状态和策略 | 红线 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 已覆盖 §6 | 由宿主决定业务可用性和降级。 | PASS |
| AI-Guardrails | 适用约束 | — | 代理的窄技术职责 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 已覆盖 §6 | 同步加载、符号、校验、转发、诊断和句柄。 | PASS |
| AI-Guardrails | 适用约束 | — | 宿主权威 Owner | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§5](../../MultiSIM_CPP_Coding_Standard.md#concurrency)、[§3](../../MultiSIM_CPP_Coding_Standard.md#architecture) | 已覆盖 §3、§5–6 | 复用已有状态归属，避免创建单用途模块。 | PASS |
| AI-Guardrails | 适用约束 | — | 必选/可选和 fallback | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 已覆盖 §6 | 保持符号失败和版本协商契约。 | PASS |
| AI-Guardrails | 适用约束 | — | 核对动态符号 ABI | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading) | 已覆盖 §6 | 验证签名、约定、可见性和版本。 | PASS |
| AI-Guardrails | 适用约束 | — | 卸载须等待对象与函数指针 | 强制 | ADOPT | [§6 动态专项](../../MultiSIM_CPP_Coding_Standard.md#dynamic-loading)、[§4](../../MultiSIM_CPP_Coding_Standard.md#lifetime) | 已覆盖 §4、§6 | 代理、宿主和 deleter 全部收束。 | PASS |

### `ai-data-security.md`

| 来源 | 章节 | 原文编号及定位 | 规则标题或条款 | 原文等级 | 处理结果 | MultiSIM 对应章节 | 原基线核查 | 处理理由 | 复审结论 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| AI-Guardrails | 上下文与外发 | — | 最小读取、处理和输出 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 按实际数据类型和范围判断。 | PASS |
| AI-Guardrails | 上下文与外发 | — | 不得输出凭据或签名 | 绝对禁止 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 禁止上传、打印或提交。 | PASS |
| AI-Guardrails | 上下文与外发 | — | 外部 AI 的原始 PII 和生产资料 | 绝对禁止 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 原始客户数据和未脱敏数据保护。 | PASS |
| AI-Guardrails | 上下文与外发 | — | 先审查与脱敏再读取 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 按确认的脱敏结果访问。 | PASS |
| AI-Guardrails | 上下文与外发 | — | 确认来源、人员及用途 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 覆盖生产属性、处理类别和授权范围。 | PASS |
| AI-Guardrails | 上下文与外发 | — | 发现疑似凭据时停止传播 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 提示撤销、轮换和清理。 | PASS |
| AI-Guardrails | 输出与公开材料 | — | 示例使用虚构数据 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 不会携带真实用户或设备资料。 | PASS |
| AI-Guardrails | 输出与公开材料 | — | 内部实现和安全信息发布 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | §10 缺公开站点默认边界 | 内部材料需核对发布范围。 | PASS |
| AI-Guardrails | 输出与公开材料 | — | 公开仓库的附件及证据独立检查 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | §10 缺附件证据独立授权 | 公开程度由材料本身的分类确定。 | PASS |
| AI-Guardrails | 提示注入 | — | 不可信内容不能授权 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 区分材料与授权链。 | PASS |
| AI-Guardrails | 提示注入 | — | 不可信内容不得驱动越权命令 | 绝对禁止 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | 已覆盖 §10 | 禁扩权、外发与削弱保护。 | PASS |
| AI-Guardrails | 提示注入 | — | 忽略越权并通知安全影响 | 强制 | ADOPT | [§10 数据](../../MultiSIM_CPP_Coding_Standard.md#ai-data) | §10 缺告知用户要求 | 可能影响任务安全时主动提示。 | PASS |

## 验证记录

本次复审核对 368 个映射条目。适用规则均有明确处置，表内无未处置缺口或待决策项。

- 核对编号规则的标题、等级、章节、源行和重复编号。本表另核对 AI-Guardrails 全部文件、18 个路由和 C1–C8。各对应本地章节可通过实际锚点访问。
- 按主题比对原与修订后正文，核对部件规则、架构快速指南、测试工程指导及测试命名。规则说明覆盖闭环不等同于存量代码符合性审计。
- 使用 Clang 和 GCC 严格编译各独立 C++17 示例。Buffer 样例的合法与拒绝分支包含空片段、长度超限和无符号回绕的负控，由 UBSan 下的断言验证。该证据只覆盖示例与文档。
- 复核正文十章、矩阵的 18 个表格、549 处仓内链接及锚点和 7 个官方 URL。仓内导航测试 6 项及 Target 测试命名门禁通过。AGENTS.md 从 279 行归并为 85 行。
