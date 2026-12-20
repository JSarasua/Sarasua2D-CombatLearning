#pragma once

#include <set>
#include <utility>

#include "Game/Mobs/WaveDirector.hpp"
#include "Game/Run/RunMode.hpp"

//-----------------------------------------------------------------------------------------
// Waves that never stop, in open country that goes on forever: land is scattered with
// trees, rocks and ponds a chunk at a time as the player nears it. Survive the clock to win.
//-----------------------------------------------------------------------------------------
class SurvivalMode : public RunMode
{
public:
    static constexpr float RUN_LENGTH_SECONDS = 20.f * 60.f;

    explicit SurvivalMode(unsigned int seed);

    Vec2 GetStartPosition() const override;
    void Tick(float seconds, RunModeContext& context) override;

    bool IsWon(const Player& player, float elapsedSeconds) const override;
    String DescribeStatus(const Player& player, float elapsedSeconds) const override;
    const char* GetVictoryTitle() const override;

    int GetWaveNumber() const;

private:
    void ScatterLandAround(const Vec2& center, WorldMap& world);
    void ScatterChunk(int chunkX, int chunkY, WorldMap& world) const;

    static constexpr float CHUNK_SIZE = 512.f;
    static constexpr int CHUNKS_AROUND_PLAYER = 3;
    static constexpr float CLEAR_RADIUS_AT_START = 260.f;

    unsigned int m_seed = 1;
    WaveDirector m_waves;
    std::set<std::pair<int, int>> m_scatteredChunks;
};
