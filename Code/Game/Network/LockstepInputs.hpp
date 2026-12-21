#pragma once

#include <map>
#include <optional>
#include <vector>

#include "Game/Input/PlayerCommand.hpp"

//-----------------------------------------------------------------------------------------
// Every player's command for every tick, gathered from the network. A tick may run only
// once all of its commands are here, so every machine runs it with the same ones.
//
// A command is played INPUT_DELAY_TICKS after it is made, which gives it time to cross the
// network before anyone needs it. The first ticks, before anyone could have sent anything,
// are empty commands for everyone.
//-----------------------------------------------------------------------------------------
class LockstepInputs
{
public:
    static constexpr int INPUT_DELAY_TICKS = 6;

    explicit LockstepInputs(int playerCount);

    // A second copy of the same command is ignored, so messages may repeat.
    void Add(int seat, int tick, const PlayerCommand& command);
    bool HasAll(int tick) const;
    // Requires HasAll. Forgets the tick.
    std::vector<PlayerCommand> Take(int tick);

private:
    int m_playerCount = 0;
    std::map<int, std::vector<std::optional<PlayerCommand>>> m_commandsByTick;
};
