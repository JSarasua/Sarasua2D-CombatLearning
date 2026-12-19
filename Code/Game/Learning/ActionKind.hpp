#pragma once

//-----------------------------------------------------------------------------------------
// The things a player does that the game pays attention to. Some are counted per event
// (a click), some per second spent doing them (moving).
//-----------------------------------------------------------------------------------------
enum class ActionKind : int
{
    MovingSeconds,
    SprintingSeconds,
    AttackClicks,
    RapidAttackClicks,
    AttackHeldSeconds,
    WeaponSwaps,
    Count
};

constexpr int ACTION_KIND_COUNT = static_cast<int>(ActionKind::Count);
