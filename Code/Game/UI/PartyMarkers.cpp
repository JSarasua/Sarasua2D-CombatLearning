#include "Game/UI/PartyMarkers.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/String.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/Run/Party.hpp"

//-----------------------------------------------------------------------------------------
void PartyMarkers::Draw(const Party& party) const
{
    if (party.GetSize() < 2) return;

    for (int seat = 0; seat < party.GetSize(); ++seat)
    {
        const PartyMember& member = party.GetMember(seat);
        const Player& player = member.GetPlayer();
        const Rgba8 color = Party::GetColor(seat);
        const Disc2 body = player.GetBody();
        const float barTop = body.center.y - body.radius - GAP_ABOVE_PLAYER;
        const Rect bar(body.center.x - BAR_WIDTH * 0.5f, barTop, BAR_WIDTH, BAR_HEIGHT);

        g_theRenderer->DrawRect(bar, Rgba8(0, 0, 0, 170));
        const float health = ClampZeroToOne(player.GetHealth() / player.GetMaxHealth());
        g_theRenderer->DrawRect(Rect(bar.x, bar.y, bar.w * health, bar.h), color);

        const String tag = member.IsStanding() ? String::Format("P%d", seat + 1) : String::Format("P%d DOWN", seat + 1);
        const Vec2 tagSize = BitmapFont::GetTextDimensions(tag, 1.f);
        g_theRenderer->DrawText(Vec2(body.center.x - tagSize.x * 0.5f, barTop - tagSize.y - 3.f).GetRounded(), tag,
                                member.IsStanding() ? color : Rgba8::WHITE, 1.f);
    }
}
