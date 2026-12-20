#pragma once

enum class GameMode : int
{
    Survival,    // hold out against waves until the clock runs out
    Expedition,  // fight your way from A to B
    Count
};

constexpr int GAME_MODE_COUNT = static_cast<int>(GameMode::Count);

struct GameModeInfo
{
    static const GameModeInfo& Get(GameMode mode);

    GameMode m_mode = GameMode::Survival;
    const char* m_name = "";
    const char* m_description = "";
};
