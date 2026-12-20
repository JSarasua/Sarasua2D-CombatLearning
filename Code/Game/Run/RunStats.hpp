#pragma once

#include <array>
#include <optional>
#include <vector>

#include "Game/Learning/SkillDefinition.hpp"
#include "Game/Mobs/MobDefinition.hpp"
#include "Game/Weapons/WeaponKind.hpp"

//-----------------------------------------------------------------------------------------
// What happened during one run, kept for the play report: when each skill was learned,
// how long each weapon was held, who did the damage, and a snapshot every so often. The
// game learns from how the player plays; this is how we learn from it too.
//-----------------------------------------------------------------------------------------
class RunStats
{
public:
    struct LearnedSkill
    {
        SkillId m_skill = SkillId::Dash;
        float m_atSeconds = 0.f;
    };

    struct Snapshot
    {
        float m_atSeconds = 0.f;
        int m_kills = 0;
        float m_health = 0.f;
        int m_skillsKnown = 0;
    };

    static constexpr float SECONDS_BETWEEN_SNAPSHOTS = 30.f;

    void Tick(float seconds, float elapsedSeconds, WeaponKind heldWeapon, int kills, float health, int skillsKnown);
    void NoteSkillLearned(SkillId skill, float elapsedSeconds);
    void NoteDamageTaken(MobKind from, float damage);
    void NoteKill(MobKind kind);
    void NoteLoadoutChange();

    const std::vector<LearnedSkill>& GetLearnedSkills() const;
    const std::vector<Snapshot>& GetSnapshots() const;
    float GetSecondsHeld(WeaponKind weapon) const;
    float GetDamageTakenFrom(MobKind kind) const;
    int GetKills(MobKind kind) const;
    int GetLoadoutChanges() const;
    std::optional<MobKind> GetLastAttacker() const;

private:
    std::vector<LearnedSkill> m_learnedSkills;
    std::vector<Snapshot> m_snapshots;
    std::array<float, WEAPON_KIND_COUNT> m_secondsHeld = {};
    std::array<float, MOB_KIND_COUNT> m_damageTaken = {};
    std::array<int, MOB_KIND_COUNT> m_kills = {};
    int m_loadoutChanges = 0;
    std::optional<MobKind> m_lastAttacker;
    float m_secondsUntilSnapshot = SECONDS_BETWEEN_SNAPSHOTS;
};
