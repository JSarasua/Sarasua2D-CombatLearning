#include "Game/Rendering/GameCamera.hpp"

#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Window/Window.hpp"

//-----------------------------------------------------------------------------------------
void GameCamera::Follow(const Vec2& target)
{
    m_center = target;
}

//-----------------------------------------------------------------------------------------
void GameCamera::BeginWorldDrawing() const
{
    g_theRenderer->SetCamera(m_center, ZOOM);
}

//-----------------------------------------------------------------------------------------
void GameCamera::EndWorldDrawing() const
{
    g_theRenderer->ResetCamera();
}

//-----------------------------------------------------------------------------------------
Vec2 GameCamera::ScreenToWorld(const Vec2& screenPosition) const
{
    const Vec2 screenCenter = g_theWindow->GetDimensions() * 0.5f;
    return m_center + (screenPosition - screenCenter) / ZOOM;
}

//-----------------------------------------------------------------------------------------
Rect GameCamera::GetVisibleWorldBounds() const
{
    return Rect::FromCenterAndSize(m_center, g_theWindow->GetDimensions() / ZOOM);
}
