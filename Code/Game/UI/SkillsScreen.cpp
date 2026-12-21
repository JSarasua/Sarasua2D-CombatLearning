#include "Game/UI/SkillsScreen.hpp"

#include <algorithm>
#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Combat/SpinAttack.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Player/RotationResources.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
std::optional<LoadoutChange> SkillsScreen::Show(const Player& player)
{
    const Vec2 screenSize = g_theWindow->GetDimensions();
    const Metrics metrics = MakeMetrics(screenSize);
    if (!m_selectedTab) m_selectedTab = static_cast<int>(player.GetWeapon().GetKind());

    g_theRenderer->DrawRect(Rect(0.f, 0.f, screenSize.x, screenSize.y), Rgba8(0, 0, 0, 190));
    // Only as tall as what it shows, centred, so there is no empty space to read past.
    const float margin = metrics.m_gap * 2.f;
    const float height = Min(screenSize.y - margin * 2.f, Max(GetLoadoutHeight(player, metrics), GetCatalogHeight(metrics)));
    const Rect area(margin, std::round((screenSize.y - height) * 0.5f), screenSize.x - margin * 2.f, height);
    const float loadoutWidth = std::round(area.w * 0.3f);
    const Rect loadoutBounds(area.x, area.y, loadoutWidth, area.h);
    const Rect catalogBounds(loadoutBounds.GetRight() + metrics.m_gap, area.y,
                             area.w - loadoutWidth - metrics.m_gap, area.h);

    std::optional<SkillId> hoveredInLoadout;
    const std::optional<LoadoutChange> change = ShowLoadout(player, loadoutBounds, metrics, hoveredInLoadout);

    g_theUI->DrawPanel(catalogBounds);
    const Rect tabBounds(catalogBounds.x + metrics.m_gap, catalogBounds.y + metrics.m_gap,
                         catalogBounds.w - metrics.m_gap * 2.f, metrics.m_rowHeight);
    ShowTabs(tabBounds, metrics);
    const float tableTop = tabBounds.GetBottom() + metrics.m_gap;
    const Rect tableBounds(tabBounds.x, tableTop, tabBounds.w, catalogBounds.GetBottom() - tableTop - metrics.m_gap);
    const std::optional<SkillId> hoveredInTable = ShowSkillTable(player, tableBounds, metrics);
    const std::optional<SkillId> hovered = hoveredInTable ? hoveredInTable : hoveredInLoadout;

    // Drawn last so it sits over everything else.
    if (hovered) ShowSkillDetails(player, SkillDefinition::Get(*hovered), metrics);
    return change;
}

//-----------------------------------------------------------------------------------------
SkillsScreen::Metrics SkillsScreen::MakeMetrics(const Vec2& screenSize)
{
    // Whole-number scales only: the font is pixel art. 720 lines gets 2, 1080 gets 3.
    Metrics metrics;
    metrics.m_textScale = Max(2.f, std::round(screenSize.y / 360.f));
    metrics.m_headingScale = metrics.m_textScale + 1.f;
    metrics.m_rowHeight = BitmapFont::GetLineHeight(metrics.m_textScale) + 4.f * metrics.m_textScale;
    metrics.m_gap = 4.f * metrics.m_textScale;
    return metrics;
}

//-----------------------------------------------------------------------------------------
std::vector<String> SkillsScreen::BreakIntoLines(const char* text, float maxWidth, float scale)
{
    std::vector<String> lines;
    String line;
    for (const String& word : String(text).Split(' '))
    {
        const String longer = line.IsEmpty() ? word : line + " " + word;
        if (!line.IsEmpty() && BitmapFont::GetTextDimensions(longer, scale).x > maxWidth)
        {
            lines.push_back(line);
            line = word;
        }
        else
        {
            line = longer;
        }
    }
    if (!line.IsEmpty()) lines.push_back(line);
    return lines;
}

//-----------------------------------------------------------------------------------------
std::optional<LoadoutChange> SkillsScreen::ShowLoadout(const Player& player, const Rect& bounds,
                                                      const Metrics& metrics, std::optional<SkillId>& hovered)
{
    const Vec2 mouse = g_theInput->GetCursorPosition();
    const UIStyle& style = g_theUI->GetStyle();
    const HeldWeapon& weapon = player.GetWeapon();
    const AbilityLoadout& loadout = player.GetLoadout();
    const float scale = metrics.m_textScale;
    const float rowWidth = bounds.w - metrics.m_gap * 2.f;
    const float textInset = metrics.m_gap;
    const float textDrop = (metrics.m_rowHeight - BitmapFont::GetLineHeight(scale)) * 0.5f;

    g_theUI->DrawPanel(bounds);
    Vec2 cursor(bounds.x + metrics.m_gap, bounds.y + metrics.m_gap);
    g_theRenderer->DrawText(cursor, String::Format("%s buttons", weapon.GetDefinition().m_name),
                            weapon.GetDefinition().m_color, metrics.m_headingScale);
    cursor.y += BitmapFont::GetLineHeight(metrics.m_headingScale) + metrics.m_gap;

    const std::optional<WeaponUpgradeId> upgrade = weapon.GetUpgrade();
    g_theRenderer->DrawText(cursor, upgrade ? WeaponUpgrade::Get(*upgrade).m_name : "No upgrade yet",
                            upgrade ? weapon.GetDefinition().m_color : style.m_dimTextColor, scale);
    cursor.y += BitmapFont::GetLineHeight(scale) + metrics.m_gap * 0.5f;
    const char* upgradeNote = upgrade ? WeaponUpgrade::Get(*upgrade).m_description
                                      : "Brutes and side rooms have upgrades for your weapon";
    for (const String& line : BreakIntoLines(upgradeNote, rowWidth, 1.f))
    {
        g_theRenderer->DrawText(cursor, line, style.m_dimTextColor, 1.f);
        cursor.y += BitmapFont::GetLineHeight(1.f) + 2.f;
    }
    cursor.y += metrics.m_gap;

    // A row is a button with the key on the left and the skill after it.
    const auto drawRow = [&](const Rect& row, const char* key, const char* name, const Rgba8& nameColor) {
        if (key[0] != '\0') g_theRenderer->DrawText(Vec2(row.x + textInset, row.y + textDrop), key, style.m_dimTextColor, scale);
        const float nameLeft = row.x + textInset + (key[0] != '\0' ? BitmapFont::GetGlyphAdvance(scale) * 6.f : 0.f);
        g_theRenderer->DrawText(Vec2(nameLeft, row.y + textDrop), name, nameColor, scale);
    };

    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        const AbilitySlot slot = static_cast<AbilitySlot>(index);
        if (slot == AbilitySlot::PrimaryAttack) continue;

        const std::optional<SkillId> equipped = loadout.GetEquipped(slot);
        const Rect row(cursor.x, cursor.y, rowWidth, metrics.m_rowHeight);
        if (g_theUI->Button(row, "")) m_selectedSlot = slot;
        if (equipped && row.Contains(mouse)) hovered = equipped;
        drawRow(row, AbilityLoadout::GetKeyLabel(slot), equipped ? SkillDefinition::Get(*equipped).m_name : "-",
                equipped ? style.m_textColor : style.m_dimTextColor);
        if (slot == m_selectedSlot) g_theRenderer->DrawRectOutline(row, style.m_accentColor, 2.f);
        cursor.y += metrics.m_rowHeight + 2.f;
    }

    cursor.y += metrics.m_gap;
    g_theRenderer->DrawText(cursor, String::Format("Put on %s:", AbilityLoadout::GetKeyLabel(m_selectedSlot)),
                            style.m_accentColor, scale);
    cursor.y += BitmapFont::GetLineHeight(scale) + metrics.m_gap;

    std::optional<LoadoutChange> change;
    bool hasCandidate = false;
    for (SkillId skill : player.GetSkills().GetLearnedSkills())
    {
        const SkillDefinition& definition = SkillDefinition::Get(skill);
        if (!loadout.CanHold(m_selectedSlot, definition)) continue;
        if (loadout.IsEquippedIn(skill, m_selectedSlot)) continue;

        hasCandidate = true;
        const Rect row(cursor.x, cursor.y, rowWidth, metrics.m_rowHeight);
        if (g_theUI->Button(row, "")) change = LoadoutChange{m_selectedSlot, skill};
        if (row.Contains(mouse)) hovered = skill;
        drawRow(row, "", definition.m_name, style.m_textColor);
        cursor.y += metrics.m_rowHeight + 2.f;
    }
    if (!hasCandidate)
    {
        g_theRenderer->DrawText(cursor, "Nothing else fits yet", style.m_dimTextColor, scale);
        cursor.y += metrics.m_rowHeight;
    }
    if (loadout.GetEquipped(m_selectedSlot))
    {
        const Rect row(cursor.x, cursor.y, rowWidth, metrics.m_rowHeight);
        if (g_theUI->Button(row, "")) change = LoadoutChange{m_selectedSlot, {}};
        drawRow(row, "", "Empty it", style.m_dimTextColor);
    }

    g_theRenderer->DrawText(Vec2(bounds.x + metrics.m_gap, bounds.GetBottom() - metrics.m_gap - BitmapFont::GetLineHeight(scale)),
                            "Tab to close", style.m_dimTextColor, scale);
    return change;
}

//-----------------------------------------------------------------------------------------
void SkillsScreen::ShowTabs(const Rect& bounds, const Metrics& metrics)
{
    const UIStyle& style = g_theUI->GetStyle();
    constexpr int TAB_COUNT = WEAPON_KIND_COUNT + 1;
    const float tabWidth = (bounds.w - metrics.m_gap * (TAB_COUNT - 1)) / TAB_COUNT;
    for (int tab = 0; tab < TAB_COUNT; ++tab)
    {
        const bool isGeneral = tab == GENERAL_TAB;
        const char* name = isGeneral ? "General" : WeaponDefinition::Get(static_cast<WeaponKind>(tab)).m_name;
        const Rgba8 color = isGeneral ? style.m_accentColor : WeaponDefinition::Get(static_cast<WeaponKind>(tab)).m_color;
        const Rect tabRect(bounds.x + tab * (tabWidth + metrics.m_gap), bounds.y, tabWidth, bounds.h);

        if (g_theUI->Button(tabRect, "")) m_selectedTab = tab;
        const bool isSelected = m_selectedTab == tab;
        if (isSelected) g_theRenderer->DrawRect(tabRect, color.WithAlpha(70));
        g_theRenderer->DrawRect(Rect(tabRect.x, tabRect.GetBottom() - 4.f, tabRect.w, 4.f),
                                isSelected ? color : color.WithAlpha(90));

        const Vec2 size = BitmapFont::GetTextDimensions(name, metrics.m_textScale);
        const Vec2 textAt(tabRect.x + (tabRect.w - size.x) * 0.5f, tabRect.y + (tabRect.h - 4.f - size.y) * 0.5f);
        g_theRenderer->DrawText(textAt.GetRounded(), name, isSelected ? style.m_textColor : style.m_dimTextColor,
                                metrics.m_textScale);
    }
}

//-----------------------------------------------------------------------------------------
std::optional<SkillId> SkillsScreen::ShowSkillTable(const Player& player, const Rect& bounds,
                                                    const Metrics& metrics) const
{
    const UIStyle& style = g_theUI->GetStyle();
    const float scale = metrics.m_textScale;
    const float advance = BitmapFont::GetGlyphAdvance(scale);
    const float textDrop = (metrics.m_rowHeight - BitmapFont::GetLineHeight(scale)) * 0.5f;

    // Columns, measured in characters so they fit the text at any scale.
    const float nameX = bounds.x + metrics.m_gap;
    const float kindX = nameX + advance * 17.f;
    // "Combo, moving" is the longest kind.
    const float statusWidth = advance * 6.f;
    const float statusX = bounds.GetRight() - metrics.m_gap - statusWidth;
    const float summaryX = kindX + advance * 15.f;
    const int summaryChars = Max(8, static_cast<int>((statusX - summaryX - metrics.m_gap) / advance));

    float rowTop = bounds.y;
    for (const auto& [x, title] : {std::pair{nameX, "Skill"}, std::pair{kindX, "Type"},
                                   std::pair{summaryX, "Does"}, std::pair{statusX, "You"}})
    {
        g_theRenderer->DrawText(Vec2(x, rowTop + textDrop), title, style.m_dimTextColor, scale);
    }
    rowTop += metrics.m_rowHeight;
    g_theRenderer->DrawRect(Rect(bounds.x, rowTop - 2.f, bounds.w, 2.f), style.m_panelBorderColor);

    const Vec2 mouse = g_theInput->GetCursorPosition();
    std::optional<SkillId> hovered;
    bool isOddRow = false;
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        const SkillDefinition& skill = SkillDefinition::Get(static_cast<SkillId>(index));
        if (!IsOnSelectedTab(skill)) continue;

        const Rect row(bounds.x, rowTop, bounds.w, metrics.m_rowHeight);
        const bool isHovered = row.Contains(mouse);
        if (isHovered) hovered = skill.m_id;
        if (isHovered) g_theRenderer->DrawRect(row, style.m_controlHoveredColor);
        else if (isOddRow) g_theRenderer->DrawRect(row, Rgba8(255, 255, 255, 8));
        isOddRow = !isOddRow;

        const bool isKnown = player.GetSkills().Knows(skill.m_id);
        const Rgba8 textColor = isKnown ? style.m_textColor : style.m_dimTextColor;
        const float textY = rowTop + textDrop;
        String summary = skill.m_summary;
        if (summary.GetLength() > summaryChars) summary = summary.GetSubString(0, summaryChars);

        g_theRenderer->DrawText(Vec2(nameX, textY), skill.m_name, textColor, scale);
        g_theRenderer->DrawText(Vec2(kindX, textY), DescribeKind(skill), style.m_dimTextColor, scale);
        g_theRenderer->DrawText(Vec2(summaryX, textY), summary, textColor, scale);
        g_theRenderer->DrawText(Vec2(statusX, textY), DescribeStatus(player, skill),
                                isKnown ? style.m_accentColor : style.m_dimTextColor, scale);
        rowTop += metrics.m_rowHeight;
    }

    g_theRenderer->DrawText(Vec2(nameX, bounds.GetBottom() - BitmapFont::GetLineHeight(scale)),
                            "Hover for details. You: level, or % of the way (! = may learn)",
                            style.m_dimTextColor, scale);
    return hovered;
}

//-----------------------------------------------------------------------------------------
void SkillsScreen::ShowSkillDetails(const Player& player, const SkillDefinition& skill, const Metrics& metrics) const
{
    const UIStyle& style = g_theUI->GetStyle();
    const float scale = metrics.m_textScale;
    const float lineHeight = BitmapFont::GetLineHeight(scale) + scale * 2.f;

    struct Line
    {
        String m_text;
        Rgba8 m_color;
    };
    std::vector<Line> lines;
    lines.push_back({skill.m_description, style.m_textColor});
    const String effect = DescribeEffect(skill);
    if (!effect.IsEmpty()) lines.push_back({effect, style.m_dimTextColor});
    for (size_t step = 0; step < skill.m_comboFollowUps.size(); ++step)
    {
        const AttackModifiers& hit = skill.m_comboFollowUps[step];
        lines.push_back({String::Format("Hit %d: %s", static_cast<int>(step) + 2, DescribeAttack(hit).c_str()),
                         hit.color.value_or(style.m_dimTextColor)});
    }
    if (player.GetSkills().Knows(skill.m_id))
    {
        lines.push_back({String::Format("Used %d times", player.GetSkills().GetUseCount(skill.m_id)),
                         style.m_dimTextColor});
    }
    else
    {
        lines.push_back({DescribeLearning(player, skill), style.m_dimTextColor});
    }

    float width = BitmapFont::GetTextDimensions(skill.m_name, metrics.m_headingScale).x;
    for (const Line& line : lines)
    {
        width = Max(width, BitmapFont::GetTextDimensions(line.m_text, scale).x);
    }
    const float padding = metrics.m_gap;
    const float height = BitmapFont::GetLineHeight(metrics.m_headingScale) + padding + lineHeight * lines.size() + padding * 2.f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    const Vec2 mouse = g_theInput->GetCursorPosition();
    const float boxWidth = width + padding * 2.f;
    const float left = std::clamp(mouse.x + 16.f, 0.f, screenSize.x - boxWidth);
    const float top = mouse.y + 20.f + height > screenSize.y ? mouse.y - height - 8.f : mouse.y + 20.f;
    const Rect box(left, top, boxWidth, height);

    g_theRenderer->DrawRect(box, Rgba8::FromHex(0x151A24F0));
    g_theRenderer->DrawRectOutline(box, style.m_accentColor, 2.f);
    Vec2 cursor(box.x + padding, box.y + padding);
    g_theRenderer->DrawText(cursor, skill.m_name, style.m_textColor, metrics.m_headingScale);
    cursor.y += BitmapFont::GetLineHeight(metrics.m_headingScale) + padding;
    for (const Line& line : lines)
    {
        g_theRenderer->DrawText(cursor, line.m_text, line.m_color, scale);
        cursor.y += lineHeight;
    }
}

//-----------------------------------------------------------------------------------------
float SkillsScreen::GetLoadoutHeight(const Player& player, const Metrics& metrics) const
{
    int candidateRows = 1;  // "Nothing else fits yet", or "Empty it"
    for (SkillId skill : player.GetSkills().GetLearnedSkills())
    {
        if (player.GetLoadout().CanHold(m_selectedSlot, SkillDefinition::Get(skill))) ++candidateRows;
    }
    const float slotRows = static_cast<float>(ABILITY_SLOT_COUNT - 1 + candidateRows);
    return BitmapFont::GetLineHeight(metrics.m_headingScale) + BitmapFont::GetLineHeight(metrics.m_textScale) * 2.f +
           slotRows * (metrics.m_rowHeight + 2.f) + metrics.m_gap * 7.f;
}

//-----------------------------------------------------------------------------------------
float SkillsScreen::GetCatalogHeight(const Metrics& metrics)
{
    int mostRowsOnATab = 0;
    for (int tab = 0; tab <= GENERAL_TAB; ++tab)
    {
        int rows = 0;
        for (int index = 0; index < SKILL_COUNT; ++index)
        {
            const SkillDefinition& skill = SkillDefinition::Get(static_cast<SkillId>(index));
            const int skillTab = skill.m_weapon ? static_cast<int>(*skill.m_weapon) : GENERAL_TAB;
            if (skillTab == tab) ++rows;
        }
        mostRowsOnATab = Max(mostRowsOnATab, rows);
    }
    // Tabs, column titles, the rows, and the footer line.
    return metrics.m_rowHeight * static_cast<float>(mostRowsOnATab + 2) +
           BitmapFont::GetLineHeight(metrics.m_textScale) + metrics.m_gap * 5.f;
}

//-----------------------------------------------------------------------------------------
bool SkillsScreen::IsOnSelectedTab(const SkillDefinition& skill) const
{
    if (!skill.m_weapon) return m_selectedTab == GENERAL_TAB;
    return m_selectedTab == static_cast<int>(*skill.m_weapon);
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeKind(const SkillDefinition& skill)
{
    switch (skill.m_kind)
    {
    case SkillKind::SlottedAbility:
        if (skill.m_isMovementOnly) return "Shift move";
        if (skill.m_chargeSeconds > 0.f) return "Heavy";
        return String::Format("Ability %s", AbilityLoadout::GetKeyLabel(skill.m_preferredSlot));
    case SkillKind::Combo:
        return skill.m_comboStance == ComboStance::Standing ? "Combo, still" : "Combo, moving";
    case SkillKind::FollowUp: return "Follow-up";
    case SkillKind::Passive: return "Passive";
    case SkillKind::Trait: return "Trait";
    }
    return "";
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeLearning(const Player& player, const SkillDefinition& skill)
{
    const float score = player.GetRecorder().GetHabitScore(skill.m_learnedFrom, skill.m_weapon);
    String text = String::Format("Learned by %s%s%s: %.1f of %.0f",
                                 ActionRecorder::GetActionName(skill.m_learnedFrom),
                                 skill.m_weapon ? " with the " : "",
                                 skill.m_weapon ? WeaponDefinition::Get(*skill.m_weapon).m_name : "",
                                 score, skill.m_habitScoreToLearn);
    if (skill.m_prerequisite)
    {
        text.AppendFormat("  (needs %s)", SkillDefinition::Get(*skill.m_prerequisite).m_name);
    }
    return text;
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeStatus(const Player& player, const SkillDefinition& skill)
{
    const SkillBook& skills = player.GetSkills();
    if (skills.Knows(skill.m_id))
    {
        return String::Format("Lv %d", skills.GetLevel(skill.m_id));
    }
    if (!SkillLearning::IsLearnable(skill, skills)) return "Locked";

    const float score = player.GetRecorder().GetHabitScore(skill.m_learnedFrom, skill.m_weapon);
    const float chance = SkillLearning::GetChanceToLearn(skill, score);
    if (chance <= 0.f) return String::Format("%d%%", static_cast<int>(100.f * score / skill.m_habitScoreToLearn));
    return String::Format("%d%%!", static_cast<int>(100.f * score / skill.m_habitScoreToLearn));
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeEffect(const SkillDefinition& skill)
{
    String text;
    switch (skill.m_effect)
    {
    case SkillEffect::WeaponAttack: text = DescribeAttack(skill.m_attack); break;
    case SkillEffect::TravellingWave:
        text = String::Format("x%.1f weapon damage to all in a line %.0f long, %.0f wide at the end",
                              skill.m_effectAmount, skill.m_effectRange, skill.m_effectWidth);
        break;
    case SkillEffect::OrbitingWards:
        text = String::Format("%d orbs for %.0fs, x%.1f weapon damage per touch", skill.m_effectCount,
                              skill.m_effectSeconds, skill.m_effectAmount);
        break;
    case SkillEffect::ArcaneShield:
        text = String::Format("Soaks up %.0f damage for %.0fs", skill.m_effectAmount, skill.m_effectSeconds);
        break;
    case SkillEffect::FrostNova:
        text = String::Format("x%.1f weapon damage in a %.0f radius, slows for %.0fs", skill.m_effectAmount,
                              skill.m_effectRadius, skill.m_effectSeconds);
        break;
    case SkillEffect::Heal: text = String::Format("Heals %.0f", skill.m_effectAmount); break;
    case SkillEffect::CallMeteor:
        text = String::Format("x%.1f weapon damage in a %.0f radius where you aim, after %.1fs",
                              skill.m_effectAmount, skill.m_effectRadius, skill.m_effectSeconds);
        break;
    case SkillEffect::LeapSlam:
        text = String::Format("Leap up to %.0f, x%.1f weapon damage in a %.0f radius, stuns", skill.m_effectRange,
                              skill.m_effectAmount, skill.m_effectRadius);
        break;
    case SkillEffect::BladeRush:
        text = String::Format("Dash %.0f, x%.1f weapon damage to all you pass, can't be hit",
                              skill.m_effectRange, skill.m_effectAmount);
        break;
    case SkillEffect::BattleFury:
        text = String::Format("For %.0fs: x%.1f damage, faster attacks, double Momentum", skill.m_effectSeconds,
                              RotationResources::FURY_DAMAGE_MULTIPLIER);
        break;
    case SkillEffect::Whirlwind:
        text = String::Format("Up to %.0fs; x%.1f weapon damage to each enemy within reach, every %.1fs",
                              skill.m_effectSeconds, skill.m_effectAmount, SpinAttack::REHIT_SECONDS);
        break;
    case SkillEffect::Dash:
        text = String::Format("x%.1f speed for %.2fs", skill.m_effectAmount, skill.m_effectSeconds);
        break;
    case SkillEffect::Roll:
        text = String::Format("x%.1f speed for %.2fs, can't be hit", skill.m_effectAmount,
                              skill.m_effectSeconds);
        break;
    case SkillEffect::FasterLockpicking:
        text = String::Format("x%.0f lockpicking speed, more with each level", skill.m_effectAmount);
        break;
    case SkillEffect::BreakWalls:
        text = "A cracked wall needs Strength at or above its number";
        break;
    case SkillEffect::None:
        if (skill.m_kind == SkillKind::FollowUp) text = DescribeAttack(skill.m_attack);
        break;
    }

    if (skill.m_chargeSeconds > 0.f) text.AppendFormat(", charge %.1fs", skill.m_chargeSeconds);
    if (skill.m_cooldownSeconds > 0.f) text.AppendFormat(", cooldown %.1fs", skill.m_cooldownSeconds);
    return text;
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeAttack(const AttackModifiers& attack)
{
    String text;
    const auto add = [&text](const String& part) {
        text.AppendFormat("%s%s", text.IsEmpty() ? "" : ", ", part.c_str());
    };
    if (attack.arcRadians)
    {
        const int degrees = static_cast<int>(ConvertRadiansToDegrees(*attack.arcRadians) + 0.5f);
        add(degrees >= 360 ? String("spin") : String::Format("%d deg cone", degrees));
    }
    if (attack.damageMultiplier != 1.f) add(String::Format("x%.1f damage", attack.damageMultiplier));
    if (attack.reachMultiplier != 1.f) add(String::Format("x%.1f reach", attack.reachMultiplier));
    if (attack.cooldownMultiplier < 1.f) add("faster");
    if (attack.cooldownMultiplier > 1.f) add("slower");
    if (attack.extraProjectiles > 0) add(String::Format("+%d shots", attack.extraProjectiles));
    if (attack.ringProjectileCount > 0) add(String::Format("ring of %d", attack.ringProjectileCount));
    if (attack.extraPierce > 0) add(String::Format("+%d pierce", attack.extraPierce));
    if (attack.projectileSpeedMultiplier != 1.f)
    {
        add(String::Format("x%.1f shot speed", attack.projectileSpeedMultiplier));
    }
    if (attack.knockbackMultiplier != 1.f)
    {
        add(String::Format("x%.1f knockback", attack.knockbackMultiplier));
    }
    return text;
}
