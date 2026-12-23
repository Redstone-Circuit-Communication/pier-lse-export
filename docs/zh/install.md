# 安装与验证

## 26.60.2 适配版本

目标为 Windows x64 服务端：BDS **1.26.60**、LeviLamina **26.60.12**、[Pier 26.60.2](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2)（ABI v3，布局 `0x6EDEE61B`）及 [LegacyRemoteCall 0.23.0](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0)。安装匹配的 [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine) 后端和它要求的依赖。示例使用 QuickJS。

[LeviLamina 官方文档](https://levimc.org/) · [LSE 官方文档](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier 中文文档](https://redstone-circuit-communication.github.io/Pier/zh/) · [Pier 仓库](https://github.com/Redstone-Circuit-Communication/Pier)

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

## 下载与安装

从 [Releases](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases) 选择版本。

| 文件 | 用途 |
| --- | --- |
| `pier-lse-export-server-windows-x64.zip` | 主模组。关服后解压到 `mods/`。 |
| `pier-lse-export-client-windows-x64.zip` | 关闭游戏后解压到客户端 `mods/`，不要与服务端包混装。 |
| `pier-lse-examples-windows-x64.zip` | 可选联调包。含两个示例模组，只在测试服需要。 |
| `pier-lse-export.d.ts` | JS/TS 编辑器声明，不是服务端模组。 |

```text
mods/
  Pier/
  LegacyRemoteCall/
  legacy-script-engine-quickjs/
  pier-lse-export/
    manifest.json
    pier-lse-export.dll
```

不要多套一层目录，也不要把桥放进脚本目录。桥由 Pier 加载，脚本通过 LegacyRemoteCall 调用它。默认不订阅事件。

## 验证两个方向

将示例包也解压到 `mods/`，得到 `PierLseDemo/` 和 `pier-lse-demo-rs/`。开服后检查以下步骤：

1. 看到 `Pier/LSE bridge enabled`，随后脚本打印补充事件数量。
2. QuickJS 调用 `demo.echo`，Rust 原样回复 `hello from QuickJS`。
3. 脚本发布 `demo.ready`。Rust 在服务端线程调用 `demo.greet` 和 `add`，脚本收到 `demo.reply`，日志包含 `2 + 3 = 5`。
4. 在测试服切换游戏模式，应记录 `PlayerChangeGameModeEvent: 旧值 -> 新值`，默认不阻止操作。

## 故障排查

| 现象 | 检查 |
| --- | --- |
| ABI layout 不匹配 | 即使 ABI 都是 v3，布局也必须相同。使用匹配的 Pier 版本或重新编译。 |
| `ll.hasExported` 为 `false` | 检查依赖和桥启用日志，确认大小写是 `Pier`，在 `onServerStarted` 再绑定。 |
| `events()` 列出但订阅失败 | 清单不是安装挂点成功的保证。检查 `hooks.disabled`、宿主日志和回调是否先导出。 |
| 只收到 `hello from QuickJS` | 检查服务 `demo.greet`、导出 `PierLseDemo::add` 和 Rust 端服务错误。 |
| 重载后回调消失 | 重载桥后让脚本重新绑定；脚本导出被移除后，桥会定期清理失效绑定。 |
