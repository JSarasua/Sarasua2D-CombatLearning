#include "Game/PlayData/PlayReport.hpp"

#include "Game/PlayData/JsonWriter.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

#if !defined(GAME_VERSION)
#define GAME_VERSION "unknown"
#endif

//-----------------------------------------------------------------------------------------
String PlayReport::Build(const Run& run, RunOutcome outcome, int seat)
{
    const Player& player = run.GetPlayer(seat);
    const RunStats& stats = run.GetStats();
    const SkillBook& skills = player.GetSkills();

    JsonWriter json;
    json.BeginObject();
    json.Write("format", FORMAT_VERSION);
    json.Write("gameVersion", GAME_VERSION);
    json.Write("platform", GetPlatformName());
    json.Write("mode", GameModeInfo::Get(run.GetGameMode()).m_name);
    json.Write("combatStyle", CombatStyleInfo::Get(player.GetCombatStyle()).m_name);
    json.Write("startingWeapon", WeaponDefinition::Get(run.GetStartingWeapon()).m_name);
    json.Write("players", run.GetParty().GetSize());
    json.Write("seat", seat);
    json.Write("outcome", GetOutcomeName(outcome));
    json.Write("seconds", run.GetElapsedSeconds());
    json.Write("kills", run.GetKillCount());
    json.Write("health", player.GetHealth());
    json.Write("loadoutChanges", stats.GetLoadoutChanges());
    if (const std::optional<MobKind> attacker = stats.GetLastAttacker())
    {
        json.Write("lastHitBy", MobDefinition::Get(*attacker).m_name);
    }

    json.BeginArray("weapons");
    for (WeaponKind weapon : player.GetWeapons().GetWeapons())
    {
        json.BeginObject();
        json.Write("name", WeaponDefinition::Get(weapon).m_name);
        json.Write("secondsHeld", stats.GetSecondsHeld(weapon));
        json.Write("masteryLevel", player.GetMastery().GetLevel(weapon));
        json.EndObject();
    }
    json.EndArray();

    json.BeginArray("skills");
    for (SkillId skill : skills.GetLearnedSkills())
    {
        json.BeginObject();
        json.Write("name", SkillDefinition::Get(skill).m_name);
        json.Write("uses", skills.GetUseCount(skill));
        json.Write("level", skills.GetLevel(skill));
        for (const RunStats::LearnedSkill& learned : stats.GetLearnedSkills())
        {
            if (learned.m_skill == skill) json.Write("learnedAtSeconds", learned.m_atSeconds);
        }
        json.EndObject();
    }
    json.EndArray();

    json.BeginArray("loadout");
    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        const AbilitySlot slot = static_cast<AbilitySlot>(index);
        const std::optional<SkillId> equipped = player.GetLoadout().GetEquipped(slot);
        if (!equipped) continue;
        json.BeginObject();
        json.Write("slot", AbilityLoadout::GetKeyLabel(slot));
        json.Write("skill", SkillDefinition::Get(*equipped).m_name);
        json.EndObject();
    }
    json.EndArray();

    WriteDamageBySource(player, json);

    json.BeginArray("enemies");
    for (int index = 0; index < MOB_KIND_COUNT; ++index)
    {
        const MobKind kind = static_cast<MobKind>(index);
        json.BeginObject();
        json.Write("name", MobDefinition::Get(kind).m_name);
        json.Write("killed", stats.GetKills(kind));
        json.Write("damageDealtToPlayer", stats.GetDamageTakenFrom(kind));
        json.EndObject();
    }
    json.EndArray();

    json.BeginArray("timeline");
    for (const RunStats::Snapshot& snapshot : stats.GetSnapshots())
    {
        json.BeginObject();
        json.Write("seconds", snapshot.m_atSeconds);
        json.Write("kills", snapshot.m_kills);
        json.Write("health", snapshot.m_health);
        json.Write("skillsKnown", snapshot.m_skillsKnown);
        json.EndObject();
    }
    json.EndArray();
    json.EndObject();
    return json.GetText();
}

//-----------------------------------------------------------------------------------------
const char* PlayReport::GetOutcomeName(RunOutcome outcome)
{
    switch (outcome)
    {
    case RunOutcome::Won: return "won";
    case RunOutcome::Died: return "died";
    case RunOutcome::LeftRun: return "left run";
    case RunOutcome::QuitGame: return "quit game";
    }
    return "";
}

//-----------------------------------------------------------------------------------------
const char* PlayReport::GetPlatformName()
{
#if defined(__EMSCRIPTEN__)
    return "browser";
#else
    return "desktop";
#endif
}

//-----------------------------------------------------------------------------------------
void PlayReport::WriteDamageBySource(const Player& player, JsonWriter& json)
{
    json.BeginArray("damageBySource");
    for (const DamageLedger::NamedEntry& source : player.GetDamageDone().GetSourcesByDamage())
    {
        json.BeginObject();
        json.Write("name", source.m_name.c_str());
        json.Write("damage", source.m_entry.m_damage);
        json.Write("kills", source.m_entry.m_kills);
        json.EndObject();
    }
    json.EndArray();
}
