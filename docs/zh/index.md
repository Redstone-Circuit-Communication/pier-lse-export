---
hide: [navigation, toc]
---

<div class="bridge" markdown>
<div markdown>

<span class="kicker">PIER LSE EXPORT　/　SERVER + CLIENT</span>

# 让 <span>LSE 脚本</span>用上 Pier 的事件和服务

脚本可以在玩家切换游戏模式前拦截操作，也可以向 Rust 模组查询数据。Pier 模组则能调用脚本已有的导出，不必引入脚本引擎 SDK。

[从 LSE 开始](lse.md){ .md-button .md-button--primary }
[评估 Pier 接入](pier.md){ .md-button }

</div>
<div markdown>

```js title="查看这台服务器的补充事件"
mc.listen("onServerStarted", () => {
    if (!ll.hasExported("Pier", "events")) return;

    const events = ll.imports("Pier", "events");
    const result = events();
    if (result.ok) {
        logger.info(result.value.join(", "));
    }
});
```

</div>
</div>

<div class="grid cards" markdown>

-   :material-package-variant: **安装和联调**

    ---

    按平台选择主包。用独立的 QuickJS 和 Rust 示例验证双向通信，不改变游戏规则。

    [检查版本与目录 →](install.md)

-   :material-bell-outline: **查找事件**

    ---

    区分事前取消、事后通知和动作选择。例如保留背包需要指定动作，而非取消死亡。

    [浏览事件目录 →](events.md)

-   :material-swap-horizontal: **选择通信方式**

    ---

    通知多个模组用总线，向一个模组请求结果用服务，调用已有导出用 `pier.lse.call`。

    [查看 11 个脚本接口 →](api.md)

</div>

!!! note "是否接入由模组作者决定"
    只需要 Pier 模组互通时，不必安装桥或 LSE。装桥后，脚本可以发现并调用已有的 Pier 服务；如果服务有调用者限制，请先阅读 [身份和访问控制](pier.md#identity)。

## 上游项目与开发文档

[LeviLamina 官方文档](https://levimc.org/) · [LSE 官方文档](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier 中文文档](https://redstone-circuit-communication.github.io/Pier/zh/) · [Pier 仓库](https://github.com/Redstone-Circuit-Communication/Pier)
