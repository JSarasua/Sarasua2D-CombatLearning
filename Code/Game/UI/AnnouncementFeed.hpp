#pragma once

#include <vector>

#include "Engine/Core/String.hpp"

//-----------------------------------------------------------------------------------------
// Messages that appear near the top of the screen for a few seconds and fade out.
//-----------------------------------------------------------------------------------------
class AnnouncementFeed
{
public:
    void Add(const String& message);
    void Update(float seconds);
    void Clear();
    void Draw() const;

private:
    struct Announcement
    {
        String m_message;
        float m_remainingSeconds = 0.f;
    };

    static constexpr float SHOWN_SECONDS = 5.f;
    static constexpr float FADE_SECONDS = 1.f;

    std::vector<Announcement> m_announcements;
};
