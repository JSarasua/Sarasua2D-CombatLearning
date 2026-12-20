#pragma once

//-----------------------------------------------------------------------------------------
// The things a player does that the game pays attention to. Some are counted per event
// (an attack), some per second spent doing them (moving, picking a lock), and damage per point taken.
// Attack actions are also counted per weapon, so a habit with the bow teaches bow skills.
//-----------------------------------------------------------------------------------------
enum class ActionKind : int
{
    MovingSeconds,
    AttackClicks,
    ChainedAttacksStanding,
    ChainedAttacksMoving,
    AttackHeldSeconds,
    AttacksWhileMoving,
    AttacksRightAfterDash,
    AttacksRightAfterRoll,
    SurroundedSeconds,
    DamageTaken,
    WeaponSwaps,
    LockpickingSeconds,
    ForcingSeconds,
    Count
};

constexpr int ACTION_KIND_COUNT = static_cast<int>(ActionKind::Count);
