# 从 LSE 订阅第一个事件

`mc.listen` 继续处理 LSE 原生事件。对于 Pier 事件，先用 `ll.exports` 导出具名回调，再把命名空间和函数名交给桥。**不能把 JS 函数本身作为 RemoteCall 参数。**

## 记录游戏模式切换

下面是完整的 QuickJS 脚本主体。它只记录变化；若 `NBT.parseSNBT` 无法解析，也不会阻止玩家操作。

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

如果只想禁止切入创造模式，把回调末尾的 `return true` 改为 `return to !== 1`。要记录**已经生效**的模式，请订阅 `PlayerModeChangedEvent` 并读取 `mode`；此时不能再取消。需要停用监听时调用 `ll.imports("Pier", "unsubscribe")(ticket)`，不要传事件名。

## 调用 Pier 模组并提供服务

以下片段可以加入同一个脚本。`demo.echo` 来自 [Rust 示例](install.md)，请求和回复都使用字符串。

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

服务名在整个 Pier 宿主上独占。脚本间直接 `ll.imports(ns, "greet")`，不要借桥调用自己的服务。如果是一次通知多个模组，使用 [总线](api.md#bus)。

## 接收 Pier 模组的广播

把下面的代码加到第一个脚本中。这里假设商店模组收到 `shop.refresh` 后会广播 `shop.changed`。先订阅再发布，避免错过同步回复。`publish` 只返回投递数，不会直接返回商品数据；需要一问一答时请用 `call`。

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

## 编辑器提示

在开发工程中同时引入 [LSE HelpLib](https://github.com/LiteLDev/legacy-script-engine-api/tree/4a6ea7b1c804f2fb4d12346f5b89bf0df388c352/platforms/javascript) 的 `src/index.d.ts` 和发布包的 `pier-lse-export.d.ts`。后者为 `ll.imports("Pier", ...)` 补充类型，提供 `PierLse.EventHandler`、`PierLse.BusHandler` 和 `PierLse.Provider`。无需在脚本里 `require` 声明文件。

[LegacyScriptEngine](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [HelpLib](https://github.com/LiteLDev/legacy-script-engine-api) · [LegacyRemoteCall](https://github.com/LiteLDev/LegacyRemoteCall)
