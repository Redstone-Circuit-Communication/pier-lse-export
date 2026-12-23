# API 参考

所有脚本方法都在 `Pier` 命名空间，使用 `ll.imports("Pier", "方法名")` 获取函数。以下列出 **11 个方法**。调用同步返回 `{ok:true, value:T}` 或 `{ok:false, error:string, code?:number}`。检查 `ok`，不要根据 `value` 的真假判断成功。`false`、空字符串和 `0` 都可能是合法结果。

## 事件与票据

| 签名 | 成功值和行为 |
| --- | --- |
| `events(all = false)` | `string[]`。默认是补充清单与宿主的交集；传 `true` 返回全部精确 ID。排序并去重。 |
| `listen(id, ns, fn, priority = 2)` | 数字票据。`id` 必须精确匹配；`priority` 为整数 0–4，0 最先。回调 `(snbt, id)`。 |
| `unsubscribe(ticket)` | `boolean`。同样可注销总线和服务，票据已失效时返回 `false`。 |

回调先通过 `ll.exports(callback, ns, fn)` 导出。`ns` 不能是 `Pier`，不能含 `::`。相同目标重复绑定同名回调返回原票据，改优先级需先注销。每次触发重新查找导出，BDS 每约 5 秒清理失效导出，客户端在间隔 5 秒后的下一次脚本调用中检查。禁用桥会清空全部绑定。

事件返回 `true` 表示不改动；仅布尔 `false` 请求写入 `{cancelled:1b}`。返回 `{snbt:'{action:"keep"}'}` 可提交动作。是否生效由[对应事件](events.md)决定。SNBT 是字符串而非 JSON；若标识符不能安全表示为 JS 数字，保留原始文本。

## 消息总线 {#bus}

| 签名 | 成功值和行为 |
| --- | --- |
| `subscribe(topic, ns, fn)` | 数字票据。回调 `(payload, topic)`，与 Pier 的 `(topic, payload)` 顺序相反。 |
| `publish(topic, payload)` | 实际投递数；普通广播忽略回调返回值。 |
| `publishVetoable(topic, payload)` | `{delivered:number, vetoed:boolean}`。即使有人否决也继续投递；脚本返回 `false` 等于 Pier 否决位 `true`。 |
| `subscriberCount(topic)` | 订阅者数量，包括桥自身，因此不一定等于实际投递数。 |

```js
const send = ll.imports("Pier", "publishVetoable");
const r = send("shop.before", JSON.stringify({sku: "apple"}));
if (r.ok && r.value.vetoed) logger.info("vetoed");
```

桥不会收到自己发布的消息。主题和服务名长度为 1–128 字节。消息、请求和回复必须是 UTF-8 字符串，业务 JSON 由双方编码。

## 服务

| 签名 | 成功值和行为 |
| --- | --- |
| `services()` | `{name, mod, registration}[]`，分别为名称、提供者和本次注册号。 |
| `call(name, request)` | 提供者回复的原始字符串。 |
| `callBound(endpoint, request)` | 同 `call`，但用 `services()` 返回的完整对象校验提供者和注册号，防止重载后调错服务。 |
| `provide(name, ns, fn)` | 数字票据。名称独占；回调 `(request, callerMod, name)` 必须返回 `{ok:true,value:string}` 或 `{ok:false,error:string}`。 |

```js
const list = ll.imports("Pier", "services")();
if (list.ok) {
    const endpoint = list.value.find(s => s.name === "demo.echo");
    if (endpoint) {
        const r = ll.imports("Pier", "callBound")(endpoint, "Alex");
        if (r.ok) logger.info(r.value);
    }
}
```

`call` 和 `callBound` 的宿主错误码：`1` 不存在、已禁用或注册变更；`2` 提供者失败；`3` 自调用、参数或嵌套限制。桥的本地校验失败可能没有 `code`。脚本不能经桥调用桥自身提供的服务，脚本之间直接 `ll.imports`。

## Pier 服务：`pier.lse.call`

这是 Pier 侧入口，不是第 12 个脚本方法。请求格式：

```json
{"namespace":"PierLseDemo", "function":"add", "args":[2,3]}
```

`args` 可省略，默认 `[]`。单名 `ll.exports(fn, name)` 使用 `LLSEGlobal`。结果为 JSON 文本。仅调用已知签名的导出；支持空值、布尔、字符串、绝对值不超过 `2^53-1` 的有限数字、普通对象和数组，嵌套上限 64。大整数使用字符串。不传函数、Player、Item 或 NBT 对象。LSE 可能把脚本异常转成空串，需要明确错误时用 `provide`。

仅在服务端线程执行脚本；其他线程进入服务会失败，总线不会否决，事件不会写回。桥限制嵌套 16 层，Pier 还会执行自身限制。详见 [Pier 接入指南](pier.md)。
