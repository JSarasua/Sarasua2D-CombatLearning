#include "Game/Player/ArcaneShield.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Renderer/Renderer.hpp"

//-----------------------------------------------------------------------------------------
void ArcaneShield::Raise(float amount, float seconds)
{
    m_amountLeft = amount;
    m_fullAmount = amount;
    m_secondsLeft = seconds;
}

//-----------------------------------------------------------------------------------------
void ArcaneShield::Tick(float seconds)
{
    m_secondsLeft = Max(0.f, m_secondsLeft - seconds);
    if (m_secondsLeft <= 0.f) m_amountLeft = 0.f;
}

//-----------------------------------------------------------------------------------------
float ArcaneShield::Absorb(float damage)
{
    if (!IsUp()) return 0.f;
    const float absorbed = Min(damage, m_amountLeft);
    m_amountLeft -= absorbed;
    return absorbed;
}

//-----------------------------------------------------------------------------------------
bool ArcaneShield::IsUp() const
{
    return m_amountLeft > 0.f && m_secondsLeft > 0.f;
}

//-----------------------------------------------------------------------------------------
void ArcaneShield::Render(const Disc2& body) const
{
    if (!IsUp()) return;
    const float strength = m_amountLeft / m_fullAmount;
    const Rgba8 color = Rgba8::FromHex(0x8FB8FFFF);
    const Disc2 bubble(body.center, body.radius + 10.f);
    g_theRenderer->DrawDisc(bubble, color.WithAlpha(static_cast<unsigned char>(25.f + 45.f * strength)), 32);
    g_theRenderer->DrawDiscOutline(bubble, color.WithAlpha(static_cast<unsigned char>(90.f + 140.f * strength)),
                                   2.f + 3.f * strength, 32);
}
