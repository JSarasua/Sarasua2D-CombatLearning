#pragma once

struct InteractionPrompt;

//-----------------------------------------------------------------------------------------
// Drawn in the world at the door or wall itself, so the player keeps their eyes on the fight:
// a ring that fills as the job gets done, the key to hold above it, and a short line saying
// what holding it does.
//-----------------------------------------------------------------------------------------
class InteractionMarker
{
public:
    static void Render(const InteractionPrompt& prompt);

private:
    static void RenderProgressRing(const InteractionPrompt& prompt);
    static void RenderKey(const InteractionPrompt& prompt);
    static void RenderCaption(const InteractionPrompt& prompt);

    static constexpr float RING_RADIUS = 34.f;
    static constexpr float KEY_SIZE = 28.f;
    static constexpr float KEY_TEXT_SCALE = 2.f;
    static constexpr float CAPTION_SCALE = 1.5f;
    static constexpr const char* KEY_NAME = "F";
};
