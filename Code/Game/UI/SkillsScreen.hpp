#pragma once

#include <optional>

#include "Engine/Core/String.hpp"
#include "Engine/Math/Rect.hpp"
#include "Game/Abilities/AbilitySlot.hpp"
#include "Game/Abilities/LoadoutChange.hpp"
#include "Game/Learning/SkillDefinition.hpp"
#include "Game/Weapons/WeaponKind.hpp"

class Player;

//-----------------------------------------------------------------------------------------
// The Tab screen, sized to the window so it reads at any resolution.
//
// Left: the held weapon's buttons. Pick one, then pick which learned skill goes on it.
// Right: every skill, one tab per weapon plus one for skills any weapon can use, one short
// row each: name, kind, a few words on what it does, and where you stand. Hovering a row
// shows the full details: numbers, combo hits, and the habit that teaches it.
//-----------------------------------------------------------------------------------------
class SkillsScreen
{
public:
    std::optional<LoadoutChange> Show(const Player& player);

private:
    // The tab for skills that belong to no weapon.
    static constexpr int GENERAL_TAB = WEAPON_KIND_COUNT;

    struct Metrics
    {
        float m_textScale = 2.f;
        float m_headingScale = 3.f;
        float m_rowHeight = 24.f;
        float m_gap = 8.f;
    };

    static Metrics MakeMetrics(const Vec2& screenSize);

    static std::vector<String> BreakIntoLines(const char* text, float maxWidth, float scale);
    // hovered is set to the skill under the mouse, on a button row or in the list to put on one.
    std::optional<LoadoutChange> ShowLoadout(const Player& player, const Rect& bounds, const Metrics& metrics,
                                             std::optional<SkillId>& hovered);
    void ShowTabs(const Rect& bounds, const Metrics& metrics);
    // Returns the skill under the cursor, if any.
    std::optional<SkillId> ShowSkillTable(const Player& player, const Rect& bounds, const Metrics& metrics) const;
    void ShowSkillDetails(const Player& player, const SkillDefinition& skill, const Metrics& metrics) const;

    float GetLoadoutHeight(const Player& player, const Metrics& metrics) const;
    static float GetCatalogHeight(const Metrics& metrics);
    bool IsOnSelectedTab(const SkillDefinition& skill) const;
    static String DescribeKind(const SkillDefinition& skill);
    static String DescribeLearning(const Player& player, const SkillDefinition& skill);
    static String DescribeStatus(const Player& player, const SkillDefinition& skill);
    static String DescribeEffect(const SkillDefinition& skill);
    static String DescribeAttack(const AttackModifiers& attack);

    AbilitySlot m_selectedSlot = AbilitySlot::SecondaryAttack;
    std::optional<int> m_selectedTab;
};
