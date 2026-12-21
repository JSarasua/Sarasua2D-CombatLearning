#pragma once

#include <optional>
#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Game/Weapons/UpgradePickup.hpp"

class MobSwarm;
class NavigationField;
class Challenge;
class Party;
class RandomNumberGenerator;
class WorldInteractions;
class WorldMap;

// The parts of a run a mode may read or change each tick.
struct RunModeContext
{
    Party& m_party;
    const Challenge& m_challenge;
    MobSwarm& m_mobs;
    WorldMap& m_world;
    const NavigationField& m_navigation;
    const WorldInteractions& m_interactions;
    RandomNumberGenerator& m_rng;
    std::vector<UpgradePickup>& m_pickups;
    std::vector<String>& m_announcements;
    float m_elapsedSeconds;
};

//-----------------------------------------------------------------------------------------
// What makes one kind of run different from another: what the world looks like, where and
// when enemies come, and what counts as winning. Everything else (the player, combat,
// learning, mobs) is the same in every mode and lives in Run.
//-----------------------------------------------------------------------------------------
class RunMode
{
public:
    virtual ~RunMode() = default;

    virtual Vec2 GetStartPosition() const = 0;
    virtual void Tick(float seconds, RunModeContext& context) = 0;

    virtual bool IsWon(const Party& party, float elapsedSeconds) const = 0;
    virtual String DescribeStatus(const Party& party, float elapsedSeconds) const = 0;
    virtual const char* GetVictoryTitle() const = 0;

    // Where someone following the intended way should head next, if the mode has one.
    virtual std::optional<Vec2> GetGuidePoint(const Vec2& from, const WorldMap& world) const;

    // Drawn under everything else in the world: start and goal markers and the like.
    virtual void RenderGround() const;
};
