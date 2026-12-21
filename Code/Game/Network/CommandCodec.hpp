#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "Game/Input/PlayerCommand.hpp"

//-----------------------------------------------------------------------------------------
// Writes a PlayerCommand as one word of text (no spaces) and reads it back exactly. Floats
// travel as their bits, so every machine sees the very same numbers and stays in step.
//-----------------------------------------------------------------------------------------
class CommandCodec
{
public:
    static std::string Encode(const PlayerCommand& command);
    // Nothing for text that is not a command.
    static std::optional<PlayerCommand> Decode(std::string_view word);

private:
    static void AppendFloat(std::string& out, float value);
    static float ReadFloat(unsigned int bits);
    static constexpr int BUTTON_COUNT = ABILITY_SLOT_COUNT + 1;
};
