---
hide: [navigation, toc]
---

<div class="bridge" markdown>
<div markdown>

<span class="kicker">PIER LSE EXPORT　/　SERVER + CLIENT</span>

# Use Pier events and services from <span>LSE scripts</span>

Intercept a game mode change or ask a Rust mod for data. A Pier mod can also call existing script exports without linking a scripting SDK.

[Start with LSE](lse.md){ .md-button .md-button--primary }
[Evaluate Pier integration](pier.md){ .md-button }

</div>
<div markdown>

```js title="List extra events on this server"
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

-   :material-package-variant: **Install and verify**

    ---

    Run the optional QuickJS and Rust demos together to verify both directions without changing gameplay.

    [Check the layout →](install.md)

-   :material-bell-outline: **Find an event**

    ---

    Distinguish vetoes, notifications and action decisions. Keeping inventory is a decision, not a death veto.

    [Browse the catalog →](events.md)

-   :material-swap-horizontal: **Pick a protocol**

    ---

    Broadcast on a topic, query a single provider, or use `pier.lse.call` for an existing script export.

    [See all 11 script methods →](api.md)

</div>

!!! note "Integration is optional"
    Pier-only communication needs neither this bridge nor LSE. Installing the bridge makes existing Pier services discoverable to scripts. Read [caller identity](pier.md#identity) before exposing restricted operations.

## Upstream documentation

[LeviLamina docs](https://levimc.org/) · [LSE docs (Chinese)](https://levimc.org/zh-Hans/LegacyScriptEngine/) · [Pier docs](https://redstone-circuit-communication.github.io/Pier/) · [Pier source](https://github.com/Redstone-Circuit-Communication/Pier)
