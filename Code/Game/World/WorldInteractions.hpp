#pragma once

#include <map>
#include <optional>
#include <vector>

#include "Engine/Core/String.hpp"
#include "Engine/Math/Vec2.hpp"

struct ButtonState;
class Player;
class WorldMap;

// What to show the player about the thing in front of them.
struct InteractionPrompt
{
    String m_text;
    Vec2 m_worldPosition;
    float m_progress = 0.f;
    bool m_canProceed = true;
    // Whether holding the key does anything here; a barred door shows no key.
    bool m_isKeyUseful = true;
};

//-----------------------------------------------------------------------------------------
// Holding F next to a locked door picks its lock; next to a cracked wall, forces it. Both
// take time, both teach the skill that makes them easier, and picking a lock is loud.
//-----------------------------------------------------------------------------------------
class WorldInteractions
{
public:
    void Tick(const ButtonState& interactButton, Player& player, WorldMap& world, float seconds,
              std::vector<String>& announcements);

    const std::optional<InteractionPrompt>& GetPrompt() const;
    bool IsMakingNoise() const;
    // The door whose lock is being picked this tick, or 0.
    int GetNoisyDoorId() const;

    static float GetLockpickSeconds(const Player& player);
    // Whether the player stands close enough to a door or wall to work on it.
    static bool IsInReach(const Player& player, const WorldMap& world);
    static bool IsStrongEnough(const Player& player, int strengthNeeded);

private:
    void TickLock(bool isHeld, Player& player, WorldMap& world, float seconds,
                  std::vector<String>& announcements);
    void TickCrackedWall(int strengthNeeded, bool isHeld, Player& player, WorldMap& world,
                         float seconds, std::vector<String>& announcements);
    void Finish(WorldMap& world);

    static constexpr float REACH = 34.f;
    static constexpr float BASE_LOCKPICK_SECONDS = 7.f;
    static constexpr float WALL_BREAK_SECONDS = 1.2f;

    int m_targetId = 0;
    // Walking away to fight keeps what you had done; coming back carries on from there.
    std::map<int, float> m_progressSecondsByTarget;
    bool m_isMakingNoise = false;
    std::optional<InteractionPrompt> m_prompt;
};
