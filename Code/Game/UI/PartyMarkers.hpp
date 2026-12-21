#pragma once

class Party;

//-----------------------------------------------------------------------------------------
// With more than one player on screen: each one's tag and health bar over their head, in
// their seat's colour, and "DOWN" over anyone waiting to be revived. Drawn in the world.
//-----------------------------------------------------------------------------------------
class PartyMarkers
{
public:
    void Draw(const Party& party) const;

private:
    static constexpr float BAR_WIDTH = 40.f;
    static constexpr float BAR_HEIGHT = 5.f;
    static constexpr float GAP_ABOVE_PLAYER = 16.f;
};
