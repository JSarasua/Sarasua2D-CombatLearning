#include "Game/Run/GameMode.hpp"

//-----------------------------------------------------------------------------------------
const GameModeInfo& GameModeInfo::Get(GameMode mode)
{
    static const GameModeInfo INFOS[GAME_MODE_COUNT] = {
        {GameMode::Survival, "Survival", "Hold out for 20 minutes against endless waves"},
        {GameMode::Expedition, "Expedition", "Fight from A to B through locked doors and hordes"},
    };
    return INFOS[static_cast<int>(mode)];
}
