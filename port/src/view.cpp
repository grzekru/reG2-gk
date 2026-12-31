#include "view.hpp"
#include "settings.hpp"
#include "Camera.hpp"
#include "Game.hpp"
#include "Player.hpp"
#include "Ped.hpp"
#include "sprite.hpp"
#include "winmain.hpp"
#include "../renderer/chase_view.hpp"
#include <math.h>

unsigned long long port_NowNs();

namespace PortView
{
namespace
{
// The drawn camera, as Camera::ProjectWorldToScreen_4B90E0 uses it.
struct Projection
{
    f32 mX, mY, mZ, mScale, mCx, mCy;
} sProj = {0, 0, 0, 1, 320, 240};

bool sChasing, sFreeAim;
constexpr f32 kTurn = 6.28318530718f;
ChaseView sView;
Camera* sCamera;
CameraPos sOriginal;
WorldRect sBounds;
f32 sHeading, sTargetZ;
unsigned long long sLastDraw;

f32 ToF(Fix16 v)
{
    return v.mValue / 16384.0f;
}
} // namespace

bool Chasing()
{
    return sChasing;
}

void SetFreeAim(bool aiming)
{
    sFreeAim = aiming;
}

static s32 HeadingOffset()
{
    return static_cast<s32>(roundf(sHeading * (1440 / kTurn))) % 1440 - 720;
}

// Intersect the four screen rays with a horizontal plane. The resulting
// rectangle can be asymmetric and entirely ahead of the eye.
void LayerBounds(f32 depth, s32& left, s32& top, s32& right, s32& bottom)
{
    left = top = 256;
    right = bottom = -1;
    for (int i = 0; i < 4; ++i)
    {
        f32 x = (i & 1) ? 2 * sView.cx : 0;
        f32 y = (i & 2) ? 2 * sView.cy : 0;
        sView.Unproject(x, y);
        const s32 bx = static_cast<s32>(floorf(sProj.mX + (x - sView.cx) * depth / sView.lens));
        const s32 by = static_cast<s32>(floorf(sProj.mY + (y - sView.cy) * depth / sView.lens));
        if (bx - 1 < left) left = bx - 1;
        if (by - 1 < top) top = by - 1;
        if (bx + 1 > right) right = bx + 1;
        if (by + 1 > bottom) bottom = by + 1;
    }
}

void BeginDraw()
{
    // The drawn player's camera, in a network game too: only drawing reads it there (the twin stick that also does is off)
    Player* pPlayer = gGame_0x40 ? gGame_0x40->mDrawPlayer : NULL;
    const bool continuing = sChasing;
    sChasing = false;
    if (pPlayer)
    {
        Camera& c = pPlayer->mViewCamera;
        sProj = {ToF(c.mCurPos.mX), ToF(c.mCurPos.mY), ToF(c.ProjectionZ()), ToF(c.mScreenScale.x),
                 static_cast<f32>(c.mScreenPxCenterX), static_cast<f32>(c.mScreenPxCenterY)};
        Ped* ped = pPlayer->mPlayerPed;
        if (!PortSettings::ChaseCamera() || bStartNetworkGame || PortReplaying() || gPortScriptView || !ped ||
            c.GetFollowedPed() != ped || (!ped->get_car() && !ped->mGameObject) || sProj.mScale <= 0)
            return;
        Sprite* target = ped->GetSprite();
        if (!target)
            return;

        // Follow the facing direction even when reversing. Smooth the shortest
        // arc across north, including the handover between ped and car.
        const f32 heading = target->mRotation.rValue * (kTurn / 1440);
        const auto now = port_NowNs();
        const f32 dt = (now - sLastDraw) * 1e-9f;
        sLastDraw = now;
        if (!continuing || dt > 0.5f)
            sHeading = heading;
        else if (ped->get_car() || !sFreeAim)
        {
            // Keep the frame of reference fixed when aiming independently.
            const f32 delta = remainderf(heading - sHeading, kTurn);
            sHeading = remainderf(sHeading + delta * (1 - expf(-12 * dt)), kTurn);
        }

        sView = {sProj.mCx, sProj.mCy, sProj.mScale, -sinf(sHeading), -cosf(sHeading), 0, 1};
        // Place the subject below centre, retaining camera height and speed zoom.
        sTargetZ = ToF(target->mZpos);
        const f32 depth = sProj.mZ + 8 - sTargetZ;
        const f32 offset = 0.32f * sView.cy / sView.lens;
        const f32 tilt = kTurn * (PortSettings::CameraTilt() / 360.0f);
        const f32 centreAngle = fminf(atanf(offset), tilt);
        // Bridges and roofs may obscure the target, but never change the selected pitch.
        sView.sine = sinf(tilt);
        sView.cosine = cosf(tilt);
        const f32 setback = depth * tanf(tilt - centreAngle);
        sCamera = &c;
        sOriginal = c.mCurPos;
        sBounds = c.mViewBounds;
        c.mCurPos.mX = Fix16(ToF(target->mXy.x) + setback * sView.backX);
        c.mCurPos.mY = Fix16(ToF(target->mXy.y) + setback * sView.backY);
        sProj.mX = ToF(c.mCurPos.mX);
        sProj.mY = ToF(c.mCurPos.mY);
        sChasing = true;
        gChaseView = &sView;
        s32 l, t, r, b;
        LayerBounds(sProj.mZ + 8, l, t, r, b);
        s32 l2, t2, r2, b2;
        LayerBounds(sProj.mZ + 1, l2, t2, r2, b2);
        c.mViewBounds = {Fix16(l < l2 ? l : l2), Fix16(r > r2 ? r : r2),
                         Fix16(t < t2 ? t : t2), Fix16(b > b2 ? b : b2)};
    }
}

void EndWorld()
{
    if (sCamera)
    {
        gChaseView = nullptr;
        sCamera->mCurPos = sOriginal;
        sCamera->mViewBounds = sBounds;
        sCamera = nullptr;
    }
}

void GroundToScreen(f32 x, f32 y, f32 z, f32* pX, f32* pY)
{
    const f32 d = sProj.mZ - z + 8.0f;
    *pX = sProj.mCx + (x - sProj.mX) * sProj.mScale / d;
    *pY = sProj.mCy + (y - sProj.mY) * sProj.mScale / d;
    if (sChasing && !gChaseView)
        sView.Project(*pX, *pY);
}

void TransformMarker(Fix16& x, Fix16& y, Ang16& rotation)
{
    // HUD markers are already projected in the unrotated camera by the game step.
    const f32 scale = (sProj.mZ + 8 - sTargetZ) / sProj.mScale;
    const f32 wx = ToF(sOriginal.mX) + (ToF(x) - sProj.mCx) * scale;
    const f32 wy = ToF(sOriginal.mY) + (ToF(y) - sProj.mCy) * scale;
    f32 sx, sy;
    GroundToScreen(wx, wy, sTargetZ, &sx, &sy);
    x = Fix16(sx);
    y = Fix16(sy);
    rotation.rValue -= HeadingOffset();
    rotation.Normalize();
}

void ScreenToGround(f32 x, f32 y, f32 z, f32* pX, f32* pY)
{
    const f32 d = sProj.mZ - z + 8.0f;
    if (sChasing && !gChaseView)
        sView.Unproject(x, y);
    *pX = sProj.mX + (x - sProj.mCx) * d / sProj.mScale;
    *pY = sProj.mY + (y - sProj.mCy) * d / sProj.mScale;
}
} // namespace PortView
