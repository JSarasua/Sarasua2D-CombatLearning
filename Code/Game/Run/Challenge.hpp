#pragma once

//-----------------------------------------------------------------------------------------
// How hard a run pushes back. Enemies are few and tough (BASE_ENEMY_COUNT scales every
// spawn). Every extra player brings more enemies, and every enemy gets
// tougher the further the run goes (its danger level: the wave in Survival, the area and time
// in Expedition), and tougher still with more players, so a party never has it easier than
// one player alone.
//-----------------------------------------------------------------------------------------
class Challenge
{
public:
    static constexpr float BASE_ENEMY_COUNT = 0.5f;
    static constexpr float EXTRA_ENEMIES_PER_EXTRA_PLAYER = 0.3f;
    static constexpr float EXTRA_HEALTH_PER_EXTRA_PLAYER = 0.15f;
    static constexpr float EXTRA_HEALTH_PER_DANGER_LEVEL = 0.07f;

    explicit Challenge(int playerCount);

    // How many enemies to send, given how many one player would face.
    int ScaleCount(int soloCount) const;
    float GetEnemyCountScale() const;
    float GetEnemyHealthScale(int dangerLevel) const;

private:
    int m_extraPlayers = 0;
};
