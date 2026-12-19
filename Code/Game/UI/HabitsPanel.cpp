#include "Game/UI/HabitsPanel.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/UI/UISystem.hpp"
#include "Game/Learning/SkillLearning.hpp"
#include "Game/Player/Player.hpp"

//-----------------------------------------------------------------------------------------
void HabitsPanel::Draw(const Player& player) const
{
    constexpr float TEXT_SCALE = 1.f;
    constexpr float LINE_HEIGHT = 14.f;
    const Rect bounds(20.f, 70.f, 540.f, 236.f);
    const UIStyle& style = g_theUI->GetStyle();
    g_theUI->DrawPanel(bounds, style.m_panelColor.WithAlpha(230));

    const ActionRecorder& recorder = player.GetRecorder();
    Vec2 cursor(bounds.x + 12.f, bounds.y + 12.f);

    g_theRenderer->DrawText(cursor, "HABITS                    now   lifetime", style.m_accentColor,
                            TEXT_SCALE);
    for (int index = 0; index < ACTION_KIND_COUNT; ++index)
    {
        cursor.y += LINE_HEIGHT;
        const ActionKind kind = static_cast<ActionKind>(index);
        g_theRenderer->DrawText(cursor,
                                String::Format("%-24s %6.1f %9.1f",
                                               ActionRecorder::GetActionName(kind),
                                               recorder.GetHabitScore(kind),
                                               recorder.GetLifetimeTotal(kind)),
                                style.m_textColor, TEXT_SCALE);
    }

    cursor.y += LINE_HEIGHT * 2.f;
    g_theRenderer->DrawText(cursor, "SKILLS                 habit / needs   chance",
                            style.m_accentColor, TEXT_SCALE);
    for (int index = 0; index < SKILL_COUNT; ++index)
    {
        cursor.y += LINE_HEIGHT;
        const SkillDefinition& skill = SkillDefinition::Get(static_cast<SkillId>(index));
        const float habit = recorder.GetHabitScore(skill.m_learnedFrom);

        String state;
        if (player.GetSkills().Knows(skill.m_id))
        {
            state = String::Format("learned, Lv %d, %d uses", player.GetSkills().GetLevel(skill.m_id),
                                   player.GetSkills().GetUseCount(skill.m_id));
        }
        else if (!SkillLearning::IsLearnable(skill, player.GetSkills()))
        {
            state = "locked";
        }
        else
        {
            state = String::Format("%3d%%", static_cast<int>(
                                                100.f * SkillLearning::GetChanceToLearn(skill, habit)));
        }

        g_theRenderer->DrawText(cursor,
                                String::Format("%-20s %6.1f / %5.1f   %s", skill.m_name, habit,
                                               skill.m_habitScoreToLearn, state.c_str()),
                                style.m_textColor, TEXT_SCALE);
    }

    cursor.y += LINE_HEIGHT * 2.f;
    g_theRenderer->DrawText(
        cursor,
        String::Format("Habits halve every %.0fs of not doing them.",
                       ActionRecorder::HABIT_HALF_LIFE_SECONDS),
        style.m_dimTextColor, TEXT_SCALE);
}
