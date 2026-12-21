#include "Game/World/WorldInteractions.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Player/Player.hpp"
#include "Game/World/WorldMap.hpp"

//-----------------------------------------------------------------------------------------
void WorldInteractions::Tick(const ButtonState& interactButton, Player& player, WorldMap& world,
                             float seconds, std::vector<String>& announcements)
{
    m_isMakingNoise = false;
    m_prompt.reset();

    const Vec2 position = player.GetPosition();
    const int targetId = world.FindNearestInteractable(position, player.GetBody().radius + REACH);
    m_targetId = targetId;
    const Obstacle* target = world.FindObstacle(m_targetId);
    if (!target) return;

    if (target->GetKind() == ObstacleKind::LockedDoor)
    {
        TickLock(interactButton.isDown, player, world, seconds, announcements);
    }
    else
    {
        TickCrackedWall(target->GetStrengthNeeded(), interactButton.isDown, player, world, seconds,
                        announcements);
    }
}

//-----------------------------------------------------------------------------------------
const std::optional<InteractionPrompt>& WorldInteractions::GetPrompt() const
{
    return m_prompt;
}

//-----------------------------------------------------------------------------------------
bool WorldInteractions::IsMakingNoise() const
{
    return m_isMakingNoise;
}

//-----------------------------------------------------------------------------------------
int WorldInteractions::GetNoisyDoorId() const
{
    return m_isMakingNoise ? m_targetId : 0;
}

//-----------------------------------------------------------------------------------------
bool WorldInteractions::IsInReach(const Player& player, const WorldMap& world)
{
    return world.FindNearestInteractable(player.GetPosition(), player.GetBody().radius + REACH) != 0;
}

//-----------------------------------------------------------------------------------------
float WorldInteractions::GetLockpickSeconds(const Player& player)
{
    const SkillBook& skills = player.GetSkills();
    if (!skills.Knows(SkillId::Lockpicking)) return BASE_LOCKPICK_SECONDS;

    const float speed = SkillDefinition::Get(SkillId::Lockpicking).m_effectAmount *
                        skills.GetPowerMultiplier(SkillId::Lockpicking);
    return BASE_LOCKPICK_SECONDS / speed;
}

//-----------------------------------------------------------------------------------------
bool WorldInteractions::IsStrongEnough(const Player& player, int strengthNeeded)
{
    const SkillBook& skills = player.GetSkills();
    return skills.Knows(SkillId::Strength) && skills.GetLevel(SkillId::Strength) >= strengthNeeded;
}

//-----------------------------------------------------------------------------------------
void WorldInteractions::TickLock(bool isHeld, Player& player, WorldMap& world, float seconds,
                                 std::vector<String>& announcements)
{
    const float totalSeconds = GetLockpickSeconds(player);
    const Obstacle& door = *world.FindObstacle(m_targetId);
    const Vec2 doorCenter = door.GetCenter();
    const bool isPicked = m_progressSecondsByTarget[m_targetId] >= totalSeconds;
    if (isPicked && door.IsBarred())
    {
        m_prompt = InteractionPrompt{"Barred until the swarm is beaten", doorCenter, 1.f, false, false};
        return;
    }

    if (isHeld)
    {
        m_progressSecondsByTarget[m_targetId] += seconds;
        m_isMakingNoise = true;
        player.RecordAction(ActionKind::LockpickingSeconds, seconds);
    }

    if (m_progressSecondsByTarget[m_targetId] >= totalSeconds && !door.IsBarred())
    {
        Finish(world);
        m_isMakingNoise = false;
        if (player.GetSkills().Knows(SkillId::Lockpicking)) player.RecordSkillUse(SkillId::Lockpicking);
        announcements.push_back("The lock gives");
        return;
    }

    m_prompt = InteractionPrompt{
        String::Format(isHeld ? "Picking... it's loud" : "Hold: pick the lock (%.1fs)",
                       totalSeconds),
        doorCenter, m_progressSecondsByTarget[m_targetId] / totalSeconds, true};
}

//-----------------------------------------------------------------------------------------
void WorldInteractions::TickCrackedWall(int strengthNeeded, bool isHeld, Player& player,
                                        WorldMap& world, float seconds,
                                        std::vector<String>& announcements)
{
    const Vec2 wallCenter = world.FindObstacle(m_targetId)->GetCenter();
    const bool isStrongEnough = IsStrongEnough(player, strengthNeeded);
    if (isHeld) player.RecordAction(ActionKind::ForcingSeconds, seconds);

    if (!isStrongEnough)
    {
        m_progressSecondsByTarget[m_targetId] = 0.f;
        m_prompt = InteractionPrompt{
            String::Format(isHeld ? "It won't budge. Needs Strength %d"
                                  : "Needs Strength %d (hold to try)",
                           strengthNeeded),
            wallCenter, 0.f, false};
        return;
    }

    if (isHeld) m_progressSecondsByTarget[m_targetId] += seconds;
    if (m_progressSecondsByTarget[m_targetId] >= WALL_BREAK_SECONDS)
    {
        Finish(world);
        player.RecordSkillUse(SkillId::Strength);
        announcements.push_back("The wall comes down");
        return;
    }

    m_prompt = InteractionPrompt{
        String::Format("Hold: break through (Strength %d)", strengthNeeded), wallCenter,
        m_progressSecondsByTarget[m_targetId] / WALL_BREAK_SECONDS, true};
}

//-----------------------------------------------------------------------------------------
void WorldInteractions::Finish(WorldMap& world)
{
    world.RemoveObstacle(m_targetId);
    m_progressSecondsByTarget.erase(m_targetId);
    m_targetId = 0;
}
