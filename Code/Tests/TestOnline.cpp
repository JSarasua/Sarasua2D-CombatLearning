#include <doctest/doctest.h>

#include <bit>
#include <cstdint>

#include "Game/Network/CommandCodec.hpp"
#include "Game/Network/LockstepInputs.hpp"

//-----------------------------------------------------------------------------------------
static PlayerCommand MakeBusyCommand()
{
    PlayerCommand command;
    command.moveDirection = Vec2(0.70710677f, -0.70710677f);
    command.aimWorldPosition = Vec2(-1234.5678f, 0.1f);
    command.GetSlotButton(AbilitySlot::PrimaryAttack).isDown = true;
    command.GetSlotButton(AbilitySlot::Q).wasPressed = true;
    command.GetSlotButton(AbilitySlot::Movement).wasReleased = true;
    command.interactButton = ButtonState{true, true, false};
    command.weaponScrollSteps = -2;
    command.loadoutChange = LoadoutChange{AbilitySlot::E, SkillId::Dash};
    return command;
}

TEST_CASE("a command survives being written as text and read back, bit for bit")
{
    const PlayerCommand sent = MakeBusyCommand();
    const std::string word = CommandCodec::Encode(sent);
    CHECK(word.find(' ') == std::string::npos);

    const std::optional<PlayerCommand> received = CommandCodec::Decode(word);
    REQUIRE(received.has_value());
    CHECK(std::bit_cast<uint32_t>(received->moveDirection.x) == std::bit_cast<uint32_t>(sent.moveDirection.x));
    CHECK(std::bit_cast<uint32_t>(received->aimWorldPosition.x) == std::bit_cast<uint32_t>(sent.aimWorldPosition.x));
    CHECK(std::bit_cast<uint32_t>(received->aimWorldPosition.y) == std::bit_cast<uint32_t>(sent.aimWorldPosition.y));
    for (int slot = 0; slot < ABILITY_SLOT_COUNT; ++slot)
    {
        CHECK(received->slotButtons[slot].isDown == sent.slotButtons[slot].isDown);
        CHECK(received->slotButtons[slot].wasPressed == sent.slotButtons[slot].wasPressed);
        CHECK(received->slotButtons[slot].wasReleased == sent.slotButtons[slot].wasReleased);
    }
    CHECK(received->interactButton.isDown);
    CHECK(received->interactButton.wasPressed);
    CHECK(received->weaponScrollSteps == -2);
    REQUIRE(received->loadoutChange.has_value());
    CHECK(received->loadoutChange->m_slot == AbilitySlot::E);
    CHECK(received->loadoutChange->m_skill == SkillId::Dash);
}

TEST_CASE("an emptied slot and no loadout change both survive the trip")
{
    PlayerCommand emptying;
    emptying.loadoutChange = LoadoutChange{AbilitySlot::R, std::nullopt};
    const std::optional<PlayerCommand> received = CommandCodec::Decode(CommandCodec::Encode(emptying));
    REQUIRE(received.has_value());
    REQUIRE(received->loadoutChange.has_value());
    CHECK_FALSE(received->loadoutChange->m_skill.has_value());

    const std::optional<PlayerCommand> plain = CommandCodec::Decode(CommandCodec::Encode(PlayerCommand()));
    REQUIRE(plain.has_value());
    CHECK_FALSE(plain->loadoutChange.has_value());
}

TEST_CASE("text that is not a command is refused")
{
    CHECK_FALSE(CommandCodec::Decode("").has_value());
    CHECK_FALSE(CommandCodec::Decode("hello").has_value());
    CHECK_FALSE(CommandCodec::Decode("0,0,0,0,0,0,9:99999").has_value());
}

TEST_CASE("a tick is ready only once every player's command for it is in")
{
    LockstepInputs inputs(2);
    // Nobody could have sent anything for the first ticks, so they start ready.
    for (int tick = 0; tick < LockstepInputs::INPUT_DELAY_TICKS; ++tick)
    {
        CHECK(inputs.HasAll(tick));
    }

    const int tick = LockstepInputs::INPUT_DELAY_TICKS;
    CHECK_FALSE(inputs.HasAll(tick));
    inputs.Add(0, tick, MakeBusyCommand());
    CHECK_FALSE(inputs.HasAll(tick));
    inputs.Add(1, tick, PlayerCommand());
    CHECK(inputs.HasAll(tick));

    const std::vector<PlayerCommand> commands = inputs.Take(tick);
    REQUIRE(commands.size() == 2);
    CHECK(commands[0].weaponScrollSteps == -2);
    CHECK(commands[1].weaponScrollSteps == 0);
    CHECK_FALSE(inputs.HasAll(tick));
}

TEST_CASE("a repeated command does not replace the first")
{
    LockstepInputs inputs(1);
    const int tick = LockstepInputs::INPUT_DELAY_TICKS;
    inputs.Add(0, tick, MakeBusyCommand());
    inputs.Add(0, tick, PlayerCommand());
    CHECK(inputs.Take(tick)[0].weaponScrollSteps == -2);
}
