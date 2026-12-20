#pragma once

#include <optional>

#include "Engine/Core/String.hpp"
#include "Engine/Math/Rect.hpp"
#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Learning/SkillDefinition.hpp"

class Player;

// A request to put a skill on a button of the held weapon, or to empty it.
struct LoadoutChange
{
    AbilitySlot m_slot = AbilitySlot::SecondaryAttack;
    std::optional<SkillId> m_skill;
};

//-----------------------------------------------------------------------------------------
// The Tab screen. On the left, the held weapon's buttons: pick one, then pick which learned
// skill goes on it. On the right, every skill in the game: what it does, the habit that
// teaches it, and how close you are.
//-----------------------------------------------------------------------------------------
class SkillsScreen
{
public:
    std::optional<LoadoutChange> Show(const Player& player);

private:
    std::optional<LoadoutChange> ShowLoadout(const Player& player, const Rect& bounds);
    void ShowCatalog(const Player& player, const Rect& bounds);
    void DrawCatalogEntry(const Player& player, const SkillDefinition& skill,
                          const Vec2& topLeft, float width) const;

    static String DescribeKind(const SkillDefinition& skill);
    static String DescribeLearning(const Player& player, const SkillDefinition& skill);
    static String DescribeStatus(const Player& player, const SkillDefinition& skill);
    static String DescribeEffect(const SkillDefinition& skill);
    static String DescribeAttack(const AttackModifiers& attack);
    static float GetCatalogEntryHeight(const SkillDefinition& skill);

    static constexpr float CATALOG_ENTRY_HEIGHT = 70.f;
    static constexpr float CATALOG_LINE_HEIGHT = 12.f;

    AbilitySlot m_selectedSlot = AbilitySlot::SecondaryAttack;
    float m_catalogScrollOffset = 0.f;
};
