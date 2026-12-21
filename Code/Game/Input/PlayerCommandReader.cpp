#include "Game/Input/PlayerCommandReader.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Game/Rendering/GameCamera.hpp"

//-----------------------------------------------------------------------------------------
void PlayerCommandReader::ReadFrameInput(const GameCamera& camera)
{
    m_pendingCommand.moveDirection = ReadMoveDirection();
    m_pendingCommand.aimWorldPosition = camera.ScreenToWorld(g_theInput->GetCursorPosition());

    for (int slotIndex = 0; slotIndex < ABILITY_SLOT_COUNT; ++slotIndex)
    {
        const AbilitySlot slot = static_cast<AbilitySlot>(slotIndex);
        ButtonState& button = m_pendingCommand.GetSlotButton(slot);
        button.isDown = IsSlotInputDown(slot);
        button.wasPressed = button.wasPressed || WasSlotInputJustPressed(slot);
        button.wasReleased = button.wasReleased || WasSlotInputJustReleased(slot);
    }

    ButtonState& interact = m_pendingCommand.interactButton;
    interact.isDown = g_theInput->IsKeyDown(KeyCode::F);
    interact.wasPressed = interact.wasPressed || g_theInput->WasKeyJustPressed(KeyCode::F);
    interact.wasReleased = interact.wasReleased || g_theInput->WasKeyJustReleased(KeyCode::F);

    m_unspentScroll += g_theInput->GetScrollDelta();
    const int wholeSteps = static_cast<int>(m_unspentScroll);
    m_unspentScroll -= static_cast<float>(wholeSteps);
    m_pendingCommand.weaponScrollSteps += wholeSteps;
}

//-----------------------------------------------------------------------------------------
PlayerCommand PlayerCommandReader::TakeCommandForTick()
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
    m_pendingCommand.loadoutChange.reset();

    return command;
}

//-----------------------------------------------------------------------------------------
void PlayerCommandReader::QueueLoadoutChange(const LoadoutChange& change)
{
    m_pendingCommand.loadoutChange = change;
}

//-----------------------------------------------------------------------------------------
bool PlayerCommandReader::IsSlotInputDown(AbilitySlot slot)
{
    switch (slot)
    {
    case AbilitySlot::PrimaryAttack: return g_theInput->IsMouseButtonDown(MouseButton::Left);
    case AbilitySlot::SecondaryAttack: return g_theInput->IsMouseButtonDown(MouseButton::Right);
    case AbilitySlot::Q: return g_theInput->IsKeyDown(KeyCode::Q);
    case AbilitySlot::E: return g_theInput->IsKeyDown(KeyCode::E);
    case AbilitySlot::R: return g_theInput->IsKeyDown(KeyCode::R);
    case AbilitySlot::Movement: return g_theInput->IsShiftDown();
    case AbilitySlot::Count: break;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
bool PlayerCommandReader::WasSlotInputJustPressed(AbilitySlot slot)
{
    switch (slot)
    {
    case AbilitySlot::PrimaryAttack:
        return g_theInput->WasMouseButtonJustPressed(MouseButton::Left);
    case AbilitySlot::SecondaryAttack:
        return g_theInput->WasMouseButtonJustPressed(MouseButton::Right);
    case AbilitySlot::Q: return g_theInput->WasKeyJustPressed(KeyCode::Q);
    case AbilitySlot::E: return g_theInput->WasKeyJustPressed(KeyCode::E);
    case AbilitySlot::R: return g_theInput->WasKeyJustPressed(KeyCode::R);
    case AbilitySlot::Movement:
        return g_theInput->WasKeyJustPressed(KeyCode::LeftShift) ||
               g_theInput->WasKeyJustPressed(KeyCode::RightShift);
    case AbilitySlot::Count: break;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
bool PlayerCommandReader::WasSlotInputJustReleased(AbilitySlot slot)
{
    switch (slot)
    {
    case AbilitySlot::PrimaryAttack:
        return g_theInput->WasMouseButtonJustReleased(MouseButton::Left);
    case AbilitySlot::SecondaryAttack:
        return g_theInput->WasMouseButtonJustReleased(MouseButton::Right);
    case AbilitySlot::Q: return g_theInput->WasKeyJustReleased(KeyCode::Q);
    case AbilitySlot::E: return g_theInput->WasKeyJustReleased(KeyCode::E);
    case AbilitySlot::R: return g_theInput->WasKeyJustReleased(KeyCode::R);
    case AbilitySlot::Movement:
        return g_theInput->WasKeyJustReleased(KeyCode::LeftShift) ||
               g_theInput->WasKeyJustReleased(KeyCode::RightShift);
    case AbilitySlot::Count: break;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
Vec2 PlayerCommandReader::ReadMoveDirection()
{
    Vec2 direction;
    if (g_theInput->IsKeyDown(KeyCode::A)) direction.x -= 1.f;
    if (g_theInput->IsKeyDown(KeyCode::D)) direction.x += 1.f;
    if (g_theInput->IsKeyDown(KeyCode::W)) direction.y -= 1.f;
    if (g_theInput->IsKeyDown(KeyCode::S)) direction.y += 1.f;
    return direction.GetNormalized();
}
