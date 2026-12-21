#pragma once

#include "Game/Weapons/WeaponUpgrade.hpp"

#include <memory>
#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/String.hpp"
#include "Game/Combat/CombatSystem.hpp"
#include "Game/Player/Player.hpp"

//-----------------------------------------------------------------------------------------
// What one player brings to a run: the weapon and the way of fighting they chose.
//-----------------------------------------------------------------------------------------
struct PlayerSetup
{
    WeaponKind m_weapon = WeaponKind::Greatsword;
    CombatStyle m_style = CombatStyle::LearnByUse;
};

//-----------------------------------------------------------------------------------------
// One player in a run, with the attacks they have in flight. Each member has their own
// combat, so the hits each one lands teach that player and nobody else.
//
// A member whose health reaches zero is down, not out, while anyone else is standing: a
// teammate who stays beside them long enough brings them back.
//-----------------------------------------------------------------------------------------
class PartyMember
{
public:
    PartyMember(int seat, const PlayerSetup& setup, const Vec2& startPosition);

    int GetSeat() const;
    Player& GetPlayer();
    const Player& GetPlayer() const;
    CombatSystem& GetCombat();
    const CombatSystem& GetCombat() const;

    bool IsStanding() const;
    // 0 until a teammate starts reviving, 1 when they are back up.
    float GetReviveProgress() const;

private:
    friend class Party;

    int m_seat = 0;
    Player m_player;
    CombatSystem m_combat;
    float m_reviveSeconds = 0.f;
};

//-----------------------------------------------------------------------------------------
// Everyone playing a run together. The run is over when nobody is left standing.
//-----------------------------------------------------------------------------------------
class Party
{
public:
    static constexpr int MAX_PLAYERS = 4;
    static constexpr float REVIVE_SECONDS = 3.f;
    static constexpr float REVIVE_RADIUS = 70.f;
    static constexpr float REVIVED_HEALTH_FRACTION = 0.4f;
    // Players stay this close to the middle of the party, so one screen shows everyone and
    // the enemies' pathfinding covers everyone.
    static constexpr float MAX_DISTANCE_FROM_CENTER = 300.f;
    static constexpr float SPACING_AT_START = 50.f;

    Party(const std::vector<PlayerSetup>& setups, const Vec2& startPosition);

    int GetSize() const;
    PartyMember& GetMember(int seat);
    const PartyMember& GetMember(int seat) const;
    Player& GetPlayer(int seat);
    const Player& GetPlayer(int seat) const;

    bool IsEveryoneDown() const;
    // The middle of everyone standing; of everyone, if nobody is.
    Vec2 GetCenter() const;
    std::vector<Vec2> GetStandingPositions() const;
    // Downed players too, so the camera keeps them in view to be revived.
    std::vector<Vec2> GetAllPositions() const;
    // The standing player nearest a point, or null if nobody is standing.
    const Player* FindNearestStanding(const Vec2& point) const;
    // Upgrades for a weapon someone in the party carries, that nobody has yet.
    std::vector<WeaponUpgradeId> GetUpgradesStillToFind() const;
    // "P2 " in a party, nothing alone, for putting in front of an announcement.
    String GetLabel(int seat) const;
    static Rgba8 GetColor(int seat);

    void KeepTogether();
    void TickRevives(float seconds, std::vector<String>& announcements);

private:
    std::vector<std::unique_ptr<PartyMember>> m_members;
};
