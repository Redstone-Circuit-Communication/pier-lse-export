# Pier LSE Export 开发契约

本契约约束实现、文档与发布包。它只规定这座桥的行为，不修改 [LeviLamina](https://levimc.org/)、[LegacyScriptEngine](https://levimc.org/zh-Hans/LegacyScriptEngine/) 或 [Pier](https://redstone-circuit-communication.github.io/Pier/zh/) 的契约。版本矩阵见 [CHANGELOG](CHANGELOG.md)，使用方法见 [API 参考](docs/zh/api.md)。

## 1. 边界与依赖

- 桥是 Windows x64 服务端的 **Pier 模组**，由 `pier_main_v3` 接入。`manifest.json` 必须使用 `type: pier`、`platform: server`，目录名等于 `name`，`entry` 区分大小写。不要把它当作 LL 原生模组或 LSE 脚本。
- `Bridge.cpp` 只通过 [Pier C ABI](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/packages/pier-abi/include/sdk/abi.h) 使用宿主能力。加载时拒绝客户端、版本或布局不符、表过短和必需槽位缺失。不得跨 DLL 传递 C++ 容器、临时指针或异常给 Pier。
- `Remote.cpp` 隔离 LegacyRemoteCall 与 LL 的 C++ 接口。客户端、具体脚本引擎、其他业务模组不得成为桥的硬依赖。桥不提供脚本引擎，不替换 `mc.listen`，不向脚本暴露 fast lane。

## 2. 对外协议

- `Pier` 是保留的 RemoteCall 命名空间。方法同步返回 `{ok:true,value}` 或 `{ok:false,error,code?}`；不能把 `false`、`0`、空串解释为失败。已有方法的参数顺序、类型、错误码和取消语义不得静默更改。破坏性变更必须提供新入口或明确迁移方案。
- 只传具名导出 `(namespace, function)`，每次回调重新解析，禁止保存 JS 函数。`pier.lse.call` 是 **Pier 服务**，请求与回复都是 JSON 文本。跨界只接受约定的数据类型，超出 JS 安全整数范围的 ID 用字符串。
- `events()` 取补充清单与运行时列表的交集。`events(true)` 不按名称猜测 LSE 是否已有对应事件。新增事件必须核对两边的触发阶段、有效字段与写回语义，并在中英文目录登记别名。
- 事件参数为 `(snbt, id)`，仅布尔 `false` 请求取消，动作通过 `{snbt: string}` 写回。是否生效由事件提供者决定。不得对原始 SNBT 做隐式 JSON 转换。
- 总线回调为 `(payload, topic)`，脚本 `false` 对应 Pier 的否决位 `true`。服务回调为 `(request, callerMod, name)`。消息和普通服务载荷是 UTF-8 文本。跨重载要求锁定注册身份的请求使用 `callBound`。

## 3. 生命周期、线程与权限

- 启用失败必须撤回本次成功注册的入口，不能删除同名的第三方导出。禁用时移除导出、定时任务、订阅和服务。票据在一次 DLL 生命周期内不复用；相同绑定幂等，变更优先级先注销。
- 仅在服务端线程进入脚本，嵌套最多 16 层。回调异常或线程不符时，服务报告失败，事件不写回，总线不否决。`PierStr` 只在回调期间有效；需要保留时立即复制。不得阻塞等待服务端线程自己的调度任务。
- 桥不是权限隔离层。所有脚本共用调用者 `pier-lse-export` 和票据空间；已有服务可被发现，主题可被订阅。敏感服务在提供者一侧验证 `service::caller()`，不能用请求中的名字证明身份。见 [Pier 接入决策](docs/zh/pier.md)。

## 4. 合并和发布条件

1. 修改 API 时同步更新 `types/pier-lse-export.d.ts`、示例、两种语言的 API 页面与测试。按 [README](README.md) 运行宿主模拟测试、HelpLib 类型检查、QuickJS 测试、Rust 构建和两次严格文档构建。模拟检查不能代替真实 BDS 联调。
2. 发布前同步 `lip.toml`、主模组及示例 manifest、Rust crate 和锁文件、`CHANGELOG.md`。运行 `python tests/release.py`，发布标签为 `v<版本>`。更新 Pier 时同时检查 ABI 布局、CI 固定提交和安装说明，不按版本号相近推断兼容。
3. 主包只含 `pier-lse-export/manifest.json` 与 `pier-lse-export/pier-lse-export.dll`。示例和类型声明独立发布。不得把 SDK、其他模组、服务端文件及机器本地配置打入主包。`lip.toml` 的 URL、目录映射和 Release 附件名必须一致。
