#include "Game/UI/AbilitySlotStyle.hpp"

//-----------------------------------------------------------------------------------------
Rgba8 AbilitySlotStyle::GetColor(AbilitySlot slot)
{
    switch (slot)
    {
    case AbilitySlot::PrimaryAttack: return Rgba8::FromHex(0xE8E8E8FF);
    case AbilitySlot::SecondaryAttack: return Rgba8::FromHex(0xFF9F43FF);
    case AbilitySlot::Q: return Rgba8::FromHex(0x48DBFBFF);
    case AbilitySlot::E: return Rgba8::FromHex(0x7BED9FFF);
    case AbilitySlot::R: return Rgba8::FromHex(0xD980FAFF);
    case AbilitySlot::Movement: return Rgba8::FromHex(0x4A9CFFFF);
    case AbilitySlot::Count: break;
    }
    return Rgba8::WHITE;
}
