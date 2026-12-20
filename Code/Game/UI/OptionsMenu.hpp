#pragma once

#include <optional>

enum class OptionsChoice
{
    Resume,
    ReturnToTitle,
    QuitGame,
    ToggleSharing,
};

class PlayDataSink;

//-----------------------------------------------------------------------------------------
// The menu Esc opens when no other menu is up. It holds what used to be bare keys that
// were too easy to hit by accident, like quitting.
//-----------------------------------------------------------------------------------------
class OptionsMenu
{
public:
    // Draws the menu and returns the player's choice, if they made one this frame.
    std::optional<OptionsChoice> Show(bool isRunInProgress, const PlayDataSink& playData) const;

    // A browser tab cannot close itself, so there is nothing to quit to there.
    static bool CanQuitGame();
};
