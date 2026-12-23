# API reference

All **11 script methods** are imported as `ll.imports("Pier", "method")`. Every call returns synchronously: `{ok:true, value:T}` or `{ok:false, error:string, code?:number}`. Test `ok`, not the truthiness of `value`: zero, `false` and empty strings are valid.

## Events and tickets

| Signature | Success value and behavior |
| --- | --- |
| `events(all = false)` | Sorted, unique `string[]` intersecting the extra catalog with the host list. Pass `true` for all exact IDs. |
| `listen(id, ns, fn, priority = 2)` | Numeric ticket. Use an exact ID, priority 0–4 (0 first). Callback: `(snbt, id)`. |
| `unsubscribe(ticket)` | `boolean`. Also removes bus subscriptions or providers. Returns `false` for an expired ticket. |

Export the callback with `ll.exports(callback, ns, fn)` first. The namespace must not be `Pier` or contain `::`. Rebinding the same target returns the same ticket. Unsubscribe before changing priority. The bridge resolves exports on every call, checks missing exports every five seconds on BDS or on the next script call after that interval on clients, and clears all bindings on disable.

Return `true` to observe. Boolean `false` requests `{cancelled:1b}`. Return `{snbt:'{action:"keep"}'}` to select an action. The [event](events.md) decides what applies. SNBT is a string, not JSON. Preserve the original text for identifiers beyond JS numeric precision.

## Message bus {#bus}

| Signature | Success value and behavior |
| --- | --- |
| `subscribe(topic, ns, fn)` | Numeric ticket. Callback `(payload, topic)` reverses Pier's `(topic, payload)` order. |
| `publish(topic, payload)` | Delivery count. Ignores callback returns. |
| `publishVetoable(topic, payload)` | `{delivered:number, vetoed:boolean}`. All listeners still run; script `false` maps to Pier veto `true`. |
| `subscriberCount(topic)` | Number of subscribers including the bridge, not necessarily the delivery count. |

```js
const send = ll.imports("Pier", "publishVetoable");
const r = send("shop.before", JSON.stringify({sku: "apple"}));
if (r.ok && r.value.vetoed) logger.info("vetoed");
```

The bridge does not receive its own publications. Topic and service names are 1–128 bytes. Use UTF-8 strings for messages, requests and replies. Both parties must agree on any JSON encoding.

## Services

| Signature | Success value and behavior |
| --- | --- |
| `services()` | `{name, mod, registration}[]`: service, provider and registration ID. |
| `call(name, request)` | Raw reply string. |
| `callBound(endpoint, request)` | Same as `call`, but takes a complete `services()` record to guard against a changed provider or registration after reload. |
| `provide(name, ns, fn)` | Numeric ticket for an exclusive service. Callback `(request, callerMod, name)` must return `{ok:true,value:string}` or `{ok:false,error:string}`. |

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

Host codes for `call` and `callBound`: `1` absent, disabled or changed registration; `2` provider error; `3` refused (self-call, arguments or depth). Local validation errors may lack `code`. The bridge cannot call its own services. Use `ll.imports` directly between scripts.

## Pier service: `pier.lse.call`

This is the Pier entry point, not a twelfth script method. Request:

```json
{"namespace":"PierLseDemo", "function":"add", "args":[2,3]}
```

`args` defaults to `[]`. Single-name `ll.exports(fn, name)` uses `LLSEGlobal`. The result is JSON text. Call known signatures only. Supported values: null, booleans, strings, finite numbers up to `2^53-1` in magnitude, plain objects and arrays, nesting up to 64 levels. Send large integers as strings. Functions and native Player, Item and NBT objects are not supported. LSE may translate script exceptions to an empty string. Prefer `provide` for explicit errors.

Scripts run on the server thread only. Off-thread calls fail for services, do not veto the bus and do not edit events. The bridge limits nesting to 16 levels; Pier also enforces its own limits. See the [Pier integration guide](pier.md).
