// The pause menu's MAP: the whole city, moved and zoomed, gang territories tinted, the districts' names, the pins, phones
// and targets, a waypoint, and a key of what the level has. The pause menu lays the page out and writes its texts.
#include "minimap.hpp"
#include "minimap_internal.hpp"
#if defined(GTA2_PORT_SDL)
#include "Game.hpp"
#include "Gang.hpp"
#include "Hud.hpp"
#include "Draw.hpp"
#include "Frontend.hpp"
#include "Player.hpp"
#include "ScriptManager.hpp"
#include "TextTable.hpp"
#include "enums.hpp"
#include "explored.hpp"
#include "gtx_0x106C.hpp"
#include "hud_screen.hpp"
#include "sprite.hpp"
#include <SDL3/SDL.h>
#include <dinput.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string_view>

bool port_DikHeld(DWORD dik);
bool port_TakeMouse(float* pX, float* pY, int* pLeft, int* pRight, int* pWheel);
bool port_MouseLeftDown();
bool port_TwinStickInput(float* pMoveX, float* pMoveY, float* pAimX, float* pAimY);
#endif

namespace PortMinimap
{
#if defined(GTA2_PORT_SDL)
namespace
{
// The view: its middle in blocks, the blocks across its height, opened fitted to the land.
f32 sCityX, sCityY;
f32 sCityRect[4];
f32 sCityAcross;
bool sCityFit;
const f32 kCityMinAcross = 20.0f;
// Opened no further out than this, so that it opens readable on a small screen.
const f32 kCityOpenPixelsPerBlock = 2.0f;
const f32 kCityZoomStep = 1.25f;
f32 sCityMaxAcross = kMapBlocks * 1.05f;
// The mouse: dragging the map since its button went down, and how far it moved (a click if little).
bool sCityDragging;
f32 sCityMouseX, sCityMouseY;
f32 sCityDragTravel;
// Blocks: a click or Enter this close to the waypoint takes it away, further moves it there.
f32 sCityNear = 4.0f;
Uint64 sCityTicks;
// Where DrawCityBase drew, for DrawCityMarkers.
View sCityView;
f32 sCityButtons[4];
const Sprite* spCitySprite;

// How dark the MAP is where the player has never been.
const f32 kUnexploredShade = 0.68f;

// Where the player has never been, darker: each row's runs of such cells, drawn at once.
void DrawUnexplored(const View& v)
{
    using namespace PortExplored;
    const f32 cell = kCellBlocks * v.mPixelsPerBlock;
    const f32 left = v.mCentreX - v.mPlayerX * v.mPixelsPerBlock, top = v.mCentreY - v.mPlayerY * v.mPixelsPerBlock;
    std::vector<f32> xyuv;
    for (s32 cy = 0; cy < kCells; cy++)
    {
        for (s32 cx = 0; cx < kCells;)
        {
            s32 end = cx;
            while (end < kCells && !IsExplored((end + 0.5f) * kCellBlocks, (cy + 0.5f) * kCellBlocks))
            {
                end++;
            }
            if (end > cx)
            {
                const f32 l = left + cx * cell, t = top + cy * cell, r = left + end * cell, b = t + cell;
                xyuv.insert(xyuv.end(), {l, t, 0, 0, r, t, 0, 0, r, b, 0, 0, l, t, 0, 0, r, b, 0, 0, l, b, 0, 0});
            }
            cx = end + 1;
        }
    }
    const s32 count = static_cast<s32>(xyuv.size() / 4);
    const std::vector<u32> colours(count, Rgba(0, 0, 0, kUnexploredShade));
    if (count)
    {
        port_DrawMinimap(-1, 0, 0, NULL, 0, xyuv.data(), colours.data(), count);
    }
}


// The key's rows: what the level has, then each gang's territory.
enum Look
{
    kPictureLook,
    kTargetLook,
    kPhoneLook,
    kLockedLook,
    kWaypointLook,
    kTerritoryLook,
    kExploredLook,
};
struct KeyRow
{
    Look mLook;
    Slot mSlot;
    s32 mValue; // a phone's arrow colour, a territory's gang arrow colour, 1 for the unexplored
    const wchar_t* mName;
    wchar_t mGangName[32] = {}; // a territory's: its gang's name in the game's language, over mName
};
std::vector<KeyRow> sKey;

// Zoomed by steps (in for more than 0), keeping the place dx, dy screen pixels from the view's middle where it is on a
// view that tall.
void ZoomCity(f32 steps, f32 dx = 0, f32 dy = 0, f32 height = 1)
{
    const f32 ppb = height / sCityAcross;
    const f32 wx = sCityX + dx / ppb, wy = sCityY + dy / ppb;
    sCityAcross = fminf(fmaxf(sCityAcross * powf(kCityZoomStep, -steps), kCityMinAcross), sCityMaxAcross);
    const f32 ppb2 = height / sCityAcross;
    sCityX = wx - dx / ppb2;
    sCityY = wy - dy / ppb2;
}

// The button under (x, y): 0 zoom in, 1 zoom out, 2 back to the player; -1 none.
s32 ButtonAt(f32 x, f32 y)
{
    const f32* b = sCityButtons;
    if (b[2] <= b[0] || x < b[0] || x >= b[2] || y < b[1] || y >= b[3])
    {
        return -1;
    }
    return static_cast<s32>((x - b[0]) * 3 / (b[2] - b[0]));
}

// City catalogue. Keep the screen positions from the last rendered frame
// so a click always selects the symbol the player actually saw.
struct Hit
{
    float x, y, radius;
    CityItem item;
};
std::vector<CityItem> sItems;
std::vector<Hit> sHits;
std::string sQuery;
bool sTyping, sLegend;
unsigned sHidden;
float sPointerX, sPointerY;
float sPanel[4];
constexpr int kRows = LayerCount + 4;
const char* const kLayers[] = {"TOKENS", "WEAPONS", "POWER-UPS", "KILL FRENZY", "CARS", "SERVICES", "PHONES"};

bool Matches(const CityItem& item)
{
    if (sHidden & (1u << item.layer))
        return false;
    if (sQuery.empty())
        return true;
    if (item.name.find(sQuery) != std::string::npos || std::string_view(kLayers[item.layer]).find(sQuery) != std::string::npos)
        return true;
    if (item.name.find("WANG CARS") == 0 && std::string_view("WONG CARS").find(sQuery) != std::string_view::npos)
        return true;
    if (item.car >= 0 && sQuery == "CAR")
        return true;
    if (item.object == 202)
        return std::string_view("ROCKET LOUNCHER RPG").find(sQuery) != std::string::npos;
    if (item.object == 231)
        return std::string_view("ARMOR").find(sQuery) != std::string::npos;
    if (item.object == 201 || item.object == 209)
        return std::string_view("SMG").find(sQuery) != std::string::npos;
    return false;
}

const Hit* Nearest(float x, float y)
{
    const Hit* best = nullptr;
    float distance = 0;
    for (const Hit& h : sHits)
    {
        const float d = hypotf(x - h.x, y - h.y);
        if (d <= h.radius && (!best || d <= distance))
        {
            best = &h;
            distance = d;
        }
    }
    return best;
}

void Select(float x, float y, float wx, float wy)
{
    if (const auto* h = Nearest(x, y))
        ToggleWaypoint(h->item.x, h->item.y, .01f, h->item.z);
    else
        ToggleWaypoint(wx, wy, sCityNear);
}

void Filter(int row)
{
    if (row == 1 && !sTyping)
        sCityFit = true;
    sTyping = row == 1;
    if (row == 0)
        sLegend = !sLegend;
    else if (row == 2)
    {
        sQuery.clear();
        sHidden = 0;
    }
    else if (row >= 3 && row < 3 + LayerCount)
        sHidden ^= 1u << (row - 3);
}

float RowHeight()
{
    return (sPanel[3] - sPanel[1]) / kRows;
}

int PanelRow(float x, float y)
{
    if (x < sPanel[0] || x >= sPanel[2] || y < sPanel[1] || y >= sPanel[3])
        return -1;
    return static_cast<int>((y - sPanel[1]) / RowHeight());
}

// Keys, the pad and the mouse; true when the right button asks to go back.
bool HandleInput(f32 left, f32 top, f32 right, f32 bottom, f32 ui)
{
    const f32 height = bottom - top;
    const f32 centreX = (left + right) / 2, centreY = (top + bottom) / 2;
    // Moved by the arrows or WASD while held, the left stick or the d-pad, dragged by the mouse; zoomed by its wheel, under
    // the pointer, and the right stick.
    const Uint64 now = SDL_GetTicks();
    const f32 dt = sCityTicks ? fminf((now - sCityTicks) / 1000.0f, 0.1f) : 0.0f;
    sCityTicks = now;
    float mouseX = 0, mouseY = 0;
    int leftClicks = 0, rightClicks = 0, wheel = 0;
    bool down;
    // On a HUD screen of its own, its pointer alone: the keys, sticks and mouse are the menu's beside it.
    if (PortHudScreen::LayoutPixels())
    {
        // Its press counts as a click, as the mouse's button going down.
        static bool sWasDown;
        down = PortHudScreen::Pointer(&mouseX, &mouseY);
        leftClicks = down && !sWasDown;
        sWasDown = down;
    }
    else
    {
        f32 moveX, moveY, aimX, aimY;
        port_TwinStickInput(&moveX, &moveY, &aimX, &aimY);
        moveX += (port_DikHeld(DIK_RIGHT) || port_DikHeld(DIK_D)) - (port_DikHeld(DIK_LEFT) || port_DikHeld(DIK_A));
        moveY += (port_DikHeld(DIK_DOWN) || port_DikHeld(DIK_S)) - (port_DikHeld(DIK_UP) || port_DikHeld(DIK_W));
        if (sTyping)
            moveX = moveY = aimY = 0;
        moveX = fminf(fmaxf(moveX, -1.0f), 1.0f);
        moveY = fminf(fmaxf(moveY, -1.0f), 1.0f);
        sCityX += moveX * sCityAcross * 0.75f * dt;
        sCityY += moveY * sCityAcross * 0.75f * dt;
        if (fabsf(aimY) > 0.2f)
        {
            ZoomCity(-aimY * 4.0f * dt);
        }
        port_TakeMouse(&mouseX, &mouseY, &leftClicks, &rightClicks, &wheel);
        down = port_MouseLeftDown();
    }
    sPointerX = mouseX;
    sPointerY = mouseY;
    const int row = PanelRow(mouseX, mouseY);
    if (leftClicks && !sCityDragging && row >= 0 && (!sLegend || row == 0))
    {
        Filter(row);
        return false;
    }
    if (leftClicks)
        sTyping = false;
    const bool inside = mouseX >= left && mouseX < right && mouseY >= top && mouseY < bottom;
    if (wheel && inside)
    {
        ZoomCity(static_cast<f32>(wheel), mouseX - centreX, mouseY - centreY, height);
    }
    if (down && (sCityDragging || inside))
    {
        if (sCityDragging)
        {
            sCityX -= (mouseX - sCityMouseX) * sCityAcross / height;
            sCityY -= (mouseY - sCityMouseY) * sCityAcross / height;
            sCityDragTravel += fabsf(mouseX - sCityMouseX) + fabsf(mouseY - sCityMouseY);
        }
        else
        {
            sCityDragTravel = 0;
        }
        sCityDragging = true;
        sCityMouseX = mouseX;
        sCityMouseY = mouseY;
    }
    else
    {
        // A click, not a drag: a button's, else the waypoint there, or none if it was on it. A tap of a touchpad can press
        // and release between two frames, never seen down: its press counted (leftClicks) at the pointer.
        const bool click = sCityDragging ? sCityDragTravel < 6.0f * ui : leftClicks > 0;
        const f32 clickX = sCityDragging ? sCityMouseX : mouseX, clickY = sCityDragging ? sCityMouseY : mouseY;
        const s32 button = click ? ButtonAt(clickX, clickY) : -1;
        if (button == 0 || button == 1)
        {
            ZoomCity(button == 0 ? 1.0f : -1.0f);
        }
        else if (button == 2)
        {
            CentreCityMap();
        }
        else if (click && clickX >= left && clickX < right && clickY >= top && clickY < bottom)
        {
            const f32 blocksPerPixel = sCityAcross / height;
            Select(clickX, clickY, sCityX + (clickX - centreX) * blocksPerPixel, sCityY + (clickY - centreY) * blocksPerPixel);
        }
        sCityDragging = false;
    }
    // The view's middle stays on the land, so the cross can reach any of it at any zoom.
    f32 land[4];
    LandBounds(land);
    sCityX = fminf(fmaxf(sCityX, land[0]), land[2]);
    sCityY = fminf(fmaxf(sCityY, land[1]), land[3]);
    sCityNear = 7.0f * ui * sCityAcross / height; // about the waypoint mark's size
    return rightClicks > 0;
}

// The districts' names in the HUD's text font (the zone name font is hollow, made for a banner), largest first,
// each at its area's middle clear of other names, the markers and the buttons, else just above or below; smaller
// zoomed out, but never under the font's own size.
void DrawLabels(const View& v, const std::vector<Spot>& spots)
{
    const u16 font = static_cast<u16>(gStyleTextFont);
    const f32 scale = fmaxf(v.mUi / 1.5f * fminf(fmaxf(v.mPixelsPerBlock / 8.0f, 0.6f), 1.0f), 1.0f);
    const f32 height = GetLineSpacingFromFontType(font) * scale;
    struct Box
    {
        f32 mL, mT, mR, mB;
    };
    std::vector<Box> placed;
    const auto clear = [&](const Box& b) {
        const f32* k = sCityButtons;
        if (b.mL < v.mHole[0] || b.mR > v.mHole[2] || b.mT < v.mHole[1] || b.mB > v.mHole[3] ||
            (b.mL < k[2] && k[0] < b.mR && b.mT < k[3] && k[1] < b.mB))
        {
            return false;
        }
        for (const Box& o : placed)
        {
            if (b.mL < o.mR && o.mL < b.mR && b.mT < o.mB && o.mT < b.mB)
            {
                return false;
            }
        }
        for (const Spot& s : spots)
        {
            if (s.mX + s.mRadius > b.mL && s.mX - s.mRadius < b.mR && s.mY + s.mRadius > b.mT && s.mY - s.mRadius < b.mB)
            {
                return false;
            }
        }
        return true;
    };
    for (const District& d : sDistricts)
    {
        f32 x, y, out;
        if (sqrtf(d.mArea) * v.mPixelsPerBlock < 30.0f * fmaxf(v.mUi / 1.5f, 1.0f) || !ToScreen(v, d.mX, d.mY, 0.0f, 1.0f, &x, &y, &out))
        {
            continue;
        }
        wchar_t* pName = const_cast<wchar_t*>(d.mName);
        const f32 width = Frontend::GetMaxTextWidth(pName, font) * scale;
        const f32 shifts[3] = {0.0f, -height, height};
        for (f32 shift : shifts)
        {
            const Box b = {x - width / 2, y - height / 2 + shift, x + width / 2, y + height / 2 + shift};
            if (clear(b))
            {
                placed.push_back(b);
                DrawString(pName, Fix16(b.mL), Fix16(b.mT), font, Fix16(scale), palette_types_enum::sprites_2, 0, 0, 0);
                break;
            }
        }
    }
}

// The key: the kinds of pins, phones and targets the level has now, then each gang's territory by its name.
void BuildKey()
{
    sKey.clear();
    sKey.push_back(KeyRow{kPictureLook, kArrowSlot, 0, L"YOU"});
    sKey.push_back(KeyRow{kWaypointLook, kGreyBlipSlot, 0, L"WAYPOINT"});
    bool target = false, phones[4] = {}, locked = false, info = false;
    for (Hud_Arrow& arrow : gHud_2B00->mArrows.mArray)
    {
        const Hud_ArrowTargets& t = arrow.mTargets;
        if (arrow.HasNeitherTarget())
        {
            continue;
        }
        const bool job = t.mArrowColour >= 1 && t.mArrowColour <= 3;
        target |= !t.mGangInfo.mGang;
        info |= t.mGangInfo.mGang && !job;
        if (t.mGangInfo.mGang && job)
        {
            phones[t.mArrowColour] = true;
            locked |= !PhoneAvailable(t);
        }
    }
    if (target)
    {
        sKey.push_back(KeyRow{kTargetLook, kGreyBlipSlot, 0, L"JOB TARGET"});
    }
    const struct
    {
        s32 mColour;
        const wchar_t* mName;
    } kPhones[] = {{3, L"EASY JOB"}, {1, L"MEDIUM JOB"}, {2, L"HARD JOB"}};
    for (const auto& phone : kPhones)
    {
        if (phones[phone.mColour])
        {
            sKey.push_back(KeyRow{kPhoneLook, kGreyBlipSlot, phone.mColour, phone.mName});
        }
    }
    if (locked)
    {
        sKey.push_back(KeyRow{kLockedLook, kGreyBlipSlot, 2, L"NEEDS MORE RESPECT"});
    }
    if (info)
    {
        sKey.push_back(KeyRow{kPhoneLook, kGreyBlipSlot, 0, L"GANG INFORMATION"});
    }
    const struct
    {
        Slot mSlot;
        const wchar_t* mName;
    } kPins[] = {{kSaveSlot, L"CHURCH - SAVE"}, {kGarageSlot, L"GARAGE"}, {kCraneSlot, L"CRANE"}, {kStationSlot, L"TRAIN STATION"},
                 {kPoliceSlot, L"POLICE CAR"}, {kAmbulanceSlot, L"AMBULANCE"},
                 {kFireTruckSlot, L"FIRE TRUCK"}, {kTankSlot, L"TANK"}};
    for (const auto& kind : kPins)
    {
        for (const Pin& pin : sPins)
        {
            if (pin.mSlot == kind.mSlot)
            {
                sKey.push_back(KeyRow{kPictureLook, kind.mSlot, 0, kind.mName});
                break;
            }
        }
    }
    for (const Gang* pGang : sGangs)
    {
        f32 rgb[3];
        if (GangColour(pGang->mArrowColour, rgb))
        {
            KeyRow row = {kTerritoryLook, kGreyBlipSlot, pGang->mArrowColour, L"TERRITORY", {}};
            // The gang's name as the game writes it in its job briefs (Gang::GetArrowColourText).
            char key[16];
            snprintf(key, sizeof(key), "ganga%d", row.mValue);
            if (gText_0x14 && gText_0x14->KeyExists(key))
            {
                wcsncpy(row.mGangName, gText_0x14->Find(key), 31);
                gText_0x14->StrToUpper(row.mGangName);
            }
            sKey.push_back(row);
        }
    }
    sKey.push_back(KeyRow{kExploredLook, kStyledSlot, 0, L"EXPLORED"});
    sKey.push_back(KeyRow{kExploredLook, kStyledSlot, 1, L"NOT EXPLORED"});
}

// The buttons as keys of the frame's metal, each as large as its third of the row holds.
void DrawButtons(f32 ui)
{
    const f32* b = sCityButtons;
    if (b[2] <= b[0])
    {
        return;
    }
    const s32 scale = IconView(ui).mScale;
    const Slot kKeys[3] = {kZoomInSlot, kZoomOutSlot, kButtonSlot};
    const f32 w = (b[2] - b[0]) / 3, gap = 2.0f * ui;
    for (s32 i = 0; i < 3; i++)
    {
        const Picture& p = sPictures[kKeys[i]][scale];
        const f32 l = b[0] + i * w + gap / 2, r = b[0] + (i + 1) * w - gap / 2;
        const f32 x = (l + r) / 2, y = (b[1] + b[3]) / 2;
        const f32 k = fminf((r - l) / p.mWidth, (b[3] - b[1]) / p.mHeight);
        DrawTurned(kKeys[i], scale, x, y, k, 0.0f, Rgba(1, 1, 1, 1));
        if (kKeys[i] == kButtonSlot)
        {
            DrawTurned(kArrowSlot, scale, x, y, k, 0.0f, Rgba(1, 1, 1, 1));
        }
    }
}
} // namespace

void ResetCityMap()
{
    sCityAcross = 0;
    sKey.clear();
    sItems.clear();
    sHits.clear();
    sQuery.clear();
    spCitySprite = NULL;
}
#endif

void OpenCityMap()
{
#if defined(GTA2_PORT_SDL)
    if (ReadySprite())
    {
        BuildStyled();
        BuildKey();
        sItems = CityItems();
    }
    // Fitted to the land once the page's size is known (DrawCityBase): the whole city, or a bonus level's island.
    sHits.clear();
    sTyping = sLegend = false;
    sCityFit = true;
    sCityAcross = kMapBlocks;
    sCityDragging = false;
    sCityTicks = 0;
    // The clicks and wheel turns from before it opened are not the MAP's.
    int left, right, wheel;
    float x, y;
    port_TakeMouse(&x, &y, &left, &right, &wheel);
#endif
}

void CentreCityMap()
{
#if defined(GTA2_PORT_SDL)
    if (const Sprite* pSprite = ReadySprite())
    {
        sCityX = ToF(pSprite->mXy.x);
        sCityY = ToF(pSprite->mXy.y);
    }
#endif
}

void ZoomCityMap(s32 steps)
{
#if defined(GTA2_PORT_SDL)
    ZoomCity(static_cast<f32>(steps));
#else
    (void)steps;
#endif
}

void PanCityMap(f32 dx, f32 dy)
{
    const f32 height = sCityRect[3] - sCityRect[1];
    if (height > 0)
    {
        sCityX -= dx * sCityAcross / height;
        sCityY -= dy * sCityAcross / height;
    }
}

void PinchCityMap(f32 factor, f32 x, f32 y)
{
    const f32 height = sCityRect[3] - sCityRect[1];
    if (height > 0 && factor > 0)
    {
        ZoomCity(logf(factor) / logf(kCityZoomStep), x - (sCityRect[0] + sCityRect[2]) / 2, y - (sCityRect[1] + sCityRect[3]) / 2,
                 height);
    }
}

void CityMapRect(f32* pRect)
{
    memcpy(pRect, sCityRect, sizeof(sCityRect));
}

void ToggleCityWaypoint()
{
#if defined(GTA2_PORT_SDL)
    if (sCityAcross > 0)
    {
        Select(sCityView.mCentreX, sCityView.mCentreY, sCityX, sCityY);
    }
#endif
}

bool DrawCityBase(f32 left, f32 top, f32 right, f32 bottom, f32 ui, const f32* pButtons)
{
#if defined(GTA2_PORT_SDL)
    spCitySprite = ReadySprite();
    if (!spCitySprite || sCityAcross <= 0)
    {
        spCitySprite = NULL;
        return false;
    }
    const f32 width = right - left, height = bottom - top;
    memcpy(sCityButtons, pButtons, sizeof(sCityButtons));
    sCityRect[0] = left, sCityRect[1] = top, sCityRect[2] = right, sCityRect[3] = bottom;
    // The whole city fits in the page at the furthest zoom, whatever its shape.
    sCityMaxAcross = kMapBlocks * 1.05f * fmaxf(1.0f, height / width);
    if (sCityFit)
    {
        sCityFit = false;
        f32 land[4];
        LandBounds(land);
        sCityX = (land[0] + land[2]) / 2;
        sCityY = (land[1] + land[3]) / 2;
        sCityAcross = fminf(fmaxf(fmaxf(land[3] - land[1], (land[2] - land[0]) * height / width) * 1.06f, kCityMinAcross), sCityMaxAcross);
        // A screen too small to show the whole land readably opens round the player.
        if (!sTyping && sQuery.empty() && height / sCityAcross < kCityOpenPixelsPerBlock)
        {
            sCityAcross = height / kCityOpenPixelsPerBlock;
            sCityX = ToF(spCitySprite->mXy.x);
            sCityY = ToF(spCitySprite->mXy.y);
        }
    }
    const bool back = HandleInput(left, top, right, bottom, ui);

    View& v = sCityView;
    v = IconView(ui);
    v.mHole[0] = left;
    v.mHole[1] = top;
    v.mHole[2] = right;
    v.mHole[3] = bottom;
    v.mCentreX = (left + right) / 2;
    v.mCentreY = (top + bottom) / 2;
    v.mPlayerX = sCityX;
    v.mPlayerY = sCityY;
    v.mPixelsPerBlock = height / sCityAcross;
    port_ClipMinimap(v.mHole);
    DrawMap(v, true);
    DrawUnexplored(v);
    port_ClipMinimap(NULL);
    return back;
#else
    (void)left;
    (void)top;
    (void)right;
    (void)bottom;
    (void)ui;
    (void)pButtons;
    return false;
#endif
}

bool CitySearchKey(s32 key)
{
#if defined(GTA2_PORT_SDL)
    if (key == DIK_TAB)
        Filter(0);
    else if (sTyping)
    {
        if (key == DIK_ESCAPE || key == DIK_RETURN)
            sTyping = false;
        else if (key == DIK_BACK && !sQuery.empty())
            sQuery.pop_back();
        else if (key == DIK_DELETE)
            sQuery.clear();
        else if (sQuery.size() < 32)
        {
            // DIK codes describe physical keys in keyboard row order.
            if (key >= DIK_Q && key <= DIK_P) sQuery += "QWERTYUIOP"[key - DIK_Q];
            else if (key >= DIK_A && key <= DIK_L) sQuery += "ASDFGHJKL"[key - DIK_A];
            else if (key >= DIK_Z && key <= DIK_M) sQuery += "ZXCVBNM"[key - DIK_Z];
            else if (key >= DIK_1 && key <= DIK_0) sQuery += "1234567890"[key - DIK_1];
            else if (key == DIK_SPACE) sQuery += ' ';
            else if (key == DIK_MINUS) sQuery += '-';
        }
    }
    else if (key == DIK_F || key == DIK_SLASH)
    {
        sLegend = false;
        Filter(1);
    }
    else if (key == DIK_0)
        Filter(2);
    else if (key >= DIK_1 && key < DIK_1 + LayerCount)
        Filter(3 + key - DIK_1);
    else
        return false;
    return true;
#else
    return false;
#endif
}

#if defined(GTA2_PORT_SDL)
void CityPanel(float left, float top, float right, float bottom)
{
    sPanel[0] = left;
    sPanel[1] = top;
    sPanel[2] = right;
    sPanel[3] = bottom;
}

bool CityLegend()
{
    return sLegend;
}

bool CityTarget(bool phone, float x, float y, float wx, float wy, float wz)
{
    CityItem target{Phones, wx, wy, wz, phone ? "PHONE" : "JOB TARGET"};
    if (phone && !Matches(target))
        return false;
    sHits.push_back({x, y, 7 * sCityView.mUi, target});
    return true;
}

static void Label(const std::string& text, float x, float mid, float width, float height)
{
    wchar_t buffer[96] = {};
    for (size_t i = 0; i < text.size() && i + 1 < GTA2_COUNTOF(buffer); ++i)
        buffer[i] = text[i];
    const float scale = fminf(height / GetLineSpacingFromFontType(gDebugFont),
                              width / fmaxf(1, Frontend::GetMaxTextWidth(buffer, gDebugFont)));
    DrawString(buffer, Fix16(x), Fix16(mid - GetLineSpacingFromFontType(gDebugFont) * scale / 2),
               gDebugFont, Fix16(scale), palette_types_enum::sprites_2, 0, 0, 0);
}

static void DrawFilters(int results)
{
    const float row = RowHeight(), left = sPanel[0], right = sPanel[2];
    if (row <= 0)
        return;
    for (int i = 0; i < (sLegend ? 1 : kRows); ++i)
    {
        const float y = sPanel[1] + i * row;
        std::string text;
        bool active = false;
        if (!i)
            text = sLegend ? "TAB - FILTERS" : "TAB - LEGEND";
        else if (i == 1)
        {
            text = sTyping ? sQuery + "_" : sQuery.empty() ? "F - SEARCH" : sQuery;
            active = sTyping || !sQuery.empty();
        }
        else if (i == 2)
            text = "0 - SHOW ALL";
        else if (i == kRows - 1)
            text = std::to_string(results) + " FOUND";
        else
        {
            active = !(sHidden & (1u << (i - 3)));
            text = std::to_string(i - 2) + (active ? " ON  " : " OFF ") + kLayers[i - 3];
        }
        const bool hover = PanelRow(sPointerX, sPointerY) == i;
        DrawRect(left, y + 1, right, y + row - 1, hover ? Rgba(.28f,.33f,.36f,1) :
                 active ? Rgba(.03f,.25f,.24f,1) : Rgba(.09f,.1f,.12f,1));
        Label(text, left + 5, y + row / 2, right - left - 10, row * .62f);
    }
}
#endif

void DrawCityMarkers()
{
#if defined(GTA2_PORT_SDL)
    if (!spCitySprite)
    {
        return;
    }
    const View& v = sCityView;
    const f32 ui = v.mUi;
    // Under the markers where they are over the map, so that none is hidden.
    DrawButtons(ui);
    port_ClipMinimap(v.mHole);
    const f32 z = ToF(spCitySprite->mZpos);
    std::vector<Spot> spots;
    sHits.clear();
    int results = 0;
    const float size = sQuery.empty() ? fminf(16 * ui, fmaxf(10 * ui, 3 * v.mPixelsPerBlock)) : 16 * ui;
    for (const auto& item : sItems)
    {
        if (!Matches(item))
            continue;
        ++results;
        float x, y, edge;
        if (ToScreen(v, item.x, item.y, 0, 1, &x, &y, &edge))
        {
            // Some pickups are vertically stacked, e.g. oil and mines in
            // Industrial. Separate the symbols but keep both GPS positions.
            for (auto& other : sHits)
            {
                if (other.item.x == item.x && other.item.y == item.y && other.item.z != item.z)
                {
                    other.x = fmaxf(v.mHole[0] + size / 2, x - size * .57f);
                    x = other.x + size * 1.14f;
                    if (x + size / 2 > v.mHole[2])
                    {
                        x = v.mHole[2] - size / 2;
                        other.x = x - size * 1.14f;
                    }
                    break;
                }
            }
            sHits.push_back({x, y, size * .65f, item});
        }
    }
    // Wang Cars bays are one block apart. Spread the visible cars at
    // low zoom, moving only their symbols and click areas, not GPS pins.
    if (v.mPixelsPerBlock < size)
    {
        std::vector<Hit*> bays;
        for (Hit& hit : sHits)
            if (hit.item.wangReward)
                bays.push_back(&hit);
        if (bays.size() > 1)
        {
            const float width = size * (bays.size() - 1);
            const float centre = (bays.front()->x + bays.back()->x) / 2;
            const float left = fmaxf(v.mHole[0] + size / 2, fminf(centre - width / 2, v.mHole[2] - size / 2 - width));
            for (size_t i = 0; i < bays.size(); ++i)
                bays[i]->x = left + i * size;
        }
    }
    for (const Hit& h : sHits)
        spots.push_back({h.x, h.y, size / 2});
    const size_t symbols = sHits.size();
    DrawMarkers(v, z, true, &spots);
    sHits.resize(symbols);
    f32 px, py, out;
    const bool player = ToScreen(v, ToF(spCitySprite->mXy.x), ToF(spCitySprite->mXy.y), 6.0f * ui, 1e9f, &px, &py, &out);
    spots.push_back(Spot{px, py, 12.0f * ui});
    DrawLabels(v, spots);
    for (const Hit& h : sHits)
    {
        if (h.item.icon != kNumSlots)
            DrawIcon(v, h.item.icon, h.x, h.y, Rgba(1, 1, 1, 1));
        else
            DrawItemSprite(h.item, h.x, h.y, size);
        if (h.item.layer == Frenzies && h.item.car >= 0)
        {
            static const CityItem skull{Frenzies, 0, 0, 0, "", objects::kill_frenzy_icon_286};
            DrawItemSprite(skull, h.x + size * .35f, h.y - size * .3f, size * .6f);
        }
    }
    DrawMarkers(v, z, true);
    // The cross at the middle, where Enter puts the waypoint.
    const f32 arm = 6.0f * ui, thin = 0.5f * ui;
    DrawRect(v.mCentreX - arm, v.mCentreY - thin, v.mCentreX + arm, v.mCentreY + thin, Rgba(1, 1, 1, 0.7f));
    DrawRect(v.mCentreX - thin, v.mCentreY - arm, v.mCentreX + thin, v.mCentreY + arm, Rgba(1, 1, 1, 0.7f));
    if (player)
    {
        View big = v;
        big.mUi = ui * 1.5f;
        big.mScale = 1;
        DrawPlayer(big, spCitySprite, px, py);
    }
    if (const Hit* h = Nearest(sPointerX, sPointerY))
    {
        const float w = fminf(v.mHole[2] - v.mHole[0], 135 * ui);
        const float x = fmaxf(v.mHole[0], fminf(h->x - w / 2, v.mHole[2] - w));
        const float y = h->y < v.mHole[1] + 30 * ui ? h->y + 19 * ui : h->y - 19 * ui;
        DrawRect(x, y - 8 * ui, x + w, y + 8 * ui, Rgba(.02f,.14f,.17f,.97f));
        auto label = h->item.name;
        if (h->item.z >= 0)
            label += "  LV " + std::to_string(static_cast<int>(roundf(h->item.z)));
        Label(label, x + 4 * ui, y, w - 8 * ui, 11 * ui);
    }
    port_ClipMinimap(NULL);
    DrawFilters(results + static_cast<int>(sHits.size() - symbols));
#endif
}

const wchar_t* LegendName(s32 i)
{
#if defined(GTA2_PORT_SDL)
    if (i < 0 || i >= static_cast<s32>(sKey.size()))
    {
        return NULL;
    }
    const KeyRow& row = sKey[static_cast<size_t>(i)];
    return row.mGangName[0] ? row.mGangName : row.mName;
#else
    (void)i;
    return NULL;
#endif
}

void DrawLegendIcon(s32 i, f32 x, f32 y, f32 ui)
{
#if defined(GTA2_PORT_SDL)
    if (!LegendName(i))
    {
        return;
    }
    const KeyRow& row = sKey[static_cast<size_t>(i)];
    const View v = IconView(ui);
    switch (row.mLook)
    {
        case kTargetLook:
            DrawIcon(v, row.mSlot, x, y, TargetColour(1.0f), kTargetSize);
            break;
        case kPhoneLook:
        case kLockedLook:
            DrawPhone(v, row.mValue, x, y, row.mLook == kLockedLook ? kLockedAlpha : 1.0f);
            break;
        case kWaypointLook:
            DrawIcon(v, kWaypointSlot, x, y, Rgba(1, 1, 1, 1));
            break;
        case kTerritoryLook:
        {
            // The territory's tint behind its gang's icon.
            f32 rgb[3];
            GangColour(row.mValue, rgb);
            const f32 w = 7.0f * ui, h = 5.0f * ui;
            DrawRect(x - w - ui, y - h - ui, x + w + ui, y + h + ui, Rgba(0, 0, 0, 1));
            DrawRect(x - w, y - h, x + w, y + h, Rgba(rgb[0], rgb[1], rgb[2], 1));
            DrawGangIcon(v, row.mValue, x, y, 9.0f);
            break;
        }
        case kExploredLook:
        {
            // A patch of the MAP round the player, darkened as the MAP is for the unexplored.
            const Sprite* pSprite = PlayerSprite();
            const f32 w = 7.0f * ui, h = 5.0f * ui;
            const f32 u = pSprite ? ToF(pSprite->mXy.x) / kMapBlocks : 0.5f, t = pSprite ? ToF(pSprite->mXy.y) / kMapBlocks : 0.5f;
            const f32 du = 7.0f / kMapBlocks, dv = 5.0f / kMapBlocks;
            const f32 l = x - w, r = x + w, top = y - h, b = y + h;
            const f32 xyuv[24] = {l, top, u - du, t - dv, r, top, u + du, t - dv, r, b, u + du, t + dv,
                                  l, top, u - du, t - dv, r, b, u + du, t + dv, l, b, u - du, t + dv};
            const u32 white = Rgba(1, 1, 1, 1);
            const u32 colours[6] = {white, white, white, white, white, white};
            DrawRect(l - ui, top - ui, r + ui, b + ui, Rgba(0, 0, 0, 1));
            DrawPicture(kStyledSlot, 0, xyuv, colours, 6);
            if (row.mValue)
            {
                DrawRect(l, top, r, b, Rgba(0, 0, 0, kUnexploredShade));
            }
            break;
        }
        default:
            DrawIcon(v, row.mSlot, x, y, Rgba(1, 1, 1, 1));
            break;
    }
#else
    (void)i;
    (void)x;
    (void)y;
    (void)ui;
#endif
}

void DrawShade(f32 left, f32 top, f32 right, f32 bottom)
{
#if defined(GTA2_PORT_SDL)
    DrawRect(left, top, right, bottom, Rgba(0.0f, 0.0f, 0.0f, 1.0f));
#else
    (void)left;
    (void)top;
    (void)right;
    (void)bottom;
#endif
}
} // namespace PortMinimap
