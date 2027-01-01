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
#if defined(GTA2_PORT_SDL)
#include "pause_menu.hpp"
#include <dinput.h>
bool port_DikHeld(DWORD dik);
void port_TakeFlightMouse(float& dx, float& dy, float& wheel);
#endif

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

bool sChasing, sFreeAim, sFreeCamera;
#if defined(GTA2_PORT_SDL)
CameraPos sFlight;
f32 sYaw, sPitch, sZoom;
WorldRect sOriginalPadded;
Fix16_Point sOriginalScale;
unsigned long long sFlightTime;
#endif
constexpr f32 kTurn = 6.28318530718f;
ChaseView sView;
Camera* sCamera;
Camera* sPopulation;
CameraPos sOriginal;
WorldRect sBounds;
f32 sHeading, sTargetZ;
unsigned long long sLastDraw;

f32 ToF(Fix16 v)
{
    return v.mValue / 16384.0f;
}
} // namespace

bool FreeCamera()
{
    return sFreeCamera;
}

void SetFreeCamera(bool active)
{
    sFreeCamera = active;
    sPopulation = nullptr;
#if defined(GTA2_PORT_SDL)
    sFlightTime = 0;
#endif
}

Camera* PopulationCamera()
{
    return sPopulation;
}

bool InPopulationArea(Sprite* sprite, Fix16 margin)
{
    return sPopulation && sprite && sPopulation->IsSpriteInBounds(sprite, margin);
}

#if defined(GTA2_PORT_SDL)
static void UpdatePopulation()
{
    // Intersect the centre ray with street level. Near the horizon use the
    // lower part of the picture so the focus stays on a nearby street.
    static Camera area;
    const f32 depth = sProj.mZ + 6;
    const f32 forward = depth * sView.sine / fmaxf(sView.cosine, .4f);
    const f32 radius = fminf(7, fmaxf(5, depth * sView.cx / sView.lens));
    const auto centre = [radius](f32 pos) {
        return Fix16(fminf(249 - radius, fmaxf(6 + radius, pos)));
    };
    const Fix16 x = centre(sProj.mX - forward * sView.backX);
    const Fix16 y = centre(sProj.mY - forward * sView.backY);
    const Fix16 r(radius), padded(radius + .75f);
    area.mCurPos.mX = x;
    area.mCurPos.mY = y;
    area.mViewBounds = {x - r, x + r, y - r, y + r};
    area.mPaddedViewBounds = {x - padded, x + padded, y - padded, y + padded};
    sPopulation = &area;
}

static void Fly(Camera& c)
{
    const auto now = port_NowNs();
    f32 mx, my, wheel;
    port_TakeFlightMouse(mx, my, wheel);
    if (!sFlightTime)
    {
        sFlight = c.mCurPos;
        sFlight.mZ = c.ProjectionZ();
        sFlight.mZoom = c.ProjectionZoom();
        sYaw = sPitch = 0;
        sZoom = 1;
    }
    else if (!gGame_0x40->IsPaused() && !PortPauseMenu::IsOpen())
    {
        const f32 dt = fminf((now - sFlightTime) * 1e-9f, 0.1f);
        const f32 turn = dt * kTurn / 4;
        sYaw = remainderf(sYaw + mx * .003f + turn * (port_DikHeld(DIK_L) - port_DikHeld(DIK_J)), kTurn);
        sPitch = fminf(kTurn / 4, fmaxf(0, sPitch - my * .003f + turn * (port_DikHeld(DIK_I) - port_DikHeld(DIK_K))));
        const int zoom = port_DikHeld(DIK_EQUALS) - port_DikHeld(DIK_MINUS);
        sZoom = fminf(4, fmaxf(.35f, sZoom * expf(zoom * dt * 1.5f)));
        if (port_DikHeld(DIK_HOME))
        {
            sYaw = sPitch = 0;
            sZoom = 1;
        }

        const f32 boost = port_DikHeld(DIK_LSHIFT) || port_DikHeld(DIK_RSHIFT) ? 3.6f : 1;
        const f32 step = dt * boost * (10 + ToF(sFlight.mZ) * .65f);
        const int right = (port_DikHeld(DIK_RIGHT) || port_DikHeld(DIK_D)) - (port_DikHeld(DIK_LEFT) || port_DikHeld(DIK_A));
        const int forward = (port_DikHeld(DIK_UP) || port_DikHeld(DIK_W)) - (port_DikHeld(DIK_DOWN) || port_DikHeld(DIK_S));
        const f32 distance = right && forward ? step * .70710678f : step;
        const f32 dx = right * cosf(sYaw) + forward * sinf(sYaw);
        const f32 dy = right * sinf(sYaw) - forward * cosf(sYaw);
        sFlight.mX = Fix16(fminf(255.99f, fmaxf(0, ToF(sFlight.mX) + dx * distance)));
        sFlight.mY = Fix16(fminf(255.99f, fmaxf(0, ToF(sFlight.mY) + dy * distance)));
        const int dz = port_DikHeld(DIK_E) - port_DikHeld(DIK_Q);
        const f32 height = (ToF(sFlight.mZ) + 8) * expf(-wheel * .16f) + dz * step * .65f;
        sFlight.mZ = Fix16(fminf(256, fmaxf(0, height - 8)));
    }
    sFlightTime = now;

    // Only the world draw uses this position. Simulation and the HUD keep the player's camera.
    sCamera = &c;
    sOriginal = c.mCurPos;
    sBounds = c.mViewBounds;
    sOriginalPadded = c.mPaddedViewBounds;
    sOriginalScale = c.mScreenScale;
    c.mCurPos = sFlight;
    c.UpdateBoundaries();
    c.mScreenScale.x = c.mScreenScale.x * Fix16(sZoom);
    c.mScreenScale.y = c.mScreenScale.y * Fix16(sZoom);
}
#endif

bool Chasing()
{
    return sChasing;
}

void SetFreeAim(bool aiming)
{
    sFreeAim = aiming;
}

s32 HeadingOffset()
{
    return static_cast<s32>(roundf(sHeading * (1440 / kTurn))) % 1440 - 720;
}

// Test a unit block in camera space before projecting. The bounding sphere
// includes both the roof and the base, even at grazing angles.
bool FlightBlockVisible(s32 x, s32 y, f32 depth)
{
    const f32 dx = x + .5f - sProj.mX, dy = y + .5f - sProj.mY;
    const f32 back = dx * sView.backX + dy * sView.backY;
    const f32 z = (depth - .5f) * sView.cosine - back * sView.sine;
    const f32 side = dx * sView.backY - dy * sView.backX;
    const f32 vertical = back * sView.cosine + (depth - .5f) * sView.sine;
    return z >= -1 && fabsf(side) <= 1 + (z + 1) * sView.cx / sView.lens &&
           fabsf(vertical) <= 1 + (z + 1) * sView.cy / sView.lens;
}

// Intersect the four screen rays with a horizontal plane. The resulting
// rectangle can be asymmetric and entirely ahead of the eye.
void LayerBounds(f32 depth, s32& left, s32& top, s32& right, s32& bottom)
{
    if (sFreeCamera)
    {
        // The upper rays may point above the horizon. Bound the visible
        // trapezoid by the map diagonal instead of dividing by zero.
        const f32 v = sView.cy / sView.lens;
        const f32 c = sView.cosine, s = sView.sine;
        const f32 nearSlope = (s - v * c) / (c + v * s);
        const f32 first = nearSlope * (nearSlope > 0 ? depth - 1 : depth);
        const f32 last = c > v * s ? fminf(363, depth * (s + v * c) / (c - v * s)) : 363;
        const f32 width = (depth * c + last * s) * sView.cx / sView.lens;
        const auto bounds = [=](f32 pos, f32 back, f32 side, s32& low, s32& high) {
            const f32 extra = fabsf(side) * width + 1;
            low = static_cast<s32>(fmaxf(0, pos - fmaxf(first * back, last * back) - extra));
            high = static_cast<s32>(fminf(255, pos - fminf(first * back, last * back) + extra));
        };
        bounds(sProj.mX, sView.backX, sView.backY, left, right);
        bounds(sProj.mY, sView.backY, sView.backX, top, bottom);
        return;
    }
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

static void ApplyView(Camera& c)
{
    gChaseView = &sView;
    s32 l, t, r, b;
    LayerBounds(sProj.mZ + 8, l, t, r, b);
    s32 l2, t2, r2, b2;
    LayerBounds(sProj.mZ + 1, l2, t2, r2, b2);
    c.mViewBounds = {Fix16(l < l2 ? l : l2), Fix16(r > r2 ? r : r2),
                     Fix16(t < t2 ? t : t2), Fix16(b > b2 ? b : b2)};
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
#if defined(GTA2_PORT_SDL)
        if (sFreeCamera)
            Fly(c);
#endif
        sProj = {ToF(c.mCurPos.mX), ToF(c.mCurPos.mY), ToF(c.ProjectionZ()), ToF(c.mScreenScale.x),
                 static_cast<f32>(c.mScreenPxCenterX), static_cast<f32>(c.mScreenPxCenterY)};
#if defined(GTA2_PORT_SDL)
        if (sFreeCamera)
        {
            sView = {sProj.mCx, sProj.mCy, sProj.mScale, -sinf(sYaw), cosf(sYaw), sinf(sPitch), cosf(sPitch), true};
            UpdatePopulation();
            ApplyView(c);
            c.mPaddedViewBounds = c.mViewBounds;
            return;
        }
#endif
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
        ApplyView(c);
    }
}

void EndWorld()
{
    if (sCamera)
    {
        gChaseView = nullptr;
        sCamera->mCurPos = sOriginal;
        sCamera->mViewBounds = sBounds;
#if defined(GTA2_PORT_SDL)
        if (sFreeCamera)
        {
            sCamera->mPaddedViewBounds = sOriginalPadded;
            sCamera->mScreenScale = sOriginalScale;
        }
#endif
        sCamera = nullptr;
    }
}

void GroundToScreen(f32 x, f32 y, f32 z, f32* pX, f32* pY)
{
    const f32 d = sProj.mZ - z + 8.0f;
    *pX = sProj.mCx + (x - sProj.mX) * sProj.mScale / d;
    *pY = sProj.mCy + (y - sProj.mY) * sProj.mScale / d;
    if ((sChasing || sFreeCamera) && !gChaseView)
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
    if ((sChasing || sFreeCamera) && !gChaseView)
        sView.Unproject(x, y);
    *pX = sProj.mX + (x - sProj.mCx) * d / sProj.mScale;
    *pY = sProj.mY + (y - sProj.mCy) * d / sProj.mScale;
}
} // namespace PortView
