#include "Game/Run/Challenge.hpp"

#include <algorithm>
#include <cmath>

//-----------------------------------------------------------------------------------------
Challenge::Challenge(int playerCount)
    : m_extraPlayers(std::max(0, playerCount - 1))
{
}

//-----------------------------------------------------------------------------------------
int Challenge::ScaleCount(int soloCount) const
{
    return static_cast<int>(std::round(static_cast<float>(soloCount) * GetEnemyCountScale()));
}

//-----------------------------------------------------------------------------------------
float Challenge::GetEnemyCountScale() const
{
    return BASE_ENEMY_COUNT * (1.f + EXTRA_ENEMIES_PER_EXTRA_PLAYER * static_cast<float>(m_extraPlayers));
}

//-----------------------------------------------------------------------------------------
float Challenge::GetEnemyHealthScale(int dangerLevel) const
{
    const float fromParty = 1.f + EXTRA_HEALTH_PER_EXTRA_PLAYER * static_cast<float>(m_extraPlayers);
    const float fromDanger = 1.f + EXTRA_HEALTH_PER_DANGER_LEVEL * static_cast<float>(std::max(0, dangerLevel - 1));
    return fromParty * fromDanger;
}
