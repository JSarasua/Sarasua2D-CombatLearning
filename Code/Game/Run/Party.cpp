#include "Game/Run/Party.hpp"

//-----------------------------------------------------------------------------------------
PartyMember::PartyMember(int seat, const PlayerSetup& setup, const Vec2& startPosition)
    : m_seat(seat)
    , m_player(setup.m_weapon, startPosition, setup.m_style)
{
}

//-----------------------------------------------------------------------------------------
int PartyMember::GetSeat() const
{
    return m_seat;
}

//-----------------------------------------------------------------------------------------
Player& PartyMember::GetPlayer()
{
    return m_player;
}

//-----------------------------------------------------------------------------------------
const Player& PartyMember::GetPlayer() const
{
    return m_player;
}

//-----------------------------------------------------------------------------------------
CombatSystem& PartyMember::GetCombat()
{
    return m_combat;
}

//-----------------------------------------------------------------------------------------
const CombatSystem& PartyMember::GetCombat() const
{
    return m_combat;
}

//-----------------------------------------------------------------------------------------
bool PartyMember::IsStanding() const
{
    return !m_player.IsDead();
}

//-----------------------------------------------------------------------------------------
float PartyMember::GetReviveProgress() const
{
    return m_reviveSeconds / Party::REVIVE_SECONDS;
}

//-----------------------------------------------------------------------------------------
Party::Party(const std::vector<PlayerSetup>& setups, const Vec2& startPosition)
{
    const int count = static_cast<int>(setups.size());
    for (int seat = 0; seat < count; ++seat)
    {
        // Side by side, centred on the start.
        const float offset = (static_cast<float>(seat) - static_cast<float>(count - 1) * 0.5f) * SPACING_AT_START;
        m_members.push_back(
            std::make_unique<PartyMember>(seat, setups[seat], startPosition + Vec2(offset, 0.f)));
    }
}

//-----------------------------------------------------------------------------------------
int Party::GetSize() const
{
    return static_cast<int>(m_members.size());
}

//-----------------------------------------------------------------------------------------
PartyMember& Party::GetMember(int seat)
{
    return *m_members[seat];
}

//-----------------------------------------------------------------------------------------
const PartyMember& Party::GetMember(int seat) const
{
    return *m_members[seat];
}

//-----------------------------------------------------------------------------------------
Player& Party::GetPlayer(int seat)
{
    return m_members[seat]->m_player;
}

//-----------------------------------------------------------------------------------------
const Player& Party::GetPlayer(int seat) const
{
    return m_members[seat]->m_player;
}

//-----------------------------------------------------------------------------------------
bool Party::IsEveryoneDown() const
{
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        if (member->IsStanding()) return false;
    }
    return true;
}

//-----------------------------------------------------------------------------------------
Vec2 Party::GetCenter() const
{
    const bool isAnyoneStanding = !IsEveryoneDown();
    Vec2 sum;
    int count = 0;
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        if (isAnyoneStanding && !member->IsStanding()) continue;
        sum += member->m_player.GetPosition();
        ++count;
    }
    return count > 0 ? sum / static_cast<float>(count) : Vec2::ZERO;
}

//-----------------------------------------------------------------------------------------
std::vector<Vec2> Party::GetStandingPositions() const
{
    std::vector<Vec2> positions;
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        if (member->IsStanding()) positions.push_back(member->m_player.GetPosition());
    }
    return positions;
}

//-----------------------------------------------------------------------------------------
const Player* Party::FindNearestStanding(const Vec2& point) const
{
    const Player* nearest = nullptr;
    float nearestDistanceSquared = 0.f;
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        if (!member->IsStanding()) continue;
        const float distanceSquared = member->m_player.GetPosition().GetDistanceSquaredTo(point);
        if (!nearest || distanceSquared < nearestDistanceSquared)
        {
            nearest = &member->m_player;
            nearestDistanceSquared = distanceSquared;
        }
    }
    return nearest;
}

//-----------------------------------------------------------------------------------------
std::vector<WeaponUpgradeId> Party::GetUpgradesStillToFind() const
{
    std::vector<WeaponUpgradeId> upgrades;
    for (int index = 0; index < WEAPON_UPGRADE_COUNT; ++index)
    {
        const WeaponUpgradeId upgrade = static_cast<WeaponUpgradeId>(index);
        bool isWanted = false;
        bool isTaken = false;
        for (const std::unique_ptr<PartyMember>& member : m_members)
        {
            const HeldWeapon& weapon = member->m_player.GetWeapon();
            if (weapon.GetKind() == WeaponUpgrade::Get(upgrade).m_weapon) isWanted = true;
            if (weapon.GetUpgrade() == upgrade) isTaken = true;
        }
        if (isWanted && !isTaken) upgrades.push_back(upgrade);
    }
    return upgrades;
}

//-----------------------------------------------------------------------------------------
String Party::GetLabel(int seat) const
{
    if (GetSize() < 2) return String();
    return String::Format("P%d ", seat + 1);
}

//-----------------------------------------------------------------------------------------
Rgba8 Party::GetColor(int seat)
{
    static const Rgba8 COLORS[MAX_PLAYERS] = {Rgba8::FromHex(0x4A9CFFFF), Rgba8::FromHex(0xFF6B9DFF),
                                              Rgba8::FromHex(0x7BED9FFF), Rgba8::FromHex(0xFECA57FF)};
    return COLORS[seat % MAX_PLAYERS];
}

//-----------------------------------------------------------------------------------------
void Party::KeepTogether()
{
    if (GetSize() < 2) return;
    const Vec2 center = GetCenter();
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        if (!member->IsStanding()) continue;
        const Vec2 fromCenter = member->m_player.GetPosition() - center;
        const float distance = fromCenter.GetLength();
        if (distance <= MAX_DISTANCE_FROM_CENTER) continue;
        member->m_player.PlaceAt(center + fromCenter * (MAX_DISTANCE_FROM_CENTER / distance));
    }
}

//-----------------------------------------------------------------------------------------
void Party::TickRevives(float seconds, std::vector<String>& announcements)
{
    for (const std::unique_ptr<PartyMember>& downed : m_members)
    {
        if (downed->IsStanding()) continue;

        bool isTeammateClose = false;
        for (const std::unique_ptr<PartyMember>& helper : m_members)
        {
            if (helper == downed || !helper->IsStanding()) continue;
            const float distanceSquared =
                helper->m_player.GetPosition().GetDistanceSquaredTo(downed->m_player.GetPosition());
            if (distanceSquared <= REVIVE_RADIUS * REVIVE_RADIUS) isTeammateClose = true;
        }

        downed->m_reviveSeconds = isTeammateClose ? downed->m_reviveSeconds + seconds : 0.f;
        if (downed->m_reviveSeconds < REVIVE_SECONDS) continue;

        downed->m_reviveSeconds = 0.f;
        downed->m_player.Revive(REVIVED_HEALTH_FRACTION);
        announcements.push_back(String::Format("P%d is back up", downed->m_seat + 1));
    }
}

//-----------------------------------------------------------------------------------------
std::vector<Vec2> Party::GetAllPositions() const
{
    std::vector<Vec2> positions;
    for (const std::unique_ptr<PartyMember>& member : m_members)
    {
        positions.push_back(member->GetPlayer().GetPosition());
    }
    return positions;
}
