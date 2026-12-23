# Changelog

## [26.60.1] - 2026-12-23

First release for **Bedrock Dedicated Server 1.26.60 on Windows x64**. The bridge and Pier have separate version numbers: `pier-lse-export` 26.60.1 requires **Pier 26.60.2**. Client builds are not supported.

### Compatibility

| Component | Version | Requirement |
| --- | --- | --- |
| Bedrock Dedicated Server | **1.26.60** | Windows x64 |
| [LeviLamina](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.12) | **26.60.12** | Required |
| [Pier](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2) | **26.60.2** | Required, ABI v3, layout `0x6EDEE61B` |
| [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0) | **0.23.0** | Required for cross-mod calls |
| [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine/releases/tag/v0.23.4) | **0.23.4** | Install the appropriate backend and its dependencies for scripts. The demo uses QuickJS. |

### Added

- LSE scripts can import 11 methods through `ll.imports("Pier", ...)`. The supplemental catalog lists 59 event IDs including aliases. Use `events()` to see which IDs the host reports.
- Scripts can handle SNBT events, veto broadcasts and call or provide Pier services. Pier mods can call existing `ll.exports` through `pier.lse.call`.
- English and Simplified Chinese developer guides, TypeScript declarations for LSE HelpLib, and a paired QuickJS and Rust demo.

### Installation

Install the required dependencies, stop the server and extract `pier-lse-export-server-windows-x64.zip` into `mods/`. Do not install a second copy of LegacyRemoteCall. Use `pier-lse-examples-windows-x64.zip` only on a test server. `pier-lse-export.d.ts` is for editors, not the server.

**Access control:** scripts can discover existing Pier services. All scripts share the caller identity `pier-lse-export`. Check permissions in each provider and load only trusted scripts.

**Reissue:** this release replaces the earlier `v26.60.1` tag. The project documentation, release notes and example comments now use English by default. The runtime API and dependency versions are unchanged. If you cached the earlier tag or archives, refresh them before verifying checksums.

[Installation](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/en/install.md) · [LSE guide](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/en/lse.md) · [Pier guide](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/en/pier.md) · [API reference](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/en/api.md) · [Chinese guide](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/v26.60.1/docs/zh/install.md)

[LeviLamina documentation](https://levimc.org/) · [LSE documentation (Chinese)](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier documentation](https://redstone-circuit-communication.github.io/Pier/)
