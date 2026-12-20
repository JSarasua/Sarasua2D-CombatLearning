#include "Game/Run/Run.hpp"

#include <algorithm>
#include <utility>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Run/ExpeditionMode.hpp"
#include "Game/Run/SurvivalMode.hpp"
#include "Game/UI/InteractionMarker.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
Run::Run(GameMode mode, CombatStyle style, WeaponKind startingWeapon, unsigned int seed)
    : m_gameMode(mode)
    , m_startingWeapon(startingWeapon)
    , m_rng(seed)
    , m_mode(MakeMode(mode, m_world, m_rng))
    , m_player(startingWeapon, m_mode->GetStartPosition(), style)
    , m_secondsUntilLearningCheck(SkillLearning::SECONDS_BETWEEN_CHECKS)
{
    m_navigation.Rebuild(m_world, m_player.GetPosition());
}

//-----------------------------------------------------------------------------------------
void Run::Tick(const PlayerCommand& command, float seconds)
{
    if (IsOver()) return;
    m_elapsedSeconds += seconds;

    m_player.Tick(command, seconds, m_combat);
    KeepPlayerOutOfObstacles();
    m_interactions.Tick(command.interactButton, m_player, m_world, seconds, m_announcements);
    TickNavigation(seconds);

    RunModeContext context{m_player, m_mobs,    m_world,          m_navigation,
                           m_interactions, m_rng, m_pickups, m_announcements,
                           m_elapsedSeconds};
    m_mode->Tick(seconds, context);

    m_mobs.Update(seconds, m_player.GetPosition(), m_navigation, m_world);
    m_combat.Update(seconds, m_mobs, m_world);

    ApplyContactDamage();
    if (IsPlayerSurrounded()) m_player.NoteSurrounded(seconds);
    if (IsEnemyAtArmsLength()) m_player.NoteCloseCall(seconds);
    CollectDeadMobs();
    CollectPickups();
    TickLearning(seconds);
    m_stats.Tick(seconds, m_elapsedSeconds, m_player.GetWeapons().GetHeld(), m_killCount, m_player.GetHealth(),
                 static_cast<int>(m_player.GetSkills().GetLearnedSkills().size()));
}

//-----------------------------------------------------------------------------------------
WeaponKind Run::GetStartingWeapon() const
{
    return m_startingWeapon;
}

//-----------------------------------------------------------------------------------------
const RunStats& Run::GetStats() const
{
    return m_stats;
}

//-----------------------------------------------------------------------------------------
void Run::NoteLoadoutChange()
{
    m_stats.NoteLoadoutChange();
}

//-----------------------------------------------------------------------------------------
bool Run::IsOver() const
{
    return m_player.IsDead() || WasWon();
}

//-----------------------------------------------------------------------------------------
bool Run::WasWon() const
{
    return !m_player.IsDead() && m_mode->IsWon(m_player, m_elapsedSeconds);
}

//-----------------------------------------------------------------------------------------
float Run::GetElapsedSeconds() const
{
    return m_elapsedSeconds;
}

//-----------------------------------------------------------------------------------------
int Run::GetKillCount() const
{
    return m_killCount;
}

//-----------------------------------------------------------------------------------------
GameMode Run::GetGameMode() const
{
    return m_gameMode;
}

//-----------------------------------------------------------------------------------------
const RunMode& Run::GetMode() const
{
    return *m_mode;
}

//-----------------------------------------------------------------------------------------
const WorldMap& Run::GetWorld() const
{
    return m_world;
}

//-----------------------------------------------------------------------------------------
const WorldInteractions& Run::GetInteractions() const
{
    return m_interactions;
}

//-----------------------------------------------------------------------------------------
Player& Run::GetPlayer()
{
    return m_player;
}

//-----------------------------------------------------------------------------------------
const Player& Run::GetPlayer() const
{
    return m_player;
}

//-----------------------------------------------------------------------------------------
const MobSwarm& Run::GetMobs() const
{
    return m_mobs;
}

//-----------------------------------------------------------------------------------------
std::vector<String> Run::TakeAnnouncements()
{
    return std::exchange(m_announcements, {});
}

//-----------------------------------------------------------------------------------------
void Run::Render(const Rect& visibleWorld) const
{
    m_mode->RenderGround();
    m_world.Render(visibleWorld);
    if (const std::optional<InteractionPrompt>& prompt = m_interactions.GetPrompt()) InteractionMarker::Render(*prompt);
    for (const WeaponPickup& pickup : m_pickups)
    {
        pickup.Render(m_elapsedSeconds);
    }
    m_mobs.Render();
    m_player.Render();
    m_combat.Render();
}

//-----------------------------------------------------------------------------------------
std::unique_ptr<RunMode> Run::MakeMode(GameMode mode, WorldMap& world, RandomNumberGenerator& rng)
{
    switch (mode)
    {
    case GameMode::Expedition: return std::make_unique<ExpeditionMode>(world, rng);
    case GameMode::Survival:
    case GameMode::Count: break;
    }
    return std::make_unique<SurvivalMode>(rng.GetSeed());
}

//-----------------------------------------------------------------------------------------
void Run::KeepPlayerOutOfObstacles()
{
    Disc2 body = m_player.GetBody();
    if (m_world.PushOut(body)) m_player.PlaceAt(body.center);
}

//-----------------------------------------------------------------------------------------
void Run::TickNavigation(float seconds)
{
    m_secondsUntilNavigationRebuild -= seconds;
    if (m_secondsUntilNavigationRebuild > 0.f) return;
    m_secondsUntilNavigationRebuild += SECONDS_BETWEEN_NAVIGATION_REBUILDS;
    m_navigation.Rebuild(m_world, m_player.GetPosition());
}

//-----------------------------------------------------------------------------------------
void Run::TickLearning(float seconds)
{
    m_secondsUntilLearningCheck -= seconds;
    if (m_secondsUntilLearningCheck > 0.f) return;
    m_secondsUntilLearningCheck += SkillLearning::SECONDS_BETWEEN_CHECKS;

    for (SkillId skill : m_player.TryLearnSkills(m_rng))
    {
        const SkillDefinition& definition = SkillDefinition::Get(skill);
        m_stats.NoteSkillLearned(skill, m_elapsedSeconds);
        m_announcements.push_back(
            String::Format("Learned %s: %s", definition.m_name, definition.m_description));
    }
}

//-----------------------------------------------------------------------------------------
void Run::ApplyContactDamage()
{
    const Disc2 playerBody = m_player.GetBody();
    for (Mob& mob : m_mobs.GetMobs())
    {
        if (!mob.GetBody().Overlaps(playerBody)) continue;
        const float healthBefore = m_player.GetHealth();
        const float reflected = m_player.TakeContactDamage(mob.GetDefinition().m_contactDamage);
        const float damageTaken = healthBefore - m_player.GetHealth();
        if (damageTaken > 0.f) m_stats.NoteDamageTaken(mob.GetKind(), damageTaken);
        if (reflected > 0.f) mob.TakeDamage(reflected, mob.GetPosition() - playerBody.center, 300.f);

        Disc2 mobBody = mob.GetBody();
        mobBody.PushOutOf(playerBody);
        mob.MoveBy(mobBody.center - mob.GetPosition());
    }
}

//-----------------------------------------------------------------------------------------
bool Run::IsPlayerSurrounded() const
{
    int nearbyMobs = 0;
    const Vec2 playerPosition = m_player.GetPosition();
    for (const Mob& mob : m_mobs.GetMobs())
    {
        const float gap = mob.GetPosition().GetDistanceTo(playerPosition) - mob.GetBody().radius;
        if (gap <= SURROUNDED_RADIUS) ++nearbyMobs;
    }
    return nearbyMobs >= SURROUNDED_MOB_COUNT;
}

//-----------------------------------------------------------------------------------------
bool Run::IsEnemyAtArmsLength() const
{
    const Vec2 playerPosition = m_player.GetPosition();
    for (const Mob& mob : m_mobs.GetMobs())
    {
        const float gap = mob.GetPosition().GetDistanceTo(playerPosition) - mob.GetBody().radius;
        if (gap <= ARMS_LENGTH) return true;
    }
    return false;
}

//-----------------------------------------------------------------------------------------
void Run::CollectDeadMobs()
{
    for (const Mob& mob : m_mobs.TakeDeadMobs())
    {
        ++m_killCount;
        m_stats.NoteKill(mob.GetKind());
        TryDropWeapon(mob);
    }
}

//-----------------------------------------------------------------------------------------
void Run::TryDropWeapon(const Mob& mob)
{
    if (m_player.GetWeapons().HasEveryWeapon()) return;

    const bool isGuaranteedDrop = mob.GetKind() == MobKind::Brute;
    if (!isGuaranteedDrop && !m_rng.RollChance(WEAPON_DROP_CHANCE)) return;

    std::vector<WeaponKind> unfound;
    for (int index = 0; index < WEAPON_KIND_COUNT; ++index)
    {
        const WeaponKind weapon = static_cast<WeaponKind>(index);
        const bool isAlreadyOnGround =
            std::find_if(m_pickups.begin(), m_pickups.end(), [weapon](const WeaponPickup& p) {
                return p.GetKind() == weapon;
            }) != m_pickups.end();
        if (!m_player.GetWeapons().Has(weapon) && !isAlreadyOnGround) unfound.push_back(weapon);
    }
    if (unfound.empty()) return;

    const int choice = m_rng.RollLessThan(static_cast<int>(unfound.size()));
    m_pickups.emplace_back(unfound[choice], mob.GetPosition());
}

//-----------------------------------------------------------------------------------------
void Run::CollectPickups()
{
    const Disc2 playerBody = m_player.GetBody();
    std::erase_if(m_pickups, [this, &playerBody](const WeaponPickup& pickup) {
        if (!pickup.GetBody().Overlaps(playerBody)) return false;
        m_player.PickUpWeapon(pickup.GetKind());
        m_announcements.push_back(String::Format(
            "Found %s: scroll to switch", WeaponDefinition::Get(pickup.GetKind()).m_name));
        return true;
    });
}
