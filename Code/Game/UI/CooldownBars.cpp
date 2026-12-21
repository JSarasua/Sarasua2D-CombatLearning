#include "Game/UI/CooldownBars.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Player/Player.hpp"
#include "Game/UI/AbilitySlotStyle.hpp"
#include "Game/UI/MomentumStyle.hpp"

//-----------------------------------------------------------------------------------------
void CooldownBars::Draw(const Player& player) const
{
    constexpr AbilitySlot SLOTS[] = {AbilitySlot::SecondaryAttack, AbilitySlot::Q, AbilitySlot::E,
                                     AbilitySlot::R, AbilitySlot::Movement};
    constexpr int SLOT_COUNT = static_cast<int>(sizeof(SLOTS) / sizeof(SLOTS[0]));
    const float rowWidth = BAR_WIDTH * SLOT_COUNT + BAR_GAP * (SLOT_COUNT - 1);
    const Disc2 body = player.GetBody();
    const float left = body.center.x - rowWidth * 0.5f;
    const float top = body.center.y + body.radius + GAP_BELOW_PLAYER;

    for (int index = 0; index < SLOT_COUNT; ++index)
    {
        DrawBar(player, SLOTS[index], left + static_cast<float>(index) * (BAR_WIDTH + BAR_GAP), top);
    }
    if (player.GetCombatStyle() == CombatStyle::Rotation)
    {
        DrawRotation(player, body.center.x, top + BAR_HEIGHT + BAR_GAP);
        if (player.GetRotation().IsMomentumFull())
        {
            const float ringGrowth = 4.f + 6.f * MomentumStyle::GetPulse();
            g_theRenderer->DrawDiscOutline(Disc2(body.center, body.radius + ringGrowth), MomentumStyle::GetFullColor(),
                                           3.f, 32);
        }
    }
}

//-----------------------------------------------------------------------------------------
void CooldownBars::DrawRotation(const Player& player, float centerX, float top) const
{
    const RotationResources& rotation = player.GetRotation();
    const Rgba8 momentumColor = rotation.IsMomentumFull() ? MomentumStyle::GetFullColor()
                                                           : MomentumStyle::GetBuildingColor();
    const int maxMomentum = RotationResources::MAX_MOMENTUM;
    const float rowWidth = PIP_SIZE * maxMomentum + PIP_GAP * (maxMomentum - 1);
    const float left = centerX - rowWidth * 0.5f;
    for (int pip = 0; pip < maxMomentum; ++pip)
    {
        const Rect square(left + static_cast<float>(pip) * (PIP_SIZE + PIP_GAP), top, PIP_SIZE, PIP_SIZE);
        if (pip < rotation.GetMomentum())
        {
            g_theRenderer->DrawRect(square, momentumColor);
        }
        else
        {
            g_theRenderer->DrawRectOutline(square, MomentumStyle::GetEmptyColor(), 1.f);
        }
    }

    if (!rotation.IsFurious()) return;
    const float furyTop = top + PIP_SIZE + PIP_GAP;
    const Rect fury(left, furyTop, rowWidth * rotation.GetFuryFraction(), 3.f);
    g_theRenderer->DrawRect(fury, Rgba8::FromHex(0xFF5A3CFF));
}

//-----------------------------------------------------------------------------------------
void CooldownBars::DrawBar(const Player& player, AbilitySlot slot, float left, float top) const
{
    const Rect bar(left, top, BAR_WIDTH, BAR_HEIGHT);
    const std::optional<SkillId> skill = player.GetLoadout().GetEquipped(slot);
    if (!skill)
    {
        g_theRenderer->DrawRectOutline(bar, Rgba8::FromHex(0xFFFFFF30), 1.f);
        return;
    }

    const Rgba8 color = AbilitySlotStyle::GetColor(slot);
    const SlottedAbilityController& abilities = player.GetSlottedAbilities();
    const float readiness = 1.f - abilities.GetCooldownFraction(*skill);
    g_theRenderer->DrawRect(bar, Rgba8(0, 0, 0, 170));
    if (abilities.IsUsable(*skill, player.GetRotation()))
    {
        g_theRenderer->DrawRect(bar, color);
        return;
    }
    // Off cooldown but waiting on Momentum or an Opportunity.
    if (readiness >= 1.f)
    {
        g_theRenderer->DrawRectOutline(bar, color.WithAlpha(150), 1.f);
        return;
    }
    g_theRenderer->DrawRect(Rect(bar.x, bar.y, bar.w * readiness, bar.h), color.WithAlpha(110));
}
