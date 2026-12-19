#pragma once

class Player;

//-----------------------------------------------------------------------------------------
// A tuning view of the learning system: what the player's habits are right now, and how
// close each skill is to being learned. Toggled with Tab.
//-----------------------------------------------------------------------------------------
class HabitsPanel
{
public:
    void Draw(const Player& player) const;
};
