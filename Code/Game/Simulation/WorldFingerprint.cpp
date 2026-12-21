#include "Game/Simulation/WorldFingerprint.hpp"

#include <bit>

#include "Game/Run/Run.hpp"

//-----------------------------------------------------------------------------------------
uint64_t WorldFingerprint::Of(const Run& run)
{
    WorldFingerprint fingerprint;
    fingerprint.Add(run.GetElapsedSeconds());
    fingerprint.Add(static_cast<uint64_t>(run.GetKillCount()));

    const Party& party = run.GetParty();
    for (int seat = 0; seat < party.GetSize(); ++seat)
    {
        const Player& player = party.GetPlayer(seat);
        fingerprint.Add(player.GetPosition().x);
        fingerprint.Add(player.GetPosition().y);
        fingerprint.Add(player.GetHealth());
    }

    for (const Mob& mob : run.GetMobs().GetMobs())
    {
        fingerprint.Add(static_cast<uint64_t>(mob.GetId()));
        fingerprint.Add(mob.GetPosition().x);
        fingerprint.Add(mob.GetPosition().y);
    }
    return fingerprint.m_hash;
}

//-----------------------------------------------------------------------------------------
void WorldFingerprint::Add(uint64_t value)
{
    // FNV-1a, a byte at a time: simple, and the same on every platform.
    for (int byte = 0; byte < 8; ++byte)
    {
        m_hash ^= (value >> (byte * 8)) & 0xFF;
        m_hash *= 1099511628211ull;
    }
}

//-----------------------------------------------------------------------------------------
void WorldFingerprint::Add(float value)
{
    Add(static_cast<uint64_t>(std::bit_cast<uint32_t>(value)));
}
