# Does your Pier mod need LSE?

For Pier-to-Pier communication, keep using `bus` and `service`. **You do not have to depend on LSE or link LegacyRemoteCall.** Operators decide whether to install the bridge. Mod authors choose which protocols to support, whether to call scripts and how to handle bridge requests.

| Goal | Approach |
| --- | --- |
| Pier only | No bridge dependency or gateway calls. Review visibility below. |
| Offer a query | Define a versioned UTF-8 protocol, such as `shop.price.v1`. Register a normal Pier service. Scripts use `call`. |
| Optional integration | Keep the non-script path. Detect the service and handle runtime failures. |
| Script required for a rule | Depend on `pier-lse-export` and the script in your manifest. Deny the operation until the service is ready; errors are not approval. |

## Caller identity {#identity}

!!! warning "Installation does not create an allowlist"
    Scripts can list and call existing Pier services and subscribe to topics even if a mod does not declare the bridge as a dependency. All scripts appear as `pier-lse-export`; a Pier provider cannot authenticate individual scripts. Bus messages have no trusted sender argument. Never broadcast private data.

Check `service::caller()` inside sensitive services. For example, restrict writes to one trusted Pier mod:

```rust
let registration = service::register("shop.write.v1", |_, request| {
    if service::caller().as_deref() != Some("shop-admin") {
        return Err("not authorized".into());
    }
    // Validate the request and perform the authorized operation here.
    Ok(format!("accepted {} bytes", request.len()))
})?;
```

Keep `registration` in the mod instance. Dropping it unregisters the service. Do not trust a claimed name or XUID in a payload. Tickets are shared across scripts, not proof of ownership. Deploy only between trusted mods.

## Optional calls to scripts

Use `service::exists` for feature discovery, not as a guarantee. This server-thread function calls `ll.exports((a,b) => a+b, "PierLseDemo", "add")` when available. It returns `None` for an absent gateway and propagates invocation errors.

```rust
use levilamina::{service, CallError};

fn script_sum() -> Result<Option<String>, CallError> {
    if !service::exists("pier.lse.call") {
        return Ok(None);
    }
    service::call(
        "pier.lse.call",
        r#"{"namespace":"PierLseDemo","function":"add","args":[2,3]}"#,
    ).map(Some)
}
```

The reply is the JSON text `5`; a returned string includes JSON quotes. For explicit application errors, use a script service registered via `provide`, then call `service::call("demo.greet", "Alex")` for an unquoted text reply.

## Other bindings and threads

C++, Go and Zig share the Pier ABI. Pass `pier.lse.call` and the JSON request above to `service_call`. Copy the response from `PierStrSink` and check the return code. Never retain a borrowed `PierStr`. For broadcasts use `bus_publish` or `bus_publish_vetoable`.

Pier bus and service callbacks run synchronously on the calling thread. On BDS, from a worker or bus callback, use `Host::get().schedule(...)` (`schedule_for` in C) to enter scripts on the server thread. Do not block that thread waiting for its own task. See the [complete Rust example](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/main/examples/rust/src/lib.rs).

## Pier references

[Pier](https://redstone-circuit-communication.github.io/Pier/) · [Manifest](https://redstone-circuit-communication.github.io/Pier/guide/manifest/) · [Rust bus & service](https://redstone-circuit-communication.github.io/Pier/rust/cross-mod/) · [ABI v3](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/packages/pier-abi/include/sdk/abi.h)

On a client host, `schedule_for` runs on the client thread, not the integrated server thread. Call LSE only from a local server callback, never from input or rendering callbacks.
