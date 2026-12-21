#pragma once

#include "Game/Combat/DamageCredit.hpp"

#include <optional>
#include <vector>

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/Vec2.hpp"

class HitTally;
class ImpactEffects;
class MobSwarm;

//-----------------------------------------------------------------------------------------
// The player spinning in place while the button is held. A blade spin strikes everything
// within reach, each mob again every REHIT_SECONDS; a ranged spin instead sends out a
// spiral of shots, one every VOLLEY_SECONDS, for the combat system to launch.
//-----------------------------------------------------------------------------------------
class SpinAttack
{
public:
    struct Shape
    {
        float m_radius = 0.f;
        float m_damage = 0.f;
        float m_knockback = 0.f;
        float m_seconds = 0.f;
        bool m_isRanged = false;
        Rgba8 m_color;
        DamageCredit m_credit;
    };

    SpinAttack(const Shape& shape, const Vec2& center);

    void FollowTo(const Vec2& center);
    void Stop();
    void Update(float seconds, MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    // For a ranged spin: the way the next shot flies, once each time one is due.
    std::optional<Vec2> TakeVolleyDirection();
    bool IsFinished() const;
    const Vec2& GetCenter() const;
    void Render() const;

    static constexpr float REHIT_SECONDS = 0.3f;
    static constexpr float VOLLEY_SECONDS = 0.07f;

private:
    struct RecentHit
    {
        int m_mobId = 0;
        float m_secondsLeft = 0.f;
    };

    void StrikeMobsInReach(MobSwarm& swarm, ImpactEffects& impacts, HitTally& tally);
    bool WasHitRecently(int mobId) const;

    static constexpr float RADIANS_PER_SECOND = 14.f;
    static constexpr float VOLLEY_RADIANS_PER_SECOND = 9.f;

    Shape m_shape;
    Vec2 m_center;
    float m_angleRadians = 0.f;
    float m_secondsLeft = 0.f;
    float m_secondsUntilVolley = 0.f;
    int m_volleysDue = 0;
    std::vector<RecentHit> m_recentHits;
};
