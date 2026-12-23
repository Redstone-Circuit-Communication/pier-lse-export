# Pier 模组需要接入 LSE 吗？

如果只在 Pier 模组间通信，继续用原来的 `bus` 和 `service` 即可。**Pier 模组不必依赖 LSE，也不必链接 LegacyRemoteCall。** 桥由服主选择安装；模组作者决定是否主动调用脚本、公开哪些协议、怎样处理来自桥的请求。

| 需求 | 建议 |
| --- | --- |
| 只在 Pier 内部使用 | 不添加桥依赖，不调用 `pier.lse.call`。已有服务的可见性见下文。 |
| 让脚本复用查询 | 定义有版本的 UTF-8 请求/响应，例如 `shop.price.v1`。用普通 Pier 服务注册，脚本通过 `call` 访问。 |
| 可选接入脚本 | 保持原有运行路径，调用前检查服务是否存在，调用失败时明确降级。 |
| 游戏规则必须依赖脚本 | 在 manifest 的 `dependencies` 加入 `pier-lse-export` 和目标脚本；服务就绪前拒绝依赖它的操作，不把错误当作允许。 |

## 身份和访问控制 {#identity}

!!! warning "安装桥不是服务白名单"
    桥可枚举和调用现有 Pier 服务，也可订阅现有主题。即使你的模组没有声明桥依赖，脚本仍可能访问这些接口。所有脚本在 Pier 看来共用一个调用者 `pier-lse-export`，不能按脚本名鉴权。总线没有可信的发送者参数，切勿广播私密数据。

敏感服务需要在提供者侧验证 `service::caller()`。例如只允许一个受信任的 Pier 模组发起写操作：

```rust
let registration = service::register("shop.write.v1", |_, request| {
    if service::caller().as_deref() != Some("shop-admin") {
        return Err("not authorized".into());
    }
    // Validate the request and perform the authorized operation here.
    Ok(format!("accepted {} bytes", request.len()))
})?;
```

将 `registration` 存在模组实例中，丢弃句柄会注销服务。不要把请求里的 `caller`、XUID 或插件名当成身份证明。脚本之间同样共享桥票据的操作权限，只在互相信任的环境部署。

## 可选调用脚本

`service::exists` 适合决定是否显示集成功能，不保证下一次调用成功。以下函数在服务端线程调用已有 `ll.exports((a,b) => a+b, "PierLseDemo", "add")`，桥未安装时返回 `None`，实际调用错误则向上传递。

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

`add` 的回复是 JSON 文本 `5`。字符串返回值带 JSON 引号。需要明确失败原因时，优先让脚本用 `provide` 注册业务服务，然后直接 `service::call("demo.greet", "Alex")`，得到未加引号的文本。

## 非 Rust 绑定与线程

C++、Go、Zig 都调用同一套 Pier ABI。传给 `service_call` 的名称是 `pier.lse.call`，请求使用上例 JSON；从 `PierStrSink` 拷贝响应后检查返回码。不要跨回调保存 `PierStr` 指针。发送通知使用 `bus_publish` 或 `bus_publish_vetoable`。

Pier 的总线和服务同步运行在调用线程。在 BDS 的工作线程或总线回调中，请通过 `Host::get().schedule(...)`（C ABI：`schedule_for`）切回服务端线程，再调用脚本。不要在服务端线程阻塞等待自己的调度任务。[完整 Rust 示例](https://github.com/Redstone-Circuit-Communication/pier-lse-export/blob/main/examples/rust/src/lib.rs) 演示了这一流程。

## Pier 参考资料

[Pier](https://redstone-circuit-communication.github.io/Pier/zh/) · [Manifest](https://redstone-circuit-communication.github.io/Pier/zh/guide/manifest/) · [Rust bus & service](https://redstone-circuit-communication.github.io/Pier/zh/rust/cross-mod/) · [ABI v3](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/packages/pier-abi/include/sdk/abi.h)

在客户端，`schedule_for` 调度到客户端线程，并非内置服务器线程。请在本地服务器回调中调用 LSE，不要从输入或渲染回调直接进入脚本。
