#include "Data/TacticalMapData.h"
#include "Data/TacticalUnitData.h"
#include "Tactical/BattleInternal.h"
#include "Tactical/CombatInternal.h"
#include "Tactical/Tactical.h"

#include <stdio.h>
#include <string.h>

/* Where a unit with a target heads (Tactical/UnitState.cpp, TacticalMovementDestination; the original's 2D1B:10E1-112B
 * in AdvanceUnitTacticalMovement), and the target's cell (Tactical/CombatInternal.h, TacticalTargetMapX/Y). The
 * original reads ScenarioUnitMapX/Y[target] for any target but none, so the map-cell slot (18h) reads the byte after
 * the 24 units' positions: DS:857A/DS:8593, the port's DropShipMapX/Y (the cell the last rolling barrage was called
 * on). tools/trace/README.md, finding 14. */

static int failures = 0;

static void Check(int ok, const char *what)
{
    printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failures;
}

static void Reset(void)
{
    memset(ScenarioUnitMapX, 0x00, sizeof(ScenarioUnitMapX));
    memset(ScenarioUnitMapY, 0x00, sizeof(ScenarioUnitMapY));
    memset(UnitTargetMapX, 0x00, sizeof(UnitTargetMapX));
    memset(UnitTargetMapY, 0x00, sizeof(UnitTargetMapY));
    memset(UnitTacticalTarget, TACTICAL_TARGET_NONE, sizeof(UnitTacticalTarget));
    memset(UnitAttackTarget, TACTICAL_TARGET_NONE, sizeof(UnitAttackTarget));
    memset(UnitTacticalOrderMode, TACTICAL_ORDER_SEEK_AND_DESTROY, sizeof(UnitTacticalOrderMode));
    for (uint16_t unit = 0x00; unit < TACTICAL_UNIT_COUNT; ++unit)
    {
        ScenarioUnitMapX[unit] = (uint8_t) (10 + unit);
        ScenarioUnitMapY[unit] = (uint8_t) (50 + unit);
    }
    DropShipMapX = 0x00;
    DropShipMapY = 0x00;
}

int main(void)
{
    uint16_t x = 0xFFFF, y = 0xFFFF;

    Reset();
    Check(TacticalTargetMapX(5) == 15 && TacticalTargetMapY(5) == 55, "a unit target's cell is its position");
    DropShipMapX = 33;
    DropShipMapY = 44;
    Check(TacticalTargetMapX(TACTICAL_TARGET_MAP_CELL) == 33 && TacticalTargetMapY(TACTICAL_TARGET_MAP_CELL) == 44,
          "the map-cell slot (18h) reads the byte after the positions: the barrage's cell");

    Reset();
    UnitTacticalTarget[3] = 7;
    Check(!TacticalMovementDestination(3, &x, &y) && x == 17 && y == 57, "a unit with a unit target heads for its cell");

    Reset();
    UnitTacticalTarget[3] = TACTICAL_TARGET_MAP_CELL;
    UnitAttackTarget[3] = TACTICAL_TARGET_MAP_CELL;
    UnitTargetMapX[3] = 46;
    UnitTargetMapY[3] = 91;
    Check(!TacticalMovementDestination(3, &x, &y) && x == 46 && y == 91,
          "a unit firing on its map cell in seek-and-destroy heads for that cell");

    /* Stage 10's unit 3 (finding 14): its cell destroyed, its attack target cleared, its tactical target still 18h. */
    UnitAttackTarget[3] = TACTICAL_TARGET_NONE;
    x = y = 0xFFFF;
    Check(!TacticalMovementDestination(3, &x, &y) && x == 0 && y == 0,
          "its cell destroyed, it heads for the barrage's cell: 0,0 with none called, not its route");
    DropShipMapX = 20;
    DropShipMapY = 70;
    Check(!TacticalMovementDestination(3, &x, &y) && x == 20 && y == 70, "after a barrage, that barrage's cell");

    Reset();
    Check(TacticalMovementDestination(3, &x, &y) != 0, "with no target, its route");

    printf("%s (%d failed)\n", failures ? "FAILED" : "passed", failures);
    return failures ? 1 : 0;
}
