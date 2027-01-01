// What the minimap and the MAP show, read from the level: the map's picture from its blocks and lid tiles, the pins,
// the gangs' territories and colours, the districts' names, and the waypoint.
#include "minimap.hpp"
#include "view.hpp"
#include "minimap_internal.hpp"
#include "map_navigation.hpp"
#include "retry.hpp"
#if defined(GTA2_PORT_SDL)
#include "token_gps.hpp"
#include "foot_autopilot.hpp"
#include "input_bits.hpp"
#include "wang_cars.hpp"
#include "autosave.hpp"
#include "Car.hpp"
#include "Cranes.hpp"
#include "DoorPool.hpp"
#include "Game.hpp"
#include "GameSession.hpp"
#include "Gang.hpp"
#include "Hud.hpp"
#include "ObjectPool.hpp"
#include "Ped.hpp"
#include "Player.hpp"
#include "ScriptManager.hpp"
#include "ScriptThread.hpp"
#include "TextTable.hpp"
#include "block_face.hpp"
#include "enums.hpp"
#include "gtx_0x106C.hpp"
#include "map_0x370.hpp"
#include "png.hpp"
#include "sprite.hpp"
#include "winmain.hpp"
#include <math.h>
#include <string.h>
#include <algorithm>
#include <array>
#endif

namespace PortMinimap
{
#if defined(GTA2_PORT_SDL)
RoadMap sRoads;

namespace
{
// The markers, pins and frames: original art from port/docs/minimap/assets (tools/make_all.py, tools/fullmap.py,
// tools/make_frames.py, tools/make_buttons.py), at 1x and 2x.
const unsigned char kScannerFrame1x[] = {
#embed "../resources/minimap/scanner_frame_1x.png"
};
const unsigned char kScannerFrame2x[] = {
#embed "../resources/minimap/scanner_frame_2x.png"
};
const unsigned char kScannerGlass1x[] = {
#embed "../resources/minimap/scanner_glass_1x.png"
};
const unsigned char kScannerGlass2x[] = {
#embed "../resources/minimap/scanner_glass_2x.png"
};
const unsigned char kScannerLampGang1x[] = {
#embed "../resources/minimap/scanner_lamp_gang_1x.png"
};
const unsigned char kScannerLampGang2x[] = {
#embed "../resources/minimap/scanner_lamp_gang_2x.png"
};
const unsigned char kScannerLampHostile1x[] = {
#embed "../resources/minimap/scanner_lamp_hostile_1x.png"
};
const unsigned char kScannerLampHostile2x[] = {
#embed "../resources/minimap/scanner_lamp_hostile_2x.png"
};
const unsigned char kRadarFrame1x[] = {
#embed "../resources/minimap/radar_frame_1x.png"
};
const unsigned char kRadarFrame2x[] = {
#embed "../resources/minimap/radar_frame_2x.png"
};
const unsigned char kArrow1x[] = {
#embed "../resources/minimap/player_arrow_1x.png"
};
const unsigned char kArrow2x[] = {
#embed "../resources/minimap/player_arrow_2x.png"
};
const unsigned char kBlip1x[] = {
#embed "../resources/minimap/blip_1x.png"
};
const unsigned char kBlip2x[] = {
#embed "../resources/minimap/blip_2x.png"
};
const unsigned char kSave1x[] = {
#embed "../resources/minimap/save_1x.png"
};
const unsigned char kSave2x[] = {
#embed "../resources/minimap/save_2x.png"
};
const unsigned char kGarage1x[] = {
#embed "../resources/minimap/garage_1x.png"
};
const unsigned char kGarage2x[] = {
#embed "../resources/minimap/garage_2x.png"
};
const unsigned char kStation1x[] = {
#embed "../resources/minimap/station_1x.png"
};
const unsigned char kStation2x[] = {
#embed "../resources/minimap/station_2x.png"
};
const unsigned char kCrane1x[] = {
#embed "../resources/minimap/crane_1x.png"
};
const unsigned char kCrane2x[] = {
#embed "../resources/minimap/crane_2x.png"
};
const unsigned char kPhoneGreen1x[] = {
#embed "../resources/minimap/phone_green_1x.png"
};
const unsigned char kPhoneGreen2x[] = {
#embed "../resources/minimap/phone_green_2x.png"
};
const unsigned char kPhoneYellow1x[] = {
#embed "../resources/minimap/phone_yellow_1x.png"
};
const unsigned char kPhoneYellow2x[] = {
#embed "../resources/minimap/phone_yellow_2x.png"
};
const unsigned char kPhoneRed1x[] = {
#embed "../resources/minimap/phone_red_1x.png"
};
const unsigned char kPhoneRed2x[] = {
#embed "../resources/minimap/phone_red_2x.png"
};
const unsigned char kPhoneInfo1x[] = {
#embed "../resources/minimap/phone_info_1x.png"
};
const unsigned char kPhoneInfo2x[] = {
#embed "../resources/minimap/phone_info_2x.png"
};
const unsigned char kWaypoint1x[] = {
#embed "../resources/minimap/waypoint_1x.png"
};
const unsigned char kWaypoint2x[] = {
#embed "../resources/minimap/waypoint_2x.png"
};
const unsigned char kZoomIn1x[] = {
#embed "../resources/minimap/button_plus_1x.png"
};
const unsigned char kZoomIn2x[] = {
#embed "../resources/minimap/button_plus_2x.png"
};
const unsigned char kZoomOut1x[] = {
#embed "../resources/minimap/button_minus_1x.png"
};
const unsigned char kZoomOut2x[] = {
#embed "../resources/minimap/button_minus_2x.png"
};
const unsigned char kButton1x[] = {
#embed "../resources/minimap/button_blank_1x.png"
};
const unsigned char kButton2x[] = {
#embed "../resources/minimap/button_blank_2x.png"
};

struct Art
{
    template <size_t N1, size_t N2>
    Art(Slot slot, const unsigned char (&png1x)[N1], const unsigned char (&png2x)[N2]) : mSlot(slot), mPng{png1x, png2x}, mSize{N1, N2}
    {
    }
    Slot mSlot;
    const unsigned char* mPng[2];
    size_t mSize[2];
};
const Art kArt[] = {
    {kScannerFrameSlot, kScannerFrame1x, kScannerFrame2x},
    {kScannerGlassSlot, kScannerGlass1x, kScannerGlass2x},
    {kScannerLampGangSlot, kScannerLampGang1x, kScannerLampGang2x},
    {kScannerLampHostileSlot, kScannerLampHostile1x, kScannerLampHostile2x},
    {kRadarFrameSlot, kRadarFrame1x, kRadarFrame2x},
    {kArrowSlot, kArrow1x, kArrow2x},
    {kGreyBlipSlot, kBlip1x, kBlip2x},
    {kSaveSlot, kSave1x, kSave2x},
    {kGarageSlot, kGarage1x, kGarage2x},
    {kStationSlot, kStation1x, kStation2x},
    {kCraneSlot, kCrane1x, kCrane2x},
    {kPhoneGreenSlot, kPhoneGreen1x, kPhoneGreen2x},
    {kPhoneYellowSlot, kPhoneYellow1x, kPhoneYellow2x},
    {kPhoneRedSlot, kPhoneRed1x, kPhoneRed2x},
    {kPhoneInfoSlot, kPhoneInfo1x, kPhoneInfo2x},
    {kWaypointSlot, kWaypoint1x, kWaypoint2x},
    {kZoomInSlot, kZoomIn1x, kZoomIn2x},
    {kZoomOutSlot, kZoomOut1x, kZoomOut2x},
    {kButtonSlot, kButton1x, kButton2x},
};
bool sLoaded;
bool sLoadedOk;

const s32 kLevels = 8;
// Tiles a style has (gtx_0x106C::InitTileMapping): a lid's tile above them is no picture. 1023 marks a diagonal block's
// three-sided lid (MapRenderer::DrawTriangularDiagonal); read as a tile, it would be past the style's tiles.
const s32 kStyleTiles = 992;

// The level's map, art and districts ready (Reset).
bool sBuilt;

// Logic steps until the pins are looked for again: the cranes and the gangs' respect come with the level's script,
// after the map loads.
s32 sPinCountdown;
const s32 kPinRefreshSteps = 60;

const f32 kWaypointReached = 3.0f;

// Per lid tile, -1 until worked out: the share of its texels that are see-through (colour 0), and its colour in 4x4
// cells (RGB, 0 to 1). Tiles live four to a 256 texel wide row (gtx_0x106C::get_tile), their palette is the tile's
// (palette_types_enum::tiles_1), a physical palette's colours 64 palettes apart (gtx_0x106C::GetPalData), BGRA.
f32 sTileClear[kStyleTiles];
f32 sTileCells[kStyleTiles][kTexelsPerBlock][kTexelsPerBlock][3];

void ReadTile(s32 tile)
{
    if (sTileClear[tile] >= 0.0f)
    {
        return;
    }
    const u8* pTexels = gGtx_0x106C->get_tile(static_cast<u16>(tile));
    const s16 palette = gGtx_0x106C->GetTruePalette(palette_types_enum::tiles_1, static_cast<s16>(tile));
    const u8* pPalette = gGtx_0x106C->GetPalData(gGtx_0x106C->get_phys_pal(palette));
    const s32 cell = 64 / kTexelsPerBlock;
    s32 clear = 0;
    for (s32 cy = 0; cy < kTexelsPerBlock; cy++)
    {
        for (s32 cx = 0; cx < kTexelsPerBlock; cx++)
        {
            u32 sum[3] = {0, 0, 0};
            s32 n = 0;
            for (s32 y = cy * cell; y < (cy + 1) * cell; y++)
            {
                for (s32 x = cx * cell; x < (cx + 1) * cell; x++)
                {
                    const u8 index = pTexels[y * 256 + x];
                    if (!index)
                    {
                        clear++;
                        continue;
                    }
                    const u8* pColour = pPalette + index * 256;
                    sum[0] += pColour[2];
                    sum[1] += pColour[1];
                    sum[2] += pColour[0];
                    n++;
                }
            }
            for (s32 k = 0; k < 3; k++)
            {
                sTileCells[tile][cy][cx][k] = n ? sum[k] / (n * 255.0f) : 0.0f;
            }
        }
    }
    sTileClear[tile] = clear / 4096.0f;
}

// The top lid of a column: its level (1 and 2 the ground, 3 up roofs) and face word. A mostly see-through lid above
// the ground lets the one below show, as for tree tops and wires (render_map.py), and so does a lid without a tile.
bool TopLid(s32 x, s32 y, s32* pHeight, u16* pLid)
{
    // Its column's blocks, as Map_0x370::GetBlockOrNull finds them.
    gmp_compressed_map_32* pDmap = gMap_0x370->mpDmap;
    const gmp_col_info* pCol = reinterpret_cast<const gmp_col_info*>(&pDmap->mpColumn[*pDmap->get_base(y, x)]);
    for (s32 z = (pCol->mHeight < kLevels ? pCol->mHeight : kLevels) - 1; z >= pCol->mOffset; z--)
    {
        const gmp_block_info* pBlock = &pDmap->mBlock[pCol->mBlockd[z - pCol->mOffset]];
        const s32 tile = pBlock->mLid & block_face::tile_idx_mask;
        if (!tile || tile >= kStyleTiles)
        {
            continue;
        }
        ReadTile(tile);
        if (z > 0 && sTileClear[tile] > 0.6f)
        {
            continue;
        }
        *pHeight = z;
        *pLid = pBlock->mLid;
        return true;
    }
    return false;
}

// Where the level is played: the bounds of its largest stretch of land, without the bits of land out at sea.
f32 sLand[4];

void FindLand()
{
    static s32 sRegion[kMapBlocks][kMapBlocks]; // 0 water or not yet reached, else the region's number
    memset(sRegion, 0, sizeof(sRegion));
    std::vector<s32> stack;
    s32 regions = 0, best = 0;
    sLand[0] = sLand[1] = 0;
    sLand[2] = sLand[3] = static_cast<f32>(kMapBlocks);
    for (s32 start = 0; start < kMapBlocks * kMapBlocks; start++)
    {
        if (sWater[start / kMapBlocks][start % kMapBlocks] || sRegion[start / kMapBlocks][start % kMapBlocks])
        {
            continue;
        }
        s32 size = 0, l = kMapBlocks, t = kMapBlocks, r = 0, b = 0;
        sRegion[start / kMapBlocks][start % kMapBlocks] = ++regions;
        stack.assign(1, start);
        while (!stack.empty())
        {
            const s32 x = stack.back() % kMapBlocks, y = stack.back() / kMapBlocks;
            stack.pop_back();
            size++;
            l = x < l ? x : l;
            t = y < t ? y : t;
            r = x + 1 > r ? x + 1 : r;
            b = y + 1 > b ? y + 1 : b;
            const s32 next[4][2] = {{x - 1, y}, {x + 1, y}, {x, y - 1}, {x, y + 1}};
            for (const auto& n : next)
            {
                if (n[0] >= 0 && n[1] >= 0 && n[0] < kMapBlocks && n[1] < kMapBlocks && !sWater[n[1]][n[0]] && !sRegion[n[1]][n[0]])
                {
                    sRegion[n[1]][n[0]] = regions;
                    stack.push_back(n[1] * kMapBlocks + n[0]);
                }
            }
        }
        if (size > best)
        {
            best = size;
            sLand[0] = static_cast<f32>(l);
            sLand[1] = static_cast<f32>(t);
            sLand[2] = static_cast<f32>(r);
            sLand[3] = static_cast<f32>(b);
        }
    }
}

void AddRoads(s32 x, s32 y, bool residential)
{
    gmp_compressed_map_32* pDmap = gMap_0x370->mpDmap;
    const gmp_col_info* pCol = reinterpret_cast<const gmp_col_info*>(&pDmap->mpColumn[*pDmap->get_base(y, x)]);
    for (s32 z = (pCol->mHeight < kLevels ? pCol->mHeight : kLevels) - 1; z >= pCol->mOffset; z--)
    {
        const gmp_block_info* pBlock = &pDmap->mBlock[pCol->mBlockd[z - pCol->mOffset]];
        const auto wallMask = [](const gmp_block_info& face) {
            return ((face.mLeft & block_face::wall) ? 1u : 0u) | ((face.mRight & block_face::wall) ? 2u : 0u) |
                   ((face.mTop & block_face::wall) ? 4u : 0u) | ((face.mBottom & block_face::wall) ? 8u : 0u);
        };
        // A fence can occupy an otherwise empty tile along a jump.
        const auto tile = pBlock->mLid & block_face::tile_idx_mask;
        const bool water = IsDeepWater(gGtx_0x106C->IsWaterTile(tile), tile, residential);
        // Match Map_0x370::FindRailwayAtCoord on this level only. Some
        // tracks have ordinary lids, and some live rails have no arrows.
        const bool railway = GET_BLOCK_TYPE(pBlock->mSlopeType) == FIELD && (pBlock->mArrows & block_arrow::green_mask);
        if (railway || gGtx_0x106C->IsElectrifiedFloorType(tile))
        {
            sRoads.BlockTrack(x, y, z, wallMask(*pBlock), railway);
            continue;
        }
        sRoads.SetFaces(x, y, z, wallMask(*pBlock), water);
        if (IS_AIR_TYPE(pBlock->mSlopeType) || water)
            continue;
        const bool ramp = IS_GRADIENT_SLOPE(pBlock->mSlopeType);
        const unsigned above = z + 1 < pCol->mHeight ? wallMask(pDmap->mBlock[pCol->mBlockd[z + 1 - pCol->mOffset]]) : 0u;
        float centre = 1, riseX = 0, riseY = 0;
        if (ramp)
        {
            const auto& slope = gGmpSlopes[GET_SLOPE_IDX(pBlock->mSlopeType)];
            const float rise = ToF(slope.mZposHigher) - ToF(slope.mZposLower);
            centre = ToF(slope.mZposLower) + rise * .5f;
            switch (slope.mGradientDirection)
            {
                case NORTH_1: riseY = -rise; break;
                case SOUTH_2: riseY = rise; break;
                case WEST_3: riseX = -rise; break;
                case EAST_4: riseX = rise; break;
            }
        }
        const unsigned walls = RoadMap::SurfaceWalls(wallMask(*pBlock), above, centre, riseX, riseY);
        sRoads.Add(x, y, z, GET_BLOCK_TYPE(pBlock->mSlopeType) == ROAD, walls, pBlock->mArrows, centre, riseX, riseY);
    }
}

// The map from the lids as seen from above (turned and flipped as the face word says), roofs lighter as they rise and
// a shadow to the bottom right of what stands higher (render_map.py's shading).
void BuildMap()
{
    sRoads.Reset();
    const bool residential = !strcmp(gGameSession.GetScriptName(), "data\\ste.scr");
    s8 (&sHeight)[kMapBlocks][kMapBlocks] = sHeights;
    static u16 sLid[kMapBlocks][kMapBlocks];
    for (f32& clear : sTileClear)
    {
        clear = -1.0f; // the level's style may differ from the last one's
    }
    for (s32 y = 0; y < kMapBlocks; y++)
    {
        for (s32 x = 0; x < kMapBlocks; x++)
        {
            AddRoads(x, y, residential);
            s32 height = 0;
            u16 lid = 0;
            sHeight[y][x] = TopLid(x, y, &height, &lid) ? static_cast<s8>(height) : -1;
            sLid[y][x] = lid;
            sWater[y][x] = sHeight[y][x] < 0 || gGtx_0x106C->IsWaterTile(lid & block_face::tile_idx_mask);
        }
    }
    LoadCityFlights(sRoads, gGameSession.GetScriptName());
    // Blocks with no lid at all (a bonus level's unused part of the grid) show as the level's most common water lid.
    std::vector<s32> waterLids(kStyleTiles, 0);
    u16 sea = 0;
    for (s32 y = 0; y < kMapBlocks; y++)
    {
        for (s32 x = 0; x < kMapBlocks; x++)
        {
            const s32 tile = sLid[y][x] & block_face::tile_idx_mask;
            if (sHeight[y][x] >= 0 && sWater[y][x] && ++waterLids[tile] > waterLids[sea & block_face::tile_idx_mask])
            {
                sea = sLid[y][x];
            }
        }
    }
    for (s32 y = 0; y < kMapBlocks && sea; y++)
    {
        for (s32 x = 0; x < kMapBlocks; x++)
        {
            if (sHeight[y][x] < 0)
            {
                sHeight[y][x] = 0;
                sLid[y][x] = sea;
            }
        }
    }
    FindLand();
    const auto heightAt = [](s32 x, s32 y) {
        x = x < 0 ? 0 : (x >= kMapBlocks ? kMapBlocks - 1 : x);
        y = y < 0 ? 0 : (y >= kMapBlocks ? kMapBlocks - 1 : y);
        return static_cast<f32>(sHeight[y][x] < 0 ? 0 : sHeight[y][x]);
    };
    Picture& map = sPictures[kMapSlot][0];
    map.mWidth = map.mHeight = kMapTexels;
    map.mPixels.assign(static_cast<size_t>(kMapTexels) * kMapTexels, Rgba(0.04f, 0.06f, 0.08f, 1.0f));
    for (s32 y = 0; y < kMapBlocks; y++)
    {
        for (s32 x = 0; x < kMapBlocks; x++)
        {
            if (sHeight[y][x] < 0)
            {
                continue;
            }
            const f32 h = heightAt(x, y);
            f32 cast = 0.0f;
            for (s32 k = 1; k <= 2; k++)
            {
                cast = fmaxf(cast, fminf(fmaxf(heightAt(x - k, y - k) - h, 0.0f), 3.0f) / (3.0f * k));
            }
            // Brighter than the lids' own colours, which are dark at this size.
            const f32 shade = 1.25f * (0.85f + 0.045f * fminf(fmaxf(h - 2.0f, 0.0f), 6.0f)) * (1.0f - 0.35f * fminf(cast, 1.0f));
            const u16 lid = sLid[y][x];
            const s32 tile = lid & block_face::tile_idx_mask;
            const bool flip = (lid & block_face::flip) != 0;
            const s32 turns = (lid >> 14) & 3; // quarter turns clockwise
            for (s32 ty = 0; ty < kTexelsPerBlock; ty++)
            {
                for (s32 tx = 0; tx < kTexelsPerBlock; tx++)
                {
                    // The tile's cell shown here: undo the turns, then the flip.
                    s32 cx = tx, cy = ty;
                    for (s32 t = 0; t < turns; t++)
                    {
                        const s32 ox = cx;
                        cx = cy;
                        cy = kTexelsPerBlock - 1 - ox;
                    }
                    if (flip)
                    {
                        cx = kTexelsPerBlock - 1 - cx;
                    }
                    const f32* c = sTileCells[tile][cy][cx];
                    map.mPixels[static_cast<size_t>(y * kTexelsPerBlock + ty) * kMapTexels + x * kTexelsPerBlock + tx] =
                        Rgba(c[0] * shade, c[1] * shade, c[2] * shade, 1.0f);
                }
            }
        }
    }
    map.mVersion++;
}

// The gangs' territories, from the map's gang zones.
void FindTurfs()
{
    sTurfs.clear();
    sGangs.clear();
    if (!gGangPool_CA8 || !gMap_0x370->mpZones)
    {
        return;
    }
    for (u16 i = 0; i < gMap_0x370->mpZones->mNumZones; i++)
    {
        const gmp_map_zone* pZone = gMap_0x370->GetZone(i);
        Gang* pGang = pZone && pZone->mZoneType == Gang_14 ? gGangPool_CA8->FindGangByName(pZone->mName) : NULL;
        // As the respect meters (GangPool::FirstGang): the zones of the police and others are no gang of the player's.
        if (pGang && pGang->mUsed && pGang->HasKillRespectChange() && pGang->mArrowColour)
        {
            sTurfs.push_back(Turf{pGang, {static_cast<f32>(pZone->mX), static_cast<f32>(pZone->mY), static_cast<f32>(pZone->mX + pZone->mW),
                                          static_cast<f32>(pZone->mY + pZone->mH)}});
            if (std::find(sGangs.begin(), sGangs.end(), pGang) == sGangs.end())
            {
                sGangs.push_back(pGang);
            }
        }
    }
}

// The districts: the navigation zones by name, each name once at the area-weighted middle of its zones.
void FindDistricts()
{
    sDistricts.clear();
    if (!gMap_0x370->mpZones || !gText_0x14)
    {
        return;
    }
    for (u16 i = 0; i < gMap_0x370->mpZones->mNumZones; i++)
    {
        gmp_map_zone* pZone = gMap_0x370->GetZone(i);
        wchar_t* pName = pZone && pZone->mZoneType == Navigation_1 && pZone->mW && pZone->mH ? pZone->get_zone_str() : NULL;
        if (!pName)
        {
            continue;
        }
        wchar_t name[48];
        wcsncpy(name, gText_0x14->StrToUpper(pName), 47);
        name[47] = 0;
        const f32 area = static_cast<f32>(pZone->mW) * pZone->mH;
        const f32 x = pZone->mX + pZone->mW / 2.0f, y = pZone->mY + pZone->mH / 2.0f;
        size_t d = 0;
        while (d < sDistricts.size() && wcscmp(sDistricts[d].mName, name))
        {
            d++;
        }
        if (d == sDistricts.size())
        {
            District district = {};
            wcscpy(district.mName, name);
            sDistricts.push_back(district);
        }
        District& district = sDistricts[d];
        // A running weighted mean: the middle so far, moved toward this zone by its share of the area.
        district.mArea += area;
        district.mX += (x - district.mX) * area / district.mArea;
        district.mY += (y - district.mY) * area / district.mArea;
    }
    // The largest first: they keep their labels where names crowd.
    std::sort(sDistricts.begin(), sDistricts.end(), [](const District& a, const District& b) { return a.mArea > b.mArea; });
}

// A pin, unless one of its kind is already within this many blocks: one for a garage's bays, a station's platforms.
void AddPin(f32 x, f32 y, Slot slot, f32 apart)
{
    for (const Pin& pin : sPins)
    {
        if (pin.mSlot == slot && fabsf(pin.mX - x) < apart && fabsf(pin.mY - y) < apart)
        {
            return;
        }
    }
    sPins.push_back(Pin{x, y, slot});
}

// The pins the level's script declares, read once per script, its commands staying as loaded. The church: an area where
// the player on foot starts a thread whose first commands save the game (THREAD_DECLARE5, then DO_SAVE_GAME, as
// tools/fullmap.py reads the .scr), at the area's centre (its touch point). The garages: the car shop bays
// (car_shop_130 objects) it sets (OBJ_DATA, opcodes 15 to 20, as tools/fullmap.py reads them).
std::vector<Pin> sScriptPins;
char sScriptName[sizeof(ScriptManager::mFullScrFileName)];

Slot VehicleSlot(s16 model)
{
    switch (model)
    {
        case car_model_enum::COPCAR: return kPoliceSlot;
        case car_model_enum::MEDICAR: return kAmbulanceSlot;
        case car_model_enum::FIRETRUK: return kFireTruckSlot;
        case car_model_enum::TANK: return kTankSlot;
        default: return kNumSlots;
    }
}

void ReadScriptPins()
{
    if (!strcmp(sScriptName, gScriptManager->mFullScrFileName))
    {
        return;
    }
    strcpy(sScriptName, gScriptManager->mFullScrFileName);
    sScriptPins.clear();
    const u16 kNumBasePointers = GTA2_COUNTOF(gScriptManager->mBasePointers);
    for (u16 i = 0; i < kNumBasePointers; i++)
    {
        const SCR_CMD_HEADER* pCmd = gScriptManager->GetBasePointer(i);
        // Fixed spawns use the declaration coordinates even after the
        // vehicle is taken. Ignore temporary cars created by mission logic.
        if (pCmd && ((pCmd->mType >= SCRCMD_PARKED_CAR_DECSET_2D && pCmd->mType <= SCRCMD_PARKED_CAR_DECSET_3D_STR) ||
                     (pCmd->mType >= SCRCMD_CAR_DECSET_2D && pCmd->mType <= SCRCMD_CAR_DECSET_3D_STR)))
        {
            const auto* car = static_cast<const SCR_CAR_DATA_DEC*>(pCmd);
            const Slot slot = VehicleSlot(car->mCarId);
            if (slot != kNumSlots && car->mTrailerId != -2)
                sScriptPins.push_back(Pin{ToF(car->mPos.x), ToF(car->mPos.y), slot});
            continue;
        }
        if (pCmd && pCmd->mType >= SCRCMD_OBJ_DECSET_2D && pCmd->mType <= SCRCMD_OBJ_DECSET_3D_STR)
        {
            const SCR_OBJ_DATA* pObj = reinterpret_cast<const SCR_OBJ_DATA*>(pCmd);
            if (pObj->mObjId == objects::car_shop_130)
            {
                sScriptPins.push_back(Pin{ToF(pObj->mPos.x), ToF(pObj->mPos.y), kGarageSlot});
            }
            continue;
        }
        if (!pCmd || pCmd->mType != SCRCMD_THREAD_DECLARE5)
        {
            continue;
        }
        const SCR_CHAR_AREA_ANY* pArea = reinterpret_cast<const SCR_CHAR_AREA_ANY*>(pCmd);
        s32 next = pArea->mThreadStartCmd;
        bool saves = false;
        for (s32 k = 0; k < 4 && next > 0 && next < kNumBasePointers && !saves; k++)
        {
            const SCR_CMD_HEADER* pThreadCmd = gScriptManager->GetBasePointer(static_cast<u16>(next));
            if (!pThreadCmd)
            {
                break;
            }
            saves = pThreadCmd->mType == SCRCMD_DO_SAVE_GAME;
            next = pThreadCmd->mCmdNext;
        }
        if (saves)
        {
            sScriptPins.push_back(Pin{ToF(pArea->mX), ToF(pArea->mY), kSaveSlot});
        }
    }
}

void FindChurches()
{
    for (const Pin& pin : sScriptPins)
    {
        if (pin.mSlot == kSaveSlot)
        {
            sPins.push_back(pin);
        }
    }
}

// The garages: car shop bays, each respraying or selling a car weapon (Car::HandleShops), in a row two blocks apart: one
// pin for the row. Those the level's script declares, wherever the player is, and those in the object pool, which a
// job's script may add.
void FindGarages()
{
    const f32 kRow = 12.0f;
    for (const Pin& pin : sScriptPins)
    {
        if (pin.mSlot == kGarageSlot)
        {
            AddPin(pin.mX, pin.mY, kGarageSlot, kRow);
        }
    }
    for (Object* pObj = gObject_2C_Pool ? gObject_2C_Pool->GetFirstUsed() : NULL; pObj; pObj = pObj->mpNext)
    {
        if (pObj->mModel == objects::car_shop_130 && pObj->mSprite)
        {
            AddPin(ToF(pObj->mSprite->mXy.x), ToF(pObj->mSprite->mXy.y), kGarageSlot, kRow);
        }
    }
}

// The cranes the level's script set up (CranePool), at their rotors.
void FindCranes()
{
    if (!gCranePool_D9C)
    {
        return;
    }
    for (s32 i = 0; i < gCranePool_D9C->mCount && i < GTA2_COUNTOF_S(gCranePool_D9C->mCranes); i++)
    {
        const Crane& crane = gCranePool_D9C->mCranes[i];
        if (crane.mRotorObj && crane.mRotorObj->mSprite)
        {
            AddPin(ToF(crane.mRotorObj->mSprite->mXy.x), ToF(crane.mRotorObj->mSprite->mXy.y), kCraneSlot, 4.0f);
        }
    }
}

// The train stations: their platforms' zones.
void FindStations()
{
    if (!gMap_0x370->mpZones)
    {
        return;
    }
    for (u16 i = 0; i < gMap_0x370->mpZones->mNumZones; i++)
    {
        const gmp_map_zone* pZone = gMap_0x370->GetZone(i);
        if (pZone && pZone->mZoneType == gmp_zone_type_enum::railway_station_platform)
        {
            AddPin(pZone->mX + pZone->mW / 2.0f, pZone->mY + pZone->mH / 2.0f, kStationSlot, 8.0f);
        }
    }
}

// Each gang's colour, the brighter half of its respect meter pip's texels (user sprite 70 plus its arrow colour, as
// tools/fullmap.py takes it): its bar's colour beside its icon on the HUD, read from the player's style once per level.
const s32 kMaxArrowColours = 16;
const f32 kMinValue = 0.85f;
f32 sGangColours[kMaxArrowColours][3];
bool sGangColourRead[kMaxArrowColours];

void ReadGangColour(s32 arrowColour)
{
    sGangColours[arrowColour][0] = -1;
    if (70 + arrowColour >= gGtx_0x106C->GetSpriteBaseOfType(sprite_types_enum::user_6))
    {
        return;
    }
    const u16 index = gGtx_0x106C->GetSpriteTrueIndex(sprite_types_enum::user_6, static_cast<s16>(70 + arrowColour));
    const sprite_index* pSprite = gGtx_0x106C->get_sprite_index(index);
    if (!pSprite || !pSprite->mpData)
    {
        return;
    }
    const s16 palette = gGtx_0x106C->GetTruePalette(palette_types_enum::sprites_2, static_cast<s16>(index));
    const u8* pPalette = gGtx_0x106C->GetPalData(gGtx_0x106C->get_phys_pal(palette));
    struct Texel
    {
        f32 mBrightness;
        f32 mRgb[3];
    };
    std::vector<Texel> texels;
    for (s32 y = 0; y < pSprite->mHeight; y++)
    {
        for (s32 x = 0; x < pSprite->mWidth; x++)
        {
            const u8 c = pSprite->mpData[y * 256 + x];
            if (c)
            {
                const u8* pColour = pPalette + c * 256;
                texels.push_back(Texel{static_cast<f32>(pColour[0] + pColour[1] + pColour[2]),
                                       {pColour[2] / 255.0f, pColour[1] / 255.0f, pColour[0] / 255.0f}});
            }
        }
    }
    if (texels.empty())
    {
        return;
    }
    std::vector<f32> sorted;
    for (const Texel& t : texels)
    {
        sorted.push_back(t.mBrightness);
    }
    std::sort(sorted.begin(), sorted.end());
    const f32 median = sorted[sorted.size() / 2];
    f32 sum[3] = {0, 0, 0};
    s32 count = 0;
    for (const Texel& t : texels)
    {
        if (t.mBrightness >= median)
        {
            for (s32 k = 0; k < 3; k++)
            {
                sum[k] += t.mRgb[k];
            }
            count++;
        }
    }
    // Its hue and saturation at a value of at least kMinValue.
    f32* rgb = sGangColours[arrowColour];
    for (s32 k = 0; k < 3; k++)
    {
        rgb[k] = sum[k] / count;
    }
    const f32 high = fmaxf(rgb[0], fmaxf(rgb[1], rgb[2]));
    if (high > 0.0f)
    {
        const f32 value = fmaxf(high, kMinValue);
        for (s32 k = 0; k < 3; k++)
        {
            rgb[k] *= value / high;
        }
    }
}
} // namespace

bool CrossingTrack(int x, int y, int z, int vx, int vy)
{
    return sBuilt && sRoads.CrossingTrack(x, y, z, vx, vy);
}

Picture sPictures[kNumSlots][2];
bool sWater[kMapBlocks][kMapBlocks];
s8 sHeights[kMapBlocks][kMapBlocks];
std::vector<Pin> sPins;
std::vector<Turf> sTurfs;
std::vector<Gang*> sGangs;
std::vector<District> sDistricts;
bool sWaypoint;
f32 sWaypointX, sWaypointY, sWaypointZ = -1;
enum class Hunt { None, Tokens, WangCars };
static Hunt sHunt = Hunt::None;
static int sLastWangCount;
int sWangNoticeTicks;
static bool sTrackingFrenzies;
static int sFrenzy = -1;
static int sLastPassed;
int sFrenzyNoticeTicks;
static int sHuntTarget = -1;
static TokenGPS sGPS;
static int sLastCollected;
int sTokenNoticeTicks;

u32 Rgba(f32 r, f32 g, f32 b, f32 a)
{
    // Compares, not fminf and fmaxf, calls on some C libraries: the map's pictures take hundreds of thousands of these.
    const auto byte = [](f32 v) { return v <= 0.0f ? 0u : v >= 1.0f ? 255u : static_cast<u32>(v * 255.0f + 0.5f); };
    return byte(r) | (byte(g) << 8) | (byte(b) << 16) | (byte(a) << 24);
}

// Outline the 9x9 pictogram itself, leaving the rest of the pin transparent.
// Rows run from the most significant pixel on the left to the right.
static void VehicleArt(Slot slot, u32 outline, u32 ink, const u16 (&rows)[9])
{
    const auto filled = [&](int x, int y) {
        return x >= 0 && x < 9 && y >= 0 && y < 9 && (rows[y] & (1u << (8 - x)));
    };
    for (int scale = 1; scale <= 2; ++scale)
    {
        Picture& p = sPictures[slot][scale - 1];
        p.mWidth = p.mHeight = 13 * scale;
        p.mPixels.resize(p.mWidth * p.mHeight);
        for (int y = 0; y < p.mHeight; ++y)
        for (int x = 0; x < p.mWidth; ++x)
        {
            const int i = x / scale - 2, j = y / scale - 2;
            u32 colour = filled(i, j) ? ink : 0;
            for (int dy = -1; !colour && dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                    if (filled(i + dx, j + dy))
                        colour = outline;
            p.mPixels[y * p.mWidth + x] = colour;
        }
    }
}

bool Load()
{
    if (sLoaded)
    {
        return sLoadedOk;
    }
    sLoaded = true;
    sLoadedOk = true;
    const u32 white = Rgba(1, 1, 1, 1);
    // Police shield, medical cross, flame and tank in side view.
    VehicleArt(kPoliceSlot, Rgba(.08f, .34f, .92f, 1), white,
               {0x010, 0x0fe, 0x1ff, 0x1ff, 0x0fe, 0x0fe, 0x07c, 0x038, 0x010});
    VehicleArt(kAmbulanceSlot, white, Rgba(.88f, .02f, .13f, 1),
               {0x038, 0x038, 0x038, 0x1ff, 0x1ff, 0x1ff, 0x038, 0x038, 0x038});
    VehicleArt(kFireTruckSlot, Rgba(.86f, .12f, .02f, 1), Rgba(1, .9f, .26f, 1),
               {0x020, 0x030, 0x038, 0x0b8, 0x0fe, 0x0ee, 0x0c6, 0x044, 0x038});
    VehicleArt(kTankSlot, Rgba(.17f, .34f, .08f, 1), Rgba(.91f, 1, .65f, 1),
               {0x000, 0x070, 0x0ff, 0x0f0, 0x1ff, 0x000, 0x1ff, 0x155, 0x0fe});
    for (const Art& art : kArt)
    {
        for (s32 s = 0; s < 2; s++)
        {
            Picture& p = sPictures[art.mSlot][s];
            sLoadedOk &= PortPng::Decode(art.mPng[s], art.mSize[s], &p.mPixels, &p.mWidth, &p.mHeight);
        }
    }
    // The blip grey: the red dome's shading, its brightest texel white, to take the targets' colour.
    for (s32 s = 0; s < 2 && sLoadedOk; s++)
    {
        Picture& grey = sPictures[kGreyBlipSlot][s];
        u32 brightest = 1;
        for (u32 c : grey.mPixels)
        {
            brightest = (c & 0xFF) > brightest ? (c & 0xFF) : brightest;
        }
        for (u32& c : grey.mPixels)
        {
            const u32 v = (c & 0xFF) * 255 / brightest;
            c = (c & 0xFF000000u) | v | (v << 8) | (v << 16);
        }
    }
    return sLoadedOk;
}

bool GangColour(s32 arrowColour, f32* pRgb)
{
    if (arrowColour <= 0 || arrowColour >= kMaxArrowColours)
    {
        return false;
    }
    if (!sGangColourRead[arrowColour])
    {
        sGangColourRead[arrowColour] = true;
        ReadGangColour(arrowColour);
    }
    if (sGangColours[arrowColour][0] < 0)
    {
        return false;
    }
    memcpy(pRgb, sGangColours[arrowColour], sizeof(sGangColours[arrowColour]));
    return true;
}

void ToggleWaypoint(f32 x, f32 y, f32 radius, f32 z)
{
    sTrackingFrenzies = false;
    sHunt = Hunt::None;
    sGPS.Cancel();
    sHuntTarget = -1;
    const bool sameLevel = z < 0 || z == sWaypointZ;
    sWaypointZ = z;
    if (sWaypoint && sameLevel && fabsf(sWaypointX - x) < radius && fabsf(sWaypointY - y) < radius)
    {
        sWaypoint = false;
        return;
    }
    sWaypoint = true;
    sWaypointX = fminf(fmaxf(x, 0.0f), static_cast<f32>(kMapBlocks));
    sWaypointY = fminf(fmaxf(y, 0.0f), static_cast<f32>(kMapBlocks));
}

// The map's own colours, each gang's territory tinted with the gang's colour and edged with it, as San Andreas shows
// the territories of its gang wars.
void BuildStyled()
{
    static s8 sTurf[kMapBlocks][kMapBlocks]; // index in sGangs and colours, -1 none
    std::vector<std::array<f32, 4>> colours; // r, g, b and how pale, by sGangs
    for (const Gang* pGang : sGangs)
    {
        std::array<f32, 4> rgb = {-1, -1, -1, 0};
        if (GangColour(pGang->mArrowColour, rgb.data()))
        {
            // How pale it is, from 0 for a strong colour to 1 for grey: a pale one lightens its territory.
            const f32 high = fmaxf(rgb[0], fmaxf(rgb[1], rgb[2])), low = fminf(rgb[0], fminf(rgb[1], rgb[2]));
            rgb[3] = fminf(fmaxf((0.6f - (high - low) / high) / 0.3f, 0.0f), 1.0f);
        }
        colours.push_back(rgb);
    }
    // Built again only when the map, the territories or their colours changed.
    static u32 sBuiltKey;
    u32 key = 2166136261u ^ sPictures[kMapSlot][0].mVersion;
    const auto mix = [&key](const void* p, size_t size) {
        for (size_t i = 0; i < size; i++)
        {
            key = (key ^ static_cast<const u8*>(p)[i]) * 16777619u;
        }
    };
    mix(colours.data(), colours.size() * sizeof(colours[0]));
    for (const Turf& turf : sTurfs)
    {
        const size_t g = std::find(sGangs.begin(), sGangs.end(), turf.mGang) - sGangs.begin();
        mix(&g, sizeof(g));
        mix(turf.mRect, sizeof(turf.mRect));
    }
    if (sPictures[kStyledSlot][0].mVersion && key == sBuiltKey)
    {
        return;
    }
    sBuiltKey = key;
    memset(sTurf, -1, sizeof(sTurf));
    for (const Turf& turf : sTurfs)
    {
        const size_t g = std::find(sGangs.begin(), sGangs.end(), turf.mGang) - sGangs.begin();
        for (s32 y = static_cast<s32>(turf.mRect[1]); y < static_cast<s32>(turf.mRect[3]) && y < kMapBlocks; y++)
        {
            for (s32 x = static_cast<s32>(turf.mRect[0]); x < static_cast<s32>(turf.mRect[2]) && x < kMapBlocks; x++)
            {
                sTurf[y][x] = static_cast<s8>(g);
            }
        }
    }
    const auto turfAt = [](s32 x, s32 y) { return x < 0 || y < 0 || x >= kMapBlocks || y >= kMapBlocks ? -1 : sTurf[y][x]; };
    Picture& styled = sPictures[kStyledSlot][0];
    styled.mPixels = sPictures[kMapSlot][0].mPixels;
    styled.mWidth = styled.mHeight = kMapTexels;
    styled.mVersion++;
    for (s32 ty = 0; ty < kMapTexels; ty++)
    {
        for (s32 tx = 0; tx < kMapTexels; tx++)
        {
            const s32 bx = tx / kTexelsPerBlock, by = ty / kTexelsPerBlock;
            const s32 g = sTurf[by][bx];
            if (g < 0 || sWater[by][bx] || colours[static_cast<size_t>(g)][0] < 0)
            {
                continue;
            }
            const f32* tint = colours[static_cast<size_t>(g)].data();
            // The territory's edge: the outer texel of a block next to another territory or none.
            const s32 sx = tx % kTexelsPerBlock, sy = ty % kTexelsPerBlock;
            const bool edge = (sx == 0 && turfAt(bx - 1, by) != g) || (sx == kTexelsPerBlock - 1 && turfAt(bx + 1, by) != g) ||
                (sy == 0 && turfAt(bx, by - 1) != g) || (sy == kTexelsPerBlock - 1 && turfAt(bx, by + 1) != g);
            u32& c = styled.mPixels[static_cast<size_t>(ty) * kMapTexels + tx];
            const f32 rgb[3] = {(c & 0xFF) / 255.0f, ((c >> 8) & 0xFF) / 255.0f, ((c >> 16) & 0xFF) / 255.0f};
            const f32 lum = 0.30f * rgb[0] + 0.59f * rgb[1] + 0.11f * rgb[2];
            const f32 k = edge ? 0.85f : 0.4f;
            f32 out[3];
            for (s32 i = 0; i < 3; i++)
            {
                // The tint keeps the map's light and shade: the gang's colour at the texel's brightness, lighter if pale.
                const f32 tinted = tint[i] * (0.3f + 1.1f * lum + (0.5f - 0.6f * lum) * tint[3]);
                out[i] = rgb[i] + (tinted - rgb[i]) * k;
            }
            c = Rgba(out[0], out[1], out[2], 1.0f);
        }
    }
}

void LandBounds(f32* pRect)
{
    memcpy(pRect, sLand, sizeof(sLand));
}

const Ped* NavigationPed()
{
    const Player* player = gGame_0x40 ? gGame_0x40->mLocalPlayer : nullptr;
    if (!player)
        return nullptr;
    // The alternate camera also shows a stand-in after death or arrest.
    // Only follow an actual remote driver with a live vehicle.
    const Ped* controlled = player->GetCameraModePed();
    if (controlled && controlled != player->mPlayerPed && !player->mWastedOrBusted &&
        player->IsRemoteControlActive() && controlled->get_car() && controlled->get_car()->mCarSprite)
        return controlled;
    return player->mPlayerPed;
}

const Sprite* PlayerSprite()
{
    const Ped* ped = NavigationPed();
    return ped && (ped->get_car() || ped->mGameObject) ? ped->GetSprite() : nullptr;
}

static FootAutopilot sDriver;

bool AutopilotMove(float& x, float& y)
{
    x = sDriver.x;
    y = sDriver.y;
    return sDriver.enabled && sDriver.Moving();
}

static const wchar_t* sAutopilotNotice;
static int sAutopilotTicks;

const wchar_t* AutopilotNotice()
{
    return sAutopilotTicks ? sAutopilotNotice : nullptr;
}

u32 AutopilotControls(u32 input, bool toggle)
{
    sDriver.ClearInput();
    if (!toggle && !sDriver.enabled)
        return input;

    const auto stop = [input](const wchar_t* notice = nullptr) {
        sDriver = {};
        sAutopilotNotice = notice;
        sAutopilotTicks = notice ? 90 : 0;
        return input;
    };
    const Ped* ped = NavigationPed();
    if (PortView::FreeCamera() || !ped || gGame_0x40->mLocalPlayer->mWastedOrBusted)
        return stop();
    if (ped->get_car() || ped->IsPedGoingToEnterCar())
        return stop(L"AUTOPILOT: YOU MUST BE ON FOOT");
    if ((toggle && sDriver.enabled) ||
        (input & (input_bit::Forward | input_bit::Backward | input_bit::Left | input_bit::Right |
                  input_bit::Attack | input_bit::HandbrakeJump | input_bit::EnterExit)))
        return stop();

    const Sprite* sprite = ReadySprite();
    f32 tx, ty, tz;
    if (!sprite || !RouteTarget(tx, ty, tz))
        return stop(toggle ? L"AUTOPILOT: SELECT A GPS TARGET" : nullptr);
    if (toggle)
    {
        sDriver = {};
        sDriver.enabled = true;
        sDriver.waypoint = sWaypoint;
        sDriver.targetX = tx;
        sDriver.targetY = ty;
        sDriver.targetZ = tz;
        sAutopilotTicks = 0;
    }
    // A hunt may select another pickup on the very next update.
    if (sDriver.waypoint != sWaypoint || (sWaypoint && (tx != sDriver.targetX || ty != sDriver.targetY || tz != sDriver.targetZ)))
        return stop();

    const float x = ToF(sprite->mXy.x), y = ToF(sprite->mXy.y), z = ToF(sprite->mZpos);
    // Wait for a matching pedestrian route, even with all GPS overlays hidden.
    if (sWaypoint && (TrackingTokens() || TrackingWangCars()))
    {
        if (!sRoads.Targets(tx, ty, tz) || !sRoads.Advance(x, y, z, false, ped->get_health()))
            return input;
    }
    else if (!UpdateGPS(*sprite, tx, ty, tz))
        return input;

    if (sRoads.NeedsCarJump())
        return stop(L"AUTOPILOT: THIS ROUTE REQUIRES A CAR");
    if (sRoads.IsPartial() || sRoads.Path().empty())
        return stop(L"AUTOPILOT: NO COMPLETE WALKING ROUTE");
    if (!sWaypoint && sRoads.Path().size() == 1 && std::hypot(tx - x, ty - y) < .2f)
        return stop();
    sDriver.Follow(sRoads, x, y, tx, ty);
    if (!sDriver.Moving())
        return input;
    return input | input_bit::Forward | (sDriver.jump ? input_bit::HandbrakeJump : 0);
}

static TokenGPS::Origin GPSOrigin(const Sprite& sprite)
{
    const Ped* ped = NavigationPed();
    return {ToF(sprite.mXy.x), ToF(sprite.mXy.y), ToF(sprite.mZpos), ped->get_car() != nullptr, ped->get_health()};
}

const Sprite* ReadySprite()
{
    return sBuilt ? PlayerSprite() : NULL;
}

static bool DowntownTokens()
{
    return !strcmp(gGameSession.GetScriptName(), "data\\wil.scr");
}

static const Sprite* WangSprite(int slot)
{
    if (PortWangCars::Flag(slot)->mCounter)
        return nullptr;
    auto* entry = static_cast<SCR_POINTER*>(gScriptManager->GetBasePointer(PortWangCars::FirstCar + slot));
    Car* car = entry ? entry->mCar : nullptr;
    return car && car->mCarInfoIdx == car_model_enum::GT24640 && car->IsCarThreadPending()
               ? car->mCarSprite : nullptr;
}

static void UpdateRoadGates()
{
    if (gDoor_4D4)
        for (const Door& door : gDoor_4D4->mDoors)
            for (const DoorData* part : {door.mPrimaryDoorData, door.mSecondaryDoorData})
                if (part)
                    sGPS.SetGate(sRoads, part->mX, part->mY, part->mZ, part->mFace, part->mState == door_state::open_2);
}

static void UpdateHunt(const Sprite& player)
{
    const bool cars = sHunt == Hunt::WangCars;
    const int total = cars ? WangCarTotal() : TokenTotal();
    const int found = cars ? sLastWangCount : TokensCollected();
    const bool finished = total > 0 && found == total;
    if (!total || (!cars && !gObject_2C_Pool) || !gScriptManager || gScriptManager->IsOnMission() ||
        gScriptManager->IsKillFrenzyActive() || finished)
    {
        sGPS.CancelHunt();
        sWaypoint = false;
        // Missions suspend token tracking without releasing the pickup.
        if (cars || finished)
            sHuntTarget = -1;
        if (finished)
            sHunt = Hunt::None;
        return;
    }
    UpdateRoadGates();
    const auto from = GPSOrigin(player);
    const auto available = [&](int id, float x, float y, float z) {
        if (id < 0 || id >= total)
            return false;
        if (cars)
        {
            const Sprite* sprite = WangSprite(id);
            return sprite && int(ToF(sprite->mXy.x)) == int(x) && int(ToF(sprite->mXy.y)) == int(y) &&
                   fabsf(ToF(sprite->mZpos) - z) < .51f;
        }
        return gObject_5C->mUncollectedTokens[id] != 0;
    };
    auto* result = sGPS.Poll(sRoads);
    if (result &&
        available(result->token.id, result->token.x, result->token.y, result->token.z) &&
        result->route.Advance(from.x, from.y, from.z, from.car, from.health))
    {
        // Publish the arrow and its complete route together between frames.
        sRoads.TakeRoute(result->route);
        sHuntTarget = result->token.id;
        sWaypointX = result->token.x;
        sWaypointY = result->token.y;
        sWaypointZ = result->token.z;
        sWaypoint = true;
        return;
    }
    if (sWaypoint && available(sHuntTarget, sWaypointX, sWaypointY, sWaypointZ))
    {
        if (sRoads.Advance(from.x, from.y, from.z, from.car, from.health))
            return;
        if (!cars)
        {
            // Replan to the same pickup without scanning the object pool.
            sGPS.Start(sRoads, from, {{sHuntTarget, sWaypointX, sWaypointY, sWaypointZ}});
            return;
        }
    }
    else if (!cars)
        sWaypoint = false;
    if (sGPS.Busy())
        return;

    std::vector<TokenGPS::Token> tokens;
    const auto add = [&](int id, const Sprite& sprite) {
        tokens.push_back({id, ToF(sprite.mXy.x), ToF(sprite.mXy.y), ToF(sprite.mZpos)});
    };
    if (cars)
    {
        for (int id = 0; id < total; ++id)
            if (const Sprite* car = WangSprite(id))
                add(id, *car);
        if (tokens.empty())
        {
            sWaypoint = false;
            sHuntTarget = -1;
        }
    }
    else
    {
        // The pickup frees its sprite before the next update. Snapshot values only.
        for (const Object& obj : gObject_2C_Pool->mPool)
        {
            if (obj.mModel != objects::secret_token_266 || !obj.mSprite)
                continue;
            const int id = obj.GetParam();
            if (id >= 0 && id < total && gObject_5C->mUncollectedTokens[id])
                add(id, *obj.mSprite);
        }
    }
    if (!tokens.empty())
    {
        if (!cars)
        {
            const auto target = TokenGPS::SelectToken(from, tokens, sHuntTarget);
            sHuntTarget = target.id;
            tokens.assign(1, target);
        }
        sGPS.Start(sRoads, from, std::move(tokens));
        return;
    }
    // WIL_TRA creates token 49 at the end of training. A skipped tutorial
    // or a reload leaves only the 49 permanent pickups. Restore the last
    // one at its original position only when no other token remains.
    if (!cars && DowntownTokens() && found == 49 && gObject_5C->mUncollectedTokens[49])
    {
        gObject_5C->mUncollectedTokenIndex = 49;
        gObject_5C->NewPhysicsObj(objects::secret_token_266, Fix16(161.5f), Fix16(138.5f), Fix16(2), Ang16(0));
    }
}

// The game saves started slots, including failures when respawn was off.
// Only the separate secrets counter records actual successes.
static const Fix16_Vec* FrenzySpot(int slot)
{
    const u16 id = gScriptManager->mBasicKf[slot];
    if (!id || (gGameSave.mCarAndScriptData.mStartedBasicKfMask & (1 << slot)))
        return nullptr;
    const auto* start = static_cast<const SCR_START_BASIC_KF_TEMPLATE*>(gScriptManager->GetBasePointer(id));
    if (!start || start->mType != SCRCMD_START_BASIC_KF)
        return nullptr;
    const auto* trigger = gScriptManager->GetBasePointer(start->mObjname);
    if (!trigger)
        return nullptr;
    if (trigger->mType == SCRCMD_PARKED_CAR_DECSET_3D)
        return &static_cast<const SCR_CAR_DATA_DEC*>(trigger)->mPos;
    if (trigger->mType == SCRCMD_OBJ_DECSET_2D || trigger->mType == SCRCMD_OBJ_DECSET_3D)
        return &static_cast<const SCR_OBJ_DATA*>(trigger)->mPos;
    return nullptr;
}

static std::string CarLabel(int model)
{
    char key[16];
    snprintf(key, sizeof(key), "car%d", model);
    wchar_t name[48] = {};
    if (gText_0x14 && gText_0x14->KeyExists(key))
    {
        if (const auto* label = gText_0x14->TKeyFind(key))
            wcsncpy(name, label, GTA2_COUNTOF(name) - 1);
        gText_0x14->StrToUpper(name);
    }
    const Slot slot = VehicleSlot(model);
    if (slot == kPoliceSlot) return "POLICE CAR";
    if (slot == kAmbulanceSlot) return "AMBULANCE";
    if (slot == kFireTruckSlot) return "FIRE TRUCK";
    if (slot == kTankSlot) return "TANK";
    std::string label;
    for (wchar_t c : name)
    {
        if (!c)
            break;
        label += c < 128 ? static_cast<char>(c) : '?';
    }
    return label.empty() ? "CAR" : label;
}

std::vector<CityItem> CityItems()
{
    std::vector<CityItem> items;
    for (const Pin& pin : sPins)
    {
        if (VehiclePin(pin.mSlot))
            continue;
        const char* name = pin.mSlot == kSaveSlot ? "CHURCH - SAVE" : pin.mSlot == kGarageSlot ? "GARAGE" :
                              pin.mSlot == kStationSlot ? "TRAIN STATION" : "CRANE";
        items.push_back({Services, pin.mX, pin.mY, -1, name, -1, -1, pin.mSlot});
    }
    if (!gScriptManager)
        return items;

    // The generator and its current pickup can occupy exactly the same spot.
    auto pickup = [&](int id, float x, float y, float z) {
        static const char* names[] = {
            "PISTOL", "MACHINE GUN", "ROCKET LAUNCHER", "ELECTROGUN", "MOLOTOV COCKTAIL", "GRENADES",
            "SHOTGUN", "ELECTRO BATON", "FLAMETHROWER", "SILENCED MACHINE GUN", "DUAL PISTOLS",
            "WEAPON", "WEAPON", "WEAPON", "WEAPON", "CAR BOMB", "OIL SLICK", "CAR MINES", "CAR MACHINE GUN",
            "TANK GUN", "WATER CANNON", "FIRE TRUCK FLAMETHROWER", "JEEP GUN", "WEAPON", "WEAPON",
            "WEAPON", "WEAPON", "WEAPON", "MULTIPLIER", "EXTRA LIFE", "HEALTH", "ARMOUR",
            "GET OUT OF JAIL FREE", "COP BRIBE", "INVULNERABILITY", "DOUBLE DAMAGE", "FAST RELOAD",
            "ELECTROFINGERS", "RESPECT", "INVISIBILITY", "INSTANT GANG"};
        if (id < 200 || id >= 200 + static_cast<int>(GTA2_COUNTOF(names)))
            return;
        for (const auto& item : items)
            if (item.object == id && fabsf(item.x - x) < .1f && fabsf(item.y - y) < .1f && fabsf(item.z - z) < .75f)
                return;
        items.push_back({id < 228 ? Weapons : Bonuses, x, y, z, names[id - 200], id});
    };

    // The challenge may be a car instead of a skull. Index its declaration
    // so the car only gets one marker and keeps its normal name for search.
    std::vector<int> frenzy(GTA2_COUNTOF(gScriptManager->mBasePointers), -1);
    for (int i = 0; i < GTA2_COUNTOF(gScriptManager->mBasicKf); ++i)
    {
        const auto id = gScriptManager->mBasicKf[i];
        const auto* cmd = id ? gScriptManager->GetBasePointer(id) : nullptr;
        if (!cmd || cmd->mType != SCRCMD_START_BASIC_KF)
            continue;
        const auto index = static_cast<const SCR_START_BASIC_KF_TEMPLATE*>(cmd)->mObjname;
        if (index < frenzy.size())
            frenzy[index] = i;
    }
    const int wangCount = WangCarTotal();
    for (u16 i = 1; i < frenzy.size(); ++i)
    {
        const auto* cmd = gScriptManager->GetBasePointer(i);
        if (!cmd)
            continue;
        const int type = cmd->mType;
        const int slot = frenzy[i];
        const bool available = slot >= 0 && FrenzySpot(slot) && !PortRetry::FrenzyCarPending(slot);
        if ((type >= SCRCMD_PARKED_CAR_DECSET_2D && type <= SCRCMD_PARKED_CAR_DECSET_3D_STR) ||
            (type >= SCRCMD_CAR_DECSET_2D && type <= SCRCMD_CAR_DECSET_3D_STR))
        {
            const auto* car = static_cast<const SCR_CAR_DATA_DEC*>(cmd);
            if (car->mTrailerId == -2 || car->mCarId < 0)
                continue;
            const auto& pos = car->mPos;
            auto name = CarLabel(car->mCarId);
            if (i >= PortWangCars::FirstCar && i < PortWangCars::FirstCar + wangCount)
            {
                if (const Sprite* sprite = WangSprite(i - PortWangCars::FirstCar))
                    items.push_back({Cars, ToF(sprite->mXy.x), ToF(sprite->mXy.y), ToF(sprite->mZpos),
                                     "WANG CARS - " + name, -1, car->mCarId, VehicleSlot(car->mCarId)});
                continue;
            }
            if (available)
                name = "KILL FRENZY - " + name;
            items.push_back({available ? Frenzies : Cars, ToF(pos.x), ToF(pos.y), ToF(pos.z), name, -1,
                             car->mCarId, VehicleSlot(car->mCarId)});
        }
        else if (type >= SCRCMD_GENERATOR_DECSET1 && type <= SCRCMD_GENERATOR_DECSET4)
        {
            const auto* gen = static_cast<const SCR_GENERATOR*>(cmd);
            pickup(gen->mObjId, ToF(gen->mPos.x), ToF(gen->mPos.y), ToF(gen->mPos.z));
        }
        else if (type >= SCRCMD_OBJ_DECSET_2D && type <= SCRCMD_OBJ_DECSET_3D_STR)
        {
            const auto* obj = static_cast<const SCR_OBJ_DATA*>(cmd);
            const auto& pos = obj->mPos;
            if (obj->mObjId == objects::kill_frenzy_icon_286 && (available || slot < 0))
                items.push_back({Frenzies, ToF(pos.x), ToF(pos.y), ToF(pos.z), "KILL FRENZY", obj->mObjId});
        }
    }
    if (gObject_2C_Pool && gObject_5C)
    {
        const int total = TokenTotal();
        for (const Object& obj : gObject_2C_Pool->mPool)
        {
            if (!obj.mSprite || !obj.mDefinition)
                continue;
            const Sprite& s = *obj.mSprite;
            const float x = ToF(s.mXy.x), y = ToF(s.mXy.y), z = ToF(s.mZpos);
            if (obj.mModel == objects::secret_token_266)
            {
                const int id = obj.GetParam();
                if (id >= 0 && id < total && gObject_5C->mUncollectedTokens[id])
                    items.push_back({Tokens, x, y, z, "GTA2 TOKEN", obj.mModel});
            }
            else if (obj.IsPickup())
                pickup(obj.mModel <= 108 ? obj.mModel + 136 : obj.mModel, x, y, z);
        }
    }
    // CREATE_CAR rewards are not parked-car declarations. Their locations
    // remain useful while the bay is empty or the car is elsewhere.
    if (wangCount && WangCarsFound() == wangCount)
    {
        for (int bay = 0; bay < wangCount; ++bay)
        {
            const auto* car = PortWangCars::RewardSpawn(bay);
            if (!car || car->mCarId < 0)
                continue;
            const auto& pos = car->mPos;
            const auto name = "WANG CARS #" + std::to_string(bay + 1) + " - " + CarLabel(car->mCarId);
            items.push_back({Cars, ToF(pos.x), ToF(pos.y), ToF(pos.z), name, -1,
                             car->mCarId, VehicleSlot(car->mCarId), true});
        }
    }
    return items;
}

static void UpdateFrenzies(const Sprite& player)
{
    sWaypoint = false;
    sWaypointZ = -1;
    const int passed = FrenziesPassed();
    if (passed > sLastPassed)
        sFrenzyNoticeTicks = 75;
    sLastPassed = passed;
    if (!gScriptManager || gScriptManager->IsOnMission() || gScriptManager->IsKillFrenzyActive())
    {
        sFrenzy = -1;
        return;
    }
    if (passed >= FrenzyTotal())
    {
        sTrackingFrenzies = false;
        return;
    }

    // Keep the selected trigger until an attempt starts. Cars can take a
    // while to respawn after failure, so prefer other targets meanwhile.
    int next = -1;
    f32 best = 0;
    bool pending = false;
    for (int i = 0; i < GTA2_COUNTOF(gScriptManager->mBasicKf); ++i)
    {
        const auto* pos = FrenzySpot(i);
        if (!pos)
            continue;
        if (PortRetry::FrenzyCarPending(i))
        {
            pending = true;
            continue;
        }
        const f32 dx = ToF(pos->x) - ToF(player.mXy.x);
        const f32 dy = ToF(pos->y) - ToF(player.mXy.y);
        const f32 dz = ToF(pos->z) - ToF(player.mZpos);
        const f32 distance = dx * dx + dy * dy + dz * dz;
        if (i != sFrenzy && next >= 0 && distance >= best)
            continue;
        next = i;
        best = distance;
        sWaypointX = ToF(pos->x);
        sWaypointY = ToF(pos->y);
        sWaypointZ = ToF(pos->z);
        if (i == sFrenzy)
            break;
    }
    sFrenzy = next;
    sWaypoint = next >= 0;
    sTrackingFrenzies = sWaypoint || pending;
}

bool UpdateGPS(const Sprite& player, f32 x, f32 y, f32 z)
{
    // A hunt can still be choosing its first waypoint. Do not consume
    // its pending result when another HUD arrow is visible.
    if (sHunt != Hunt::None && gScriptManager && !gScriptManager->IsOnMission() && !gScriptManager->IsKillFrenzyActive())
        return false;
    UpdateRoadGates();
    return sGPS.Update(sRoads, GPSOrigin(player), x, y, z);
}

void Step()
{
    const Sprite* pSprite = ReadySprite();
    if (!pSprite)
    {
        return;
    }
    const f32 toWaypointX = ToF(pSprite->mXy.x) - sWaypointX, toWaypointY = ToF(pSprite->mXy.y) - sWaypointY;
    if (sAutopilotTicks > 0)
        --sAutopilotTicks;
    // Check actual pickups, including tokens other than the marked one.
    if (sTokenNoticeTicks > 0)
        --sTokenNoticeTicks;
    const int collected = gGameSession.get_secret_tokens_collected();
    if (collected > sLastCollected)
        sTokenNoticeTicks = 75;
    sLastCollected = collected;
    if (sWangNoticeTicks > 0)
        --sWangNoticeTicks;
    const int wangCount = WangCarsFound();
    if (wangCount > sLastWangCount)
    {
        sWangNoticeTicks = 75;
        if (wangCount == PortWangCars::Count)
            PortAutosave::WangCarsFinished();
    }
    sLastWangCount = wangCount;
    if (sFrenzyNoticeTicks > 0)
        --sFrenzyNoticeTicks;
    if (sTrackingFrenzies)
        UpdateFrenzies(*pSprite);
    else if (sHunt != Hunt::None)
        UpdateHunt(*pSprite);
    else if (sWaypoint && fabsf(toWaypointX) < kWaypointReached && fabsf(toWaypointY) < kWaypointReached &&
             (!sDriver.enabled || std::hypot(toWaypointX, toWaypointY) < .25f))
    {
        const float z = ToF(pSprite->mZpos);
        // Unknown-height pins must wait for the matching route. An empty
        // or previous route says nothing about the destination floor.
        if (sWaypointZ >= 0 ? fabsf(sWaypointZ - z) < .75f :
            UpdateGPS(*pSprite, sWaypointX, sWaypointY, sWaypointZ) && !sRoads.Path().empty() &&
            fabsf(sRoads.At(sRoads.Path().back()).height - z) < .75f)
            sWaypoint = false;
    }
    if (--sPinCountdown <= 0)
    {
        sPinCountdown = kPinRefreshSteps;
        sPins.clear();
        if (gScriptManager)
        {
            ReadScriptPins();
            for (const Pin& pin : sScriptPins)
                if (VehiclePin(pin.mSlot))
                    sPins.push_back(pin);
        }
        FindTurfs();
        FindStations();
        FindGarages();
        FindCranes();
        FindChurches(); // last, drawn over the others
    }
}
#endif

int TokenTotal()
{
#if defined(GTA2_PORT_SDL)
    if (sBuilt && gObject_5C)
    {
        const int slots = GTA2_COUNTOF(gObject_5C->mUncollectedTokens);
        return DowntownTokens() ? slots : std::min<int>(gObject_5C->mUncollectedTokenIndex, slots);
    }
#endif
    return 0;
}

int TokensCollected()
{
    int collected = 0;
#if defined(GTA2_PORT_SDL)
    for (int i = 0, n = TokenTotal(); i < n; ++i)
        if (!gObject_5C->mUncollectedTokens[i])
            ++collected;
#endif
    return collected;
}

bool TrackingTokens()
{
#if defined(GTA2_PORT_SDL)
    return sHunt == Hunt::Tokens;
#else
    return false;
#endif
}

int WangCarTotal()
{
#if defined(GTA2_PORT_SDL)
    return sBuilt && PortWangCars::Supported() ? PortWangCars::Count : 0;
#else
    return 0;
#endif
}

int WangCarsFound()
{
    int found = 0;
#if defined(GTA2_PORT_SDL)
    for (int i = 0, n = WangCarTotal(); i < n; ++i)
        if (PortWangCars::Flag(i)->mCounter)
            ++found;
#endif
    return found;
}

bool TrackingWangCars()
{
#if defined(GTA2_PORT_SDL)
    return sHunt == Hunt::WangCars;
#else
    return false;
#endif
}

#if defined(GTA2_PORT_SDL)
static bool ToggleHunt(Hunt hunt, int found, int total)
{
    if (sHunt != hunt && found >= total)
        return false;
    sTrackingFrenzies = false;
    sHunt = sHunt == hunt ? Hunt::None : hunt;
    sGPS.Cancel();
    sHuntTarget = -1;
    if (sHunt == Hunt::None)
    {
        sWaypoint = false;
        sWaypointZ = -1;
    }
    return true;
}
#endif

bool ToggleTokens()
{
#if defined(GTA2_PORT_SDL)
    return ToggleHunt(Hunt::Tokens, TokensCollected(), TokenTotal());
#else
    return false;
#endif
}

bool ToggleWangCars()
{
#if defined(GTA2_PORT_SDL)
    return ToggleHunt(Hunt::WangCars, WangCarsFound(), WangCarTotal());
#else
    return false;
#endif
}

int FrenzyTotal()
{
#if defined(GTA2_PORT_SDL)
    if (gScriptManager && gScriptManager->mSecretsPassed)
        return gScriptManager->mTotalSecrets;
#endif
    return 0;
}

int FrenziesPassed()
{
#if defined(GTA2_PORT_SDL)
    if (gScriptManager && gScriptManager->mSecretsPassed)
        return *gScriptManager->mSecretsPassed;
#endif
    return 0;
}

bool FrenzyAvailable()
{
#if defined(GTA2_PORT_SDL)
    if (FrenziesPassed() < FrenzyTotal())
        for (int i = 0; i < GTA2_COUNTOF(gScriptManager->mBasicKf); ++i)
            if (FrenzySpot(i))
                return true;
#endif
    return false;
}

bool TrackingFrenzies()
{
#if defined(GTA2_PORT_SDL)
    return sTrackingFrenzies;
#else
    return false;
#endif
}

bool ToggleFrenzies()
{
#if defined(GTA2_PORT_SDL)
    if (!sTrackingFrenzies && !FrenzyAvailable())
        return false;
    sHunt = Hunt::None;
    sGPS.Cancel();
    sHuntTarget = -1;
    sTrackingFrenzies = !sTrackingFrenzies;
    sFrenzy = -1;
    sLastPassed = FrenziesPassed();
    sWaypoint = false;
    sWaypointZ = -1;
    return true;
#else
    return false;
#endif
}

void Reset()
{
#if defined(GTA2_PORT_SDL)
    // A new level: nothing of the last one's is kept, its gangs' pointers least of all.
    sBuilt = false;
    sDriver = {};
    sAutopilotTicks = 0;
    sLastCollected = gGameSession.get_secret_tokens_collected();
    sTokenNoticeTicks = 0;
    sWangNoticeTicks = 0;
    sFrenzyNoticeTicks = 0;
    sTrackingFrenzies = false;
    sFrenzy = -1;
    sHunt = Hunt::None;
    sGPS.Cancel();
    sHuntTarget = -1;
    sWaypointZ = -1;
    sPinCountdown = 0;
    sPins.clear();
    sScriptPins.clear();
    sScriptName[0] = 0;
    sTurfs.clear();
    sGangs.clear();
    sDistricts.clear();
    sWaypoint = false;
    memset(sGangColourRead, 0, sizeof(sGangColourRead));
    ResetCityMap();
    // Built while the level loads, not on the first frame that shows it; the MAP and the minimap are off in a network game.
    if (!IsNetworkGame() && gGtx_0x106C && gMap_0x370 && gMap_0x370->mpDmap && gMap_0x370->mpDmap->mBlock && Load())
    {
        BuildMap();
        sGPS.Prepare(sRoads);
        ReadyScreen();
        // Its texture uploaded while the level loads rather than on the first frame that shows it.
        DrawPicture(kScreenSlot, 0, NULL, NULL, 0);
        FindDistricts();
        sBuilt = true;
        sLastWangCount = WangCarsFound();
    }
#endif
}
} // namespace PortMinimap
