# Installation and verification

## Requirements for 26.60.2

Windows x64 server, BDS **1.26.60**, LeviLamina **26.60.12**, [Pier 26.60.2](https://github.com/Redstone-Circuit-Communication/Pier/releases/tag/v26.60.2) (ABI v3, layout `0x6EDEE61B`) and [LegacyRemoteCall 0.23.0](https://github.com/LiteLDev/LegacyRemoteCall/releases/tag/v0.23.0). Install a compatible [LegacyScriptEngine](https://github.com/LiteLDev/LegacyScriptEngine) backend with its dependencies. The demo uses QuickJS.

[LeviLamina docs](https://levimc.org/) · [LSE docs (Chinese)](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier docs](https://redstone-circuit-communication.github.io/Pier/) · [Pier source](https://github.com/Redstone-Circuit-Communication/Pier)

**Client:** Minecraft for Windows **1.26.60** uses **LeviLamina 26.60.7**, Pier 26.60.2 and LegacyRemoteCall 0.23.0. Select the client builds, including your LSE 0.23.4 backend. Scripts run on the integrated server thread of a locally hosted world, not on a remote multiplayer server. The examples target BDS only.

## Install with lip

Run this in a BDS 1.26.60 server directory with LL 26.60.12 already set up. Use a lip version that supports format 4. If lip cannot access a private repository or returns 404, sign in to GitHub and install the assets manually instead.

```powershell
lip install github.com/Redstone-Circuit-Communication/pier-lse-export@26.60.2
```

The bridge declares LL, Pier and LegacyRemoteCall dependencies, but does not choose a script engine. For the examples install **LegacyScriptEngine 0.23.4 QuickJS** unless already present:

```powershell
lip install "github.com/LiteLDev/LegacyScriptEngine#quickjs@0.23.4"
```

LegacyMoney 0.23.0 and iListenAttentively 0.18.0 are dependencies of the QuickJS backend, not of the bridge. Do not mix client and server builds.

## Pick a release asset

Download from [Releases](https://github.com/Redstone-Circuit-Communication/pier-lse-export/releases).

| Asset | Use |
| --- | --- |
| `pier-lse-export-server-windows-x64.zip` | Stop the server and extract this mod into `mods/`. |
| `pier-lse-export-client-windows-x64.zip` | Close Minecraft and extract into the client `mods/` folder. |
| `pier-lse-examples-windows-x64.zip` | Optional pair of demo mods for a test server. |
| `pier-lse-export.d.ts` | Editor declarations, not a server mod. |

```text
mods/
  Pier/
  LegacyRemoteCall/
  legacy-script-engine-quickjs/
  pier-lse-export/
    manifest.json
    pier-lse-export.dll
```

Avoid an extra wrapper folder. Pier loads the bridge, not the script engine. No events are subscribed by default.

## Exercise both directions

Extract the examples into `mods/` too. This adds `PierLseDemo/` and `pier-lse-demo-rs/`.

1. Start the server. Look for `Pier/LSE bridge enabled` and an event count.
2. QuickJS calls `demo.echo`. Rust replies `hello from QuickJS`.
3. The script publishes `demo.ready`. Rust calls `demo.greet` and `add` on the server thread. The script receives `demo.reply` containing `2 + 3 = 5`.
4. Change game mode. The script logs `PlayerChangeGameModeEvent: old -> new` without blocking it.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| Layout mismatch | ABI v3 alone is insufficient. Match the layout or rebuild against the installed SDK. |
| `ll.hasExported` is false | Verify dependencies, startup logs, exact namespace `Pier` and registration time (`onServerStarted`). |
| Listed event refused | Check `hooks.disabled`, host diagnostics and the named export. Enumeration does not install a hook. |
| Only the echo succeeds | Check `demo.greet`, `PierLseDemo::add` and Rust service errors. |
| No callbacks after reload | Rebind after reloading the bridge. The bridge periodically prunes missing script exports. |
