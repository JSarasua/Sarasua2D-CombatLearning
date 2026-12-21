#pragma once

#include "Game/Input/PlayerCommand.hpp"

class Gamepad;
class Player;

//-----------------------------------------------------------------------------------------
// Builds PlayerCommands from one controller, for a second player on the same screen.
//
//   left stick   move              right trigger  attack (LMB)
//   right stick  aim               left trigger   heavy attack (RMB)
//   X / Y / B    Q / E / R         A              movement ability (Shift)
//   right bumper doors and walls   d-pad left / right  switch weapon
//
// Like the keyboard reader, presses and releases wait here until a tick takes them.
//-----------------------------------------------------------------------------------------
class GamepadCommandReader
{
public:
    explicit GamepadCommandReader(int gamepadIndex);

    // Aim is a point out along the right stick from the player; with the stick at rest it
    // stays where it last pointed, relative to them.
    void ReadFrameInput(const Player& player);
    PlayerCommand TakeCommandForTick();
    bool IsConnected() const;

private:
    static void Merge(ButtonState& button, bool isDown, bool wasPressed, bool wasReleased);

    static constexpr float AIM_DISTANCE = 200.f;

    int m_gamepadIndex = 0;
    Vec2 m_aimDirection = Vec2::RIGHT;
    PlayerCommand m_pendingCommand;
};
