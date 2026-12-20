#include "Game/UI/Hud.hpp"

#include <vector>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Learning/SkillDefinition.hpp"
#include "Game/Run/Run.hpp"
#include "Game/Weapons/WeaponDefinition.hpp"

//-----------------------------------------------------------------------------------------
void Hud::Draw(const Run& run) const
{
    const Player& player = run.GetPlayer();
    DrawHealth(player);
    DrawRunStatus(run);
    DrawAbilitySlots(player);
    DrawWeapons(player);
    DrawKnownMoves(player);
    DrawInteractionPrompt(run);
    DrawControlsHint();
}

//-----------------------------------------------------------------------------------------
String Hud::FormatClock(float seconds)
{
    const int wholeSeconds = static_cast<int>(seconds);
    return String::Format("%02d:%02d", wholeSeconds / 60, wholeSeconds % 60);
}

//-----------------------------------------------------------------------------------------
void Hud::DrawHealth(const Player& player) const
{
    const Rect bar(MARGIN, MARGIN, 300.f, 24.f);
    const float fraction = ClampZeroToOne(player.GetHealth() / player.GetMaxHealth());
    g_theRenderer->DrawRect(bar, Rgba8::FromHex(0x00000090));
    g_theRenderer->DrawRect(Rect(bar.x, bar.y, bar.w * fraction, bar.h), Rgba8::FromHex(0xC8463CFF));
    g_theRenderer->DrawRectOutline(bar, Rgba8::FromHex(0xFFFFFF60), 2.f);
    g_theUI->DrawLabel(Vec2(bar.x + 8.f, bar.y + 4.f),
                       String::Format("HP %d / %d", static_cast<int>(player.GetHealth()),
                                      static_cast<int>(player.GetMaxHealth())));
}

//-----------------------------------------------------------------------------------------
void Hud::DrawRunStatus(const Run& run) const
{
    const String status = String::Format(
        "%s   Kills %d", run.GetMode().DescribeStatus(run.GetPlayer(), run.GetElapsedSeconds()).c_str(),
        run.GetKillCount());
    const float textScale = g_theUI->GetStyle().m_textScale;
    const Vec2 size = BitmapFont::GetTextDimensions(status, textScale);
    const float screenWidth = g_theWindow->GetDimensions().x;
    g_theUI->DrawLabel(Vec2((screenWidth - size.x) * 0.5f, MARGIN + 4.f).GetRounded(), status);
}

//-----------------------------------------------------------------------------------------
void Hud::DrawAbilitySlots(const Player& player) const
{

    const Vec2 screenSize = g_theWindow->GetDimensions();
    const float rowWidth = SLOT_WIDTH * ABILITY_SLOT_COUNT + SLOT_GAP * (ABILITY_SLOT_COUNT - 1);
    const float left = (screenSize.x - rowWidth) * 0.5f;
    const float top = screenSize.y - MARGIN - SLOT_HEIGHT;

    for (int index = 0; index < ABILITY_SLOT_COUNT; ++index)
    {
        const Rect bounds(left + index * (SLOT_WIDTH + SLOT_GAP), top, SLOT_WIDTH, SLOT_HEIGHT);
        DrawAbilitySlot(bounds, static_cast<AbilitySlot>(index), player);
    }
}

//-----------------------------------------------------------------------------------------
void Hud::DrawAbilitySlot(const Rect& bounds, AbilitySlot slot, const Player& player) const
{
    const UIStyle& style = g_theUI->GetStyle();
    g_theUI->DrawPanel(bounds);
    g_theUI->DrawLabel(Vec2(bounds.x + 6.f, bounds.y + 6.f), AbilityLoadout::GetKeyLabel(slot),
                       style.m_dimTextColor);

    String name;
    String level;
    Rgba8 accent = style.m_accentColor;
    float cooldown = 0.f;
    if (slot == AbilitySlot::PrimaryAttack)
    {
        const WeaponKind weapon = player.GetWeapons().GetHeld();
        name = WeaponDefinition::Get(weapon).m_name;
        level = String::Format("Lv %d", player.GetMastery().GetLevel(weapon));
        accent = WeaponDefinition::Get(weapon).m_color;
    }
    else if (const std::optional<SkillId> skill = player.GetLoadout().GetEquipped(slot))
    {
        name = SkillDefinition::Get(*skill).m_name;
        level = String::Format("Lv %d", player.GetSkills().GetLevel(*skill));
        cooldown = player.GetSlottedAbilities().GetCooldownFraction(*skill);
    }

    if (name.IsEmpty())
    {
        g_theRenderer->DrawText(Vec2(bounds.x + 6.f, bounds.y + 40.f), "empty",
                                style.m_dimTextColor, 1.f);
        return;
    }

    g_theRenderer->DrawRect(Rect(bounds.x, bounds.GetBottom() - 4.f, bounds.w, 4.f), accent);
    g_theRenderer->DrawText(Vec2(bounds.x + 6.f, bounds.y + 30.f), name, style.m_textColor, 1.f);
    g_theRenderer->DrawText(Vec2(bounds.x + 6.f, bounds.y + 44.f), level, accent, 1.f);

    if (cooldown > 0.f)
    {
        const float coveredHeight = bounds.h * cooldown;
        g_theRenderer->DrawRect(Rect(bounds.x, bounds.GetBottom() - coveredHeight, bounds.w,
                                     coveredHeight),
                                Rgba8(0, 0, 0, 150));
    }
}

//-----------------------------------------------------------------------------------------
void Hud::DrawWeapons(const Player& player) const
{
    const UIStyle& style = g_theUI->GetStyle();
    const WeaponInventory& weapons = player.GetWeapons();
    const float lineHeight = 22.f;
    const float bottom = g_theWindow->GetDimensions().y - MARGIN - SLOT_HEIGHT - MARGIN;
    float y = bottom - lineHeight * static_cast<float>(weapons.GetCount() + 1);

    g_theUI->DrawLabel(Vec2(MARGIN, y), "Weapons (scroll)", style.m_dimTextColor);
    for (int index = 0; index < weapons.GetCount(); ++index)
    {
        y += lineHeight;
        const WeaponKind kind = weapons.GetWeapons()[index];
        const bool isHeld = index == weapons.GetHeldIndex();
        const String line = String::Format("%s %s Lv %d", isHeld ? ">" : " ",
                                           WeaponDefinition::Get(kind).m_name,
                                           player.GetMastery().GetLevel(kind));
        g_theUI->DrawLabel(Vec2(MARGIN, y), line,
                           isHeld ? WeaponDefinition::Get(kind).m_color : style.m_dimTextColor);
    }
}

//-----------------------------------------------------------------------------------------
void Hud::DrawKnownMoves(const Player& player) const
{
    const SkillBook& skills = player.GetSkills();
    const WeaponKind weapon = player.GetWeapons().GetHeld();
    std::vector<String> lines;

    for (ComboStance stance : {ComboStance::Standing, ComboStance::Moving})
    {
        const std::optional<SkillId> combo = SkillDefinition::FindCombo(weapon, stance);
        if (!combo || !skills.Knows(*combo)) continue;

        const int steps = static_cast<int>(SkillDefinition::Get(*combo).m_comboFollowUps.size());
        const int hits = Min(skills.GetLevel(*combo), steps) + 1;
        lines.push_back(String::Format("%s  %d hits  %s", SkillDefinition::Get(*combo).m_name, hits,
                                       stance == ComboStance::Standing ? "standing" : "moving"));
    }
    for (SkillId learned : {SkillId::DashStrike, SkillId::RollStrike})
    {
        if (skills.Knows(learned)) lines.push_back(SkillDefinition::Get(learned).m_name);
    }
    for (SkillId passive : {SkillId::Lockpicking, SkillId::Strength})
    {
        if (!skills.Knows(passive)) continue;
        lines.push_back(String::Format("%s Lv %d", SkillDefinition::Get(passive).m_name,
                                       skills.GetLevel(passive)));
    }
    if (lines.empty()) return;

    const UIStyle& style = g_theUI->GetStyle();
    const float right = g_theWindow->GetDimensions().x - MARGIN;
    const float lineHeight = 22.f;
    float y = MARGIN + 40.f;
    const char* heading = "Moves";
    g_theUI->DrawLabel(Vec2(right - BitmapFont::GetTextDimensions(heading, style.m_textScale).x, y),
                       heading, style.m_dimTextColor);
    for (const String& line : lines)
    {
        y += lineHeight;
        const float width = BitmapFont::GetTextDimensions(line, style.m_textScale).x;
        g_theUI->DrawLabel(Vec2(right - width, y), line);
    }
}

//-----------------------------------------------------------------------------------------
void Hud::DrawInteractionPrompt(const Run& run) const
{
    const std::optional<InteractionPrompt>& prompt = run.GetInteractions().GetPrompt();
    if (!prompt) return;

    const UIStyle& style = g_theUI->GetStyle();
    const Vec2 screenSize = g_theWindow->GetDimensions();
    const Vec2 size = BitmapFont::GetTextDimensions(prompt->m_text, style.m_textScale);
    const Vec2 position((screenSize.x - size.x) * 0.5f, screenSize.y - MARGIN - SLOT_HEIGHT - 50.f);
    g_theRenderer->DrawRect(Rect(position.x - 10.f, position.y - 8.f, size.x + 20.f, size.y + 16.f),
                            Rgba8(0, 0, 0, 160));
    g_theUI->DrawLabel(position.GetRounded(), prompt->m_text,
                       prompt->m_canProceed ? style.m_textColor : Rgba8::FromHex(0xE07A6AFF));
}

//-----------------------------------------------------------------------------------------
void Hud::DrawControlsHint() const
{
    const char* lines[2] = {"F use     Tab skills", "P pause   Esc quit"};
    const Vec2 screenSize = g_theWindow->GetDimensions();
    for (int index = 0; index < 2; ++index)
    {
        const Vec2 size = BitmapFont::GetTextDimensions(lines[index], 1.f);
        const float y = screenSize.y - MARGIN - size.y * (2 - index) - 4.f * (1 - index);
        g_theRenderer->DrawText(Vec2(screenSize.x - MARGIN - size.x, y), lines[index],
                                g_theUI->GetStyle().m_dimTextColor, 1.f);
    }
}
