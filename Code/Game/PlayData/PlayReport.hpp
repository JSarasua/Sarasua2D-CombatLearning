#pragma once

#include "Engine/Core/String.hpp"

class JsonWriter;
class Player;
class Run;

enum class RunOutcome
{
    Won,
    Died,
    LeftRun,
    QuitGame,
};

//-----------------------------------------------------------------------------------------
// One finished run as anonymous JSON, for balancing: the choices made at the start, how it
// ended, which skills were learned and when, how much each was used, which weapons were
// held, and who did the damage. Nothing in it says who the player is.
//-----------------------------------------------------------------------------------------
class PlayReport
{
public:
    static constexpr int FORMAT_VERSION = 2;

    // About the player in this seat: the one at this keyboard. The run's totals are everyone's.
    static String Build(const Run& run, RunOutcome outcome, int seat);
    static const char* GetOutcomeName(RunOutcome outcome);
    static const char* GetPlatformName();

private:
    static void WriteDamageBySource(const Player& player, JsonWriter& json);
};
