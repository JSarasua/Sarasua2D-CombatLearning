#include "Game/Run/RunStats.hpp"

//-----------------------------------------------------------------------------------------
void RunStats::Tick(float seconds, float elapsedSeconds, WeaponKind heldWeapon, int kills, float health,
                    int skillsKnown)
{
    m_secondsHeld[static_cast<int>(heldWeapon)] += seconds;
    m_secondsUntilSnapshot -= seconds;
    if (m_secondsUntilSnapshot > 0.f) return;
    m_secondsUntilSnapshot += SECONDS_BETWEEN_SNAPSHOTS;
    m_snapshots.push_back(Snapshot{elapsedSeconds, kills, health, skillsKnown});
}

//-----------------------------------------------------------------------------------------
void RunStats::NoteSkillLearned(SkillId skill, float elapsedSeconds)
{
    m_learnedSkills.push_back(LearnedSkill{skill, elapsedSeconds});
}

//-----------------------------------------------------------------------------------------
void RunStats::NoteDamageTaken(MobKind from, float damage)
{
    m_damageTaken[static_cast<int>(from)] += damage;
    m_lastAttacker = from;
}

//-----------------------------------------------------------------------------------------
void RunStats::NoteKill(MobKind kind)
{
    ++m_kills[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
void RunStats::NoteLoadoutChange()
{
    ++m_loadoutChanges;
}

//-----------------------------------------------------------------------------------------
const std::vector<RunStats::LearnedSkill>& RunStats::GetLearnedSkills() const
{
    return m_learnedSkills;
}

//-----------------------------------------------------------------------------------------
const std::vector<RunStats::Snapshot>& RunStats::GetSnapshots() const
{
    return m_snapshots;
}

//-----------------------------------------------------------------------------------------
float RunStats::GetSecondsHeld(WeaponKind weapon) const
{
    return m_secondsHeld[static_cast<int>(weapon)];
}

//-----------------------------------------------------------------------------------------
float RunStats::GetDamageTakenFrom(MobKind kind) const
{
    return m_damageTaken[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
int RunStats::GetKills(MobKind kind) const
{
    return m_kills[static_cast<int>(kind)];
}

//-----------------------------------------------------------------------------------------
int RunStats::GetLoadoutChanges() const
{
    return m_loadoutChanges;
}

//-----------------------------------------------------------------------------------------
std::optional<MobKind> RunStats::GetLastAttacker() const
{
    return m_lastAttacker;
}
