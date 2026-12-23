# pier-lse-export

**English** · [简体中文](README.zh.md)

[![Build](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/build.yml/badge.svg)](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/build.yml) [![Docs](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/docs.yml/badge.svg)](https://github.com/Redstone-Circuit-Communication/pier-lse-export/actions/workflows/docs.yml)

`pier-lse-export` lets LegacyScriptEngine (LSE) scripts listen to Pier events, exchange messages with Pier mods and call their services. Pier mods can also call existing LSE exports. The bridge runs as a **Pier mod on Windows clients and servers** and uses LegacyRemoteCall. It does not patch Pier, LSE or `mc.listen`.

[Installation](docs/en/install.md) · [LSE guide](docs/en/lse.md) · [Pier guide](docs/en/pier.md) · [API reference](docs/en/api.md) · [Event catalog](docs/en/events.md) · [Releases](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases)

## Compatibility

| Component | Target for `pier-lse-export` 26.60.2 |
| --- | --- |
| Bedrock Dedicated Server | 1.26.60, Windows x64 only |
| [LeviLamina](https://github.com/LiteLDev/LeviLamina/releases/tag/v26.60.12) | 26.60.12 |
| [Pier](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2) | 26.60.2, ABI v3, layout `0x6EDEE61B` |
| [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0) | 0.23.0 |
| [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine/releases/tag/v0.23.4) | 0.23.4 for scripts. The demo uses QuickJS. |

**Before installing:** scripts can discover existing Pier services and subscribe to topics. All scripts share the caller identity `pier-lse-export`. Only load trusted scripts and check permissions in the service provider. See [caller identity](docs/en/pier.md#identity).

**Client:** Minecraft for Windows **1.26.60** uses **LeviLamina 26.60.7**, Pier 26.60.2 and LegacyRemoteCall 0.23.0. Select the client builds, including your LSE 0.23.4 backend. Scripts run on the integrated server thread of a locally hosted world, not on a remote multiplayer server. The examples target BDS only.

## Installation

From the server root, use a version of `lip` that supports [manifest format 4](lip.toml). The bridge declares LeviLamina, Pier and LegacyRemoteCall as dependencies. It leaves the choice of script backend to the operator.

```powershell
lip install github.com/Redstone-Circuit-Communication/pier-lse-export@26.60.2
```

For the example script, install QuickJS if it is not already present:

```powershell
lip install "github.com/LiteLDev/LegacyScriptEngine#quickjs@0.23.4"
```

If `lip` cannot access the repository or its assets, sign in to GitHub and download the [client ZIP](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases/download/v26.60.2/pier-lse-export-client-windows-x64.zip) or [server ZIP](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases/download/v26.60.2/pier-lse-export-server-windows-x64.zip). Install the dependencies above, close the game or stop the server and extract the ZIP into `mods/`. Check that `mods/pier-lse-export/` contains `manifest.json` and `pier-lse-export.dll`. Do not install a second copy of LegacyRemoteCall.

## Listen to an event from QuickJS

Export a named callback first. LegacyRemoteCall passes the namespace and function name, not a JavaScript function. Use your mod's name as the namespace; `Pier` is reserved and names must not contain `::`.

```js
ll.exports((snbt, id) => {
    const tag = NBT.parseSNBT(snbt);
    if (!tag) return true;
    const data = tag.toObject();
    logger.info(`${id}: ${data.from} -> ${data.to}`);
    return true; // Return false to block the game mode change.
}, "MyMod", "onMode");

mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "listen")) return;
    const listen = ll.imports("Pier", "listen");
    const result = listen("PlayerChangeGameModeEvent", "MyMod", "onMode", 2);
    if (!result.ok) logger.error(result.error);
});
```

No subscriptions are active by default. Save `result.value` on success and pass it to `unsubscribe` to remove the binding. Rebind after the bridge reloads. For editor support, use the [type declarations](types/pier-lse-export.d.ts) alongside [LSE HelpLib](https://github.com/LiteLDev/legacy-script-engine-api).

## Exchange messages and services

Import each method with `ll.imports("Pier", "method")`. Calls return `{ok:true, value}` or `{ok:false, error, code?}` synchronously. Check `ok`: `false`, `0` and `""` are valid results.

| Task | Methods |
| --- | --- |
| Discover events, register a callback or remove a binding | `events`, `listen`, `unsubscribe` |
| Exchange UTF-8 messages and collect vetoes | `subscribe`, `publish`, `publishVetoable`, `subscriberCount` |
| Discover, call or provide services | `services`, `call`, `callBound`, `provide` |

`events()` returns the intersection of the [supplemental catalog](src/Events.h) and the runtime list. The catalog compares the phases and payloads of [LSE events](https://github.com/LiteLDev/LegacyScriptEngine/tree/af4208a88c8a370b4b947c169c996dcce7d324e6/src) with [Pier events](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/bindings/rust/pier-rs/src/plugin/event/names.rs). Use `events(true)` to see all IDs reported by the host. The [API reference](docs/en/api.md) covers SNBT edits, cancellation, priorities, vetoes and error codes.

A script can provide a service that ordinary Pier mods call with `service::call("demo.greet", "Alex")`:

```js
ll.exports((request, caller) => ({ok: true, value: `${caller}: hello ${request}`}), "Demo", "greet");
mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "provide")) return;
    const result = ll.imports("Pier", "provide")("demo.greet", "Demo", "greet");
    if (!result.ok) logger.error(result.error);
});
```

Pier mods can keep using their existing bus and service APIs without linking LSE. To call an existing export such as `ll.exports((a, b) => a + b, "Demo", "add")`, send a JSON request to `pier.lse.call` on the server thread:

```rust
let result = levilamina::service::call(
    "pier.lse.call",
    r#"{"namespace":"Demo","function":"add","args":[2,3]}"#,
)?;
```

The reply is JSON text. Call only known signatures. Pass large IDs as strings and never pass native game objects. See [when to integrate with LSE](docs/en/pier.md) and the [QuickJS](examples/PierLseDemo/) and [Rust](examples/rust/) examples.

## Build and test

Check out Pier v26.60.2 next to this repository at `../pier`. Install Visual Studio 2022 with C++ tools, the Windows SDK, clang-cl 21.1.8, xmake and PowerShell 7. From the repository root:

```powershell
.\scripts\prepare-lrc.ps1
.\build.bat test server
.\scripts\prepare-lrc.ps1 -Side client
.\build.bat test client
```

The preparation script verifies the official LegacyRemoteCall server archive and header against pinned SHA-256 digests, then creates the import library. For offline builds, point `LRC_SDK` at a directory containing `RemoteCallAPI.h` and `LegacyRemoteCall.lib`. Without an SDK, xmake builds LegacyRemoteCall from source. Set `LLVM_BIN` or `LEVIMC_REPO` to override the compiler directory or package repository.

Use Node.js, Python 3.12 and Rust for the remaining checks. Skip the clone if `build/lse-api` already exists. The host and QuickJS tests use mocks; follow the [server test procedure](docs/en/install.md#exercise-both-directions) for an end-to-end check.

```powershell
git clone https://github.com/LiteLDev/legacy-script-engine-api.git build/lse-api
git -C build/lse-api checkout 4a6ea7b1c804f2fb4d12346f5b89bf0df388c352
node --check examples/PierLseDemo/main.js
npx --yes --package typescript@5.9.3 tsc -p tsconfig.json
python -m pip install quickjs-ng==0.18.0.2
python tests/quickjs_demo.py
cargo build --locked --release --manifest-path examples/rust/Cargo.toml --target-dir build/rust
python tests/release.py
pwsh -File scripts/package.ps1 -Side server -Tag v26.60.2
pwsh -File scripts/package.ps1 -Side client -Tag v26.60.2
```

## Releases and documentation

[Build](.github/workflows/build.yml) checks the script types, examples, both DLLs and host ABI. Publishing a GitHub Release triggers [Release](.github/workflows/release.yml), which runs the build again and attaches the server and client ZIPs, examples ZIP and declarations. The tag must match `v` plus the version in `lip.toml`. See the [development contract](CONTRACT.md) and [changelog](CHANGELOG.md).

[Docs](.github/workflows/docs.yml) checks both languages and deploys to [GitHub Pages](https://redstone-circuit-communication.github.io/pier-lse-export/) when **Settings → Pages → Source** is set to **GitHub Actions**. Otherwise, download the `documentation` artifact. Set `DOCS_SITE_URL` to override the site root. For a local preview, build English first so the root build does not erase `site/zh/`, then open `http://127.0.0.1:8018/`.

```powershell
python -m pip install -r docs/requirements.txt
python tests/docs.py
$env:DOCS_LINK_EN = '/'
$env:DOCS_LINK_ZH = '/zh/'
mkdocs build --strict -f docs/mkdocs.yml
mkdocs build --strict -f docs/mkdocs.zh.yml
python -m http.server 8018 --bind 127.0.0.1 --directory site
```

[LeviLamina documentation](https://levimc.org/) · [LSE documentation (Chinese)](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier documentation](https://redstone-circuit-communication.github.io/Pier/) · [Pier source](https://github.com/Redstone-Circuit-Communication/Pier)
