#include "Game/UI/RunOverScreen.hpp"

#include <cmath>

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Run/Run.hpp"
#include "Game/UI/Hud.hpp"

//-----------------------------------------------------------------------------------------
bool RunOverScreen::Show(const Run& run, int localSeat) const
{
    constexpr float TITLE_SCALE = 4.f;
    constexpr float COLUMN_WIDTH = 420.f;
    constexpr float COLUMN_GAP = 40.f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    g_theRenderer->DrawRect(Rect(0.f, 0.f, screenSize.x, screenSize.y), Rgba8(0, 0, 0, 170));

    const char* title = run.WasWon() ? run.GetMode().GetVictoryTitle() : "You fell";
    const Vec2 titleSize = BitmapFont::GetTextDimensions(title, TITLE_SCALE);
    float y = screenSize.y * 0.15f;
    g_theRenderer->DrawText(Vec2((screenSize.x - titleSize.x) * 0.5f, y).GetRounded(), title,
                            Rgba8::WHITE, TITLE_SCALE);

    const float left = screenSize.x * 0.5f - COLUMN_WIDTH - COLUMN_GAP * 0.5f;
    const float right = screenSize.x * 0.5f + COLUMN_GAP * 0.5f;
    y += 70.f;
    g_theUI->DrawLabel(Vec2(left, y),
                       String::Format("%s   Kills %d",
                                      run.GetMode().DescribeStatus(run.GetParty(), run.GetElapsedSeconds()).c_str(),
                                      run.GetKillCount()));

    y += 40.f;
    const Player& player = run.GetPlayer(localSeat);
    const float learnedBottom = ShowLearned(player, Vec2(left, y));
    const float damageBottom = ShowDamageBySource(player, Vec2(right, y));

    y = Max(learnedBottom, damageBottom) + 30.f;
    const bool wasClicked = g_theUI->Button(Rect(left, y, 400.f, 48.f), "Play again (Enter)");
    return wasClicked || g_theInput->WasKeyJustPressed(KeyCode::Enter);
}

//-----------------------------------------------------------------------------------------
float RunOverScreen::ShowLearned(const Player& player, const Vec2& topLeft)
{
    float y = topLeft.y;
    g_theUI->DrawLabel(Vec2(topLeft.x, y), "Learned:", g_theUI->GetStyle().m_dimTextColor);
    const SkillBook& skills = player.GetSkills();
    const std::vector<SkillId> learned = skills.GetLearnedSkills();
    if (learned.empty())
    {
        y += LINE_HEIGHT;
        g_theUI->DrawLabel(Vec2(topLeft.x, y), "  nothing yet");
    }
    for (SkillId skill : learned)
    {
        y += LINE_HEIGHT;
        g_theUI->DrawLabel(Vec2(topLeft.x, y),
                           String::Format("  %s  Lv %d", SkillDefinition::Get(skill).m_name, skills.GetLevel(skill)));
    }
    return y + LINE_HEIGHT;
}

//-----------------------------------------------------------------------------------------
float RunOverScreen::ShowDamageBySource(const Player& player, const Vec2& topLeft)
{
    float y = topLeft.y;
    g_theUI->DrawLabel(Vec2(topLeft.x, y), "Your damage    share  kills", g_theUI->GetStyle().m_dimTextColor);
    const DamageLedger& ledger = player.GetDamageDone();
    const float total = Max(1.f, ledger.GetTotalDamage());
    const std::vector<DamageLedger::NamedEntry> sources = ledger.GetSourcesByDamage();
    const int shown = Min(static_cast<int>(sources.size()), MAX_DAMAGE_SOURCES_SHOWN);
    for (int index = 0; index < shown; ++index)
    {
        const DamageLedger::NamedEntry& source = sources[index];
        y += LINE_HEIGHT;
        const int percent = static_cast<int>(std::round(100.f * source.m_entry.m_damage / total));
        g_theUI->DrawLabel(Vec2(topLeft.x, y), String::Format("  %s", source.m_name.c_str()));
        g_theUI->DrawLabel(Vec2(topLeft.x + 290.f, y), String::Format("%3d%%  %5d", percent, source.m_entry.m_kills));
    }
    return y + LINE_HEIGHT;
}
