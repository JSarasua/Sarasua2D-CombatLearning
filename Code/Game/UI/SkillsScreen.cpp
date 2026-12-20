#include "Game/UI/SkillsScreen.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Learning/ActionRecorder.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Player/Player.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
std::optional<LoadoutChange> SkillsScreen::Show(const Player& player)
{
    constexpr float MARGIN = 20.f;
    constexpr float LOADOUT_WIDTH = 400.f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    g_theRenderer->DrawRect(Rect(0.f, 0.f, screenSize.x, screenSize.y), Rgba8(0, 0, 0, 170));

    const Rect loadoutBounds(MARGIN, MARGIN, LOADOUT_WIDTH, screenSize.y - MARGIN * 2.f);
    const float catalogLeft = loadoutBounds.GetRight() + MARGIN;
    const Rect catalogBounds(catalogLeft, MARGIN, screenSize.x - catalogLeft - MARGIN,
                             screenSize.y - MARGIN * 2.f);

    const std::optional<LoadoutChange> change = ShowLoadout(player, loadoutBounds);
    ShowCatalog(player, catalogBounds);
    return change;
}

//-----------------------------------------------------------------------------------------
std::optional<LoadoutChange> SkillsScreen::ShowLoadout(const Player& player, const Rect& bounds)
{
    constexpr float PADDING = 12.f;
    constexpr float ROW_HEIGHT = 34.f;
    constexpr float ROW_GAP = 6.f;
    const UIStyle& style = g_theUI->GetStyle();
    const WeaponKind weapon = player.GetWeapons().GetHeld();
    const AbilityLoadout& loadout = player.GetLoadout();

    g_theUI->DrawPanel(bounds);
    Vec2 cursor(bounds.x + PADDING, bounds.y + PADDING);
    g_theUI->DrawLabel(cursor, String::Format("%s buttons", WeaponDefinition::Get(weapon).m_name),
                       WeaponDefinition::Get(weapon).m_color);
    cursor.y += 22.f;
    g_theRenderer->DrawText(cursor, "Pick a button, then what goes on it. Shift is shared.",
                            style.m_dimTextColor, 1.f);
    cursor.y += 18.f;

    const float rowWidth = bounds.w - PADDING * 2.f;
    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        const AbilitySlot slot = static_cast<AbilitySlot>(index);
        if (slot == AbilitySlot::PrimaryAttack) continue;

        const std::optional<SkillId> equipped = loadout.GetEquipped(slot);
        const Rect row(cursor.x, cursor.y, rowWidth, ROW_HEIGHT);
        const String label = String::Format("%-6s %s", AbilityLoadout::GetKeyLabel(slot),
                                            equipped ? SkillDefinition::Get(*equipped).m_name
                                                     : "-");
        if (g_theUI->Button(row, label)) m_selectedSlot = slot;
        if (slot == m_selectedSlot) g_theRenderer->DrawRectOutline(row, style.m_accentColor, 3.f);
        cursor.y += ROW_HEIGHT + ROW_GAP;
    }

    cursor.y += 14.f;
    g_theUI->DrawLabel(cursor, String::Format("Put on %s:", AbilityLoadout::GetKeyLabel(m_selectedSlot)),
                       style.m_dimTextColor);
    cursor.y += 26.f;

    std::optional<LoadoutChange> change;
    bool hasCandidate = false;
    for (SkillId skill : player.GetSkills().GetLearnedSkills())
    {
        const SkillDefinition& definition = SkillDefinition::Get(skill);
        if (!loadout.CanHold(m_selectedSlot, definition)) continue;
        if (loadout.IsEquippedIn(skill, m_selectedSlot)) continue;

        hasCandidate = true;
        const Rect row(cursor.x, cursor.y, rowWidth, ROW_HEIGHT);
        if (g_theUI->Button(row, definition.m_name)) change = LoadoutChange{m_selectedSlot, skill};
        cursor.y += ROW_HEIGHT + ROW_GAP;
    }
    if (!hasCandidate)
    {
        g_theRenderer->DrawText(cursor, "Nothing else you know fits here yet.",
                                style.m_dimTextColor, 1.f);
        cursor.y += ROW_HEIGHT;
    }
    if (loadout.GetEquipped(m_selectedSlot))
    {
        const Rect row(cursor.x, cursor.y, rowWidth, ROW_HEIGHT);
        if (g_theUI->Button(row, "Empty this button")) change = LoadoutChange{m_selectedSlot, {}};
    }

    g_theRenderer->DrawText(Vec2(bounds.x + PADDING, bounds.GetBottom() - PADDING - 8.f),
                            "Tab to close", style.m_dimTextColor, 1.f);
    return change;
}

//-----------------------------------------------------------------------------------------
void SkillsScreen::ShowCatalog(const Player& player, const Rect& bounds)
{
    constexpr float PADDING = 12.f;
    constexpr float HEADER_HEIGHT = 34.f;
    g_theUI->DrawPanel(bounds);
    g_theUI->DrawLabel(Vec2(bounds.x + PADDING, bounds.y + PADDING), "Every skill",
                       g_theUI->GetStyle().m_accentColor);

    const Rect listBounds(bounds.x + PADDING, bounds.y + PADDING + HEADER_HEIGHT,
                          bounds.w - PADDING * 2.f, bounds.h - PADDING * 2.f - HEADER_HEIGHT);
    float contentHeight = 0.f;
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        contentHeight += GetCatalogEntryHeight(SkillDefinition::Get(static_cast<SkillId>(index)));
    }

    const Vec2 topLeft = g_theUI->BeginScroll(listBounds, &m_catalogScrollOffset, contentHeight);
    float entryTop = 0.f;
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        const SkillDefinition& skill = SkillDefinition::Get(static_cast<SkillId>(index));
        DrawCatalogEntry(player, skill, topLeft + Vec2(0.f, entryTop), listBounds.w - 16.f);
        entryTop += GetCatalogEntryHeight(skill);
    }
    g_theUI->EndScroll();
}

//-----------------------------------------------------------------------------------------
void SkillsScreen::DrawCatalogEntry(const Player& player, const SkillDefinition& skill,
                                    const Vec2& topLeft, float width) const
{
    const UIStyle& style = g_theUI->GetStyle();
    const bool isKnown = player.GetSkills().Knows(skill.m_id);
    const Rgba8 accent = skill.m_weapon ? WeaponDefinition::Get(*skill.m_weapon).m_color
                                        : style.m_accentColor;

    g_theRenderer->DrawRect(
        Rect(topLeft.x, topLeft.y + 2.f, 4.f, GetCatalogEntryHeight(skill) - 12.f), accent);
    const float textLeft = topLeft.x + 12.f;
    g_theUI->DrawLabel(Vec2(textLeft, topLeft.y), skill.m_name,
                       isKnown ? style.m_textColor : style.m_dimTextColor);

    const String status = DescribeStatus(player, skill);
    const float statusWidth = BitmapFont::GetTextDimensions(status, 1.f).x;
    g_theRenderer->DrawText(Vec2(topLeft.x + width - statusWidth, topLeft.y + 4.f), status,
                            isKnown ? accent : style.m_dimTextColor, 1.f);

    g_theRenderer->DrawText(Vec2(textLeft, topLeft.y + 20.f),
                            String::Format("%s.  %s", DescribeKind(skill).c_str(),
                                           skill.m_description),
                            style.m_textColor, 1.f);
    float lineTop = topLeft.y + 32.f;
    const String effect = DescribeEffect(skill);
    if (!effect.IsEmpty())
    {
        g_theRenderer->DrawText(Vec2(textLeft, lineTop), effect, style.m_dimTextColor, 1.f);
        lineTop += CATALOG_LINE_HEIGHT;
    }
    for (size_t step = 0; step < skill.m_comboFollowUps.size(); ++step)
    {
        const AttackModifiers& hit = skill.m_comboFollowUps[step];
        const Rgba8 hitColor = hit.color.value_or(style.m_dimTextColor);
        g_theRenderer->DrawText(Vec2(textLeft, lineTop),
                                String::Format("Hit %d: %s", static_cast<int>(step) + 2,
                                               DescribeAttack(hit).c_str()),
                                isKnown ? hitColor : style.m_dimTextColor, 1.f);
        lineTop += CATALOG_LINE_HEIGHT;
    }
    g_theRenderer->DrawText(Vec2(textLeft, lineTop), DescribeLearning(player, skill),
                            style.m_dimTextColor, 1.f);
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeKind(const SkillDefinition& skill)
{
    const char* owner = skill.m_weapon ? WeaponDefinition::Get(*skill.m_weapon).m_name
                                       : "Any weapon";
    switch (skill.m_kind)
    {
    case SkillKind::SlottedAbility:
        if (skill.m_isMovementOnly) return "Movement, on Shift";
        return String::Format("%s ability, best on %s", owner,
                              AbilityLoadout::GetKeyLabel(skill.m_preferredSlot));
    case SkillKind::Combo:
        return String::Format("%s combo, %s", owner,
                              skill.m_comboStance == ComboStance::Standing ? "chained standing still"
                                                                           : "chained on the move");
    case SkillKind::FollowUp: return "Follow-up";
    case SkillKind::Passive: return "Passive";
    }
    return "";
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeLearning(const Player& player, const SkillDefinition& skill)
{
    const float score = player.GetRecorder().GetHabitScore(skill.m_learnedFrom, skill.m_weapon);
    String text = String::Format("Learned from: %s%s%s  %.1f / %.0f",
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
        String status = String::Format("Lv %d, used %d", skills.GetLevel(skill.m_id),
                                       skills.GetUseCount(skill.m_id));
        if (skill.m_kind == SkillKind::Combo)
        {
            const int steps = static_cast<int>(skill.m_comboFollowUps.size());
            status.AppendFormat(", %d of %d hits", Min(skills.GetLevel(skill.m_id), steps) + 1,
                                steps + 1);
        }
        return status;
    }
    if (!SkillLearning::IsLearnable(skill, skills)) return "Locked";

    const float score = player.GetRecorder().GetHabitScore(skill.m_learnedFrom, skill.m_weapon);
    const float chance = SkillLearning::GetChanceToLearn(skill, score);
    if (chance <= 0.f) return "Not yet";
    return String::Format("%d%% chance a second", static_cast<int>(chance * 100.f));
}

//-----------------------------------------------------------------------------------------
String SkillsScreen::DescribeEffect(const SkillDefinition& skill)
{
    String text;
    switch (skill.m_effect)
    {
    case SkillEffect::WeaponAttack: text = DescribeAttack(skill.m_attack); break;
    case SkillEffect::Shockwave:
        text = String::Format("%.0f damage in a %.0f radius, pushes away", skill.m_effectAmount,
                              skill.m_effectRadius);
        break;
    case SkillEffect::Heal: text = String::Format("Heals %.0f", skill.m_effectAmount); break;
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
float SkillsScreen::GetCatalogEntryHeight(const SkillDefinition& skill)
{
    const float comboLines = static_cast<float>(skill.m_comboFollowUps.size());
    const float effectLines = DescribeEffect(skill).IsEmpty() ? 0.f : 1.f;
    return CATALOG_ENTRY_HEIGHT + (comboLines + effectLines - 1.f) * CATALOG_LINE_HEIGHT;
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
