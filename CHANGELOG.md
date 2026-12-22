# Changelog

## [26.60.1] - 2026-12-22

首个 **Windows x64 服务端**版本。桥的版本号独立于 Pier；本版需要 **Pier 26.60.2**，不是 26.60.1。不支持客户端。

### 适配版本 / Compatibility

| 组件 | 版本 | 说明 |
| --- | --- | --- |
| Bedrock Dedicated Server | **1.26.60** | 服务端 |
| [LeviLamina](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.12) | **26.60.12** | 构建与安装目标 |
| [Pier](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2) | **26.60.2** | ABI v3，layout `0x6EDEE61B` |
| [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0) | **0.23.0** | 必需，提供跨模组调用 |
| [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine/releases/tag/v0.23.4) | **0.23.4** | 脚本端另装对应后端及其依赖；示例使用 QuickJS |

### 新增 / Added

- LSE 通过 `ll.imports("Pier", ...)` 使用 11 个方法。补充清单含 59 个事件 ID（含别名），实际可用事件以 `events()` 为准。
- 支持 SNBT 事件回调、可否决广播、服务发现和双向调用。Pier 模组可以通过 `pier.lse.call` 调用已有 `ll.exports`。
- 提供中英文开发指南、HelpLib 扩展声明和 QuickJS / Rust 联调示例。

### 安装 / Installation

关服后将 `pier-lse-export-server-windows-x64.zip` 解压到 `mods/`。`pier-lse-examples-windows-x64.zip` 仅用于测试服，`pier-lse-export.d.ts` 仅供编辑器使用。不要重复安装 LegacyRemoteCall。

**信任边界**：安装后脚本可以发现已有的 Pier 服务，调用方统一显示为 `pier-lse-export`。请在服务端校验调用权限，只加载可信脚本。

[安装说明](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/zh/install.md) · [LSE 接入](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/zh/lse.md) · [Pier 接入](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/zh/pier.md) · [API](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/zh/api.md) · [LL 官方文档](https://levimc.org/) · [LSE 官方文档](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier 文档](https://redstone-circuit-communication.github.io/Pier/zh/)
