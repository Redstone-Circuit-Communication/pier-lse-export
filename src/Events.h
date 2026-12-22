#pragma once
#include <string_view>

namespace bridge {
// Curated against LSE EVENT_TYPES and its actual hook sites, not name substrings.
// A distinct phase or lower-level operation is useful even when LSE sees its outcome.
inline bool extraEvent(std::string_view id) {
    static constexpr std::string_view ids[]{
        "BlockDestroyEvent",
        "ChestPairEvent",
        "SpawnItemActorEvent",
        "WeatherChangeEvent",
        "PlayerChangeSlotEvent",
        "PlayerUseItemCompleteEvent",
        "PlayerAttackItemFrameEvent",
        "PlayerEditSignEvent",
        "PlayerRequestItemActionEvent",
        "PlayerAttackTargetEvent",
        "PlayerChangeGameModeEvent",
        "PlayerPushEntityEvent",
        "PlayerTakeEntityEvent",
        "PlayerChangedDimensionEvent",
        "PlayerDimensionTransferEvent",
        "PlayerDimensionTransferAcceptedEvent",
        "PlayerStateInputEvent",
        "PlayerKeepInventoryEvent",
        "HopperTransferEvent",
        "PlayerStopSleepEvent",
        "ExplosionBlocksEvent",
        "ActorDestroyBlockEvent",
        "ActorPickupItemEvent",
        "ActorChangeDimensionEvent",
        "DragonEggTeleportEvent",
        "BlockFallEvent",
        "SculkBlockGrowthEvent",
        "DragonRespawnEvent",
        "PlacementCheckEvent",
        "ChestOpenCheckEvent",
        "HopperSlotWriteEvent",
        "PlayerInputEvent",
        "PlayerPortalCheckEvent",
        "PlayerMineProgressEvent",
        "PlayerPickBlockEvent",
        "PlayerItemUseStartEvent",
        "PlayerItemUseFinishEvent",
        "PlayerTotemCheckEvent",
        "PlayerLoadedEvent",
        "PlayerModeChangedEvent",
        "PlayerHurtResultEvent",
        "BlockLootEvent",
        "MovingBlockDropsEvent",
        "PistonPartBreakEvent",
        "PistonCollisionEvent",
        "FallingBlockTeleportEvent",
        "PortalSpawnRollEvent",
        "PortalTickFinishedEvent",
        "MachineItemCostEvent",
        "PlayerDroppedStackEvent",
        "VillageAddedEvent",
        "VillageTickEvent",
        "ServerLevelTickEndEvent",
        "PlayerTryPlaceBlockEvent",
        "ExecutedCommandEvent",
        "ll::event::PlayerChangePermEvent",
        "ll::event::player::PlayerChangePermEvent",
        "ll::event::ServerStoppingEvent",
        "ll::event::server::ServerStoppingEvent",
    };
    for (auto name : ids)
        if (id == name)
            return true;
    return false;
}
} // namespace bridge
