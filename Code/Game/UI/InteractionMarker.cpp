#include "Game/UI/InteractionMarker.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Game/World/WorldInteractions.hpp"

//-----------------------------------------------------------------------------------------
void InteractionMarker::Render(const InteractionPrompt& prompt)
{
    RenderProgressRing(prompt);
    if (prompt.m_isKeyUseful) RenderKey(prompt);
    RenderCaption(prompt);
}

//-----------------------------------------------------------------------------------------
void InteractionMarker::RenderProgressRing(const InteractionPrompt& prompt)
{
    const Rgba8 color = prompt.m_canProceed ? Rgba8::FromHex(0xE8C547FF) : Rgba8::FromHex(0xC8463CFF);
    g_theRenderer->DrawDiscOutline(Disc2(prompt.m_worldPosition, RING_RADIUS), color.WithAlpha(90), 3.f, 32);
    if (prompt.m_progress <= 0.f) return;

    // The ring fills clockwise from the top.
    constexpr int SEGMENTS = 32;
    const int filled = static_cast<int>(SEGMENTS * ClampZeroToOne(prompt.m_progress));
    for (int index = 0; index < filled; ++index)
    {
        const float from = -TWO_PI * 0.25f + TWO_PI * index / SEGMENTS;
        const float to = -TWO_PI * 0.25f + TWO_PI * (index + 1) / SEGMENTS;
        g_theRenderer->DrawLine(prompt.m_worldPosition + Vec2::MakeFromPolarRadians(from, RING_RADIUS),
                                prompt.m_worldPosition + Vec2::MakeFromPolarRadians(to, RING_RADIUS), color, 5.f);
    }
}

//-----------------------------------------------------------------------------------------
void InteractionMarker::RenderKey(const InteractionPrompt& prompt)
{
    // A keycap sitting on top of the ring.
    const Vec2 center = prompt.m_worldPosition - Vec2(0.f, RING_RADIUS + KEY_SIZE * 0.5f + 8.f);
    const Rect cap(center.x - KEY_SIZE * 0.5f, center.y - KEY_SIZE * 0.5f, KEY_SIZE, KEY_SIZE);
    g_theRenderer->DrawRect(cap.GetTranslated(Vec2(0.f, 3.f)), Rgba8(0, 0, 0, 150));
    g_theRenderer->DrawRect(cap, Rgba8::FromHex(0xE8E2D0FF));
    g_theRenderer->DrawRectOutline(cap, Rgba8::FromHex(0x3A3A3AFF), 2.f);

    const Vec2 textSize = BitmapFont::GetTextDimensions(KEY_NAME, KEY_TEXT_SCALE);
    g_theRenderer->DrawText((center - textSize * 0.5f).GetRounded(), KEY_NAME, Rgba8::FromHex(0x202020FF),
                            KEY_TEXT_SCALE);
}

//-----------------------------------------------------------------------------------------
void InteractionMarker::RenderCaption(const InteractionPrompt& prompt)
{
    const Vec2 size = BitmapFont::GetTextDimensions(prompt.m_text, CAPTION_SCALE);
    const Vec2 topLeft = prompt.m_worldPosition + Vec2(-size.x * 0.5f, RING_RADIUS + 12.f);
    g_theRenderer->DrawRect(Rect(topLeft.x - 6.f, topLeft.y - 4.f, size.x + 12.f, size.y + 8.f), Rgba8(0, 0, 0, 170));
    const Rgba8 color = prompt.m_canProceed ? Rgba8::WHITE : Rgba8::FromHex(0xE07A6AFF);
    g_theRenderer->DrawText(topLeft.GetRounded(), prompt.m_text, color, CAPTION_SCALE);
}
