// The minimap in the HUD's bottom left corner in one of its skins, the MAP waypoint's arrow by the player, and the drawing
// both maps share.
#include "minimap.hpp"
#include "minimap_internal.hpp"
#include "gps.hpp"
#include "view.hpp"
#include "Hud.hpp"
#include "Camera.hpp"
#include "Car.hpp"
#include "CarInfoTable.hpp"
#include "traffic_models.hpp"
#include "Char_Pool.hpp"
#include "Draw.hpp"
#include "Frontend.hpp"
#include "Game.hpp"
#include "Ped.hpp"
#include "Player.hpp"
#include "enums.hpp"
#include "settings.hpp"
#if defined(GTA2_PORT_SDL)
#include "TextTable.hpp"
#include "mission_hints.hpp"
#include "../compat/src/recording.hpp"
#include <SDL3/SDL_stdinc.h>
#include <cstdio>
#include "Gang.hpp"
#include "ObjectDefinitions.hpp"
#include "ScriptManager.hpp"
#include "explored.hpp"
#include "hud_screen.hpp"
#include "player_looks.hpp"
#include "gtx_0x106C.hpp"
#include "sprite.hpp"
#include "winmain.hpp"
#if defined(__ANDROID__)
#include "touch_controls.hpp"
#endif
#include <math.h>
#include <string.h>
#include <vector>

EXTERN_GLOBAL(u16, gBriefFont);
#endif

namespace PortMinimap
{
#if defined(GTA2_PORT_SDL)
namespace
{
const f32 kPi = 3.14159265f;

static_assert(kNumSlots * 2 <= 64, "port_DrawMinimap's textures (gbh_api.cpp kNumMinimapTextures)");

// A skin: a frame round the map (port/docs/minimap/assets/frames, tools/make_frames.py), in HUD pixels at 1x.
struct Skin
{
    Slot mFrame, mGlass; // drawn over the map, the glass first (kNumSlots for none)
    f32 mW, mH;
    f32 mInset; // the map's hole: the frame less this on each side
    bool mRound; // the map a disc in the hole
    // Lamps lit over the frame while the player is in a gang's territory: its colour, and red while the gang hates the
    // player or else green. Their top left in the frame; kNumSlots for none.
    Slot mGangLamp, mHostileLamp;
    f32 mGangLampAt[2], mHostileLampAt[2];
    // A plain column of the frame and glass, repeated to draw them wider than they are; 0 for a skin kept to its shape.
    f32 mStretchX;
};
// In the order of the setting's names (settings.cpp kMinimapSkins).
const Skin kSkins[] = {
    // J, the police scanner (tools/designs.py police_scanner2 at 100x100).
    // Its own glass gives way to the old monitor's (minimap_look.cpp).
    {kScannerFrameSlot, kNumSlots, 100.0f, 100.0f, 13.0f, false, kScannerLampGangSlot, kScannerLampHostileSlot,
     {40.0f, 2.0f}, {89.0f, 4.0f}, 77.0f},
    // K, a plain black round radar after GTA3's (tools/designs.py radar_ring at 88x88).
    {kRadarFrameSlot, kNumSlots, 88.0f, 88.0f, 3.0f, true, kNumSlots, kNumSlots, {0, 0}, {0, 0}, 0.0f},
};
const f32 kMargin = 6.0f;
const f32 kGangIconSize = 8.0f;
// A gang that hates the player: its respect at most this.
const s32 kHostileRespect = -20;

// Blocks across the map: as many on foot, more in the same ratio as the game's view widens when its camera rises
// with speed.
const f32 kMinBlocksAcross = 24.0f;
const f32 kMaxBlocksAcross = 48.0f;
const f32 kRestHeight = 7.0f;

f32 BlocksAcross(const Sprite* pSprite)
{
    // The game's view is as wide as the camera's height above the player plus 8 (Camera::IsSpriteInView), 7 at rest.
    const f32 height = ToF(gViewCamera->mCurPos.mZ) - ToF(pSprite->mZpos) + 8.0f;
    return fminf(fmaxf(kMinBlocksAcross * height / kRestHeight, kMinBlocksAcross), kMaxBlocksAcross);
}


// A frame's see-through gaps (frame J's vents and the strip beside them) filled with its dark brown, once, so the game
// no longer shows through: texels outside the map's hole (inset texels at 1x) with the frame on both sides of them in
// their row or in their column. Rounded corners keep their outside.
void SealFrame(Slot slot, f32 inset)
{
    static bool sSealed[kNumSlots];
    if (sSealed[slot])
    {
        return;
    }
    sSealed[slot] = true;
    for (s32 s = 0; s < 2; s++)
    {
        Picture& p = sPictures[slot][s];
        const s32 w = p.mWidth, h = p.mHeight, hole = static_cast<s32>(inset * (s + 1) + 0.5f);
        const auto solid = [&](s32 x, s32 y) { return (p.mPixels[static_cast<size_t>(y) * w + x] >> 24) >= 128; };
        std::vector<s32> rowFirst(h, w), rowLast(h, -1), colFirst(w, h), colLast(w, -1);
        for (s32 y = 0; y < h; y++)
        {
            for (s32 x = 0; x < w; x++)
            {
                if (solid(x, y))
                {
                    rowFirst[y] = rowFirst[y] < x ? rowFirst[y] : x;
                    rowLast[y] = x;
                    colFirst[x] = colFirst[x] < y ? colFirst[x] : y;
                    colLast[x] = y;
                }
            }
        }
        for (s32 y = 0; y < h; y++)
        {
            for (s32 x = 0; x < w; x++)
            {
                const bool inHole = x >= hole && x < w - hole && y >= hole && y < h - hole;
                const bool enclosed = (x > rowFirst[y] && x < rowLast[y]) || (y > colFirst[x] && y < colLast[x]);
                if (!inHole && enclosed && !solid(x, y))
                {
                    p.mPixels[static_cast<size_t>(y) * w + x] = Rgba(0.1f, 0.07f, 0.05f, 1.0f);
                }
            }
        }
        p.mVersion++;
    }
}

// Pins up to this many times the map's half size away show at its edge.
const f32 kPinLeadOut = 2.0f;

// A target this far above or below the player (blocks) shows as a triangle pointing that way.
const f32 kLevelTolerance = 0.5f;

// Screen pixels per texel of the view's pictures: the 2x ones drawn at half size.
f32 TexelSize(const View& v)
{
    return v.mUi / (v.mScale + 1);
}

// Each gang's icon inside the map's edge, as GTA3's radar keeps its blips, the way the game's gang arrows lead: toward
// its information phone, above the phone once it is on the map. A gang without one: toward the nearest part of its
// territory. None while the player is in its territory. Icons that would overlap turn along the edge, away from each
// other.
void DrawTurfs(const View& v)
{
    const f32 inset = (kGangIconSize / 2 + 1.5f) * v.mUi, step = (kGangIconSize + 1.0f) * v.mUi;
    const f32 turn = step / ((v.mHole[2] - v.mHole[0]) / 2 - inset);
    f32 placed[16][2];
    s32 numPlaced = 0;
    for (const Gang* pGang : sGangs)
    {
        // The nearest point of all its zones.
        f32 bestX = 0, bestY = 0, best = 1e9f;
        for (const Turf& other : sTurfs)
        {
            if (other.mGang != pGang)
            {
                continue;
            }
            const f32 nx = fminf(fmaxf(v.mPlayerX, other.mRect[0]), other.mRect[2]);
            const f32 ny = fminf(fmaxf(v.mPlayerY, other.mRect[1]), other.mRect[3]);
            const f32 d = (nx - v.mPlayerX) * (nx - v.mPlayerX) + (ny - v.mPlayerY) * (ny - v.mPlayerY);
            if (d < best)
            {
                best = d;
                bestX = nx;
                bestY = ny;
            }
        }
        if (best < 0.01f)
        {
            continue;
        }
        const bool phone = pGang->mInfoPhoneX.mValue || pGang->mInfoPhoneY.mValue;
        if (phone)
        {
            bestX = ToF(pGang->mInfoPhoneX);
            bestY = ToF(pGang->mInfoPhoneY);
        }
        f32 x, y, out;
        if (phone && ToScreen(v, bestX, bestY, 0.0f, 0.85f, &x, &y, &out))
        {
            // The phone in view: the icon just above it, which says whose it is.
            DrawGangIcon(v, pGang->mArrowColour, x, y - 9.0f * v.mUi, kGangIconSize);
            continue;
        }
        f32 angle = atan2f(bestY - v.mPlayerY, bestX - v.mPlayerX);
        for (s32 tries = 0;; tries++)
        {
            // A point far out that way, held at the edge.
            ToScreen(v, v.mPlayerX + 1e4f * cosf(angle), v.mPlayerY + 1e4f * sinf(angle), inset, 1e9f, &x, &y, &out);
            s32 hit = -1;
            for (s32 i = 0; i < numPlaced && hit < 0; i++)
            {
                hit = fabsf(placed[i][0] - x) < step && fabsf(placed[i][1] - y) < step ? i : -1;
            }
            if (hit < 0 || tries == 4)
            {
                break;
            }
            const f32 away = remainderf(angle - atan2f(placed[hit][1] - v.mCentreY, placed[hit][0] - v.mCentreX), 2 * kPi);
            angle += away < 0 ? -turn : turn;
        }
        if (numPlaced < 16)
        {
            placed[numPlaced][0] = x;
            placed[numPlaced][1] = y;
            numPlaced++;
        }
        DrawGangIcon(v, pGang->mArrowColour, x, y, kGangIconSize);
    }
}

// The skin's lamps while the player is in a gang's territory (Player::get_gang_curr_location), as the respect meters
// show that gang: lit in its colour at full brightness, and red while it hates the player, else green.
void DrawLamps(const View& v, const Skin& skin, f32 frameLeft, f32 frameTop, f32 width)
{
    const Player* pPlayer = gGame_0x40 ? gGame_0x40->mLocalPlayer : NULL;
    const Gang* pGang = pPlayer ? pPlayer->get_gang_curr_location() : NULL;
    f32 rgb[3];
    if (skin.mGangLamp == kNumSlots || !pGang || !GangColour(pGang->mArrowColour, rgb))
    {
        return;
    }
    const f32 high = fmaxf(rgb[0], fmaxf(rgb[1], rgb[2]));
    const bool hostile = static_cast<s8>(pGang->GetRespectForPlayer(pPlayer->get_idx())) <= kHostileRespect;
    const struct
    {
        Slot mSlot;
        const f32* mAt;
        u32 mRgba;
    } lamps[2] = {
        {skin.mGangLamp, skin.mGangLampAt, Rgba(rgb[0] / high, rgb[1] / high, rgb[2] / high, v.mAlpha)},
        {skin.mHostileLamp, skin.mHostileLampAt, hostile ? Rgba(1.0f, 0.2f, 0.12f, v.mAlpha) : Rgba(0.3f, 1.0f, 0.25f, v.mAlpha)},
    };
    for (const auto& lamp : lamps)
    {
        const Picture& p = sPictures[lamp.mSlot][v.mScale];
        const f32 k = TexelSize(v);
        const f32 x = lamp.mAt[0] + (skin.mStretchX && lamp.mAt[0] > skin.mStretchX ? width - skin.mW : 0.0f);
        DrawIcon(v, lamp.mSlot, frameLeft + x * v.mUi + p.mWidth * k / 2, frameTop + lamp.mAt[1] * v.mUi + p.mHeight * k / 2, lamp.mRgba);
    }
}
// The skin's frame or glass, width HUD pixels wide from (left, top): its column at mStretchX repeated where wider.
void DrawFrame(const View& v, const Skin& skin, Slot slot, f32 left, f32 top, f32 width)
{
    const Picture& p = sPictures[slot][v.mScale];
    if (!p.mWidth)
    {
        return;
    }
    if (width <= skin.mW)
    {
        DrawIcon(v, slot, left + skin.mW / 2 * v.mUi, top + skin.mH / 2 * v.mUi, Rgba(1, 1, 1, v.mAlpha));
        return;
    }
    const f32 bottom = top + skin.mH * v.mUi, extra = (width - skin.mW) * v.mUi;
    const f32 cut = skin.mStretchX * v.mUi, cutU = skin.mStretchX / skin.mW, colU = (floorf(skin.mStretchX * p.mWidth / skin.mW) + 0.5f) / p.mWidth;
    // Left of the column, the column stretched, and the rest moved right.
    const f32 parts[3][4] = {{left, left + cut, 0.0f, cutU},
                             {left + cut, left + cut + extra, colU, colU},
                             {left + cut + extra, left + width * v.mUi, cutU, 1.0f}};
    const u32 white = Rgba(1, 1, 1, v.mAlpha);
    f32 xyuv[3 * 24];
    u32 colours[3 * 6];
    s32 n = 0;
    for (const auto& q : parts)
    {
        if (q[1] <= q[0])
        {
            continue;
        }
        const f32 quad[24] = {q[0], top, q[2], 0, q[1], top, q[3], 0, q[1], bottom, q[3], 1,
                              q[0], top, q[2], 0, q[1], bottom, q[3], 1, q[0], bottom, q[2], 1};
        memcpy(&xyuv[n * 4], quad, sizeof(quad));
        for (s32 i = 0; i < 6; i++)
        {
            colours[n + i] = white;
        }
        n += 6;
    }
    DrawPicture(slot, v.mScale, xyuv, colours, n);
}
} // namespace

View IconView(f32 ui)
{
    View v = {};
    v.mUi = ui;
    v.mScale = ui >= 1.5f ? 1 : 0;
    v.mAlpha = 1.0f;
    return v;
}

void DrawRect(f32 left, f32 top, f32 right, f32 bottom, u32 rgba)
{
    const f32 xyuv[24] = {left, top, 0, 0, right, top, 0, 0, right, bottom, 0, 0, left, top, 0, 0, right, bottom, 0, 0, left, bottom, 0, 0};
    const u32 colours[6] = {rgba, rgba, rgba, rgba, rgba, rgba};
    port_DrawMinimap(-1, 0, 0, NULL, 0, xyuv, colours, 6);
}

void DrawPicture(Slot slot, s32 scale, const f32* pXyuv, const u32* pColours, s32 count)
{
    const Picture& p = sPictures[slot][scale];
    port_DrawMinimap(slot * 2 + scale, p.mWidth, p.mHeight, p.mPixels.data(), p.mVersion, pXyuv, pColours, count);
}

void DrawIcon(const View& v, Slot slot, f32 x, f32 y, u32 rgba, f32 size)
{
    DrawTurned(slot, v.mScale, x, y, TexelSize(v) * size, 0.0f, rgba);
}

void DrawTurned(Slot slot, s32 scale, f32 x, f32 y, f32 k, f32 angle, u32 rgba)
{
    const Picture& p = sPictures[slot][scale];
    if (!p.mWidth)
    {
        return;
    }
    const f32 hw = p.mWidth * k / 2, hh = p.mHeight * k / 2;
    const f32 s = sinf(angle), c = cosf(angle);
    const f32 corners[4][4] = {{-hw, -hh, 0, 0}, {hw, -hh, 1, 0}, {hw, hh, 1, 1}, {-hw, hh, 0, 1}};
    f32 pts[4][4];
    for (s32 i = 0; i < 4; i++)
    {
        const f32 cx = corners[i][0], cy = corners[i][1];
        pts[i][0] = x + cx * c + cy * s;
        pts[i][1] = y - cx * s + cy * c;
        pts[i][2] = corners[i][2];
        pts[i][3] = corners[i][3];
    }
    const s32 order[6] = {0, 1, 2, 0, 2, 3};
    f32 xyuv[24];
    u32 colours[6];
    for (s32 i = 0; i < 6; i++)
    {
        memcpy(&xyuv[i * 4], pts[order[i]], sizeof(pts[0]));
        colours[i] = rgba;
    }
    DrawPicture(slot, scale, xyuv, colours, 6);
}

void DrawTriangle(f32 x, f32 y, f32 size, bool up, u32 rgba)
{
    const f32 dir = up ? -1.0f : 1.0f;
    const f32 xyuv[12] = {x - size, y - dir * size * 0.6f, 0, 0, x + size, y - dir * size * 0.6f, 0, 0, x, y + dir * size * 0.8f, 0, 0};
    const u32 colours[3] = {rgba, rgba, rgba};
    port_DrawMinimap(-1, 0, 0, NULL, 0, xyuv, colours, 3);
}

bool ToScreen(const View& v, f32 wx, f32 wy, f32 inset, f32 maxOut, f32* pX, f32* pY, f32* pOut)
{
    const f32 halfW = (v.mHole[2] - v.mHole[0]) / 2 - inset;
    const f32 halfH = (v.mHole[3] - v.mHole[1]) / 2 - inset;
    const f32 dx = (wx - v.mPlayerX) * v.mPixelsPerBlock;
    const f32 dy = (wy - v.mPlayerY) * v.mPixelsPerBlock;
    const f32 out = v.mRound ? sqrtf(dx * dx / (halfW * halfW) + dy * dy / (halfH * halfH)) : fmaxf(fabsf(dx) / halfW, fabsf(dy) / halfH);
    *pOut = out;
    if (out > maxOut)
    {
        return false;
    }
    const f32 k = out > 1.0f ? 1.0f / out : 1.0f;
    f32 lx = dx * k, ly = dy * k;
    Lens(v, &lx, &ly);
    *pX = v.mCentreX + lx;
    *pY = v.mCentreY + ly;
    return true;
}

f32 EdgeAlpha(f32 out)
{
    return out <= 1.0f ? 1.0f : (out >= 5.0f ? 0.5f : 1.0f - 0.5f * (out - 1.0f) / 4.0f);
}

void DrawMap(const View& v, bool styled)
{
    const f32* h = v.mHole;
    const f32 ppb = v.mPixelsPerBlock;
    const auto u = [&](f32 sx) { return (v.mPlayerX + (sx - v.mCentreX) / ppb) / kMapBlocks; };
    const auto w = [&](f32 sy) { return (v.mPlayerY + (sy - v.mCentreY) / ppb) / kMapBlocks; };
    const f32 left = fmaxf(h[0], v.mCentreX - v.mPlayerX * ppb);
    const f32 top = fmaxf(h[1], v.mCentreY - v.mPlayerY * ppb);
    const f32 right = fminf(h[2], v.mCentreX + (kMapBlocks - v.mPlayerX) * ppb);
    const f32 bottom = fminf(h[3], v.mCentreY + (kMapBlocks - v.mPlayerY) * ppb);
    const Slot slot = styled ? kStyledSlot : kMapSlot;
    const u32 empty = Rgba(0.04f, 0.06f, 0.08f, v.mAlpha), white = Rgba(1, 1, 1, v.mAlpha);
    if (v.mRound)
    {
        // A fan round the disc, a little past the hole to slide under the frame's ring; off the map's edge the empty
        // map's colour, the map clipped to its own edge.
        const s32 kSides = 48;
        const f32 radius = (h[2] - h[0]) / 2 + 0.5f * v.mUi;
        f32 xyuv[kSides * 12];
        u32 colours[kSides * 3];
        for (s32 i = 0; i < kSides; i++)
        {
            const f32 a0 = 2 * kPi * i / kSides, a1 = 2 * kPi * (i + 1) / kSides;
            const f32 pts[3][2] = {{v.mCentreX, v.mCentreY},
                                   {v.mCentreX + radius * cosf(a0), v.mCentreY + radius * sinf(a0)},
                                   {v.mCentreX + radius * cosf(a1), v.mCentreY + radius * sinf(a1)}};
            for (s32 k = 0; k < 3; k++)
            {
                f32* p = &xyuv[(i * 3 + k) * 4];
                p[0] = pts[k][0];
                p[1] = pts[k][1];
                p[2] = u(pts[k][0]);
                p[3] = w(pts[k][1]);
            }
        }
        for (u32& c : colours)
        {
            c = empty;
        }
        port_DrawMinimap(-1, 0, 0, NULL, 0, xyuv, colours, kSides * 3);
        if (right > left && bottom > top)
        {
            for (u32& c : colours)
            {
                c = white;
            }
            const f32 clip[4] = {left, top, right, bottom};
            port_ClipMinimap(clip);
            DrawPicture(slot, 0, xyuv, colours, kSides * 3);
            port_ClipMinimap(h);
        }
        return;
    }
    // Off the map's edge: the empty map's colour.
    DrawRect(h[0], h[1], h[2], h[3], empty);
    if (right <= left || bottom <= top)
    {
        return;
    }
    const f32 xyuv[24] = {left, top, u(left), w(top), right, top, u(right), w(top), right, bottom, u(right), w(bottom),
                          left, top, u(left), w(top), right, bottom, u(right), w(bottom), left, bottom, u(left), w(bottom)};
    const u32 colours[6] = {white, white, white, white, white, white};
    DrawPicture(slot, 0, xyuv, colours, 6);
}

// A sprite of the player's style as the HUD draws them (DrawFigure), see-through below alpha 1 (CalcQuadFlags' mode 1,
// 31 steps).
static void DrawSprite(s32 type, s16 sprite, s32 paletteType, s16 remap, f32 x, f32 y, f32 width, f32 alpha)
{
    if (sprite < 0 || sprite >= gGtx_0x106C->GetSpriteBaseOfType(type))
    {
        return;
    }
    const sprite_index* pIndex = gGtx_0x106C->get_sprite_index(gGtx_0x106C->GetSpriteTrueIndex(type, sprite));
    const s32 texels = pIndex ? (pIndex->mWidth > pIndex->mHeight ? pIndex->mWidth : pIndex->mHeight) : 0;
    if (!texels)
    {
        return;
    }
    const bool faded = alpha < 0.99f;
    DrawFigure(type, sprite, Fix16(x), Fix16(y), Ang16(0), Fix16(width / texels), paletteType, remap, faded ? 1 : 0,
               faded ? static_cast<u8>(alpha * 31.0f + 0.5f) : 0, false);
}

void DrawGangIcon(const View& v, s32 arrowColour, f32 x, f32 y, f32 size)
{
    // The respect meters' icon: user sprite 63 plus the gang's arrow colour (Hud_GangRespectBars).
    const s16 sprite = static_cast<s16>(63 + arrowColour);
    DrawSprite(sprite_types_enum::user_6, sprite, palette_types_enum::sprites_2, 0, x, y, v.mUi * size, v.mAlpha);
}

void DrawPhone(const View& v, s32 arrowColour, f32 x, f32 y, f32 alpha)
{
    // The phones' colours by the arrow's (Hud.cpp get_phone_colour).
    const Slot slot = arrowColour == 1   ? kPhoneYellowSlot
                      : arrowColour == 2 ? kPhoneRedSlot
                      : arrowColour == 3 ? kPhoneGreenSlot
                                         : kPhoneInfoSlot;
    DrawIcon(v, slot, x, y, Rgba(1, 1, 1, alpha));
}

bool PhoneAvailable(const Hud_ArrowTargets& t)
{
    const Player* pPlayer = gGame_0x40 ? gGame_0x40->mLocalPlayer : NULL;
    return PortSettings::NoJobRespect() || !pPlayer || !t.mGangInfo.mGang || t.mGangInfo.mGang->GetRespectForPlayer(pPlayer->get_idx()) >= t.mGangInfo.mMinRespect;
}

u32 TargetColour(f32 alpha)
{
    // Pink, as GTA3's radar shows a job's targets, apart from the phones' red.
    return Rgba(1.0f, 0.35f, 0.8f, alpha);
}

// With pSpots, where a marker would be drawn goes there instead: true.
static bool Spotted(std::vector<Spot>* pSpots, const View& v, f32 x, f32 y)
{
    if (pSpots)
    {
        pSpots->push_back(Spot{x, y, 8.0f * v.mUi});
    }
    return pSpots != NULL;
}

// The HUD's arrows: show all active phones on the city map. During a job the minimap focuses on its targets.
static void DrawTargets(const View& v, f32 playerZ, bool city, std::vector<Spot>* pSpots)
{
    for (Hud_Arrow& arrow : gHud_2B00->mArrows.mArray)
    {
        if (arrow.HasNeitherTarget())
        {
            continue;
        }
        const Hud_ArrowTargets& t = arrow.mTargets;
        const ArrowTrace* traces[2] = {&t.mPrimaryTarget, &t.mSecondaryTarget};
        for (const ArrowTrace* pTrace : traces)
        {
            if (pTrace->HasNoTarget())
            {
                continue;
            }
            const f32 wx = ToF(pTrace->mAimX), wy = ToF(pTrace->mAimY), wz = ToF(pTrace->mAimZ);
            f32 x, y, out;
            if (t.mGangInfo.mGang)
            {
                // A phone on the minimap where its arrow shows or within twice the map's size; on the MAP where it is.
                if ((!city && gScriptManager && gScriptManager->IsOnMission()) ||
                    !ToScreen(v, wx, wy, 3.0f * v.mUi, city ? 1.0f : 2.0f, &x, &y, &out) ||
                    (out > 1.0f && !arrow.IsVisible()))
                {
                    continue;
                }
                if ((city && !CityTarget(true, x, y, wx, wy, wz)) || Spotted(pSpots, v, x, y))
                {
                    continue;
                }
                const bool job = t.mArrowColour >= 1 && t.mArrowColour <= 3;
                const f32 locked = !job || PhoneAvailable(t) ? 1.0f : kLockedAlpha;
                DrawPhone(v, t.mArrowColour, x, y, EdgeAlpha(out) * v.mAlpha * locked);
                continue;
            }
            // A job's target, at the edge when far.
            ToScreen(v, wx, wy, 3.0f * v.mUi, 1e9f, &x, &y, &out);
            if ((city && !CityTarget(false, x, y, wx, wy, wz)) || Spotted(pSpots, v, x, y))
            {
                continue;
            }
            const f32 alpha = EdgeAlpha(out) * v.mAlpha;
            const f32 dz = wz - playerZ;
            if (fabsf(dz) <= kLevelTolerance)
            {
                DrawIcon(v, kGreyBlipSlot, x, y, TargetColour(alpha), kTargetSize);
            }
            else
            {
                const f32 size = 3.5f * v.mUi;
                DrawTriangle(x, y, size * 1.4f, dz > 0, Rgba(0, 0, 0, alpha));
                DrawTriangle(x, y, size, dz > 0, TargetColour(alpha));
            }
        }
    }
}

extern RoadMap sRoads;

bool RouteTarget(f32& tx, f32& ty, f32& tz)
{
    tx = sWaypointX;
    ty = sWaypointY;
    tz = sWaypointZ;
    if (!sWaypoint)
    {
        if (!gHud_2B00)
            return false;
        const ArrowTrace* target = nullptr;
        for (Hud_Arrow& arrow : gHud_2B00->mArrows.mArray)
        {
            if (arrow.HasNeitherTarget() || arrow.mTargets.mGangInfo.mGang)
                continue;
            const Hud_ArrowTargets& t = arrow.mTargets;
            target = t.mPrimaryTarget.HasNoTarget() ? &t.mSecondaryTarget : &t.mPrimaryTarget;
            break;
        }
        if (!target)
            return false;
        tx = ToF(target->mAimX);
        ty = ToF(target->mAimY);
        tz = ToF(target->mAimZ);
        if (target->mTargetType == ArrowTargetType::XYZ_Coord_1)
            tz = sRoads.ArrowHeight(tx, ty, tz);
    }

    return true;
}

static const std::vector<int>* CurrentRoute()
{
    const Sprite* player = PlayerSprite();
    f32 tx, ty, tz;
    if (!player || !RouteTarget(tx, ty, tz))
        return nullptr;
    if (!sWaypoint || (!TrackingTokens() && !TrackingWangCars()))
        UpdateGPS(*player, tx, ty, tz);
    return &sRoads.Path();
}

// Keep the bottom-right HUD above any dialogue, including multi-line briefings.
static float HudBottom()
{
    const auto& brief = gHud_2B00->mBrief;
    const int height = brief.mCurrBriefs ? GetLineSpacingFromFontType_5D7700_inlined(gBriefFont) * brief.mNumLines : 0;
    return ToF(UI_Y(Fix16(480))) - (height + 8) * ToF(gViewCamera->mUiScale);
}

static bool VehicleName(int model, wchar_t (&name)[48])
{
    char key[16];
    snprintf(key, sizeof(key), "car%d", model);
    if (!gText_0x14->KeyExists(key))
        return false;
    const wchar_t* label = gText_0x14->TKeyFind(key);
    if (!label || !*label)
        return false;
    wcsncpy(name, label, GTA2_COUNTOF(name) - 1);
    name[GTA2_COUNTOF(name) - 1] = 0;
    gText_0x14->StrToUpper(name);
    return true;
}

constexpr float ticksPerSecond = 30.f;

// Return the space left above the vehicle panel for GPS and mission hints.
static float DrawVehicleStatus(float bottom)
{
    const Ped* ped = NavigationPed();
    Car* car = ped ? ped->get_car() : nullptr;
    if (!car || car->IsTrainModel() || !gText_0x14 || !gCarInfo_808 ||
        !gCarInfo_808->GetModelPhysicsFromIdx(car->GetCarInfoIdx()))
        return bottom;

    wchar_t name[48] = {};
    VehicleName(car->GetCarInfoIdx(), name);

    // AccumulateDamage multiplies incoming damage by the model's anti-strength
    // before applying it to the common 32000-point damage meter.
    const int percent = car->mDamage <= 0 ? 100 : 100 - car->mDamage / 320;
    const float multiplier = ToF(car->GetAntiStrength());
    wchar_t value[8], speed[32], limit[24], mass[32], health[24];
    swprintf(value, L"%d%%", percent);
    if (multiplier > 0)
        swprintf(health, L"%d HP", static_cast<int>(roundf(32000.f / multiplier)));
    else
        swprintf(health, L"-- HP");

    // Map blocks per game second, independent of rendering frame rate.
    swprintf(speed, L"%.1f %ls", ToF(car->GetCarLinearSpeed()) * ticksPerSecond, PortSettings::Translate(L"BLOCKS/S"));
    swprintf(limit, L"MAX %.1f", ToF(car->GetMaxSpeed()) * ticksPerSecond);
    swprintf(mass, L"%ls %.1f", PortSettings::Translate(L"MASS"), ToF(car->GetMass()));

    const float ui = ToF(gViewCamera->mUiScale);
    const float right = ToF(UI_X(Fix16(640))) - 8 * ui;
    const float top = bottom - 50 * ui;
    const float left = right - 174 * ui;
    DrawRect(left, top, right, bottom, Rgba(.015f, .03f, .05f, .82f));
    const u32 colour = percent <= 20 ? Rgba(1, .2f, .14f, 1) : percent <= 50 ? Rgba(1, .78f, .15f, 1) : Rgba(.2f, .9f, .55f, 1);
    DrawRect(left, bottom - 2 * ui, left + (right - left) * percent / 100, bottom, colour);

    // Reserve fixed columns so the panel stays still as the speed changes.
    const auto row = [&](wchar_t* label, wchar_t* number, float y, float size, float column) {
        const int lw = Frontend::GetMaxTextWidth(label, gDebugFont);
        const int rw = Frontend::GetMaxTextWidth(number, gDebugFont);
        const float ls = ui * fminf(size, column / fmaxf(1, lw));
        const float rs = ui * fminf(size, (156 - column) / fmaxf(1, rw));
        DrawString(label, Fix16(left + 6 * ui), Fix16(top + y * ui - 13 * ls), gDebugFont, Fix16(ls),
                   palette_types_enum::sprites_2, 0, 0, 0);
        DrawString(number, Fix16(right - 6 * ui - rw * rs), Fix16(top + y * ui - 13 * rs), gDebugFont, Fix16(rs),
                   palette_types_enum::font_remaps_8, 2, 0, 0);
    };
    row(name, value, 9.5f, .68f, 116);
    row(speed, limit, 25, .56f, 89);
    row(mass, health, 39.5f, .56f, 79);
    return top - 4 * ui;
}

static void DrawHintCar(const car_info& info, int model, const Car* target, float x, float y, float size)
{
    const auto type = sprite_types_enum::car_2;
    const auto* sprite = gGtx_0x106C->get_sprite_index(gGtx_0x106C->GetSpriteTrueIndex(type, info.sprite));
    const float side = sprite ? fmaxf(sprite->mWidth, sprite->mHeight) : 0;
    if (side <= 0)
        return;

    // A marked instance can be a civilian variant of a gang model. For a
    // model-only objective use the same paint and roof badge as gang traffic.
    int badge = 0;
    int remap = -1;
    if (target && target->mCarSprite)
    {
        badge = target->mAttachments.GetGangIdxFromSpriteIfAny();
        if (target->mCarSprite->mPaletteType == palette_types_enum::car_remaps_3)
            remap = target->mCarSprite->mRemap;
    }
    else if (gGangPool_CA8)
    {
        const int index = gGangPool_CA8->FindGangByCarModel(model);
        if (index >= 0)
        {
            const Gang* gang = gGangPool_CA8->GangByIdx(index);
            badge = gang->mArrowColour;
            if (badge)
                remap = static_cast<u8>(gang->mGangCarRemap);
        }
    }

    const bool painted = remap >= 0 && remap != 255 && remap < gGtx_0x106C->GetPaletteBaseOfType(palette_types_enum::car_remaps_3);
    const Fix16 scale(size / side);
    const Ang16 angle(360);
    DrawFigure(type, info.sprite, Fix16(x), Fix16(y), angle, scale,
               painted ? palette_types_enum::car_remaps_3 : palette_types_enum::sprites_2,
               painted ? remap : 0, 0, 0, true);

    // Car::AttachGangIcon attaches this object at the sprite origin.
    const int icon = 286 + badge;
    if (!gObjectDefinitions || icon < objects::loonies_icon_287 || icon > objects::russian_mafia_icon_293)
        return;
    const auto* logo = gObjectDefinitions->GetObjectDefinition(icon);
    if (logo && logo->mBaseSpriteIdx >= 0 && logo->mBaseSpriteIdx < gGtx_0x106C->GetSpriteBaseOfType(logo->mSpriteType))
        DrawFigure(logo->mSpriteType, logo->mBaseSpriteIdx, Fix16(x), Fix16(y), angle, scale, logo->mPaletteType,
                   logo->mPaletteType == palette_types_enum::sprites_2 ? 0 : logo->mRemap, 0, 0, true);
}

static void DrawMissionHint(float bottom)
{
    using namespace PortMissionHints;
    if (!Job().base || !PortSettings::MissionHints() || !gHud_2B00)
        return;

    const Ped* ped = nullptr;
    const Car* car = nullptr;
    for (const Hud_Arrow& arrow : gHud_2B00->mArrows.mArray)
    {
        const auto& targets = arrow.mTargets;
        if (targets.mGangInfo.mGang)
            continue;
        const auto& trace = targets.mPrimaryTarget.HasNoTarget() ? targets.mSecondaryTarget : targets.mPrimaryTarget;
        if (trace.mTargetType == ArrowTargetType::Car_3 && !car)
            car = trace.mCar;
        if (trace.mTargetType == ArrowTargetType::Ped_2 && !ped)
            ped = trace.mPed;
    }
    const Hint hint = Job().Resolve(ped, car);
    wchar_t title[96] = {};
    if (Job().title && gText_0x14)
    {
        char key[16];
        snprintf(key, sizeof(key), "%u", Job().title);
        if (gText_0x14->KeyExists(key))
        {
            wcsncpy(title, gText_0x14->Find(key), GTA2_COUNTOF(title) - 1);
            gText_0x14->StrToUpper(title);
        }
    }
    if (!hint.action && !*title)
        return;

    const int model = hint.model == markedCar && car ? car->GetCarInfoIdx() : hint.model;
    const car_info* info = model >= 0 && model < 256 && gGtx_0x106C && gGtx_0x106C->mCari
                               ? gGtx_0x106C->get_car_info_4BF1F0(static_cast<u8>(model)) : nullptr;
    wchar_t action[48] = {}, name[48] = {};
    wchar_t detail[64] = {};
    if (hint.action)
        wcsncpy(action, hint.action, GTA2_COUNTOF(action) - 1);
    if (hint.detail)
        wcsncpy(detail, hint.detail, GTA2_COUNTOF(detail) - 1);
    if (info && gText_0x14)
    {
        char key[16];
        snprintf(key, sizeof(key), "car%d", model);
        if (const wchar_t* label = gText_0x14->TKeyFind(key))
        {
            wcsncpy(name, label, GTA2_COUNTOF(name) - 1);
            gText_0x14->StrToUpper(name);
        }
    }

    const float ui = ToF(gViewCamera->mUiScale);
    const float right = ToF(UI_X(Fix16(640))) - 8 * ui;
    const float textRight = right - (info ? 40 : 6) * ui;
    // Fit each row separately so a long translated title never shrinks the instruction.
    struct Row
    {
        wchar_t* text;
        float scale, height;
        float x = 0;
    };
    Row rows[] = {{title, .55f, 13}, {action, .65f, 12}, {name, .65f, 12}, {detail, .58f, 11}};
    float left = textRight;
    float top = bottom - 8 * ui;
    for (auto& row : rows)
    {
        if (!*row.text)
            continue;
        const int width = Frontend::GetMaxTextWidth(row.text, gDebugFont);
        row.scale = ui * fminf(row.scale, 196.f / fmaxf(1, width));
        row.x = textRight - width * row.scale;
        left = fminf(left, row.x - 7 * ui);
        top -= row.height * ui;
    }
    const float mid = (top + bottom) * .5f;
    DrawRect(left, top, right, bottom, Rgba(.015f, .03f, .05f, .76f));
    DrawRect(left, top, left + 1.5f * ui, bottom, Rgba(1, .78f, .15f, .92f));
    float y = top + 4 * ui;
    for (const auto& row : rows)
    {
        if (!*row.text)
            continue;
        const bool heading = row.text == title;
        DrawString(row.text, Fix16(row.x), Fix16(y), gDebugFont, Fix16(row.scale),
                   heading ? palette_types_enum::font_remaps_8 : palette_types_enum::sprites_2, heading ? 6 : 0, 0, 0);
        y += row.height * ui;
    }
    if (info)
        DrawHintCar(*info, model, hint.model == markedCar ? car : nullptr, right - 20 * ui, mid, 30 * ui);
}

static JumpEstimate CheckJumpCar(int model, float condition = 1.f)
{
    const auto* p = gCarInfo_808->GetModelPhysicsFromIdx(static_cast<u8>(model));
    if (!p || ToF(p->mMass) <= 0 || ToF(p->mMaxSpeed) <= 0)
        return {0, -1.f};
    const JumpCar car = {ToF(p->mMass) * 1.05f, ToF(p->mThrust), ToF(p->mMaxSpeed), ToF(p->mRearEndStability),
                         ToF(p->mGear1Multiplier), ToF(p->mGear2Multiplier), ToF(p->mGear3Multiplier),
                         ToF(p->mGear2Speed), ToF(p->mGear3Speed), p->mTurbo != 0, condition};
    return EstimateJumps(sRoads.JumpPlan(), sRoads.Path().size(), car);
}

static int JumpAdvice(Car* car, wchar_t (&suggestion)[128])
{
    if (!gCarInfo_808 || (car && car->IsTrainModel()))
        return 0;
    const int failed = car ? CheckJumpCar(car->GetCarModelForPhysics(), ToF(car->GetDamageFactorOnSpeed())).failed : 0;
    if ((car && !failed) || !gCarManager_6C || !gGtx_0x106C || !gGtx_0x106C->mCari || !gText_0x14)
        return failed;

    const auto traffic = PortTraffic::DistrictModels();
    // Rank traffic models by their smallest surplus across the remaining jumps.
    float best[2] = {-1, -1};
    wchar_t names[2][48] = {};
    for (int id = 0; id < 256; ++id)
    {
        if (!traffic.available[id] || (car && id == car->GetCarInfoIdx()))
            continue;
        const auto* info = gGtx_0x106C->get_car_info_4BF1F0(static_cast<u8>(id));
        if (!info || info->IsTrailer() || !info->passengers)
            continue;
        const float margin = CheckJumpCar(id).margin;
        wchar_t name[48];
        if (margin <= best[1] || margin < 0 || !VehicleName(id, name))
            continue;
        const int slot = margin > best[0] ? 0 : 1;
        if (!slot)
        {
            best[1] = best[0];
            wcscpy(names[1], names[0]);
        }
        best[slot] = margin;
        wcscpy(names[slot], name);
    }
    if (best[0] >= 0)
    {
        wchar_t models[100];
        PortSettings::Format(models, GTA2_COUNTOF(models), L"%ls%ls%ls", names[0], best[1] >= 0 ? L", " : L"", names[1]);
        PortSettings::Format(suggestion, GTA2_COUNTOF(suggestion), PortSettings::Translate(L"TRY %ls"), models);
    }
    return failed;
}

// Sample on simulation ticks so a skipped render frame cannot miss
// takeoff. Air drag after launch no longer changes the indication.
static const Car* sAirborneCar = nullptr;
static float sTakeoffX, sTakeoffY;

static void TrackTakeoff(Car* car)
{
    if (!car || car->IsTrainModel() || !car->IsCarInAir())
        sAirborneCar = nullptr;
    else if (sAirborneCar != car)
    {
        const auto v = car->GetLinearVelocity();
        sTakeoffX = ToF(v.x);
        sTakeoffY = ToF(v.y);
        sAirborneCar = car;
    }
}

static bool DrawRouteInfo(const Sprite& player, float bottom)
{
    wchar_t text[64];
    if (const wchar_t* notice = AutopilotNotice())
    {
        PortSettings::Format(text, GTA2_COUNTOF(text), PortSettings::Translate(notice));
        DrawStringScaled(text, Fix16(320 - Frontend::GetMaxTextWidth(text, gDebugFont) / 2), Fix16(101), gDebugFont);
    }
    else if (sTokenNoticeTicks > 0 && TokenTotal() > 0)
    {
        PortSettings::Format(text, GTA2_COUNTOF(text), L"TOKEN COLLECTED %d/%d", TokensCollected(), TokenTotal());
        DrawStringScaled(text, Fix16(320 - Frontend::GetMaxTextWidth(text, gDebugFont) / 2), Fix16(101), gDebugFont);
    }
    else if (sWangNoticeTicks > 0)
    {
        PortSettings::Format(text, GTA2_COUNTOF(text), L"WANG CARS %d/%d", WangCarsFound(), WangCarTotal());
        DrawStringScaled(text, Fix16(320 - Frontend::GetMaxTextWidth(text, gDebugFont) / 2), Fix16(101), gDebugFont);
    }
    else if (sFrenzyNoticeTicks > 0)
    {
        PortSettings::Format(text, GTA2_COUNTOF(text), L"KILL FRENZY PASSED %d/%d", FrenziesPassed(), FrenzyTotal());
        DrawStringScaled(text, Fix16(320 - Frontend::GetMaxTextWidth(text, gDebugFont) / 2), Fix16(101), gDebugFont);
    }
    if (!PortSettings::GpsDistance() && !PortSettings::Gps() && !PortSettings::StreetGps())
        return false;
    const auto* route = CurrentRoute();
    if (!route || route->empty() || !gHud_2B00)
        return false;

    if (sRoads.IsPartial() || sRoads.NeedsCarJump())
    {
        wchar_t suggestion[128] = {};
        Car* car = NavigationPed()->get_car();
        const int failed = sRoads.IsPartial() ? 0 : JumpAdvice(car, suggestion);
        if (sRoads.LimitedByHealth())
            PortSettings::Format(text, GTA2_COUNTOF(text), PortSettings::Translate(L"GPS: PARTIAL ROUTE - LOW HP"));
        else if (sRoads.IsPartial())
            PortSettings::Format(text, GTA2_COUNTOF(text), L"GPS: PARTIAL ROUTE");
        else if (failed)
            PortSettings::Format(text, GTA2_COUNTOF(text), PortSettings::Translate(L"GPS: CAR TOO SLOW FOR JUMP %d/%d"),
                                 failed, sRoads.CarJumpsLeft());
        else if (!car)
            PortSettings::Format(text, GTA2_COUNTOF(text), L"GPS: GET A FAST CAR");
        else if (sRoads.CarJumpsLeft() > 1)
            PortSettings::Format(text, GTA2_COUNTOF(text), L"GPS: %d CAR JUMPS AHEAD", sRoads.CarJumpsLeft());
        else if (sRoads.ShortRunAhead())
            PortSettings::Format(text, GTA2_COUNTOF(text), L"GPS: CAR JUMP - SHORT RUN-UP");
        else
            PortSettings::Format(text, GTA2_COUNTOF(text), L"GPS: CAR JUMP AHEAD");
        // Leave the top centre to temporary location, vehicle and radio banners.
        const auto& banner = gHud_2B00->mCarName;
        const bool occupied = (gHud_2B00->mZoneName.mTimer && PortSettings::LocationNames()) ||
                              (banner.mDisplayTime && (banner.mRadioStation || PortSettings::CarNames()));
        const auto drawLine = [&](wchar_t* line, int y, int remap = 0) {
            const int width = Frontend::GetMaxTextWidth(line, gDebugFont);
            const Fix16 scale = gViewCamera->mUiScale * Fix16(fminf(.75f, 200.f / fmaxf(1, width)));
            DrawString(line, UI_X(Fix16(320)) - Fix16(width * .5f) * scale, UI_Y(Fix16(y)),
                       gDebugFont, scale, remap ? palette_types_enum::font_remaps_8 : palette_types_enum::sprites_2,
                       remap, 0, 0);
        };
        const int top = occupied ? 50 : 4;
        int y = top;
        const JumpLeg* jump = sRoads.NextJump();
        if (car && !car->IsTrainModel() && !sRoads.IsPartial() && jump && std::isfinite(jump->required))
        {
            const auto velocity = car->GetLinearVelocity();
            const bool enough = sAirborneCar == car ? jump->FastEnough(sTakeoffX, sTakeoffY)
                                                    : jump->FastEnough(ToF(velocity.x), ToF(velocity.y));
            wchar_t speed[64];
            swprintf(speed, L"%ls %.1f %ls", PortSettings::Translate(L"GPS: REQUIRED SPEED"),
                     jump->required * ticksPerSecond, PortSettings::Translate(L"BLOCKS/S"));
            drawLine(speed, y, enough ? 2 : 5);
            y += 16;
            // The threshold replaces the generic single jump notice.
            if (!failed && sRoads.CarJumpsLeft() == 1 && !sRoads.ShortRunAhead())
                text[0] = 0;
        }
        if (*text)
        {
            drawLine(text, y);
            y += 16;
        }
        if (*suggestion)
            drawLine(suggestion, y);
    }
    if (!PortSettings::GpsDistance())
        return false;
    const float distance = sRoads.Remaining(ToF(player.mXy.x), ToF(player.mXy.y), ToF(player.mZpos));
    const int blocks = static_cast<int>(ceilf(distance));
    PortSettings::Format(text, GTA2_COUNTOF(text), blocks == 1 ? L"GPS 1 BLOCK" : L"GPS %d BLOCKS", blocks);
    const Fix16 hud = gViewCamera->mUiScale;
    const Fix16 scale = hud * Fix16(.75f);
    const Fix16 right = UI_X(Fix16(640)) - Fix16(8) * hud;
    const Fix16 top = Fix16(bottom) - Fix16(12) * hud;
    DrawString(text, right - Fix16(Frontend::GetMaxTextWidth(text, gDebugFont)) * scale, top,
               gDebugFont, scale, palette_types_enum::sprites_2, 0, 0, 0);
    return true;
}

static u32 JumpColour(const RoadMap::Node& from, const RoadMap::Node& to, f32 alpha)
{
    return RoadMap::DamagingDrop(from, to) ? Rgba(1, .06f, .08f, alpha) : Rgba(1, .32f, .04f, alpha);
}

static u32 RouteColour(const RoadMap::Node& node, bool car, f32 alpha)
{
    return car && node.road ? Rgba(.1f, 1, .9f, alpha) : Rgba(1, .78f, .15f, alpha);
}

static void DrawRouteSegment(f32 lastX, f32 lastY, f32 x, f32 y, f32 radius, u32 colour)
{
    const f32 scale = radius / hypotf(x - lastX, y - lastY);
    const f32 ox = (lastY - y) * scale, oy = (x - lastX) * scale;
    const f32 xyuv[] = {lastX + ox, lastY + oy, 0, 0, lastX - ox, lastY - oy, 0, 0, x + ox, y + oy, 0, 0,
                        x + ox, y + oy, 0, 0, lastX - ox, lastY - oy, 0, 0, x - ox, y - oy, 0, 0};
    const u32 colours[6] = {colour, colour, colour, colour, colour, colour};
    port_DrawMinimap(-1, 0, 0, NULL, 0, xyuv, colours, 6);
}

// Show the aiming line even when the ramp and landing are both off screen.
// Use the planned flight endpoints, not the waypoint beyond the landing.
static void DrawJumpLine(const RoadMap::Node& from, const RoadMap::Node& to)
{
    const f32 dx = to.x - from.x, dy = to.y - from.y;
    const f32 edge = .5f / fmaxf(fabsf(dx), fabsf(dy));
    f32 x, y, endX, endY;
    PortView::GroundToScreen(from.x + .5f + dx * edge, from.y + .5f + dy * edge,
                             from.Surface(dx * edge, dy * edge), &x, &y);
    PortView::GroundToScreen(to.x + .5f, to.y + .5f, to.height, &endX, &endY);
    const f32 vx = endX - x, vy = endY - y;
    const f32 length = hypotf(vx, vy);
    if (length < 1.f || fmaxf(x, endX) < -8 || fmaxf(y, endY) < -8 ||
        fminf(x, endX) > gViewCamera->mScreenPxWidth + 8 || fminf(y, endY) > gViewCamera->mScreenPxHeight + 8)
        return;

    const int count = std::max(2, int(ceilf(hypotf(dx, dy) * 1.6f)));
    const f32 radius = fmaxf(1.f, .035f * length / hypotf(dx, dy));
    const u32 orange = JumpColour(from, to, .89f);
    for (int i = 0; i < count; ++i)
    {
        const f32 a = i / (count - .35f), b = (i + .65f) / (count - .35f);
        const f32 x0 = x + a * vx, y0 = y + a * vy, x1 = x + b * vx, y1 = y + b * vy;
        DrawRouteSegment(x0, y0, x1, y1, radius * 1.65f, Rgba(0, .03f, .06f, .55f));
        DrawRouteSegment(x0, y0, x1, y1, radius, orange);
    }
}

// Project each arrow onto the same ground plane as the corresponding block.
static void DrawStreetRoute()
{
    const auto* path = CurrentRoute();
    if (!path)
        return;
    const size_t drivingSteps = sRoads.DrivingSteps();
    for (const JumpLeg& leg : sRoads.JumpPlan())
    {
        if (leg.stepsToGoal >= path->size())
            continue;
        const size_t landing = path->size() - leg.stepsToGoal;
        DrawJumpLine(sRoads.At((*path)[landing - 1]), sRoads.At((*path)[landing]));
    }
    // Cull by camera bounds, not by distance along the path. Long bends and
    // adjacent lanes can put visible arrows far beyond the start of the route.
    for (size_t i = 0; i + 1 < path->size(); ++i)
    {
        const auto& n = sRoads.At((*path)[i]);
        const auto& next = sRoads.At((*path)[i + 1]);
        const bool jump = sRoads.IsJump(n, next);
        const int arrows = RoadMap::StreetArrowCount(n, next, jump);
        const bool guideAhead = !i && !jump && ((path->size() == 2 && arrows == 1) || sRoads.OnTrack(n));
        const int first = !i && !jump && !guideAhead && !sRoads.AtParking() ? 1 : 0;
        if (first == arrows)
            continue;
        const int stepX = next.x - n.x, stepY = next.y - n.y;
        const f32 length = sqrtf(float(stepX * stepX + stepY * stepY));
        const f32 dx = stepX / length, dy = stepY / length;
        // A gap needs a late takeoff. Place the front chevron by the lip.
        const bool gap = length > 1.5f;
        // Keep the direction visible just ahead of a player on the rails.
        const f32 offset = jump && gap ? .34f : guideAhead ? .4f : 0.f;
        const f32 corner = jump ? sRoads.CornerOffset(n, next) : 0.f;
        for (int tile = first; tile < arrows; ++tile)
        {
            const f32 x = n.x + .5f + dx * (offset + tile) + stepX * corner;
            const f32 y = n.y + .5f + dy * (offset + tile) - stepY * corner;
            f32 sx, sy, edge, unused;
            PortView::GroundToScreen(x, y, n.height, &sx, &sy);
            PortView::GroundToScreen(x + .5f, y, n.height, &edge, &unused);
            const f32 margin = fabsf(edge - sx);
            if (sx < -margin || sy < -margin || sx > gViewCamera->mScreenPxWidth + margin ||
                sy > gViewCamera->mScreenPxHeight + margin)
                continue;
            for (int layer = 0; layer < (jump ? 4 : 2); ++layer)
            {
                const bool fill = layer % 2;
                const f32 k = jump ? (fill ? .14f : .17f) : (fill ? .18f : .23f);
                const f32 shift = layer >= 2 ? -.32f : 0.f;
                // Keep the rear chevron orange for jumps and both red for risky drops.
                const bool warning = jump && (layer >= 2 || RoadMap::DamagingDrop(n, next));
                const u32 colour = !fill ? Rgba(0, .05f, .1f, .11f) : warning ? JumpColour(n, next, .76f)
                                           : RouteColour(n, i < drivingSteps, jump ? .76f : .44f);
                const u32 colours[6] = {colour, colour, colour, colour, colour, colour};
                const f32 shape[6][2] = {{1, 0}, {-1, -1}, {-.35f, 0}, {1, 0}, {-.35f, 0}, {-1, 1}};
                f32 vertices[24] = {};
                for (int j = 0; j < 6; ++j)
                {
                    const f32 a = shape[j][0] * k + shift, b = shape[j][1] * k;
                    const f32 ox = a * dx - b * dy, oy = a * dy + b * dx;
                    PortView::GroundToScreen(x + ox, y + oy, n.Surface(ox + dx * (offset + tile), oy + dy * (offset + tile)),
                                             &vertices[4 * j], &vertices[4 * j + 1]);
                }
                port_DrawMinimap(-1, 0, 0, NULL, 0, vertices, colours, 6);
            }
        }
    }
}

void DrawItemSprite(const CityItem& item, float x, float y, float size)
{
    if (item.car >= 0 && item.car < 256 && gGtx_0x106C->mCari)
    {
        if (const auto* info = gGtx_0x106C->get_car_info_4BF1F0(static_cast<u8>(item.car)))
            DrawHintCar(*info, item.car, nullptr, x, y, size);
    }
    else if (item.object >= 200 && item.object <= 222)
    {
        DrawSprite(sprite_types_enum::user_6, 85 + item.object - 200, palette_types_enum::sprites_2, 0, x, y, size, 1);
    }
    else if (item.object >= 0 && gObjectDefinitions)
    {
        const auto* def = gObjectDefinitions->GetObjectDefinition(item.object);
        if (def && def->mSpriteType > 0)
            DrawSprite(def->mSpriteType, def->mBaseSpriteIdx, def->mPaletteType,
                       def->mPaletteType == palette_types_enum::sprites_2 ? 0 : def->mRemap, x, y, size, 1);
    }
}

static void DrawRoute(const View& v)
{
    const auto* path = CurrentRoute();
    if (!path)
        return;
    const size_t drivingSteps = sRoads.DrivingSteps();
    const f32 radius = fmaxf(1.0f, 1.4f * v.mUi);
    f32 lastX = 0, lastY = 0;
    bool visible = false;
    for (size_t i = 0; i < path->size(); ++i)
    {
        const auto& n = sRoads.At((*path)[i]);
        // Match the street arrow at the start of this segment.
        const auto& from = i ? sRoads.At((*path)[i - 1]) : n;
        const bool jump = i && sRoads.IsJump(from, n);
        const f32 wx = n.x + .5f, wy = n.y + .5f;
        const u32 colour = jump ? JumpColour(from, n, v.mAlpha)
                                : RouteColour(from, drivingSteps && i <= drivingSteps, v.mAlpha);
        f32 x, y, out;
        if (!ToScreen(v, wx, wy, radius * 2, 1.0f, &x, &y, &out))
        {
            visible = false;
            continue;
        }
        if (!visible)
        {
            lastX = x;
            lastY = y;
        }
        if (x != lastX && y != lastY)
        {
            // A bounding rectangle would fill the entire corner on the city map.
            DrawRouteSegment(lastX, lastY, x, y, radius, colour);
        }
        else
        {
            DrawRect(fminf(lastX, x) - radius, fminf(lastY, y) - radius,
                     fmaxf(lastX, x) + radius, fmaxf(lastY, y) + radius, colour);
        }
        visible = true;
        lastX = x;
        lastY = y;
    }
}

void DrawMarkers(const View& v, f32 playerZ, bool city, std::vector<Spot>* pSpots)
{
    if ((!city || pSpots) && PortSettings::Gps())
        DrawRoute(v);
    const f32 inset = city ? 0.0f : 4.0f * v.mUi;
    f32 x, y, out;
    if (!city) // The city catalogue draws these individually.
    {
        std::vector<Pin> badges;
        for (const Pin& pin : sPins)
        {
            // Places just beyond the minimap fade in at its edge.
            if (!ToScreen(v, pin.mX, pin.mY, inset, kPinLeadOut, &x, &y, &out))
                continue;

            // Group adjacent parking bays only against visible badges in screen space.
            if (VehiclePin(pin.mSlot))
            {
                const f32 near = 12 * v.mUi;
                bool covered = false;
                for (const Pin& badge : badges)
                {
                    if (pin.mSlot == badge.mSlot && fabsf(x - badge.mX) < near && fabsf(y - badge.mY) < near)
                    {
                        covered = true;
                        break;
                    }
                }
                if (covered)
                    continue;
                badges.push_back(Pin{x, y, pin.mSlot});
            }
            if (!Spotted(pSpots, v, x, y))
                DrawIcon(v, pin.mSlot, x, y, Rgba(1, 1, 1, EdgeAlpha(out) * v.mAlpha));
        }
    }
    DrawTargets(v, playerZ, city, pSpots);
    if (sWaypoint && ToScreen(v, sWaypointX, sWaypointY, inset, city ? 1.0f : 1e9f, &x, &y, &out) && !Spotted(pSpots, v, x, y))
    {
        DrawIcon(v, kWaypointSlot, x, y, Rgba(1, 1, 1, v.mAlpha));
    }
}

void DrawPlayer(const View& v, const Sprite* pSprite, f32 x, f32 y)
{
    // A heading of 0 faces south, +y (char.cpp moves by its sine and cosine), the arrow's picture north: half a turn more.
    const f32 angle = pSprite->mRotation.rValue * (2.0f * kPi / 1440.0f) + kPi;
    DrawTurned(kArrowSlot, v.mScale, x, y, TexelSize(v), angle, Rgba(1, 1, 1, v.mAlpha));
}
#endif

namespace
{
bool sHidesArrows;
} // namespace

bool HidesArrows()
{
    return PortView::FreeCamera() || sHidesArrows;
}

namespace
{
f32 sMinimapRect[4];
bool sMinimapDrawn;
} // namespace

bool MinimapRect(f32* pRect)
{
    memcpy(pRect, sMinimapRect, sizeof(sMinimapRect));
    return sMinimapDrawn;
}

#if defined(GTA2_PORT_SDL)
void DrawRecordingNotice()
{
    const char* path;
    const wchar_t* notice = PortRecording::Notice(path);
    if (!notice || !gViewCamera)
        return;

    const float ui = ToF(gViewCamera->mUiScale);
    const float centre = UI_X(Fix16(320)).ToFloat();
    const float top = UI_Y(Fix16(72)).ToFloat();
    const float half = 244 * ui;
    DrawRect(centre - half, top, centre + half, top + (path ? 40 : 24) * ui, Rgba(.015f, .03f, .05f, .92f));
    const auto line = [&](wchar_t* text, float y, float size) {
        const float width = Frontend::GetMaxTextWidth(text, gDebugFont);
        const float scale = fminf(size * ui, (2 * half - 12 * ui) / fmaxf(1, width));
        DrawString(text, Fix16(centre - width * scale / 2), Fix16(top + y * ui), gDebugFont, Fix16(scale),
                   palette_types_enum::sprites_2, 0, 0, 0);
    };
    wchar_t text[160];
    PortSettings::Format(text, GTA2_COUNTOF(text), PortSettings::Translate(notice));
    line(text, 4, .75f);
    if (path)
    {
        if (strlen(path) >= GTA2_COUNTOF(text))
            path = strstr(path, "recordings/");
        int i = 0;
        while (path && *path && i < 159)
            text[i++] = static_cast<wchar_t>(SDL_StepUTF8(&path, nullptr));
        text[i] = 0;
        line(text, 21, .63f);
    }
}
#endif

void DrawDebug()
{
    if (!PortSettings::DebugCounts() || !gViewCamera || !gGame_0x40 || !gGame_0x40->mLocalPlayer)
        return;
    const Ped* player = gGame_0x40->mLocalPlayer->GetActivePed();
    if (!player)
        return;

    int peds = 0, cars = 0;
    for (Ped* ped = gPedPool ? gPedPool->mPool.GetFirstUsed() : nullptr; ped; ped = ped->mpNext)
        if (ped->IsActive() && ped->mGameObject && !ped->mPlayer && !ped->get_car())
            ++peds;
    for (Car* car = gCar_BC_Pool ? gCar_BC_Pool->mPool.GetFirstUsed() : nullptr; car; car = car->mpNext)
        if (!car->IsTrainModel())
            ++cars;

    const float ui = gViewCamera->mUiScale.ToFloat();
    const float right = UI_X(Fix16(640)).ToFloat() - 6 * ui;
    const float left = right - 94 * ui;
    const float top = UI_Y(Fix16(68)).ToFloat();
#if defined(GTA2_PORT_SDL)
    const float bottom = top + 76 * ui;
    DrawRect(left, top, right, bottom, Rgba(.015f, .03f, .05f, .85f));
    DrawRect(left, top, left + 1.5f * ui, bottom, Rgba(1, .78f, .15f, .95f));
    DrawRect(left + 5 * ui, top + 36 * ui, right - 5 * ui, top + 37 * ui, Rgba(.72f, .80f, .86f, .45f));
#endif
    float y = top + 4 * ui;
    const float scale = ui * .53f;
    const auto row = [&](const wchar_t* name, wchar_t* value, bool total = false)
    {
        DrawString(name, Fix16(left + 6 * ui), Fix16(y), gDebugFont, Fix16(scale),
                   total ? palette_types_enum::font_remaps_8 : palette_types_enum::sprites_2, total ? 2 : 0, 0, 0);
        DrawString(value, Fix16(right - 5 * ui - scale * Frontend::GetMaxTextWidth(value, gDebugFont)), Fix16(y),
                   gDebugFont, Fix16(scale), palette_types_enum::font_remaps_8, total ? 2 : 6, 0, 0);
        y += 10.5f * ui;
    };
    wchar_t text[24];
    swprintf(text, L"%.2f", player->get_cam_x().ToFloat());
    row(L"X", text);
    swprintf(text, L"%.2f", player->get_cam_y().ToFloat());
    row(L"Y", text);
    swprintf(text, L"%.2f", player->get_cam_z().ToFloat());
    row(L"Z", text);
    y += 5 * ui;
    swprintf(text, L"%d", peds);
    row(PortSettings::Translate(L"PEDS"), text);
    swprintf(text, L"%d", cars);
    row(PortSettings::Translate(L"CARS"), text);
    swprintf(text, L"%d", peds + cars);
    row(PortSettings::Translate(L"TOTAL"), text, true);
}

void Draw()
{
#if defined(GTA2_PORT_SDL)
    sHidesArrows = false;
    sMinimapDrawn = false;
    const float bottom = gViewCamera && gHud_2B00 ? DrawVehicleStatus(HudBottom()) : 0;
    // None in a network game: it would show the players the game's arrows hide, and more streets than CAMERA ZOOM.
    if (IsNetworkGame())
    {
        return;
    }
    if (PortView::FreeCamera() && gViewCamera)
    {
        wchar_t hint[80];
        PortSettings::Format(hint, GTA2_COUNTOF(hint), PortSettings::Translate(L"F8  WASD  Q/E  MOUSE  +/-  HOME"));
        const Fix16 scale = gViewCamera->mUiScale * Fix16(.55f);
        const Fix16 x = UI_X(Fix16(320)) - Fix16(Frontend::GetMaxTextWidth(hint, gDebugFont) / 2) * scale;
        DrawString(hint, x, UI_Y(Fix16(42)), gDebugFont, scale, palette_types_enum::sprites_2, 0, 0, 0);
    }
    else if (const Sprite* player = gViewCamera ? ReadySprite() : nullptr)
    {
        if (PortSettings::StreetGps())
            DrawStreetRoute();
        const bool distanceVisible = DrawRouteInfo(*player, bottom);
        DrawMissionHint(bottom - (distanceVisible ? 17 : 0) * ToF(gViewCamera->mUiScale));
    }
    // A HUD screen of its own gives it a place, there whatever MINIMAP says.
    f32 place[4];
    const bool placed = PortHudScreen::Place(PortHudScreen::kMinimap, place);
    const Sprite* pSprite = (placed || PortSettings::Minimap()) && gViewCamera ? ReadySprite() : NULL;
    if (!pSprite)
    {
        return;
    }
    const Skin& skin = kSkins[PortSettings::MinimapSkin()];
    // At the screen's bottom left, kept at its distance from that corner of the safe area. The touch controls' stick has
    // that corner: then under the respect bars (three rows 27 apart from 11, Hud.cpp), smaller if the stick needs it.
    const f32 hud = ToF(gViewCamera->mUiScale);
    f32 ui = hud;
    bool top = false;
#if defined(__ANDROID__)
    if (PortTouch::Shown())
    {
        top = true;
        ui = fminf(ui, (PortTouch::LeftStickTop() - ToF(UI_Y(Fix16(0))) - 92 * hud) / (skin.mH + 2 * kMargin));
    }
#endif
    f32 width = skin.mW;
    f32 frameLeft = 0, frameTop = 0;
    // In its place on a HUD screen: as tall as that, as wide where the skin stretches, else centred.
    if (placed)
    {
        const f32 placeW = place[2] - place[0], placeH = place[3] - place[1];
        ui = skin.mStretchX ? placeH / skin.mH : fminf(placeW / skin.mW, placeH / skin.mH);
        width = skin.mStretchX ? fmaxf(placeW / ui, skin.mW) : skin.mW;
        frameLeft = place[0] + (placeW - width * ui) / 2;
        frameTop = place[1] + (placeH - skin.mH * ui) / 2;
    }
    View v = IconView(ui);
    v.mRound = skin.mRound;
    if (!placed)
    {
        frameLeft = ToF(UI_X(Fix16(0))) + kMargin * v.mUi;
        frameTop = top ? ToF(UI_Y(Fix16(0))) + 92 * hud + kMargin * v.mUi : ToF(UI_Y(Fix16(480))) - (kMargin + skin.mH) * v.mUi;
    }
    sMinimapRect[0] = frameLeft, sMinimapRect[1] = frameTop;
    sMinimapRect[2] = frameLeft + width * v.mUi, sMinimapRect[3] = frameTop + skin.mH * v.mUi;
    sMinimapDrawn = true;
    v.mHole[0] = frameLeft + skin.mInset * v.mUi;
    v.mHole[1] = frameTop + skin.mInset * v.mUi;
    v.mHole[2] = frameLeft + (width - skin.mInset) * v.mUi;
    v.mHole[3] = frameTop + (skin.mH - skin.mInset) * v.mUi;
    v.mCentreX = (v.mHole[0] + v.mHole[2]) / 2;
    v.mCentreY = (v.mHole[1] + v.mHole[3]) / 2;
    v.mPlayerX = ToF(pSprite->mXy.x);
    v.mPlayerY = ToF(pSprite->mXy.y);
    v.mPixelsPerBlock = fminf(v.mHole[2] - v.mHole[0], v.mHole[3] - v.mHole[1]) / BlocksAcross(pSprite);
    // A brief's face (from x 8 of the layout, which is centred) and text reach this corner on narrower screens: faded
    // while one shows there.
    f32 briefLeft;
    {
        PortUiCentred centred;
        briefLeft = ToF(UI_X(Fix16(8)));
    }
    v.mAlpha = !top && !placed && gHud_2B00->mBrief.mCurrBriefs && frameLeft + width * v.mUi > briefLeft ? 0.3f : 1.0f;

    v.mLens = ScreenLens();
    if (!skin.mRound)
    {
        ReadyGlass(skin.mFrame, skin.mInset);
    }
    // The map a little past the hole, under the frame: no gap where the frame's edge falls between pixels.
    v.mBleed = v.mRound ? 0.0f : v.mUi;
    const f32 clip[4] = {v.mHole[0] - v.mBleed, v.mHole[1] - v.mBleed, v.mHole[2] + v.mBleed, v.mHole[3] + v.mBleed};
    port_ClipMinimap(clip);
    DrawScreenMap(v);
    DrawThreats(v);
    DrawMarkers(v, ToF(pSprite->mZpos), false);
    DrawPlayer(v, pSprite, v.mCentreX, v.mCentreY);
    DrawTurfs(v);
    DrawScreenOver(v);
    port_ClipMinimap(NULL);
    if (skin.mGlass != kNumSlots)
    {
        DrawFrame(v, skin, skin.mGlass, frameLeft, frameTop, width);
    }
    SealFrame(skin.mFrame, skin.mInset);
    DrawFrame(v, skin, skin.mFrame, frameLeft, frameTop, width);
    DrawLamps(v, skin, frameLeft, frameTop, width);
    sHidesArrows = PortSettings::MinimapOnly();
#endif
}

Hud_Arrow* WaypointArrow()
{
    static Hud_Arrow sArrow;
    return &sArrow;
}

void Update()
{
#if defined(GTA2_PORT_SDL)
    // The cells round the player that fit in the minimap's view, shown or not, are explored.
    const Sprite* pSprite = gViewCamera && !IsNetworkGame() ? ReadySprite() : NULL;
    if (pSprite)
    {
        PortExplored::Mark(ToF(pSprite->mXy.x), ToF(pSprite->mXy.y), BlocksAcross(pSprite));
    }
    TrackTakeoff(pSprite ? NavigationPed()->get_car() : nullptr);
    Step();
    StepScreen();
    Hud_Arrow& arrow = *WaypointArrow();
    Player* pPlayer = gGame_0x40 ? gGame_0x40->mLocalPlayer : NULL;
    if (!sWaypoint || !pPlayer || IsNetworkGame())
    {
        arrow.ClearTargets();
        return;
    }
    if (arrow.HasNeitherTarget())
    {
        arrow.PortStart(-1);
        // The game's job arrow (user sprite 0) in the waypoint's colour (PortArrowDecode).
        arrow.mTargets.mArrowSprtIdx = PortArrowIndex(PortPlayerLook{0, 0, kPortArrowPalette, 0});
    }
    // A manual pin has no height. A token can be on a roof or below a bridge.
    Fix16 x, y, z;
    pPlayer->get_pos(&x, &y, &z);
    arrow.SetArrowAim(Fix16(sWaypointX), Fix16(sWaypointY), sWaypointZ >= 0 ? Fix16(sWaypointZ) : z);
    arrow.Service();
#endif
}

void DrawWaypointArrow()
{
#if defined(GTA2_PORT_SDL)
    if (sWaypoint && !HidesArrows())
    {
        WaypointArrow()->DrawArrow();
    }
#endif
}
} // namespace PortMinimap
