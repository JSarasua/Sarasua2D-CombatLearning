#include "Game/Run/Run.hpp"

#include <algorithm>
#include <utility>

#include "Game/Input/PlayerCommand.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
Run::Run(WeaponKind startingWeapon, unsigned int seed)
    : m_rng(seed)
    , m_player(startingWeapon)
    , m_secondsUntilLearningCheck(SkillLearning::SECONDS_BETWEEN_CHECKS)
{
}

//-----------------------------------------------------------------------------------------
void Run::Tick(const PlayerCommand& command, float seconds)
{
    if (IsOver()) return;
    m_elapsedSeconds += seconds;

    m_player.Tick(command, seconds, m_combat);
    m_waves.Update(seconds, m_player.GetPosition(), m_mobs, m_rng);
    m_mobs.Update(seconds, m_player.GetPosition());
    m_combat.Update(seconds, m_mobs);

    ApplyContactDamage();
    if (IsPlayerSurrounded()) m_player.NoteSurrounded(seconds);
    CollectDeadMobs();
    CollectPickups();
    TickLearning(seconds);
}

//-----------------------------------------------------------------------------------------
bool Run::IsOver() const
{
    return m_player.IsDead() || WasSurvived();
}

//-----------------------------------------------------------------------------------------
bool Run::WasSurvived() const
{
    return m_elapsedSeconds >= RUN_LENGTH_SECONDS;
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
int Run::GetWaveNumber() const
{
    return m_waves.GetWaveNumber();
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
void Run::Render() const
{
    for (const WeaponPickup& pickup : m_pickups)
    {
        pickup.Render(m_elapsedSeconds);
    }
    m_mobs.Render();
    m_player.Render();
    m_combat.Render();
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
        m_player.TakeContactDamage(mob.GetDefinition().m_contactDamage);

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
void Run::CollectDeadMobs()
{
    for (const Mob& mob : m_mobs.TakeDeadMobs())
    {
        ++m_killCount;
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
