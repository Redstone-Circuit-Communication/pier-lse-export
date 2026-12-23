# pier-lse-export

[English](README.md) · **简体中文**

[![Build](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/build.yml/badge.svg)](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/build.yml) [![Docs](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/docs.yml/badge.svg)](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/docs.yml)

[仓库内中文指南](docs/zh/install.md) · [English guide](docs/en/install.md) · [开发契约](CONTRACT.md) · [更新日志](CHANGELOG.md) · [lip 安装清单](lip.toml)

[LeviLamina 官方文档](https://levimc.org/) · [LSE 官方文档](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier 中文文档](https://redstone-circuit-communication.github.io/Pier/zh/) · [Pier 仓库](https://github.com/Redstone-Circuit-Communication/Pier)

[简体中文文档](https://redstone-circuit-communication.github.io/pier-lse-export/zh/) · [English docs](https://redstone-circuit-communication.github.io/pier-lse-export/) · [下载](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases) · [编辑器类型声明](types/pier-lse-export.d.ts)

[LSE 开发者：从第一个事件开始](docs/zh/lse.md) · [Pier 开发者：评估接入与权限](docs/zh/pier.md) · [API 参考](docs/zh/api.md) · [事件目录](docs/zh/events.md)

一个适用于 Windows 客户端和服务端的 Pier 模组，将 Pier 事件、消息总线和服务注册表接入 LegacyRemoteCall。LSE 用 `ll.imports("Pier", 方法名)` 调用；Rust、Go、Zig、C++ 等 Pier 模组继续使用原有的 `bus` / `service` API。不修改 Pier、LSE 或 `mc.listen`，也不把 DLL 指针或 fast lane 暴露给脚本。

## 26.60.2 支持版本

| 组件 | 服务端版本 |
| --- | --- |
| Minecraft BDS | 1.26.60（Windows x64） |
| [LeviLamina](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.12) | 26.60.12 |
| [Pier](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2) | 26.60.2，ABI v3，layout `0x6EDEE61B` |
| [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0) | 0.23.0 |
| [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine/releases/tag/v0.23.4) | 0.23.4，按需安装后端；示例使用 QuickJS |

**客户端：** Minecraft for Windows **1.26.60** 使用 **LeviLamina 26.60.7**、Pier 26.60.2 和 LegacyRemoteCall 0.23.0，LSE 0.23.4 后端及前置均选客户端版本。脚本运行在本地世界的内置服务器线程上，不会连接到远端服务器的事件或服务。示例包仅用于 BDS。

## 使用 lip 安装

在已配置 BDS 1.26.60 和 LL 26.60.12 的服务端根目录执行。要求 lip 支持 `lip.toml` 格式 4，并能读取仓库与 Release 附件。私有仓库若返回 404，请登录 GitHub 后按下方手动安装。

```powershell
lip install github.com/Redstone-Circuit-Communication/pier-lse-export@26.60.2
```

桥声明了 LL、Pier 与 LegacyRemoteCall 依赖，不强制安装脚本引擎。运行示例需要 **LegacyScriptEngine 0.23.4 QuickJS**，已有该后端的服务器跳过这一步：

```powershell
lip install "github.com/LiteLDev/LegacyScriptEngine#quickjs@0.23.4"
```

QuickJS 所需的 LegacyMoney 0.23.0、iListenAttentively 0.18.0 由后端引入，不是桥自身的依赖。不要混用客户端包。

## 手动安装

1. 按上表安装前置和所需 LSE 后端及其依赖。Pier ABI 指纹不一致需使用对应 SDK 重新编译。
2. 把 `bin/{side}/pier-lse-export/` 整个目录复制到 `mods/`，或将发布 zip 解压到 `mods/`。目录内只需 `manifest.json` 和 `pier-lse-export.dll`。不要将 `build/` 中的 SDK 或另一个 LegacyRemoteCall.dll 放进模组目录。
3. LSE 脚本可在 manifest 中声明依赖 `pier-lse-export`。在 `onServerStarted` 绑定，先用 `ll.hasExported("Pier", "events")` 检查桥是否启用。仅安装桥不会主动订阅任何事件。

## 快速使用（QuickJS）

```js
ll.exports((snbt, id) => {
    const tag = NBT.parseSNBT(snbt);
    if (!tag) return true;
    const data = tag.toObject();
    logger.info(`${id}: ${data.from} -> ${data.to}`);
    return true; // Return false to block a cancellable event.
}, "MyMod", "onMode");

mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "listen")) return;
    const listen = ll.imports("Pier", "listen");
    const result = listen("PlayerChangeGameModeEvent", "MyMod", "onMode", 2);
    if (!result.ok) logger.error(result.error);
    // To remove the binding later, save the ticket and call ll.imports("Pier", "unsubscribe")(result.value)
});
```

LegacyRemoteCall 不能传脚本函数。先 `ll.exports(fn, ns, name)` 再传两个字符串；命名空间请使用插件名，不能含 `::`，`Pier` 保留给桥。无需在别的脚本中转发事件。所有方法同步返回 `{ok:true, value:...}` 或 `{ok:false, error:"..."}`。以下返回值都指成功时的 `value`。

### 事件

| 方法 | 返回值 / 行为 |
| --- | --- |
| `events()` | 当前宿主列出的补充事件 ID 数组，排序、去重。 |
| `events(true)` | 宿主实际列出的全部 ID，包括已有 LSE 对应项及其他提供者。可发现新事件，不需要等桥升级。 |
| `listen(id, ns, fn, priority=2)` | 订阅，返回数字票据。优先级 0 最高，4 最低。只接受列表中的精确 ID；被服主禁用或挂点安装失败时返回错误。 |
| `unsubscribe(ticket)` | 撤销事件、总线订阅或服务注册。返回是否成功，重复撤销返回 `false`。 |

`events()` 取 [补充清单](src/Events.h) 与运行时列表的交集，不靠删掉 `on`、`Event` 猜测。对照 [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine/tree/af4208a88c8a370b4b947c169c996dcce7d324e6/src) 的 `EVENT_TYPES` 和事件实现，保留 LSE 没有单独提供的阶段、底层操作或额外信息。它不是对未来版本自动做语义差异分析。例如 `onChangeDim` 不等于最终准入和到达通知。普通聊天等重复事件默认不列出。字段及写回限制见同级 Pier 的 [事件定义](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/bindings/rust/pier-rs/src/plugin/event/names.rs)。

回调签名为 `(snbt, id)`。原始 SNBT 不做 JSON 转换，以免丢掉 NBT 类型和 64 位 ID。只读时返回 `true`。写回由 Pier 对应事件解释：

- `PlayerChangeGameModeEvent`、`PlayerEditSignEvent`、`PlayerDimensionTransferEvent` 等可取消事件：返回布尔值 `false` 等同写回 `{cancelled:1b}`。
- `PlayerKeepInventoryEvent` 是动作选择，不是取消死亡。返回 `{snbt: '{action:"keep"}'}` 仅对本次死亡保留背包。`ExplosionBlocksEvent` 可返回 `{snbt:'{keep:[[1,64,2]]}'}` 保护指定方块。
- `WeatherChangeEvent`、`PlayerChangedDimensionEvent`、`ServerLevelTickEndEvent` 等通知不支持取消。不要在高频事件里做阻塞 I/O。

### 消息总线

| 方法 | 返回值 / 行为 |
| --- | --- |
| `subscribe(topic, ns, fn)` | 订阅，返回票据。脚本收到 `(payload, topic)`，返回 `false` 表示否决。 |
| `publish(topic, payload)` | 实际投递数，忽略回调返回值。 |
| `publishVetoable(topic, payload)` | `{delivered, vetoed}`，所有订阅者仍会运行。桥已将 LSE 的 `false` 翻译为 Pier 的 `true` 否决位。 |
| `subscriberCount(topic)` | 宿主统计的订阅数，包括桥自身。 |

### 服务与双向调用

| 方法 | 返回值 / 行为 |
| --- | --- |
| `services()` | Pier 服务列表，元素为 `{name, mod, registration}`。 |
| `call(name, request)` | 原始回复字符串。失败结果另有 `code`：1 不存在或不可用，2 提供者报错，3 自调用、参数或深度限制。 |
| `callBound(endpoint, request)` | `endpoint` 取自 `services()`；宿主同时核对名称、提供者和注册号，防止重载后调用到不同服务。 |
| `provide(name, ns, fn)` | 注册独占的 Pier 服务并返回票据。脚本收到 `(request, callerMod, name)`，必须返回 `{ok:true,value:"text"}` 或 `{ok:false,error:"message"}`。 |

服务名和主题为 1–128 字节，消息、请求和回复为 UTF-8 **字符串**。约定使用 JSON 的双方自行 `JSON.stringify` / `JSON.parse`，桥不猜格式。

```js
// A Pier mod can call this service with service::call("demo.greet", "Alex")
ll.exports((request, caller) => ({ok:true, value:`${caller}: hello ${request}`}), "Demo", "greet");
mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "provide")) return;
    const registration = ll.imports("Pier", "provide")("demo.greet", "Demo", "greet");
    if (!registration.ok) logger.error(registration.error);
});
```

**调用已有的 LSE 导出**：Pier 服务 `pier.lse.call` 无需脚本再注册 `provide`。请求用 JSON 对象传 `namespace`、`function` 和可选 `args` 数组；原脚本若只传单个导出名，命名空间是 `LLSEGlobal`。成功回复是返回值的 JSON 文本（字符串含 JSON 引号），失败通过 Pier 服务错误通道返回。示例对应 `ll.exports((a,b)=>a+b, "Demo", "add")`：

```rust
let result = levilamina::service::call(
    "pier.lse.call",
    r#"{"namespace":"Demo","function":"add","args":[2,3]}"#,
)?;
```

仅用于约定好签名的 JSON 兼容导出。支持布尔、字符串、有限安全范围数字、空值、数组和普通对象。嵌套上限 64，XUID 等大整数按字符串传。不要传 Player、Item、NBT 原生对象或函数。LegacyRemoteCall 不能区分 LSE 内部捕获异常后返回的空串与合法空串，业务失败建议使用 `provide` 的显式错误协议。

### 线程、重载和信任边界

- LSE 必须在服务端线程调用。Pier 总线和服务在调用线程执行；仅 BDS 的工作线程可通过以下方式切回服务端线程： `Host::get().schedule(...)`。非服务端线程不会执行脚本：服务报错，总线不否决，事件不写回。桥不等待其他线程，嵌套超过 16 层拒绝；Pier 自身另有深度限制。
- 桥共用一个 Pier 身份 `pier-lse-export`。脚本发出的消息不会由桥再投回脚本，也不能通过 `call` 调用桥自己的服务；脚本之间直接用 `ll.imports`。Pier 服务看到的调用者是桥，不是具体脚本。票据不是权限凭证，仅应在相互信任的模组之间使用，不要将玩家输入直接当作服务名、函数名或票据。
- 同一个事件/主题/服务绑定同一个具名回调时返回原票据。换优先级请先撤销。每次触发重新查找导出，不跨调用缓存脚本引擎；BDS 定期清理失效导出，客户端在脚本调用时检查并在本地世界停止时清理绑定。重载时主动撤销是最确定的方式。桥禁用或卸载会移除自己的导出、定时任务、订阅和服务，重新启用后需重新绑定。

## 构建与验证

同级需要 `../pier/packages/pier-abi/include/sdk/abi.h`。安装 Visual Studio 2022 C++ 工具、Windows SDK、clang-cl 和 xmake。在 PowerShell 7 中运行：

```powershell
.\scripts\prepare-lrc.ps1
.\build.bat test server
.\scripts\prepare-lrc.ps1 -Side client
.\build.bat test client
```

可用 `LLVM_BIN` 指定 LLVM 的 `bin`。脚本优先复用同级 Pier 的 LeviMC xmake 仓库缓存，亦可设置 `LEVIMC_REPO`。CI 和上述命令使用对应平台的官方 DLL 生成导入库，并校验压缩包和头文件的 SHA-256，避免嵌套构建 LL 时争用依赖锁。没有准备 SDK 时，xmake 会尝试从源码构建 [LegacyRemoteCall 0.23.0](https://github.com/LiteLDev/LegacyRemoteCall/tree/bfd22deab4c1e727bae46dda371eeb391e590541)；离线可通过 `LRC_SDK` 或 `build/{side}/LegacyRemoteCall/` 提供配套 `RemoteCallAPI.h` 和 `LegacyRemoteCall.lib`。`test` 运行模拟的 Pier/RemoteCall 测试，不启动服务器。只构建可省略 `test`。

### 联调示例（可选）

1. 将 [QuickJS 示例](examples/PierLseDemo/) 作为 `mods/PierLseDemo/` 安装。它会记录游戏模式变化，默认不拦截。
2. 执行 `cargo build --release --manifest-path examples/rust/Cargo.toml --target-dir build/rust`。将 `build/rust/release/pier_lse_demo_rs.dll` 和 [Rust 示例清单](examples/rust/manifest.json) 放入 `mods/pier-lse-demo-rs/`。
3. 两个示例同时安装后开服，QuickJS 调用 Rust 的 `demo.echo` 并发布 `demo.ready`。Rust 在服务端线程调用 `demo.greet` 和已有的 `add` 导出，再发回 `demo.reply`。预期日志含 `hello from QuickJS` 和 `2 + 3 = 5`。再实际切换玩家游戏模式，检查 `PlayerChangeGameModeEvent` 的 `from -> to`。示例不包含在主模组包中。

## CI、Release 和 GitHub Pages

- [Build](.github/workflows/build.yml)：推送、PR 和手动触发。分别检出本仓库、Pier v26.60.2 和 LSE HelpLib 的固定提交，不依赖开发机目录。运行 JS 语法检查、HelpLib 严格类型检查，并在 QuickJS-NG 模拟环境执行示例和中英文文档中的 JS 代码块；在 Windows Server 2022 上构建 DLL、执行模拟宿主测试、编译 Rust 示例并上传构建产物。
- [Release](.github/workflows/release.yml)：在 GitHub **发布 Release**（不只是推送 tag）时复用 Build，全部通过后上传服务端和客户端主包、示例包和 `.d.ts`。标签必须为 `v` 加 `lip.toml` 中的版本（如 `v26.60.2`）。发布前按 [开发契约](CONTRACT.md) 同步版本和更新日志；版本不匹配时拒绝发布附件。重新运行会替换同名附件，不改发布说明。
- [Docs](.github/workflows/docs.yml)：PR 严格构建中英文文档，检查事件、API 与类型声明的覆盖。推送到 `main`、发布 Release 或手动运行时部署。首次在仓库 **Settings → Pages → Build and deployment → Source** 选择 **GitHub Actions**。未启用 Pages 时，改为下载 Docs 工作流的 `documentation` 构建产物。自定义域名可设置 `DOCS_SITE_URL`，填写站点根地址。

### 本地验证脚本和打包

以下代码从仓库根目录运行，已经存在 `build/lse-api` 时跳过 clone。类型检查加载的是 [HelpLib 仓库](https://github.com/LiteLDev/legacy-script-engine-api) 的声明，模拟测试只替换服务端全局 API，不能代替真实 BDS 联调。

```powershell
git clone https://github.com/LiteLDev/legacy-script-engine-api.git build/lse-api
git -C build/lse-api checkout 4a6ea7b1c804f2fb4d12346f5b89bf0df388c352
node --check examples/PierLseDemo/main.js
npx --yes --package typescript@5.9.3 tsc -p tsconfig.json
python -m pip install quickjs-ng==0.18.0.2
python tests/quickjs_demo.py
.\build.bat test
cargo build --locked --release --manifest-path examples/rust/Cargo.toml --target-dir build/rust
python tests/release.py
pwsh -File scripts/package.ps1 -Side server -Tag v26.60.2
pwsh -File scripts/package.ps1 -Side client -Tag v26.60.2
```

### 预览文档

英文构建在前，中文构建在后，避免清空 `site/zh/`。本地打开 `http://127.0.0.1:8018/zh/`。

```powershell
python -m pip install -r docs/requirements.txt
python tests/docs.py
$env:DOCS_LINK_EN = '/'
$env:DOCS_LINK_ZH = '/zh/'
mkdocs build --strict -f docs/mkdocs.yml
mkdocs build --strict -f docs/mkdocs.zh.yml
python -m http.server 8018 --bind 127.0.0.1 --directory site
```
