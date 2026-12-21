#include "Game/Run/Run.hpp"

#include <algorithm>
#include <utility>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Input/ButtonState.hpp"
#include "Game/Input/PlayerCommand.hpp"
#include "Game/Run/ExpeditionMode.hpp"
#include "Game/Run/SurvivalMode.hpp"
#include "Game/UI/InteractionMarker.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
Run::Run(GameMode mode, const std::vector<PlayerSetup>& players, unsigned int seed)
    : m_gameMode(mode)
    , m_startingWeapon(players.front().m_weapon)
    , m_rng(seed)
    , m_mode(MakeMode(mode, m_world, m_rng))
    , m_party(players, m_mode->GetStartPosition())
    , m_challenge(static_cast<int>(players.size()))
    , m_secondsUntilLearningCheck(SkillLearning::SECONDS_BETWEEN_CHECKS)
{
    m_navigation.Rebuild(m_world, m_party.GetStandingPositions());
}

//-----------------------------------------------------------------------------------------
Run::Run(GameMode mode, CombatStyle style, WeaponKind startingWeapon, unsigned int seed)
    : Run(mode, std::vector<PlayerSetup>{PlayerSetup{startingWeapon, style}}, seed)
{
}

//-----------------------------------------------------------------------------------------
void Run::Tick(const PlayerCommand& command, float seconds)
{
    Tick(std::span<const PlayerCommand>(&command, 1), seconds);
}

//-----------------------------------------------------------------------------------------
void Run::Tick(std::span<const PlayerCommand> commands, float seconds)
{
    if (IsOver()) return;
    m_elapsedSeconds += seconds;

    TickPlayers(commands, seconds);
    TickInteractions(commands, seconds);
    TickNavigation(seconds);

    RunModeContext context{m_party, m_challenge, m_mobs,    m_world,          m_navigation,
                           m_interactions, m_rng, m_pickups, m_announcements,
                           m_elapsedSeconds};
    m_mode->Tick(seconds, context);

    m_mobs.Update(seconds, m_party.GetStandingPositions(), m_navigation, m_world);
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        m_party.GetMember(seat).GetCombat().Update(seconds, m_mobs, m_world);
    }

    ApplyContactDamage();
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        Player& player = m_party.GetPlayer(seat);
        if (player.IsDead()) continue;
        if (IsPlayerSurrounded(player)) player.NoteSurrounded(seconds);
        if (IsEnemyAtArmsLength(player)) player.NoteCloseCall(seconds);
    }
    m_party.TickRevives(seconds, m_announcements);
    CollectDeadMobs();
    CollectPickups(commands);
    TickLearning(seconds);
    const Player& firstPlayer = m_party.GetPlayer(0);
    m_stats.Tick(seconds, m_elapsedSeconds, firstPlayer.GetWeapon().GetKind(), m_killCount, firstPlayer.GetHealth(),
                 static_cast<int>(firstPlayer.GetSkills().GetLearnedSkills().size()));
}

//-----------------------------------------------------------------------------------------
void Run::TickPlayers(std::span<const PlayerCommand> commands, float seconds)
{
    const PlayerCommand idle;
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        PartyMember& member = m_party.GetMember(seat);
        if (!member.IsStanding()) continue;
        const PlayerCommand& command = seat < static_cast<int>(commands.size()) ? commands[seat] : idle;
        if (command.loadoutChange) ApplyLoadoutChange(seat, *command.loadoutChange);
        member.GetPlayer().Tick(command, seconds, member.GetCombat());
    }
    m_party.KeepTogether();
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        KeepPlayerOutOfObstacles(m_party.GetPlayer(seat));
    }
}

//-----------------------------------------------------------------------------------------
void Run::TickInteractions(std::span<const PlayerCommand> commands, float seconds)
{
    // Doors and walls are worked on by one player at a time: whoever is in reach and holding
    // the button, or failing that whoever is in reach, so the prompt shows for them.
    int interactingSeat = -1;
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        const Player& player = m_party.GetPlayer(seat);
        if (player.IsDead() || !WorldInteractions::IsInReach(player, m_world)) continue;
        const bool isHolding = seat < static_cast<int>(commands.size()) && commands[seat].interactButton.isDown;
        if (interactingSeat < 0 || isHolding) interactingSeat = seat;
        if (isHolding) break;
    }
    if (interactingSeat < 0) interactingSeat = 0;

    const ButtonState released;
    const ButtonState& button =
        interactingSeat < static_cast<int>(commands.size()) ? commands[interactingSeat].interactButton : released;
    m_interactions.Tick(button, m_party.GetPlayer(interactingSeat), m_world, seconds, m_announcements);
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
void Run::ApplyLoadoutChange(int seat, const LoadoutChange& change)
{
    Player& player = m_party.GetPlayer(seat);
    if (change.m_skill)
    {
        player.TryEquip(*change.m_skill, change.m_slot);
    }
    else
    {
        player.Unequip(change.m_slot);
    }
    if (seat == 0) m_stats.NoteLoadoutChange();
}

//-----------------------------------------------------------------------------------------
bool Run::IsOver() const
{
    return m_party.IsEveryoneDown() || WasWon();
}

//-----------------------------------------------------------------------------------------
bool Run::WasWon() const
{
    return !m_party.IsEveryoneDown() && m_mode->IsWon(m_party, m_elapsedSeconds);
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
Party& Run::GetParty()
{
    return m_party;
}

//-----------------------------------------------------------------------------------------
const Party& Run::GetParty() const
{
    return m_party;
}

//-----------------------------------------------------------------------------------------
Player& Run::GetPlayer(int seat)
{
    return m_party.GetPlayer(seat);
}

//-----------------------------------------------------------------------------------------
const Player& Run::GetPlayer(int seat) const
{
    return m_party.GetPlayer(seat);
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
    for (const UpgradePickup& pickup : m_pickups)
    {
        pickup.Render(m_elapsedSeconds);
    }
    m_mobs.Render();
    RenderReviveRings();
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        m_party.GetPlayer(seat).Render(Party::GetColor(seat));
        m_party.GetMember(seat).GetCombat().Render();
    }
}

//-----------------------------------------------------------------------------------------
void Run::RenderReviveRings() const
{
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        const PartyMember& member = m_party.GetMember(seat);
        if (member.IsStanding() || m_party.GetSize() < 2) continue;
        const Vec2 position = member.GetPlayer().GetPosition();
        g_theRenderer->DrawDiscOutline(Disc2(position, Party::REVIVE_RADIUS), Party::GetColor(seat).WithAlpha(70), 2.f,
                                       48);
        const float progress = member.GetReviveProgress();
        if (progress > 0.f)
        {
            g_theRenderer->DrawDisc(Disc2(position, Party::REVIVE_RADIUS * progress),
                                    Party::GetColor(seat).WithAlpha(60));
        }
    }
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
void Run::KeepPlayerOutOfObstacles(Player& player)
{
    Disc2 body = player.GetBody();
    if (m_world.PushOut(body)) player.PlaceAt(body.center);
}

//-----------------------------------------------------------------------------------------
void Run::TickNavigation(float seconds)
{
    m_secondsUntilNavigationRebuild -= seconds;
    if (m_secondsUntilNavigationRebuild > 0.f) return;
    m_secondsUntilNavigationRebuild += SECONDS_BETWEEN_NAVIGATION_REBUILDS;
    m_navigation.Rebuild(m_world, m_party.GetStandingPositions());
}

//-----------------------------------------------------------------------------------------
void Run::TickLearning(float seconds)
{
    m_secondsUntilLearningCheck -= seconds;
    if (m_secondsUntilLearningCheck > 0.f) return;
    m_secondsUntilLearningCheck += SkillLearning::SECONDS_BETWEEN_CHECKS;

    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        for (SkillId skill : m_party.GetPlayer(seat).TryLearnSkills(m_rng))
        {
            const SkillDefinition& definition = SkillDefinition::Get(skill);
            if (seat == 0) m_stats.NoteSkillLearned(skill, m_elapsedSeconds);
            m_announcements.push_back(String::Format("%sLearned %s: %s", m_party.GetLabel(seat).c_str(),
                                                     definition.m_name, definition.m_description));
        }
    }
}

//-----------------------------------------------------------------------------------------
void Run::ApplyContactDamage()
{
    for (int seat = 0; seat < m_party.GetSize(); ++seat)
    {
        Player& player = m_party.GetPlayer(seat);
        if (player.IsDead()) continue;
        const Disc2 playerBody = player.GetBody();
        for (Mob& mob : m_mobs.GetMobs())
        {
            if (!mob.GetBody().Overlaps(playerBody)) continue;
            const float healthBefore = player.GetHealth();
            const float reflected = player.TakeContactDamage(mob.GetDefinition().m_contactDamage);
            const float damageTaken = healthBefore - player.GetHealth();
            if (damageTaken > 0.f) m_stats.NoteDamageTaken(mob.GetKind(), damageTaken);
            if (reflected > 0.f) mob.TakeDamage(reflected, mob.GetPosition() - playerBody.center, 300.f);

            Disc2 mobBody = mob.GetBody();
            mobBody.PushOutOf(playerBody);
            mob.MoveBy(mobBody.center - mob.GetPosition());
        }
    }
}

//-----------------------------------------------------------------------------------------
bool Run::IsPlayerSurrounded(const Player& player) const
{
    int nearbyMobs = 0;
    const Vec2 playerPosition = player.GetPosition();
    for (const Mob& mob : m_mobs.GetMobs())
    {
        const float gap = mob.GetPosition().GetDistanceTo(playerPosition) - mob.GetBody().radius;
        if (gap <= SURROUNDED_RADIUS) ++nearbyMobs;
    }
    return nearbyMobs >= SURROUNDED_MOB_COUNT;
}

//-----------------------------------------------------------------------------------------
bool Run::IsEnemyAtArmsLength(const Player& player) const
{
    const Vec2 playerPosition = player.GetPosition();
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
        TryDropUpgrade(mob);
    }
}

//-----------------------------------------------------------------------------------------
void Run::TryDropUpgrade(const Mob& mob)
{
    if (mob.GetKind() != MobKind::Brute) return;
    if (m_hasDroppedUpgrade && !m_rng.RollChance(UPGRADE_DROP_CHANCE)) return;

    std::vector<WeaponUpgradeId> candidates = m_party.GetUpgradesStillToFind();
    std::erase_if(candidates, [this](WeaponUpgradeId upgrade) {
        return std::any_of(m_pickups.begin(), m_pickups.end(),
                           [upgrade](const UpgradePickup& pickup) { return pickup.GetUpgrade() == upgrade; });
    });
    if (candidates.empty()) return;

    const int choice = m_rng.RollLessThan(static_cast<int>(candidates.size()));
    m_pickups.emplace_back(candidates[choice], mob.GetPosition());
    m_hasDroppedUpgrade = true;
}

//-----------------------------------------------------------------------------------------
void Run::CollectPickups(std::span<const PlayerCommand> commands)
{
    std::vector<UpgradePickup> replaced;
    std::erase_if(m_pickups, [&](const UpgradePickup& pickup) {
        for (int seat = 0; seat < m_party.GetSize(); ++seat)
        {
            Player& player = m_party.GetPlayer(seat);
            if (player.IsDead() || !player.GetWeapon().CanTake(pickup.GetUpgrade())) continue;
            if (!pickup.GetBody().Overlaps(player.GetBody())) continue;
            // Walking over an upgrade takes it, but swapping one you have is a choice.
            const bool hasUpgrade = player.GetWeapon().GetUpgrade().has_value();
            const bool asksToSwap = seat < static_cast<int>(commands.size()) && commands[seat].interactButton.wasPressed;
            if (hasUpgrade && !asksToSwap) continue;

            const WeaponUpgrade& found = WeaponUpgrade::Get(pickup.GetUpgrade());
            const std::optional<WeaponUpgradeId> previous = player.TakeUpgrade(found.m_id);
            if (previous) replaced.emplace_back(*previous, player.GetPosition() + Vec2(0.f, 50.f));
            m_announcements.push_back(String::Format("%sFound %s: %s", m_party.GetLabel(seat).c_str(),
                                                     found.m_name, found.m_description));
            return true;
        }
        return false;
    });
    m_pickups.insert(m_pickups.end(), replaced.begin(), replaced.end());
}
