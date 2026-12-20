#include "Game/UI/RunOverScreen.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Engine/Window/Window.hpp"
#include "Game/Run/Run.hpp"
#include "Game/UI/Hud.hpp"

//-----------------------------------------------------------------------------------------
bool RunOverScreen::Show(const Run& run) const
{
    constexpr float TITLE_SCALE = 4.f;
    const Vec2 screenSize = g_theWindow->GetDimensions();
    g_theRenderer->DrawRect(Rect(0.f, 0.f, screenSize.x, screenSize.y), Rgba8(0, 0, 0, 170));

    const char* title = run.WasWon() ? run.GetMode().GetVictoryTitle() : "You fell";
    const Vec2 titleSize = BitmapFont::GetTextDimensions(title, TITLE_SCALE);
    float y = screenSize.y * 0.25f;
    g_theRenderer->DrawText(Vec2((screenSize.x - titleSize.x) * 0.5f, y).GetRounded(), title,
                            Rgba8::WHITE, TITLE_SCALE);

    const float left = screenSize.x * 0.5f - 200.f;
    y += 70.f;
    g_theUI->DrawLabel(Vec2(left, y),
                       String::Format("%s   Kills %d",
                                      run.GetMode().DescribeStatus(run.GetPlayer(), run.GetElapsedSeconds()).c_str(),
                                      run.GetKillCount()));

    y += 40.f;
    g_theUI->DrawLabel(Vec2(left, y), "Learned:", g_theUI->GetStyle().m_dimTextColor);
    const SkillBook& skills = run.GetPlayer().GetSkills();
    const std::vector<SkillId> learned = skills.GetLearnedSkills();
    if (learned.empty())
    {
        y += 24.f;
        g_theUI->DrawLabel(Vec2(left, y), "  nothing yet");
    }
    for (SkillId skill : learned)
    {
        y += 24.f;
        g_theUI->DrawLabel(Vec2(left, y), String::Format("  %s  Lv %d",
                                                         SkillDefinition::Get(skill).m_name,
                                                         skills.GetLevel(skill)));
    }

    y += 50.f;
    const bool wasClicked = g_theUI->Button(Rect(left, y, 400.f, 48.f), "Play again (Enter)");
    return wasClicked || g_theInput->WasKeyJustPressed(KeyCode::Enter);
}
