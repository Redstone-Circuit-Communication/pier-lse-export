# Pier LSE Export development contract

This contract governs the bridge, its documentation and its release packages. It does not change the contracts of [LeviLamina](https://levimc.org/), [LegacyScriptEngine](https://levimc.org/zh-Hans/LegacyScriptEngine/) or [Pier](https://redstone-circuit-communication.github.io/Pier/). See the [compatibility table](CHANGELOG.md) and [API reference](docs/en/api.md).

## 1. Host and dependencies

- The bridge is a Windows x64 **Pier mod** with entry point `pier_main_v3`. The manifest must specify `type: pier` and the matching `platform: server` or `platform: client`. The directory must match `name` and the entry file must match `entry`, including case. Do not package the bridge as an LL native mod or an LSE script.
- `Bridge.cpp` accesses the host only through the [Pier C ABI](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/packages/pier-abi/include/sdk/abi.h). Reject opposite-side hosts, mismatched versions or layouts, truncated tables and missing required slots at load time. Do not pass C++ containers, dangling pointers or exceptions across the Pier DLL boundary.
- `Remote.cpp` isolates the LegacyRemoteCall and LL C++ interfaces. Do not require a client, a specific script engine or an application mod. The bridge does not supply a script engine, replace `mc.listen` or expose the fast lane to scripts.

## 2. Public protocol

- Reserve the RemoteCall namespace `Pier` for the bridge. Methods return `{ok:true,value}` or `{ok:false,error,code?}` synchronously. `false`, `0` and empty strings are valid values. Preserve argument order, types, error codes and cancellation semantics. Breaking changes require a new entry point or an explicit migration path.
- Address callbacks by `(namespace, function)`. Resolve the named export on every invocation and never retain a JavaScript function. `pier.lse.call` is a **Pier service** with JSON text requests and replies. Accept only the documented value types. Encode IDs outside the JavaScript safe integer range as strings.
- `events()` intersects the supplemental catalog with the runtime list. `events(true)` reports the host list without guessing LSE coverage from names. Before adding events, compare their timing, available fields and write-back semantics in both systems. Document aliases in both catalogs.
- Event callbacks receive `(snbt, id)`. Only boolean `false` requests cancellation. Return `{snbt: string}` to request an edit. The provider decides which operations apply. Never convert raw SNBT to JSON implicitly.
- Bus callbacks receive `(payload, topic)`. A script returning `false` sets the Pier veto flag to `true`. Service callbacks receive `(request, callerMod, name)`. Messages and ordinary service payloads are UTF-8 text. Use `callBound` when the caller must target a specific registration across reloads.

## 3. Lifecycle, threads and access control

- On enable failure, roll back only the entries registered by that attempt. Never remove a third party's conflicting export. On disable, remove exports, scheduled tasks, subscriptions and services. Do not reuse tickets within a DLL lifetime. Binding the same callback twice is idempotent. Unsubscribe before changing priority.
- Enter scripts only on the server thread, including the integrated server on clients. Never use the client-side Pier scheduler to enter LSE. Limit nesting to 16 levels. On a callback exception or a thread mismatch, fail service calls, leave events unmodified and do not veto messages. A `PierStr` is valid only during the callback; copy it immediately if it must outlive the call. Never block the server thread waiting for work scheduled on that thread.
- The bridge does not isolate scripts. They share the `pier-lse-export` caller identity and ticket space, can discover existing services and can subscribe to topics. Providers must check `service::caller()` for sensitive operations. A name in a request does not authenticate its sender. See the [Pier integration guide](docs/en/pier.md).

## 4. Documentation and releases

1. Use English for source comments, `README.md`, this contract, the changelog and GitHub release notes. Keep the Simplified Chinese translation in `README.zh.md` and `docs/zh/`. When changing an API, update `types/pier-lse-export.d.ts`, the examples, both language guides and the tests together.
2. Follow the [build instructions](README.md#build-and-test). Run the mock host tests, HelpLib type checks, QuickJS tests, Rust build and both strict documentation builds. Mock tests do not replace integration testing on a live BDS instance.
3. Keep `lip.toml`, the mod and example manifests, the Rust crate and lockfile, and `CHANGELOG.md` in sync. Run `python tests/release.py` and use the tag `v<version>`. When upgrading Pier, verify the ABI layout, CI commit pin and installation instructions. Similar version numbers do not imply compatibility.
4. Each platform archive must contain only `pier-lse-export/manifest.json` and `pier-lse-export/pier-lse-export.dll`. Publish the examples and type declarations separately. Never include SDKs, other mods, server files or local settings in the main archive. The URLs and directory mapping in `lip.toml` must match the release assets.
