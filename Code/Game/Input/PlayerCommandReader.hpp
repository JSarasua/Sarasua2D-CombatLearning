#pragma once

#include "Game/Input/PlayerCommand.hpp"

class GameCamera;

//-----------------------------------------------------------------------------------------
// Builds PlayerCommands from the keyboard and mouse.
//
// Frames and ticks do not line up: a frame may run zero ticks or several. So presses and
// releases are held here until a tick takes them, and each is delivered exactly once.
//-----------------------------------------------------------------------------------------
class PlayerCommandReader
{
public:
    void ReadFrameInput(const GameCamera& camera);
    PlayerCommand TakeCommandForTick();
    // Sent with the next command taken.
    void QueueLoadoutChange(const LoadoutChange& change);

private:
    static bool IsSlotInputDown(AbilitySlot slot);
    static bool WasSlotInputJustPressed(AbilitySlot slot);
    static bool WasSlotInputJustReleased(AbilitySlot slot);
    static Vec2 ReadMoveDirection();

    PlayerCommand m_pendingCommand;
    float m_unspentScroll = 0.f;
};
