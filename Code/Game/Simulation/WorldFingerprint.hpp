#pragma once

#include <cstdint>

class Run;

//-----------------------------------------------------------------------------------------
// A short number that changes if anything that matters in a run differs by even one bit:
// the clock, kills, the player's place and health, and every enemy's place. Lockstep
// multiplayer only works if every machine computes the same world from the same inputs,
// so comparing fingerprints is how two machines notice they have drifted apart.
//-----------------------------------------------------------------------------------------
class WorldFingerprint
{
public:
    static uint64_t Of(const Run& run);

private:
    void Add(uint64_t value);
    void Add(float value);

    uint64_t m_hash = 14695981039346656037ull;
};
