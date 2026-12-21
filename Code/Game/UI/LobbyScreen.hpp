#pragma once

class OnlineSession;

//-----------------------------------------------------------------------------------------
// The online waiting room: the room code to tell friends, who is in and with which weapon,
// your own weapon (click or number key), and for the host the mode (M), the combat style
// (C) and Start (Enter). Leaving is Esc, through the game.
//-----------------------------------------------------------------------------------------
class LobbyScreen
{
public:
    void Show(OnlineSession& session) const;

private:
    void ShowPlayers(const OnlineSession& session, float left, float top) const;
    void ShowWeaponChoice(OnlineSession& session, float left, float top) const;
    void ShowHostChoices(OnlineSession& session, float left, float top) const;
};
