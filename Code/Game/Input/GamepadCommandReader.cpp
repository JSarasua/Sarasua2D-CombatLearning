#include "Game/Input/GamepadCommandReader.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Game/Player/Player.hpp"

//-----------------------------------------------------------------------------------------
GamepadCommandReader::GamepadCommandReader(int gamepadIndex)
    : m_gamepadIndex(gamepadIndex)
{
}

//-----------------------------------------------------------------------------------------
bool GamepadCommandReader::IsConnected() const
{
    return g_theInput->GetGamepad(m_gamepadIndex).IsConnected();
}

//-----------------------------------------------------------------------------------------
void GamepadCommandReader::ReadFrameInput(const Player& player)
{
    const Gamepad& pad = g_theInput->GetGamepad(m_gamepadIndex);

    const Vec2 move = pad.GetLeftStick();
    m_pendingCommand.moveDirection = move.GetLengthSquared() > 1.f ? move.GetNormalized() : move;

    const Vec2 aim = pad.GetRightStick();
    if (aim != Vec2::ZERO)
    {
        m_aimDirection = aim.GetNormalized();
    }
    else if (move != Vec2::ZERO)
    {
        // With no aim, face where you walk, so a stick-only player can still fight.
        m_aimDirection = move.GetNormalized();
    }
    m_pendingCommand.aimWorldPosition = player.GetPosition() + m_aimDirection * AIM_DISTANCE;

    Merge(m_pendingCommand.GetSlotButton(AbilitySlot::PrimaryAttack), pad.IsRightTriggerDown(),
          pad.WasRightTriggerJustPressed(), pad.WasRightTriggerJustReleased());
    Merge(m_pendingCommand.GetSlotButton(AbilitySlot::SecondaryAttack), pad.IsLeftTriggerDown(),
          pad.WasLeftTriggerJustPressed(), pad.WasLeftTriggerJustReleased());

    const auto mergeButton = [&pad](ButtonState& button, GamepadButton padButton) {
        Merge(button, pad.IsButtonDown(padButton), pad.WasButtonJustPressed(padButton),
              pad.WasButtonJustReleased(padButton));
    };
    mergeButton(m_pendingCommand.GetSlotButton(AbilitySlot::Q), GamepadButton::X);
    mergeButton(m_pendingCommand.GetSlotButton(AbilitySlot::E), GamepadButton::Y);
    mergeButton(m_pendingCommand.GetSlotButton(AbilitySlot::R), GamepadButton::B);
    mergeButton(m_pendingCommand.GetSlotButton(AbilitySlot::Movement), GamepadButton::A);
    mergeButton(m_pendingCommand.interactButton, GamepadButton::RightBumper);

    if (pad.WasButtonJustPressed(GamepadButton::DpadRight)) m_pendingCommand.weaponScrollSteps -= 1;
    if (pad.WasButtonJustPressed(GamepadButton::DpadLeft)) m_pendingCommand.weaponScrollSteps += 1;
}

//-----------------------------------------------------------------------------------------
PlayerCommand GamepadCommandReader::TakeCommandForTick()
{
    const PlayerCommand command = m_pendingCommand;
    for (ButtonState& button : m_pendingCommand.slotButtons)
    {
        button.wasPressed = false;
        button.wasReleased = false;
    }
    m_pendingCommand.interactButton.wasPressed = false;
    m_pendingCommand.interactButton.wasReleased = false;
    m_pendingCommand.weaponScrollSteps = 0;
    return command;
}

//-----------------------------------------------------------------------------------------
void GamepadCommandReader::Merge(ButtonState& button, bool isDown, bool wasPressed, bool wasReleased)
{
    button.isDown = isDown;
    button.wasPressed = button.wasPressed || wasPressed;
    button.wasReleased = button.wasReleased || wasReleased;
}
