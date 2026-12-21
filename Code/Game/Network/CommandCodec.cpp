#include "Game/Network/CommandCodec.hpp"

#include <bit>
#include <charconv>
#include <cstdint>
#include <vector>

//-----------------------------------------------------------------------------------------
// The word is fields split by commas:
//   moveX,moveY,aimX,aimY   float bits in hex
//   buttons                 three bits per button (down, pressed, released), slots then interact
//   scroll                  weapon scroll steps
//   loadout                 "-", or slot:skill with skill -1 to empty the slot
//-----------------------------------------------------------------------------------------
std::string CommandCodec::Encode(const PlayerCommand& command)
{
    std::string out;
    AppendFloat(out, command.moveDirection.x);
    AppendFloat(out, command.moveDirection.y);
    AppendFloat(out, command.aimWorldPosition.x);
    AppendFloat(out, command.aimWorldPosition.y);

    std::uint32_t buttons = 0;
    for (int index = 0; index < BUTTON_COUNT; ++index)
    {
        const ButtonState& button = index < ABILITY_SLOT_COUNT ? command.slotButtons[index] : command.interactButton;
        const std::uint32_t bits = (button.isDown ? 1u : 0u) | (button.wasPressed ? 2u : 0u) |
                                   (button.wasReleased ? 4u : 0u);
        buttons |= bits << (index * 3);
    }
    char text[16];
    out += std::string_view(text, std::to_chars(text, text + sizeof(text), buttons, 16).ptr - text);
    out += ',';
    out += std::to_string(command.weaponScrollSteps);
    out += ',';
    if (command.loadoutChange)
    {
        out += std::to_string(static_cast<int>(command.loadoutChange->m_slot));
        out += ':';
        out += std::to_string(command.loadoutChange->m_skill ? static_cast<int>(*command.loadoutChange->m_skill) : -1);
    }
    else
    {
        out += '-';
    }
    return out;
}

//-----------------------------------------------------------------------------------------
std::optional<PlayerCommand> CommandCodec::Decode(std::string_view word)
{
    std::vector<std::string_view> fields;
    size_t start = 0;
    while (start <= word.size())
    {
        const size_t comma = word.find(',', start);
        const size_t end = comma == std::string_view::npos ? word.size() : comma;
        fields.push_back(word.substr(start, end - start));
        start = end + 1;
    }
    if (fields.size() != 7) return std::nullopt;

    const auto readNumber = [](std::string_view field, auto& value, int base) {
        const std::from_chars_result result = std::from_chars(field.data(), field.data() + field.size(), value, base);
        return result.ec == std::errc() && result.ptr == field.data() + field.size();
    };

    unsigned int floatBits[4];
    for (int index = 0; index < 4; ++index)
    {
        if (!readNumber(fields[index], floatBits[index], 16)) return std::nullopt;
    }
    PlayerCommand command;
    command.moveDirection = Vec2(ReadFloat(floatBits[0]), ReadFloat(floatBits[1]));
    command.aimWorldPosition = Vec2(ReadFloat(floatBits[2]), ReadFloat(floatBits[3]));

    std::uint32_t buttons = 0;
    if (!readNumber(fields[4], buttons, 16)) return std::nullopt;
    for (int index = 0; index < BUTTON_COUNT; ++index)
    {
        ButtonState& button = index < ABILITY_SLOT_COUNT ? command.slotButtons[index] : command.interactButton;
        const std::uint32_t bits = buttons >> (index * 3);
        button.isDown = (bits & 1u) != 0;
        button.wasPressed = (bits & 2u) != 0;
        button.wasReleased = (bits & 4u) != 0;
    }
    if (!readNumber(fields[5], command.weaponScrollSteps, 10)) return std::nullopt;

    if (fields[6] != "-")
    {
        const size_t colon = fields[6].find(':');
        if (colon == std::string_view::npos) return std::nullopt;
        int slot = 0;
        int skill = 0;
        if (!readNumber(fields[6].substr(0, colon), slot, 10) || !readNumber(fields[6].substr(colon + 1), skill, 10))
        {
            return std::nullopt;
        }
        if (slot < 0 || slot >= ABILITY_SLOT_COUNT || skill < -1 || skill >= SKILL_COUNT) return std::nullopt;
        LoadoutChange change;
        change.m_slot = static_cast<AbilitySlot>(slot);
        if (skill >= 0) change.m_skill = static_cast<SkillId>(skill);
        command.loadoutChange = change;
    }
    return command;
}

//-----------------------------------------------------------------------------------------
void CommandCodec::AppendFloat(std::string& out, float value)
{
    char text[16];
    const std::uint32_t bits = std::bit_cast<std::uint32_t>(value);
    out += std::string_view(text, std::to_chars(text, text + sizeof(text), bits, 16).ptr - text);
    out += ',';
}

//-----------------------------------------------------------------------------------------
float CommandCodec::ReadFloat(unsigned int bits)
{
    return std::bit_cast<float>(static_cast<std::uint32_t>(bits));
}
