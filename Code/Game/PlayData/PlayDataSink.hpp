#pragma once

#include "Engine/Core/String.hpp"

//-----------------------------------------------------------------------------------------
// Where play reports go. On the desktop each one is saved as a file in a PlayData folder
// beside the game. In the browser each one is sent to the play-data server, if the build
// was given one (PLAY_DATA_URL) and the player has not turned sharing off; otherwise it is
// dropped. Sending never waits: a lost report is better than a stalled game.
//-----------------------------------------------------------------------------------------
class PlayDataSink
{
public:
    void Submit(const String& report);

    void SetSharing(bool isSharing);
    bool IsSharing() const;
    // False when this build has nowhere to send reports.
    static bool CanShare();

private:
    void SaveToFile(const String& report) const;
    void SendToServer(const String& report) const;

    bool m_isSharing = true;
    int m_reportsThisSession = 0;
};
