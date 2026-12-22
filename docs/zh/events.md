# 补充事件目录

`ll.imports("Pier", "events")()` 只显示宿主报告的补充事件。传 `true` 可查看完整列表，包括重叠事件和第三方事件。请复制**运行时给出的完整 ID**，每个事件只绑定一个名称。两种 LL 命名空间形式在表中合并展示。

- **可取消**：在同步回调中返回布尔 `false` 请求阻止；`true` 不修改。
- **动作**：返回 `{snbt:'{action:"keep"}'}` 一类的写回对象，按表替换动作名。不要用 `false` 代替动作。
- **通知**：不能用 `false` 撤销。表中不展开特殊字段写回。

示例：保护爆炸范围中的一个方块，向 `ExplosionBlocksEvent` 返回 `{snbt:'{keep:[[1,64,2]]}'}`。这与取消整次爆炸不同。

[订阅示例](lse.md) · [接口约定](api.md) · [Pier 字段说明](https://github.com/Redstone-Circuit-Communication/Pier/blob/v26.60.2/bindings/rust/pier-rs/src/plugin/event/names.rs)

| 事件 ID | 触发点 | 回调处理 |
| --- | --- | --- |
| `BlockDestroyEvent` | 底层方块破坏，未必有执行玩家 | 可取消 |
| `ChestPairEvent` | 两个箱子合并 | 可取消 |
| `SpawnItemActorEvent` | 生成掉落物，取消会阻止物品出现 | 可取消 |
| `WeatherChangeEvent` | 天气变化，读取 rainLevel、rainTime | 通知 |
| `PlayerChangeSlotEvent` | 切换手持槽位，不是物品栏内容变化 | 通知 |
| `PlayerUseItemCompleteEvent` | 进食、饮用或收起望远镜完成 | 通知 |
| `PlayerAttackItemFrameEvent` | 左击展示框取出物品 | 可取消 |
| `PlayerEditSignEvent` | 编辑已有告示牌 | 可取消 |
| `PlayerRequestItemActionEvent` | 单次物品堆操作请求，读取 actionName、amount | 可取消 |
| `PlayerAttackTargetEvent` | 攻击目标，先判断 targetKnown 再读 targetIsPlayer | 可取消 |
| `PlayerChangeGameModeEvent` | 模式切换前，读取 from、to | 可取消 |
| `PlayerPushEntityEvent` | 玩家推动实体，内部限频 | 可取消 |
| `PlayerTakeEntityEvent` | 拾取箭或三叉戟等投射物 | 可取消 |
| `PlayerChangedDimensionEvent` | 已完成跨维度转移 | 通知 |
| `PlayerDimensionTransferEvent` | 重定向后的最终准入，不可再改目标 | 可取消 |
| `PlayerDimensionTransferAcceptedEvent` | 转移管理器接受请求，不代表已经到达 | 通知 |
| `PlayerStateInputEvent` | 玩家游戏状态数据包处理前 | 可取消 |
| `PlayerKeepInventoryEvent` | 本次死亡保留物品 | 动作: `keep` |
| `HopperTransferEvent` | 漏斗已转移物品 | 通知 |
| `PlayerStopSleepEvent` | 起床决定已生效 | 通知 |
| `ExplosionBlocksEvent` | 爆炸影响方块；也可用 keep 坐标列表保护部分方块 | 可取消 |
| `ActorDestroyBlockEvent` | 生物破坏方块 | 可取消 |
| `ActorPickupItemEvent` | 实体拾取物品 | 可取消 |
| `ActorChangeDimensionEvent` | 实体跨维度 | 可取消 |
| `DragonEggTeleportEvent` | 龙蛋传送前，目标位置尚未知 | 可取消 |
| `BlockFallEvent` | 方块即将变为下落实体 | 可取消 |
| `SculkBlockGrowthEvent` | 幽匿方块生长 | 可取消 |
| `DragonRespawnEvent` | 末影龙复活，不含初次生成 | 可取消 |
| `PlacementCheckEvent` | 放置条件检查 | 动作: `allow` / `deny` / `ignore_entities` / `test_as_stone` |
| `ChestOpenCheckEvent` | 箱盖开启条件检查 | 动作: `allow` / `deny` |
| `HopperSlotWriteEvent` | 漏斗写入槽位 | 动作: `consume` |
| `PlayerInputEvent` | 处理输入前 | 可取消 |
| `PlayerPortalCheckEvent` | 检查是否允许进入传送门 | 可取消 |
| `PlayerMineProgressEvent` | 初始挖掘进度时绑定目标 | 动作: `bind_target` |
| `PlayerPickBlockEvent` | 服务器处理选取方块请求 | 可取消 |
| `PlayerItemUseStartEvent` | 消耗物品前 | 可取消 |
| `PlayerItemUseFinishEvent` | 使用后补充物品 | 动作: `refill_from_slot` |
| `PlayerTotemCheckEvent` | 手动处理图腾后的返回结果 | 动作: `consumed` / `skip` |
| `PlayerLoadedEvent` | 玩家存档载入完成，可读取 mode | 通知 |
| `PlayerModeChangedEvent` | 游戏模式已生效，读取 mode | 通知 |
| `PlayerHurtResultEvent` | 伤害处理结果，含生命值未改变的尝试 | 通知 |
| `BlockLootEvent` | 选择方块掉落 | 动作: `self_item` / `none` |
| `MovingBlockDropsEvent` | 移动方块掉落前还原内容 | 动作: `unwrap` |
| `PistonPartBreakEvent` | 活塞破坏成对方块 | 动作: `drop_secondary` |
| `PistonCollisionEvent` | 移动方块推动实体 | 动作: `preserve_axes` |
| `FallingBlockTeleportEvent` | 下落方块传送后持续下落 | 动作: `keep_falling` |
| `PortalSpawnRollEvent` | 传送门生成判定通过 | 动作: `manual` |
| `PortalTickFinishedEvent` | 手动处理生成判定后的传送门刻结束 | 通知 |
| `MachineItemCostEvent` | 发射器或投掷器消耗物品前 | 动作: `keep` |
| `PlayerDroppedStackEvent` | 成功丢弃后的完整物品堆 | 通知 |
| `VillageAddedEvent` | 村庄登记，读取 uuid、dim、restored | 通知 |
| `VillageTickEvent` | 村庄更新，高频 | 通知 |
| `ServerLevelTickEndEvent` | 世界刻结束，高频 | 通知 |
| `PlayerTryPlaceBlockEvent` | 尝试放置实际方块，含 face | 可取消 |
| `ExecutedCommandEvent` | 命令已执行 | 通知 |
| `ll::event::PlayerChangePermEvent`<br>`ll::event::player::PlayerChangePermEvent` | 玩家权限变更 | 可取消 |
| `ll::event::ServerStoppingEvent`<br>`ll::event::server::ServerStoppingEvent` | 服务器正在停止，脚本可能已停止接收回调 | 通知 |
