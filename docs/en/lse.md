# Your first Pier event in LSE

Keep `mc.listen` for built-in LSE events. For a Pier event, export a named callback with `ll.exports`, then pass its namespace and name to the bridge. **A JS function cannot be a RemoteCall argument.**

## Record game mode changes

This QuickJS script observes changes. If the SNBT cannot be parsed, the player can still change mode.

```js title="main.js"
const ns = "ModeAudit";
let ticket;

const exported = ll.exports((snbt, id) => {
    const tag = NBT.parseSNBT(snbt);
    if (!tag) return true;
    const {from, to} = tag.toObject();
    logger.info(`${id}: ${from} -> ${to}`);
    return true;
}, ns, "mode");

mc.listen("onServerStarted", () => {
    if (!exported || !ll.hasExported("Pier", "listen")) return;
    const result = ll.imports("Pier", "listen")(
        "PlayerChangeGameModeEvent", ns, "mode", 2
    );
    if (result.ok) ticket = result.value;
    else logger.error(result.error);
});
```

To block creative mode, change the final `return true` to `return to !== 1`. To record what actually took effect, subscribe to `PlayerModeChangedEvent` and read `mode`; that notification is too late to cancel. Stop a listener with `ll.imports("Pier", "unsubscribe")(ticket)`, not the event name.

## Call and provide services

Append this to the script above. The [Rust demo](install.md) supplies `demo.echo`. Requests and replies are strings.

```js
ll.exports((request, caller) => {
    if (!request) return {ok: false, error: "name is required"};
    return {ok: true, value: `Hello ${request} from ${caller}`};
}, ns, "greet");

mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "provide")) return;
    const reg = ll.imports("Pier", "provide")("audit.greet", ns, "greet");
    if (!reg.ok) logger.error(reg.error);
    const reply = ll.imports("Pier", "call")("demo.echo", "Alex");
    if (reply.ok) logger.info(reply.value);
    else logger.error(reply.error);
});
```

Service names are exclusive on this host. Between scripts, call `ll.imports(ns, "greet")` directly; the bridge cannot call itself. For one-to-many notifications see [the bus](api.md#bus).

## Receive a broadcast from a Pier mod

Append this to the first script. Suppose a shop mod broadcasts `shop.changed` when it receives `shop.refresh`. Subscribe first so you do not miss a synchronous reply. `publish` returns a delivery count, not the product data. Use `call` when you need a direct reply.

```js
const canReceive = ll.exports((payload, topic) => {
    logger.info(`${topic}: ${payload}`);
    return true;
}, ns, "changed");

mc.listen("onServerStarted", () => {
    if (!canReceive || !ll.hasExported("Pier", "subscribe")) return;
    const sub = ll.imports("Pier", "subscribe")("shop.changed", ns, "changed");
    if (!sub.ok) {
        logger.error(sub.error);
        return;
    }
    const sent = ll.imports("Pier", "publish")("shop.refresh", "apple");
    if (!sent.ok) logger.error(sent.error);
});
```

## Editor support

Include `src/index.d.ts` from [LSE HelpLib](https://github.com/LiteLDev/legacy-script-engine-api/tree/4a6ea7b1c804f2fb4d12346f5b89bf0df388c352/platforms/javascript) and the released `pier-lse-export.d.ts` in your project. It augments `ll.imports("Pier", ...)` and defines `PierLse.EventHandler`, `PierLse.BusHandler` and `PierLse.Provider`. Do not load declarations at runtime.

[LegacyScriptEngine](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [HelpLib](https://github.com/LiteLDev/legacy-script-engine-api) · [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall)
