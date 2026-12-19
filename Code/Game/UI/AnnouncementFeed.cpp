#include "Game/UI/AnnouncementFeed.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Window/Window.hpp"

//-----------------------------------------------------------------------------------------
void AnnouncementFeed::Add(const String& message)
{
    m_announcements.push_back(Announcement{message, SHOWN_SECONDS});
}

//-----------------------------------------------------------------------------------------
void AnnouncementFeed::Update(float seconds)
{
    for (Announcement& announcement : m_announcements)
    {
        announcement.m_remainingSeconds -= seconds;
    }
    std::erase_if(m_announcements, [](const Announcement& announcement) {
        return announcement.m_remainingSeconds <= 0.f;
    });
}

//-----------------------------------------------------------------------------------------
void AnnouncementFeed::Clear()
{
    m_announcements.clear();
}

//-----------------------------------------------------------------------------------------
void AnnouncementFeed::Draw() const
{
    constexpr float TEXT_SCALE = 2.f;
    constexpr float LINE_HEIGHT = 30.f;
    const float screenWidth = g_theWindow->GetDimensions().x;
    float y = 90.f;

    for (const Announcement& announcement : m_announcements)
    {
        const float fade = ClampZeroToOne(announcement.m_remainingSeconds / FADE_SECONDS);
        const unsigned char alpha = static_cast<unsigned char>(255.f * fade);
        const Vec2 size = BitmapFont::GetTextDimensions(announcement.m_message, TEXT_SCALE);
        const Vec2 position = Vec2((screenWidth - size.x) * 0.5f, y).GetRounded();

        g_theRenderer->DrawRect(Rect(position.x - 10.f, position.y - 6.f, size.x + 20.f,
                                     size.y + 12.f),
                                Rgba8(0, 0, 0, static_cast<unsigned char>(160.f * fade)));
        g_theRenderer->DrawText(position, announcement.m_message, Rgba8::YELLOW.WithAlpha(alpha),
                                TEXT_SCALE);
        y += LINE_HEIGHT;
    }
}
