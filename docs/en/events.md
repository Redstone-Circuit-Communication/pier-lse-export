# Extra event catalog

`ll.imports("Pier", "events")()` lists the extra events reported by the host. Pass `true` to include overlapping and third-party events. Copy the **exact runtime ID**. Subscribe under only one spelling; the table groups LL namespace variants together.

- **Veto**: return boolean `false` synchronously to request cancellation. `true` leaves the event unchanged.
- **Action**: return an object such as `{snbt:'{action:"keep"}'}` using the indicated action. Do not substitute `false`.
- **Notice**: returning `false` cannot undo it. Specialized field edits are not listed here.

For example, return `{snbt:'{keep:[[1,64,2]]}'}` from `ExplosionBlocksEvent` to protect one cell instead of vetoing the blast.

[Subscribe](lse.md) · [API contract](api.md) · [Pier payload fields](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/bindings/rust/pier-rs/src/plugin/event/names.rs)

| Event ID | Trigger | Handling |
| --- | --- | --- |
| `BlockDestroyEvent` | Block destruction; a player may not be known | Veto |
| `ChestPairEvent` | Two chests pairing | Veto |
| `SpawnItemActorEvent` | Spawn a dropped item; veto prevents creation | Veto |
| `WeatherChangeEvent` | Weather change: rainLevel, rainTime | Notice |
| `PlayerChangeSlotEvent` | Selected hotbar slot changed | Notice |
| `PlayerUseItemCompleteEvent` | Eating, drinking or spyglass use completed | Notice |
| `PlayerAttackItemFrameEvent` | Left-click an item frame to take its item | Veto |
| `PlayerEditSignEvent` | Edit an existing sign | Veto |
| `PlayerRequestItemActionEvent` | Individual stack action: actionName, amount | Veto |
| `PlayerAttackTargetEvent` | Check targetKnown before targetIsPlayer | Veto |
| `PlayerChangeGameModeEvent` | Before mode change: from, to | Veto |
| `PlayerPushEntityEvent` | Player pushes an entity; throttled | Veto |
| `PlayerTakeEntityEvent` | Pick up a projectile such as an arrow | Veto |
| `PlayerChangedDimensionEvent` | Dimension change completed | Notice |
| `PlayerDimensionTransferEvent` | Final admission after redirects; no further redirect | Veto |
| `PlayerDimensionTransferAcceptedEvent` | Transfer accepted, not yet arrived | Notice |
| `PlayerStateInputEvent` | Before handling a gameplay state packet | Veto |
| `PlayerKeepInventoryEvent` | Keep inventory for this death | Action: `keep` |
| `HopperTransferEvent` | Hopper transfer completed | Notice |
| `PlayerStopSleepEvent` | Waking up has been decided | Notice |
| `ExplosionBlocksEvent` | Blast cells; a keep list can protect specific cells | Veto |
| `ActorDestroyBlockEvent` | Actor breaking a block | Veto |
| `ActorPickupItemEvent` | Actor picking up an item | Veto |
| `ActorChangeDimensionEvent` | Actor dimension change | Veto |
| `DragonEggTeleportEvent` | Dragon egg teleport; destination unknown | Veto |
| `BlockFallEvent` | Block turning into a falling entity | Veto |
| `SculkBlockGrowthEvent` | Sculk growth | Veto |
| `DragonRespawnEvent` | Dragon respawn, not first spawn | Veto |
| `PlacementCheckEvent` | Placement test | Action: `allow` / `deny` / `ignore_entities` / `test_as_stone` |
| `ChestOpenCheckEvent` | Chest lid test | Action: `allow` / `deny` |
| `HopperSlotWriteEvent` | Hopper slot write | Action: `consume` |
| `PlayerInputEvent` | Before applying player input | Veto |
| `PlayerPortalCheckEvent` | Portal eligibility test | Veto |
| `PlayerMineProgressEvent` | Bind target at initial mining progress | Action: `bind_target` |
| `PlayerPickBlockEvent` | Server block pick request | Veto |
| `PlayerItemUseStartEvent` | Before item consumption | Veto |
| `PlayerItemUseFinishEvent` | Refill after use | Action: `refill_from_slot` |
| `PlayerTotemCheckEvent` | Result after handling totem use | Action: `consumed` / `skip` |
| `PlayerLoadedEvent` | Saved state loaded; read mode | Notice |
| `PlayerModeChangedEvent` | Game mode applied; read mode | Notice |
| `PlayerHurtResultEvent` | Damage result, including unchanged health | Notice |
| `BlockLootEvent` | Block loot selection | Action: `self_item` / `none` |
| `MovingBlockDropsEvent` | Restore moving block contents before drops | Action: `unwrap` |
| `PistonPartBreakEvent` | Piston breaking a paired block | Action: `drop_secondary` |
| `PistonCollisionEvent` | Moving block collision | Action: `preserve_axes` |
| `FallingBlockTeleportEvent` | Keep falling after teleport | Action: `keep_falling` |
| `PortalSpawnRollEvent` | Approved portal spawn roll | Action: `manual` |
| `PortalTickFinishedEvent` | Portal tick ended after a manual spawn roll | Notice |
| `MachineItemCostEvent` | Dispenser or dropper item cost | Action: `keep` |
| `PlayerDroppedStackEvent` | Complete dropped stack after success | Notice |
| `VillageAddedEvent` | Village registered: uuid, dim, restored | Notice |
| `VillageTickEvent` | Village update; high frequency | Notice |
| `ServerLevelTickEndEvent` | End of a world tick; high frequency | Notice |
| `PlayerTryPlaceBlockEvent` | Placement attempt with actual block and face | Veto |
| `ExecutedCommandEvent` | Command already executed | Notice |
| `ll::event::PlayerChangePermEvent`<br>`ll::event::player::PlayerChangePermEvent` | Player permission change | Veto |
| `ll::event::ServerStoppingEvent`<br>`ll::event::server::ServerStoppingEvent` | Shutdown; scripts may already have stopped receiving callbacks | Notice |
