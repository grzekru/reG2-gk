#pragma once
#include "jump_advice.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <limits>
#include <utility>
#include <unordered_map>
#include <vector>

namespace PortMinimap
{
class RoadMap
{
  public:
    struct Node
    {
        int x, y, z;
        bool road;
        unsigned walls, directions;
        float height, riseX, riseY;

        float Surface(float dx, float dy) const { return height + dx * riseX + dy * riseY; }
    };

  private:
    static constexpr int width = 256, area = width * width;
    std::vector<Node> nodes;
    std::vector<int> index, path;
    std::vector<JumpLeg> jumps;
    std::vector<unsigned char> faces;
    int targetX = -1, targetY = -1;
    float targetZ = -1;
    int lastTakeoff = -1, dismount = -1;
    unsigned gateRevision = 0, routeRevision = 0;
    bool driving = false;
    static constexpr int dropDamage = 32;
    static constexpr int fullDropBudget = (100 - 1) / dropDamage;
    int dropBudget = 0;
    bool lowHealth = false;
    static constexpr unsigned hazard = 16u, trainRoute = 32u;
    // A rail encodes its start-only node as track - id. It remains
    // negative so it cannot be a normal destination or a gap.
    static constexpr int empty = -1, track = -2;

    static bool LongGap(const Node& a, const Node& b)
    {
        return std::abs(a.x - b.x) > 1 || std::abs(a.y - b.y) > 1;
    }

    static float Distance(const Node& n, int x, int y, float z)
    {
        int dx = n.x - x, dy = n.y - y;
        float dz = z < 0 ? 0 : n.height - z;
        return dx * dx + dy * dy + 4 * dz * dz;
    }

    int Start(float x, float y, float z, bool car, bool scan = true) const
    {
        float best = 1000000;
        int start = -1;
        for (int level = 0; level < 8; ++level)
        {
            const int at = level * area + int(y) * width + int(x);
            int id = index[at];
            if (id <= track && std::fabs(level + 1 - z) <= .5f)
            {
                const int rail = track - id;
                if (car)
                {
                    if (!(faces[at] & trainRoute) && std::any_of(measured.begin(), measured.end(), [&](const CarJump& run) {
                            return std::find(run.approach.begin(), run.approach.end(), rail) != run.approach.end();
                        }))
                        return rail;
                }
                else if (TrackExit(int(x), int(y), level, 1, 0) >= 0 || TrackExit(int(x), int(y), level, 0, 1) >= 0)
                    return rail;
            }
            if (id < 0)
                continue;
            const Node& n = nodes[id];
            float dz = n.Surface(x - n.x - .5f, y - n.y - .5f) - z;
            if (dz * dz < best)
            {
                best = dz * dz;
                start = id;
            }
        }
        if (start >= 0 || !scan)
            return start;
        for (int i = 0; i < int(nodes.size()); ++i)
        {
            if (OnTrack(nodes[i]) || nodes[i].z < 0)
                continue;
            float d = Distance(nodes[i], int(x), int(y), z);
            if (d < best)
            {
                best = d;
                start = i;
            }
        }
        return start;
    }

    // A parallel lane counts as progress even if the player never touches a route tile.
    // Keep the five-block reroute test separate from advancing along the current level.
    bool FollowRoute(float x, float y, float z)
    {
        float nearest = 25.f;
        bool nearby = false;
        auto progress = path.begin();
        for (auto it = path.begin(); it != path.end(); ++it)
        {
            if (driving && it != path.begin() && *(it - 1) == dismount)
                break;
            const Node& n = nodes[*it];
            float dx = n.x + .5f - x, dy = n.y + .5f - y, dz = n.height - z;
            float distance = dx * dx + dy * dy + dz * dz;
            // A fall onto the street directly below a rail breaks the run.
            if (dz >= .75f && n.x == int(x) && n.y == int(y) && OnTrack(n))
                return false;
            if (distance < 25.f)
                nearby = true;
            // Keep the run while airborne between distant arrows.
            if (driving && lastTakeoff >= 0 && it != path.begin())
            {
                const Node& a = nodes[*(it - 1)];
                if (LongGap(a, n))
                {
                    const float u = n.x - a.x, v = n.y - a.y;
                    const float t = (dx * u + dy * v) / (u * u + v * v);
                    if (t > 0 && t < 1 && z >= n.height + t * (a.height - n.height) - .75f &&
                        (dx - u * t) * (dx - u * t) + (dy - v * t) * (dy - v * t) < 25)
                        nearby = true;
                }
            }
            if (distance < nearest && dz > -.75f && dz < .75f)
            {
                nearest = distance;
                progress = it;
            }
        }
        // Street rendering skips the first node under the player. Keep one
        // predecessor so the nearest arrow (including a turn) remains visible.
        if (progress != path.begin())
            --progress;
        if (nearby)
            path.erase(path.begin(), progress);
        return nearby;
    }

    // A click on the 2D map selects the highest reachable surface in that column.
    int Highest(int x, int y) const
    {
        if (x >= 0 && x < width && y >= 0 && y < width)
        {
            for (int level = 7; level >= 0; --level)
            {
                int id = index[level * area + y * width + x];
                if (id >= 0)
                    return id;
            }
        }
        return -1;
    }

    // GMP uses left, right, up, down in both the green and red arrow groups.
    // Check both ends so an unmarked junction cannot lead into oncoming traffic.
    static bool CanDrive(const Node& from, const Node& to, int dir)
    {
        const unsigned forward = 1u << dir, reverse = 1u << (dir ^ 1);
        for (unsigned lanes : {from.directions, to.directions})
        {
            if ((lanes & reverse) && !(lanes & forward))
                return false;
        }
        // Crossing perpendicular to traffic is allowed even between opposing lanes.
        return true;
    }

    // Find a surface meeting the common corner. The two edges touching
    // the corner must be open even if the wall is on the far side.
    int Corner(int x, int y, int dx, int dy, float height) const
    {
        const unsigned mask = (dx < 0 ? 1u : 2u) | (dy < 0 ? 4u : 8u);
        for (int z = int(height); z >= int(height) - 1; --z)
        {
            if (z < 0 || z >= 8)
                continue;
            const int id = index[z * area + y * width + x];
            if (id < 0)
                continue;
            const Node& n = nodes[id];
            if (!(n.walls & mask) && n.Surface(.5f * dx, .5f * dy) == height)
                return id;
        }
        return -1;
    }

    // A crossing is a single foot edge between two banks. Never turn,
    // park or end a route on a live rail. Count both ways so the same
    // test applies to a player already partway across.
    int TrackExit(int x, int y, int z, int dx, int dy) const
    {
        if (z < 0 || z >= 8 || x < 0 || x >= width || y < 0 || y >= width ||
            index[z * area + y * width + x] > track)
            return -1;

        const unsigned forward = dx < 0 ? 1u : dx > 0 ? 2u : dy < 0 ? 4u : 8u;
        const unsigned back = ((forward & 5u) << 1) | ((forward & 10u) >> 1);
        int tiles = 1;
        for (int sign : {-1, 1})
        {
            int u = x, v = y;
            for (;;)
            {
                const int at = z * area + v * width + u;
                if (z < 7 && (index[at + area] != empty || (faces[at + area] & (forward | back))))
                    return -1;
                u += sign * dx;
                v += sign * dy;
                if (u < 0 || u >= width || v < 0 || v >= width)
                    return -1;
                const int id = index[z * area + v * width + u];
                if (id > track)
                {
                    if (id < 0 || nodes[id].height != z + 1 || (nodes[id].walls & (sign < 0 ? forward : back)))
                        return -1;
                    if (sign > 0)
                        return id;
                    break;
                }
                if (++tiles > 4)
                    return -1;
            }
        }
        return -1;
    }

    int Diagonal(const Node& n, int dx, int dy) const
    {
        const int x = n.x + dx, y = n.y + dy;
        if (x < 0 || x >= width || y < 0 || y >= width ||
            (n.walls & ((dx < 0 ? 1u : 2u) | (dy < 0 ? 4u : 8u))))
            return -1;
        const float h = n.Surface(.5f * dx, .5f * dy);
        const int sideX = Corner(x, n.y, -dx, dy, h);
        const int sideY = Corner(n.x, y, dx, -dy, h);
        if (sideX < 0 || sideY < 0)
            return -1;
        const int dest = Corner(x, y, -dx, -dy, h);
        if (dest < 0)
            return -1;
        // A shared point alone is insufficient on slopes. Both ways
        // around the corner must also agree along their shared edges.
        const Node& a = nodes[sideX];
        const Node& b = nodes[sideY];
        const Node& to = nodes[dest];
        return n.riseY == a.riseY && n.riseX == b.riseX &&
               to.riseX == a.riseX && to.riseY == b.riseY ? dest : -1;
    }

    // A diagonal crosses the shared corner of four cells. Both side
    // cells must leave room for the player's collision radius.
    bool ClearFlight(int cell, int level, unsigned walls) const
    {
        const int at = level * area + cell;
        return !(faces[at] & walls) && index[at] == empty && index[at - area] == empty;
    }

    // Char::DoJump travels about 1.25 blocks. From the centre this reaches
    // a neighbouring tile (including diagonally). A full gap requires a
    // straight jump from the lip. Use the actual ramp edges, not tile Z.
    int Landing(const Node& n, int dx, int dy, int span, int* openSide = nullptr) const
    {
        const int x = n.x + dx * span, y = n.y + dy * span;
        if (x < 0 || x >= width || y < 0 || y >= width)
            return -1;

        const unsigned forward = (dx < 0 ? 1u : dx > 0 ? 2u : 0u) | (dy < 0 ? 4u : dy > 0 ? 8u : 0u);
        const unsigned back = ((forward & 5u) << 1) | ((forward & 10u) >> 1);
        // Leaving the upper half of a slope sideways over its supporting
        // wall puts the pedestrian at the block ceiling, including when
        // jumping across a gap. A fence above that ceiling still blocks it.
        const bool straight = span == 1 && (!dx || !dy);
        const bool sideExit = (!dx || !dy) && n.height == n.z + .75f && (dx ? n.riseY : n.riseX) != 0 &&
                              (faces[n.z * area + n.y * width + n.x] & forward);
        const float lip = sideExit ? n.z + 1.f : n.Surface(dx * .5f, dy * .5f);
        const int level = int(lip);
        if (level < 1 || level >= 8)
            return -1;
        // Perpendicular sloped roofs can meet at their high corners.
        // Side walls of the supporting tiles end at the lip, but a
        // fence at flight height still blocks takeoff or landing.
        const bool highCorner = dx && dy && lip == n.z + 1 && n.height == lip - .25f;
        if ((n.walls & forward) && (!(highCorner || sideExit) || (faces[level * area + n.y * width + n.x] & forward)))
            return -1;
        const int cell = y * width + x;
        if (faces[level * area + cell] & back)
            return -1;
        bool offset = false;
        if (dx && dy)
        {
            const int a = n.y * width + x, b = y * width + n.x;
            const bool clearX = ClearFlight(a, level, (back & 3u) | (forward & 12u));
            const bool clearY = ClearFlight(b, level, (back & 12u) | (forward & 3u));
            if (!clearX && !clearY)
                return -1;
            // Shift the takeoff away from a crate or a building corner.
            // Require a solid corner, not just a fence across the gap.
            offset = !clearX || !clearY;
            if (offset)
            {
                const int side = level * area + (clearX ? b : a);
                const bool crate = index[side] >= 0 && nodes[index[side]].height == lip + 1 &&
                                   index[side - area] >= 0 && nodes[index[side - area]].walls == 15;
                const unsigned corner = clearX ? (back & 12u) | (forward & 3u) : (back & 3u) | (forward & 12u);
                const bool building = level < 7 && (faces[side] & faces[side + area] & corner) == corner &&
                                      index[side + area] >= 0 && nodes[index[side + area]].height == lip + 2;
                if (n.riseX || n.riseY || (!crate && !building))
                    return -1;
                if (openSide)
                    *openSide = clearX ? 1 : -1;
            }
        }
        else if (span == 2 && !ClearFlight(cell - dx - dy * width, level, forward | back))
            return -1;

        // A straight jump or drop can reach a second
        // level below, but only with a flat takeoff and landing.
        const bool deep = (!dx || !dy) && dropBudget && !n.riseX && !n.riseY;
        for (int z = level; z >= 0 && z >= level - (deep ? 3 : 2); --z)
        {
            const int at = z * area + cell;
            if (faces[at] & hazard)
                return -1;
            const int id = index[at];
            if (id < 0)
                continue;
            const Node& to = nodes[id];
            if (offset && (to.height != lip || to.riseX || to.riseY))
                return -1;
            const float entry = to.Surface(-dx * .5f, -dy * .5f);
            const bool roofCorner = highCorner && entry == lip && to.height == n.height &&
                                    ((n.riseX && to.riseY) || (n.riseY && to.riseX));
            // A flat takeoff one level above the landing clears a low
            // railing on its near edge. The checks above still reject
            // walls at flight height and obstructions in the gap.
            const bool overRail = span == 2 && !n.riseX && !n.riseY && !to.riseX && !to.riseY &&
                                  lip == to.height + 1 && (faces[(level - 1) * area + cell] & back);
            const bool clearSide = sideExit && !to.riseX && !to.riseY &&
                                   ((straight && to.height == lip - 1) || (span == 2 && to.height == lip));
            if ((!roofCorner && !clearSide && (n.walls & forward)) ||
                (!roofCorner && !overRail && (to.walls & back)) ||
                entry > lip || (to.height > lip && !(span == 2 && entry == lip)) ||
                (straight && lip == entry))
                return -1;
            if (lip - entry > 1.f || lip - to.height > 1.f)
            {
                if (!deep || to.riseX || to.riseY || lip - to.height != 2.f ||
                    (faces[(level - 1) * area + cell] & back))
                    return -1;
            }
            return id;
        }
        return -1;
    }

    static int DriveCost(const Node& to) { return to.road ? 1 : 8; }

    struct CarJump
    {
        int landing;
        std::vector<int> priorApproach; // already travelled when replanning mid-run
        bool shortRun = false;
        bool parkOnLanding = false;
        std::vector<int> approach; // backwards from the last lip to the start of the run-up
    };

    std::vector<CarJump> measured;
    static constexpr int runUp = 20;
    static constexpr int lowerSpan = 9; // eight open tiles to a deck one level down

    // At low speed a car still travels several tiles before it can steer.
    // Require a continuous lower deck and a clear corridor above it.
    int CarDrop(const Node& n, int dir, int cell, int step, int& cost) const
    {
        if (n.z < 1 || n.height != n.z + 1 || n.riseX || n.riseY ||
            index[n.z * area + cell] != empty)
            return -1;
        // Use the first surface below the edge, regardless of fall height.
        int deck = n.z - 1;
        while (deck >= 0 && index[deck * area + cell] == empty)
            --deck;
        const int span = deck == n.z - 1 ? 3 : 4;
        if (deck < 0 || (dir == 0 && n.x < span) ||
            (dir == 1 && n.x + span >= width))
            return -1;
        const unsigned forward = 1u << dir, back = 1u << (dir ^ 1);
        const Node* prev = &n;
        int id = -1;
        cost = 0;
        for (int i = 0; i < span; ++i, cell += step)
        {
            if (cell < 0 || cell >= area)
                return -1;
            const int floor = deck * area + cell;
            id = index[floor];
            if (id < 0 || (faces[floor] & hazard))
                return -1;
            const Node& to = nodes[id];
            if (to.height != deck + 1 || to.riseX || to.riseY ||
                (prev->walls & forward) || (to.walls & back) ||
                ((prev->road || to.road) && !CanDrive(*prev, to, dir)))
                return -1;
            for (int z = deck + 1; z <= n.z + 1 && z < 8; ++z)
            {
                const int at = z * area + cell;
                if (index[at] >= 0 || (faces[at] & (forward | back | hazard)))
                    return -1;
            }
            cost += DriveCost(to);
            prev = &to;
        }
        return id;
    }

    int CarLanding(const Node& n, int dir, int* flatLip = nullptr) const
    {
        const int dx = (dir == 1) - (dir == 0), dy = (dir == 3) - (dir == 2);
        const unsigned forward = 1u << dir, back = 1u << (dir ^ 1);
        if (n.riseX * dx + n.riseY * dy != .5f || n.height != n.z + .75f || n.z >= 7 ||
            (n.walls & (forward | back)))
            return -1;
        const auto cell = [&](int step) {
            const int x = n.x + step * dx, y = n.y + step * dy;
            return x < 0 || x >= width || y < 0 || y >= width ? -1 : y * width + x;
        };
        const auto deck = [&](int span, int z) {
            for (int k = 0; k < 4; ++k)
            {
                const int next = cell(span + k);
                if (next < 0)
                    return -1;
                const int at = z * area + next;
                if (index[at] < 0 || (faces[at] & hazard) || nodes[index[at]].height != z + 1 ||
                    (nodes[index[at]].walls & (forward | back)) || index[at + area] != empty)
                    return -1;
            }
            return index[z * area + cell(span)];
        };
        int lower = -1;
        for (int span = 1; span <= lowerSpan; ++span)
        {
            const int xy = cell(span);
            if (xy < 0)
                break;
            const int at = n.z * area + xy;
            if (index[at + area] != empty || (faces[at + area] & (forward | back)))
                break;
            if (index[at] != empty)
            {
                // A single flat tile after a ramp turns the launch into
                // a horizontal drop. Require open air over the gap and
                // a clear landing one level below, up to three tiles away.
                if (span == 1 && flatLip && n.z > 0 && index[at] >= 0)
                {
                    const Node& lip = nodes[index[at]];
                    if (lip.height != n.z + 1 || lip.riseX || lip.riseY ||
                        (lip.walls & (forward | back)) || (faces[at] & hazard))
                        return -1;
                    for (int step = 2; step <= 5; ++step)
                    {
                        const int pos = cell(step);
                        if (pos < 0)
                            break;
                        const int level = n.z * area + pos;
                        if (index[level] != empty || index[level + area] != empty ||
                            ((faces[level] | faces[level + area]) & (forward | back)))
                            break;
                        if (index[level - area] == empty)
                            continue;
                        const int landing = step >= 3 ? deck(step, n.z - 1) : -1;
                        if (landing >= 0)
                            *flatLip = index[at];
                        return landing;
                    }
                    return -1;
                }
                // A later ramp can rise back to takeoff height after a
                // clear four-tile landing. Keep that lower deck available.
                const int same = span >= 2 && span <= 6 ? deck(span, n.z) : -1;
                return same >= 0 ? same : lower;
            }
            if (n.z > 0 && span >= 2 && lower < 0 && index[at - area] >= 0)
                lower = deck(span, n.z - 1);
        }
        return lower;
    }

    // Trace an uninterrupted run-up backwards. A short intermediate deck
    // can carry speed from a previous jump only along the same straight line.
    bool CarApproach(int lip, int dir, CarJump& jump, int steps = runUp) const
    {
        const int dx = (dir == 1) - (dir == 0), dy = (dir == 3) - (dir == 2);
        const unsigned walls = dx ? 3u : 12u;
        const Node& n = nodes[lip];
        jump.approach.push_back(lip);
        float edge = n.Surface(-.5f * dx, -.5f * dy);
        for (int step = 1; step <= steps; ++step)
        {
            const int x = n.x - step * dx, y = n.y - step * dy;
            if (x < 0 || x >= width || y < 0 || y >= width)
                return false;
            int id = -1;
            for (int z = int(edge); z >= 0 && z >= int(edge) - 1; --z)
            {
                const int at = z * area + y * width + x;
                if (index[at] < 0 || (faces[at] & hazard))
                    continue;
                const Node& prev = nodes[index[at]];
                if ((prev.walls & walls) || prev.Surface(.5f * dx, .5f * dy) != edge ||
                    prev.Surface(-.5f * dx, -.5f * dy) > edge || (prev.road && !CanDrive(prev, n, dir)))
                    continue;
                id = index[at];
                break;
            }
            if (id < 0)
            {
                // Leave room to land and regain speed before the next lip.
                if (step <= 12)
                    return false;
                const int landing = jump.approach.back();
                const Node& deck = nodes[landing];
                for (int span = 2; span <= lowerSpan; ++span)
                {
                    const int px = deck.x - span * dx, py = deck.y - span * dy;
                    if (px < 0 || px >= width || py < 0 || py >= width)
                        break;
                    for (int z = deck.z; z <= deck.z + 1 && z < 7; ++z)
                    {
                        const int prev = index[z * area + py * width + px];
                        if (prev < 0 || CarLanding(nodes[prev], dir) != landing)
                            continue;
                        const size_t size = jump.approach.size();
                        if (CarApproach(prev, dir, jump))
                            return true;
                        jump.approach.resize(size);
                    }
                }
                return false;
            }
            jump.approach.push_back(id);
            edge = nodes[id].Surface(-.5f * dx, -.5f * dy);
        }
        return true;
    }

    bool AtTarget(const Node& n) const
    {
        return n.x == targetX && n.y == targetY && std::fabs(n.height - targetZ) < .51f;
    }

    // The approach is stored backwards, including intermediate landings.
    // Price each run-up tile like ordinary driving. Airborne segments
    // and the rollout after the final landing keep their physical length.
    double FlightCost(int start, const CarJump& jump) const
    {
        int next = jump.landing;
        bool approachingRamp = false;
        double cost = 0;
        const auto segment = [&](int id) {
            const Node& from = nodes[id];
            const Node& to = nodes[next];
            const int dx = to.x - from.x, dy = to.y - from.y;
            const bool gap = LongGap(from, to);
            if (gap)
                approachingRamp = from.riseX * dx + from.riseY * dy > 0;
            if (approachingRamp && !gap && !to.road)
                cost += DriveCost(to);
            else
                cost += std::hypot(dx, dy, to.height - from.height);
            next = id;
        };
        for (int id : jump.approach)
            segment(id);
        segment(start);
        return cost;
    }

    // Trace backwards from the checkpoint to the first edge of its own
    // roof. A lower street, another roof across a gap or a wall cannot
    // shorten the jump. An airborne pickup has no supporting roof.
    float RoofRun(const Node& lip, const Node& end, float span) const
    {
        if (end.z < 0)
            return 0;
        const int dx = lip.x - end.x, dy = lip.y - end.y;
        const int sx = (dx > 0) - (dx < 0), sy = (dy > 0) - (dy < 0);
        const int ax = std::abs(dx), ay = std::abs(dy);
        const Node* tile = &end;
        // Compare half-tile boundary times as integers, including exact
        // corner crossings on diagonal approaches.
        int tx = 1, ty = 1;
        for (;;)
        {
            const bool crossX = tx * ay <= ty * ax;
            const bool crossY = ty * ax <= tx * ay;
            const float run = .5f * span * (crossX ? float(tx) / ax : float(ty) / ay);
            const int x = tile->x + (crossX ? sx : 0), y = tile->y + (crossY ? sy : 0);
            const int at = end.z * area + y * width + x;
            if ((x == lip.x && y == lip.y) || index[at] < 0 || (faces[at] & hazard) || tile->riseX || tile->riseY)
                return run;
            const Node& next = nodes[index[at]];
            const unsigned out = (crossX ? (sx > 0 ? 2u : 1u) : 0u) | (crossY ? (sy > 0 ? 8u : 4u) : 0u);
            const unsigned in = ((out & 5u) << 1) | ((out & 10u) >> 1);
            if (next.height != end.height || next.riseX || next.riseY || (tile->walls & out) || (next.walls & in))
                return run;
            tile = &next;
            tx += crossX ? 2 : 0;
            ty += crossY ? 2 : 0;
        }
    }

    // Build once, before Advance trims the approach. Distances from the
    // destination remain valid as the front of the route is consumed.
    void PlanJumps()
    {
        float run = 0;
        int dx = 0, dy = 0;
        bool continuous = false;
        for (size_t i = 1; i < path.size() && path[i - 1] != dismount; ++i)
        {
            const Node& a = At(path[i - 1]);
            const Node& b = At(path[i]);
            const int x = b.x - a.x, y = b.y - a.y;
            // Small lane corrections preserve speed. A turn starts a new run.
            if (dx * x + dy * y <= 0)
            {
                run = 0;
                continuous = false;
            }
            dx = x;
            dy = y;
            const float span = std::hypot(x, y);
            if (!LongGap(a, b))
            {
                run += span;
                continue;
            }

            const float slope = std::max(0.f, (a.riseX * x + a.riseY * y) / span);
            const float lipHeight = a.height + slope * .5f;
            const float roof = RoofRun(a, b, span);
            jumps.push_back({path.size() - i, run + .5f, span - roof, slope, lipHeight - b.height, continuous, x / span, y / span});
            jumps.back().required = RequiredJumpSpeed(jumps.back());
            lastTakeoff = path[i - 1];
            run = roof; // driving distance available before a subsequent jump
            continuous = true;
        }
    }

    // Dijkstra from the player. Keep the closest reachable point for a pin on water or an isolated roof.
    void Search(int start, bool useCar, bool mixed)
    {
        // Enter the straight approach at speed-building distance. A turn
        // just before the ramp may be shorter but cannot clear the gap.
        std::unordered_multimap<int, CarJump> jumpsFrom;
        std::unordered_map<int, const CarJump*> jumpTo;
        if (useCar)
        {
            // Keep the full approach for speed estimation, including a
            // preceding ramp if we restart on the connecting deck.
            const auto trimRun = [start](CarJump& jump) {
                auto here = std::find(jump.approach.begin(), jump.approach.end(), start);
                if (here != jump.approach.end())
                {
                    jump.priorApproach.assign(here + 1, jump.approach.end());
                    jump.approach.erase(here + 1, jump.approach.end());
                }
            };
            for (auto jump : measured)
            {
                if (nodes[jump.landing].z < 0 && !AtTarget(nodes[jump.landing]))
                    continue;
                if (driving)
                    trimRun(jump);
                const int enter = jump.approach.back();
                jump.approach.pop_back();
                jumpsFrom.emplace(enter, std::move(jump));
            }
            for (int id = 0; id < int(nodes.size()); ++id)
            {
                const Node& n = nodes[id];
                if (n.height != n.z + .75f || (!n.riseX && !n.riseY))
                    continue;
                const int dir = n.riseX ? (n.riseX > 0 ? 1 : 0) : (n.riseY > 0 ? 3 : 2);
                if (n.walls & (1u << dir))
                    continue;
                CarJump jump;
                int flatLip = -1;
                jump.landing = CarLanding(n, dir, &flatLip);
                if (jump.landing < 0)
                    continue;
                // Six tiles of acceleration suffice for a short flat drop.
                if (flatLip >= 0 ? !CarApproach(flatLip, dir, jump, 6) : !CarApproach(id, dir, jump))
                    continue;
                // A measured run to the same level supersedes the generic
                // run-up. Extra speed may put the car into an overhead deck.
                if (std::any_of(measured.begin(), measured.end(), [&](const CarJump& run) {
                        return run.shortRun && run.approach.front() == id && nodes[run.landing].height == nodes[jump.landing].height;
                    }))
                    continue;
                // A restart while already driving along the approach.
                trimRun(jump);
                const int enter = jump.approach.back();
                jump.approach.pop_back();
                // Keep going straight over the landing zone. The car is
                // still in the air as it passes the leading edge.
                const Node& deck = nodes[jump.landing];
                const int dx = (dir == 1) - (dir == 0), dy = (dir == 3) - (dir == 2);
                for (int k = 1; k <= 3; ++k)
                {
                    jump.approach.insert(jump.approach.begin(), jump.landing);
                    jump.landing = index[deck.z * area + (deck.y + dy * k) * width + deck.x + dx * k];
                }
                jumpsFrom.emplace(enter, std::move(jump));
            }
        }
        // One turn or walking jump costs one extra block in the search only.
        // The HUD still measures the physical length of the chosen route.
        constexpr int stepCost = 100;
        using Score = double;
        using Entry = std::pair<Score, int>;
        const int count = static_cast<int>(nodes.size());
        // Keep arrivals from each direction separate: a tied approach can
        // continue straight where the other would need another turn.
        const int footBase = useCar ? 4 * count : 0;
        const int states = footBase + (useCar && !mixed ? 0 : count * (dropBudget + 1));
        std::vector<Score> cost(states, std::numeric_limits<Score>::infinity());
        // A different heading can save at most one turn. Exclude forced
        // stops from this bound as they cannot continue through the tile.
        std::vector<Score> bestDrive(driving ? count : 0, std::numeric_limits<Score>::infinity());
        if (driving)
            bestDrive[start] = 0;
        // A pedestrian looking for a car needs a real jump before switching
        // back to walking. Track that fact separately from the travel cost.
        std::vector<bool> jumped(mixed && !driving ? footBase : 0);
        std::vector<int> parent(states, -1);
        std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
        cost[start] = 0;
        queue.push({cost[start], start});
        int goal = start;
        float best = 1000000;
        const int top = targetZ < 0 ? Highest(targetX, targetY) : -1;
        while (!queue.empty())
        {
            auto entry = queue.top();
            queue.pop();
            const int state = entry.second;
            if (entry.first != cost[state])
                continue;
            const int from = state % count;
            const Node& n = nodes[from];
            // Never assume a new vehicle is waiting on the far roof.
            const bool walking = mixed && state >= footBase;
            const bool motor = useCar && !walking;
            if (motor && driving && entry.first >= bestDrive[from] + stepCost)
                continue;
            if (mixed && motor && (driving || jumped[state]) && n.z >= 0 && !OnTrack(n))
            {
                const Score transfer = entry.first + 512 * stepCost;
                if (transfer < cost[from + footBase])
                {
                    cost[from + footBase] = transfer;
                    parent[from + footBase] = state;
                    queue.push({transfer, from + footBase});
                }
            }
            const auto relax = [&](int id, double distance, const CarJump* flight = nullptr) {
                int nextState = id;
                Score next = entry.first;
                if (motor)
                {
                    const auto heading = [](const Node& a, const Node& b) {
                        const int dx = b.x - a.x, dy = b.y - a.y;
                        return std::abs(dx) > std::abs(dy) ? (dx > 0 ? 1 : 0) : (dy > 0 ? 3 : 2);
                    };
                    // A recorded flight is one manoeuvre. Use its approach
                    // and exit headings rather than a chord across the gap.
                    const bool run = flight && !flight->approach.empty();
                    const int enter = heading(n, nodes[run ? flight->approach.back() : id]);
                    const int exit = run ? heading(nodes[flight->approach.front()], nodes[id]) : enter;
                    nextState += exit * count;
                    next += distance;
                    if (state != start && state / count != enter)
                        next += stepCost;
                    if (driving && next >= bestDrive[id] + stepCost)
                        return;
                }
                else
                {
                    const Node& to = nodes[id];
                    const bool damaging = DamagingDrop(n, to);
                    const int spent = (state - footBase) / count + int(damaging);
                    if (spent > dropBudget)
                        return;
                    nextState += footBase + spent * count;
                    const double dx = to.x - n.x, dy = to.y - n.y, dz = to.height - n.height;
                    // Keep the car on the approach up to the pedestrian gap.
                    const int weight = walking ? (driving ? 16 : 1) * stepCost : 1;
                    next += weight * std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (damaging)
                        next += 5 * weight;
                    if (IsJump(n, to))
                        next += walking ? stepCost : 1;
                    // Only compare walking states. The car cannot take a foot jump.
                    for (int other = id + footBase; other < nextState; other += count)
                        if (cost[other] <= next)
                            return;
                }
                if (next >= cost[nextState])
                    return;
                if (motor && driving && (!flight || !flight->parkOnLanding))
                    bestDrive[id] = std::min(bestDrive[id], next);
                cost[nextState] = next;
                parent[nextState] = state;
                if (motor && !jumped.empty())
                    jumped[nextState] = jumped[state] || flight;
                if (flight)
                    jumpTo[nextState] = flight;
                else if (!jumpTo.empty())
                    jumpTo.erase(nextState);
                queue.push({next, nextState});
            };
            float d = Distance(n, targetX, targetY, targetZ);
            if (d < best || (top >= 0 && d == 0 && n.height > nodes[goal % count].height))
            {
                goal = state;
                best = d;
                if (from == top || (targetZ >= 0 && AtTarget(n)))
                    break;
            }
            if (motor)
            {
                // A narrow landing may leave room to get out but not to turn.
                // The walking transfer above remains available.
                const auto arrival = jumpTo.find(state);
                if (arrival != jumpTo.end() && arrival->second->parkOnLanding)
                    continue;
                const auto range = jumpsFrom.equal_range(from);
                for (auto it = range.first; it != range.second; ++it)
                {
                    const CarJump& jump = it->second;
                    const Node& dest = nodes[jump.landing];
                    // A forced stop cannot replace a through route in the driving layer.
                    if (!mixed && jump.parkOnLanding && jump.landing != top && !AtTarget(dest))
                        continue;
                    relax(jump.landing, FlightCost(from, jump) * stepCost, &jump);
                }
            }
            if (n.z < 0)
                continue;
            // Replanning on a crossing can only lead straight to a bank.
            // A car must stay on the recorded run handled above.
            if (from == start && OnTrack(n))
            {
                if (!motor)
                    for (int dir = 0; dir < 4; ++dir)
                    {
                        const int end = TrackExit(n.x, n.y, n.z, (dir == 1) - (dir == 0), (dir == 3) - (dir == 2));
                        if (end >= 0)
                            relax(end, 0);
                    }
                continue;
            }
            if (!motor)
            {
                const auto tryStep = [&](int dx, int dy, int span) {
                    const int walk = dx && dy ? Diagonal(n, dx, dy) : -1;
                    const int landing = walk >= 0 ? walk : Landing(n, dx, dy, span);
                    if (landing >= 0)
                        relax(landing, 0);
                };
                for (int sign : {-1, 1})
                {
                    tryStep(sign, 0, 1);
                    tryStep(0, sign, 1);
                    tryStep(sign, 0, 2);
                    tryStep(0, sign, 2);
                    tryStep(sign, -1, 1);
                    tryStep(sign, 1, 1);
                }
            }
            const int steps[] = {-1, 1, -width, width};
            for (int dir = 0; dir < 4; ++dir)
            {
                if ((dir == 0 && !n.x) || (dir == 1 && n.x == width - 1) || (n.walls & (1u << dir)))
                    continue;
                int cell = n.y * width + n.x + steps[dir];
                if (cell < 0 || cell >= area)
                    continue;
                if (!motor && n.z >= 0 && index[n.z * area + cell] <= track)
                {
                    const int end = TrackExit(cell % width, cell / width, n.z, cell % width - n.x, cell / width - n.y);
                    if (end >= 0)
                        relax(end, 0);
                }
                if (motor && driving)
                {
                    int dropCost;
                    const int end = CarDrop(n, dir, cell, steps[dir], dropCost);
                    if (end >= 0)
                        relax(end, dropCost * stepCost);
                }
                else if (motor)
                {
                    // An open one-level ledge can lead onto the run-up.
                    if (!n.riseX && !n.riseY && n.z > 0 && n.z < 7 && index[n.z * area + cell] == empty)
                    {
                        const int below = (n.z - 1) * area + cell;
                        const int down = index[below];
                        if (down >= 0 && nodes[down].height == n.height - 1 &&
                            !(faces[below] & hazard) && !(nodes[down].walls & (1u << (dir ^ 1))) &&
                            !(faces[(n.z + 1) * area + cell] & (1u << (dir ^ 1))))
                            relax(down, DriveCost(nodes[down]) * stepCost);
                    }
                }
                for (int z = n.z - 1; z <= n.z + 1; ++z)
                {
                    if (z < 0 || z >= 8)
                        continue;
                    int id = index[z * area + cell];
                    if (id < 0)
                        continue;
                    const Node& to = nodes[id];
                    // Shared edges must meet. A bridge does not connect to the street below.
                    float ex = (to.x - n.x) * .5f, ey = (to.y - n.y) * .5f;
                    if ((to.walls & (1u << (dir ^ 1))) || n.Surface(ex, ey) != to.Surface(-ex, -ey))
                        continue;
                    if (motor && n.road && to.road && !CanDrive(n, to, dir))
                        continue;
                    // Charge for distance off road, not surface changes. Equal
                    // exit and return fees of opposite sign cancel on a round trip.
                    relax(id, (motor ? DriveCost(to) : 1) * stepCost);
                }
            }
        }
        path.clear();
        const CarJump* firstRun = nullptr;
        for (int id = goal; id >= 0; id = parent[id])
        {
            if (mixed && id >= footBase && parent[id] < footBase)
            {
                dismount = parent[id] % count;
                continue;
            }
            path.push_back(id % count);
            const auto flight = jumpTo.find(id);
            if (flight != jumpTo.end())
            {
                if (parent[id] == start)
                    firstRun = flight->second;
                const auto& approach = flight->second->approach;
                path.insert(path.end(), approach.begin(), approach.end());
            }
            else if (id < footBase && parent[id] >= 0 && LongGap(nodes[parent[id] % count], nodes[id % count]))
            {
                // Restore the straight roll-out as driving arrows, not a ramp jump.
                const Node& lip = nodes[parent[id] % count];
                const Node& end = nodes[id % count];
                const int step = end.x != lip.x ? (end.x > lip.x ? 1 : -1) : (end.y > lip.y ? width : -width);
                const int span = std::abs(end.x - lip.x) + std::abs(end.y - lip.y);
                for (int k = 1; k < span; ++k)
                    path.push_back(index[end.z * area + end.y * width + end.x - k * step]);
            }
        }
        std::reverse(path.begin(), path.end());
        if (useCar && !IsPartial())
        {
            // Steps to the goal stay the same when the prefix is removed.
            if (firstRun)
                path.insert(path.begin(), firstRun->priorApproach.rbegin(), firstRun->priorApproach.rend());
            PlanJumps();
            if (firstRun)
                path.erase(path.begin(), path.begin() + firstRun->priorApproach.size());
        }
    }

  public:
    // A wall in the supporting block ends at its ceiling. At the high
    // edge of a ramp the player has already reached that ceiling. Walls
    // in the block above still block movement, including at the landing.
    static unsigned SurfaceWalls(unsigned support, unsigned above, float centre, float riseX, float riseY)
    {
        unsigned walls = above;
        if (centre - riseX * .5f < 1.f) walls |= support & 1u;
        if (centre + riseX * .5f < 1.f) walls |= support & 2u;
        if (centre - riseY * .5f < 1.f) walls |= support & 4u;
        if (centre + riseY * .5f < 1.f) walls |= support & 8u;
        return walls;
    }

    void Reset()
    {
        lastTakeoff = dismount = -1;
        measured.clear();
        jumps.clear();
        nodes.clear();
        path.clear();
        index.assign(area * 8, empty);
        faces.assign(area * 8, 0);
    }

    void SetFaces(int x, int y, int z, unsigned mask, bool unsafe = false)
    {
        faces[z * area + y * width + x] = static_cast<unsigned char>(mask | (unsafe ? hazard : 0));
    }

    void BlockTrack(int x, int y, int z, unsigned walls, bool railway = true)
    {
        SetFaces(x, y, z, walls | (railway ? trainRoute : 0u), true);
        index[z * area + y * width + x] = track - int(nodes.size());
        nodes.push_back({x, y, z, false, 15, 0, float(z + 1), 0, 0});
    }

    bool CrossingTrack(int x, int y, int z, int vx, int vy) const
    {
        if (index.empty() || (!vx && !vy))
            return false;
        const bool horizontal = std::abs(vx) > std::abs(vy);
        return TrackExit(x, y, z, horizontal, !horizontal) >= 0;
    }

    // A script can open either half of a gate long after BuildMap.
    // Invalidate even a cached partial route when that happens.
    void SetGate(int x, int y, int z, int face, bool open)
    {
        if (index.empty() || x < 0 || x >= width || y < 0 || y >= width ||
            z < 1 || z >= 8 || face < 1 || face > 4)
            return;
        const int at = z * area + y * width + x;
        const unsigned bit = 1u << (face - 1);
        if (bool(faces[at] & bit) == !open)
            return;
        faces[at] ^= bit;
        const int id = index[at - area];
        if (id >= 0)
        {
            Node& n = nodes[id];
            n.walls = SurfaceWalls(faces[at - area] & 15, faces[at] & 15,
                                   n.height - n.z, n.riseX, n.riseY);
        }
        ++gateRevision;
    }

    unsigned GateRevision() const { return gateRevision; }
    const std::vector<int>& Path() const { return path; }

    // Only transfer route state between maps built from the same snapshot.
    void TakeRoute(RoadMap& source)
    {
        path = std::move(source.path);
        jumps = std::move(source.jumps);
        routeRevision = source.routeRevision;
        targetX = source.targetX;
        targetY = source.targetY;
        targetZ = source.targetZ;
        lastTakeoff = source.lastTakeoff;
        dismount = source.dismount;
        driving = source.driving;
        dropBudget = source.dropBudget;
        lowHealth = source.lowHealth;
    }

    static bool DamagingDrop(const Node& a, const Node& b)
    {
        return !a.riseX && !a.riseY && !b.riseX && !b.riseY && a.height - b.height == 2.f;
    }

    // Place the front chevron over the takeoff line on the open side.
    float CornerOffset(const Node& a, const Node& b) const
    {
        const int dx = b.x - a.x, dy = b.y - a.y;
        int side = 0;
        if (std::abs(dx) != 1 || std::abs(dy) != 1 || a.height != b.height ||
            Landing(a, dx, dy, 1, &side) < 0)
            return 0.f;
        return side * .2f;
    }

    bool IsJump(const Node& a, const Node& b) const
    {
        const int dx = b.x - a.x, dy = b.y - a.y;
        // Walking off the high edge of a ramp carries the player across
        // the first tile of a continuous lower deck without pressing jump.
        if (std::abs(dx) + std::abs(dy) == 2 && (!dx || !dy) &&
            (a.riseX * dx + a.riseY * dy) == 1.f && !b.riseX && !b.riseY &&
            a.height + .25f == b.height + 1.f)
        {
            const int mid = Landing(a, dx / 2, dy / 2, 1);
            const unsigned forward = dx < 0 ? 1u : dx > 0 ? 2u : dy < 0 ? 4u : 8u;
            const unsigned back = ((forward & 5u) << 1) | ((forward & 10u) >> 1);
            if (mid >= 0 && nodes[mid].height == b.height && !nodes[mid].riseX && !nodes[mid].riseY &&
                !(nodes[mid].walls & forward) && !(b.walls & back))
                return false;
        }
        if (LongGap(a, b))
        {
            if ((!dx || !dy) && a.z == b.z && a.z >= 0 && !index.empty())
            {
                const int sx = (dx > 0) - (dx < 0), sy = (dy > 0) - (dy < 0);
                const int end = TrackExit(a.x + sx, a.y + sy, a.z, sx, sy);
                if (end >= 0 && nodes[end].x == b.x && nodes[end].y == b.y)
                    return false;
            }
            return true;
        }
        if (dx && dy)
            return Diagonal(a, dx, dy) < 0 || a.Surface(dx * .5f, dy * .5f) != b.Surface(-dx * .5f, -dy * .5f);
        return dx * dx + dy * dy > 1 ||
               a.Surface(dx * .5f, dy * .5f) != b.Surface(-dx * .5f, -dy * .5f);
    }

    bool OnTrack(const Node& n) const
    {
        return n.z >= 0 && index[n.z * area + n.y * width + n.x] <= track;
    }

    // A crossing is one search edge, but needs a chevron on each tile.
    static int StreetArrowCount(const Node& a, const Node& b, bool jump)
    {
        return !jump && a.height == b.height && (a.x == b.x || a.y == b.y)
            ? std::max(1, std::abs(a.x - b.x) + std::abs(a.y - b.y)) : 1;
    }

    void Add(int x, int y, int z, bool road = true, unsigned walls = 0, unsigned arrows = 0,
             float centre = 1.f, float riseX = 0, float riseY = 0)
    {
        index[z * area + y * width + x] = int(nodes.size());
        nodes.push_back({x, y, z, road, walls, (arrows | (arrows >> 4)) & 15u, z + centre, riseX, riseY});
    }

    struct Checkpoint
    {
        int x, y;
        float height;
        bool rail = false;
    };

    // A continuous drive over multiple ramps. Intermediate landings
    // are part of the manoeuvre and cannot be entered from a side road.
    void AddRun(const std::vector<Checkpoint>& run, bool parkOnLanding = false)
    {
        if (run.empty() || run.front().rail || run.back().rail)
            return;
        CarJump jump;
        jump.parkOnLanding = parkOnLanding;
        bool hasGap = false;
        for (const auto& point : run)
        {
            if (point.x < 0 || point.x >= width || point.y < 0 || point.y >= width ||
                !(point.height > 0 && point.height <= 8))
                return;
            const int at = (int(std::ceil(point.height)) - 1) * area + point.y * width + point.x;
            if (point.rail)
            {
                if (index[at] > track || (faces[at] & trainRoute))
                    return;
            }
            else if (index[at] < 0 || (faces[at] & hazard) || nodes[index[at]].height != point.height)
                return;
            if (!jump.approach.empty())
            {
                const auto& prev = run[jump.approach.size() - 1];
                if (std::abs(prev.x - point.x) > 1 || std::abs(prev.y - point.y) > 1)
                    hasGap = true;
            }
            jump.approach.push_back(point.rail ? track - index[at] : index[at]);
        }
        if (!hasGap)
            return;
        jump.landing = jump.approach.back();
        jump.approach.pop_back();
        std::reverse(jump.approach.begin(), jump.approach.end());
        measured.push_back(std::move(jump));
    }

    // Coordinate arrows can float one block above the highest floor.
    // Preserve explicit levels under bridges and targets in blocked space.
    float ArrowHeight(float x, float y, float z) const
    {
        if (index.empty() || x < 0 || y < 0)
            return z;
        const int id = Highest(int(x), int(y));
        if (id < 0)
            return z;
        const Node& n = nodes[id];
        const int at = n.z * area + n.y * width + n.x;
        if (z > n.height + .5f && z <= n.height + 1 && !(faces[at] & hazard) &&
            (n.z == 7 || (index[at + area] == empty && !faces[at + area])))
            return n.height;
        return z;
    }

    // Carry speed out of a known landing along a straight elevated deck.
    // No turns, stops or pedestrian access on intervening rail tiles.
    void ExtendFlights()
    {
        const size_t count = measured.size();
        for (size_t i = 0; i < count; ++i)
        {
            const auto& flight = measured[i];
            const Node start = nodes[flight.landing];
            if (flight.parkOnLanding || start.z < 0 || start.road || start.riseX || start.riseY)
                continue;
            const Node& lip = nodes[flight.approach.front()];
            const int dx = (start.x > lip.x) - (start.x < lip.x);
            const int dy = (start.y > lip.y) - (start.y < lip.y);
            if (bool(dx) == bool(dy) || (start.walls & (dx ? 3u : 12u)))
                continue;
            const int dir = dx ? (dx > 0) : 2 + (dy > 0);
            const unsigned walls = dx ? 3u : 12u;
            const int step = dx + dy * width;
            const auto cell = [&](int distance) {
                const int x = start.x + distance * dx, y = start.y + distance * dy;
                return x < 0 || x >= width || y < 0 || y >= width ? -1 : y * width + x;
            };
            const auto support = [&](int xy, float edge) {
                for (int z = std::min(int(edge), 7); z >= int(edge) - 1 && z >= 0; --z)
                {
                    const int at = z * area + xy, id = index[at];
                    if (id < 0 || (faces[at] & hazard) ||
                        (z < 7 && (index[at + area] != empty || (faces[at + area] & (walls | hazard)))))
                        continue;
                    const Node& n = nodes[id];
                    if (!n.road && !(n.walls & walls) && !(dx ? n.riseY : n.riseX) &&
                        n.Surface(-.5f * dx, -.5f * dy) == edge && n.height >= edge)
                        return id;
                }
                return empty;
            };
            std::vector<Checkpoint> run{{start.x, start.y, start.height}};
            int pos = 0, last = flight.landing, landing = 0;
            size_t end = 0, pending = 0;
            while (cell(pos + 1) >= 0)
            {
                const Node& n = nodes[last];
                const float edge = n.Surface(.5f * dx, .5f * dy);
                const int xy = cell(pos + 1);
                int next = support(xy, edge);
                int span = 1;
                if (next < 0 && edge == int(edge) && edge >= 1 && edge < 8 &&
                    index[(int(edge) - 1) * area + xy] <= track &&
                    !(faces[(int(edge) - 1) * area + xy] & trainRoute) &&
                    index[int(edge) * area + xy] == empty && !(faces[int(edge) * area + xy] & (walls | hazard)) &&
                    cell(pos + 2) >= 0 && (next = support(cell(pos + 2), edge)) >= 0)
                {
                    run.push_back({xy % width, xy / width, edge, true});
                    span = 2;
                }
                else if (next < 0 && edge == n.height)
                {
                    int cost;
                    next = CarDrop(n, dir, xy, step, cost);
                    if (next < 0 || nodes[next].road || nodes[next].height != edge - 1)
                        break;
                    span = 3;
                }
                else if (next < 0)
                {
                    if (pos - landing < 12 || edge != n.z + 1 || n.z >= 7)
                        break;
                    // Look for a lower roof with four tiles of clear rollout.
                    // A parapet up to lip height can pass beneath the car.
                    for (span = 1; span <= lowerSpan && cell(pos + span) >= 0; ++span)
                    {
                        const int air = (n.z + 1) * area + cell(pos + span);
                        if (index[air] != empty || (faces[air] & (walls | hazard)))
                            break;
                        if (span == 1)
                            continue;
                        const int id = Highest(n.x + span * dx, n.y + span * dy);
                        if (id < 0 || nodes[id].height >= edge || nodes[id].height < edge - 2)
                            continue;
                        const Node& deck = nodes[id];
                        if (deck.riseX || deck.riseY || support(cell(pos + span), deck.height) != id)
                            continue;
                        next = id;
                        break;
                    }
                    if (next < 0)
                        break;
                    landing = pos + span;
                    pending = run.size() + 1;
                }
                pos += span;
                last = next;
                const Node& to = nodes[next];
                run.push_back({to.x, to.y, to.height});
                if (pending)
                {
                    if (to.height != run[pending - 1].height || to.riseX || to.riseY)
                        break;
                    if (pos >= landing + 3)
                    {
                        end = pending;
                        pending = 0;
                    }
                }
            }
            if (end)
            {
                run.resize(end);
                AddRun(run);
            }
        }
    }

    // Rebuild a measured straight run from the current level. Reject it
    // if the supporting surfaces or the landing have changed. An airborne
    // intercept has no floor index and is only usable as the final goal.
    void AddFlight(int x, int y, int height, int lip, int end, float landingHeight,
                   bool alongY = false, bool airborne = false, bool shortRun = false)
    {
        if (x < 0 || x >= width || y < 0 || y >= width || lip < 0 || lip >= width ||
            end < 0 || end >= width || !(landingHeight > 0 && landingHeight <= 8))
            return;
        const int begin = alongY ? y : x;
        const int dir = end > begin ? 1 : -1;
        const int dx = alongY ? 0 : dir, dy = alongY ? dir : 0;
        if ((lip - begin) * dir < 1 || (end - lip) * dir < 2)
            return;
        CarJump jump;
        jump.shortRun = shortRun;
        float edge = height;
        for (int step = 0; step <= (lip - begin) * dir; ++step)
        {
            const int cell = (y + step * dy) * width + x + step * dx;
            int id = -1;
            for (int z = std::min(int(edge), 7); z >= 0 && z >= int(edge) - 1; --z)
            {
                const int at = z * area + cell;
                if (index[at] < 0 || (faces[at] & hazard))
                    continue;
                const Node& n = nodes[index[at]];
                if (n.Surface(-.5f * dx, -.5f * dy) == edge && !(n.walls & (alongY ? 12u : 3u)))
                {
                    id = index[at];
                    edge = n.Surface(.5f * dx, .5f * dy);
                    break;
                }
            }
            if (id < 0)
                return;
            jump.approach.push_back(id);
        }
        std::reverse(jump.approach.begin(), jump.approach.end());
        const int tx = alongY ? x : end, ty = alongY ? end : y;
        const int at = (int(std::ceil(landingHeight)) - 1) * area + ty * width + tx;
        if (airborne)
        {
            if (index[at] != empty)
                return;
            jump.landing = int(nodes.size());
            nodes.push_back({tx, ty, -1, false, 15, 0, landingHeight, 0, 0});
        }
        else
        {
            jump.landing = index[at];
            if (jump.landing < 0 || nodes[jump.landing].height != landingHeight || (faces[at] & hazard))
                return;
        }
        measured.push_back(std::move(jump));
    }

    bool Targets(float x, float y, float z) const
    {
        return targetX == int(x) && targetY == int(y) &&
               targetZ == (z < 0 ? -1 : std::round(z * 8.f) / 8.f);
    }

    // Advance a cached route without ever starting a search on the render thread.
    bool Advance(float x, float y, float z, bool car, int health)
    {
        if (path.empty() || routeRevision != gateRevision || car != driving || dropBudget != (health <= 0 ? 0 : (health - 1) / dropDamage) ||
            x < 0 || y < 0 || x >= width || y >= width)
            return false;
        // In midair there may be no node in this column. Check the
        // existing path locally and leave full-map snapping to the worker.
        return AdvanceFrom(Start(x, y, z, car, false), x, y, z);
    }

  private:
    bool AdvanceFrom(int start, float x, float y, float z)
    {
        auto it = std::find(path.begin(), path.end(), start);
        if (it == path.end())
            return !AtParking() && FollowRoute(x, y, z);
        // Replan if the car reaches the walking tail without stopping.
        if (driving && dismount >= 0 && std::find(path.begin(), it, dismount) != it)
            return false;
        path.erase(path.begin(), it);
        return true;
    }

  public:
    const std::vector<int>& Route(float x, float y, float z, float tx, float ty, float tz, bool car, int health = 0)
    {
        if (nodes.empty() || x < 0 || y < 0 || x >= width || y >= width)
        {
            path.clear();
            jumps.clear();
            return path;
        }
        int start = Start(x, y, z, car);
        const float level = tz < 0 ? -1 : std::round(tz * 8.f) / 8.f;
        // Char's fall frames 10..13 can deal 4 HP twice each. Reserve
        // all 32 HP per two-level drop and leave at least one HP.
        const int budget = health <= 0 ? 0 : (health - 1) / dropDamage;
        if (routeRevision == gateRevision && budget == dropBudget && Targets(tx, ty, tz) && car == driving &&
            AdvanceFrom(start, x, y, z))
            return path;
        routeRevision = gateRevision;
        targetX = int(tx);
        targetY = int(ty);
        targetZ = level;
        driving = car;
        dropBudget = budget;
        lastTakeoff = dismount = -1;
        jumps.clear();
        Search(start, car, false);
        // Consider switching travel modes only if the initial search failed.
        lowHealth = false;
        if (Highest(targetX, targetY) >= 0 && IsPartial())
        {
            std::vector<int> original;
            original.swap(path);
            Search(start, true, true);
            if (IsPartial() || (!car && lastTakeoff < 0))
            {
                // Diagnose only failed routes, on the GPS worker. A higher
                // budget cannot change a driving-only search.
                if (budget < fullDropBudget)
                {
                    dropBudget = fullDropBudget;
                    if (!car)
                        Search(start, false, false);
                    if (!car && !IsPartial())
                        lowHealth = true;
                    else
                    {
                        Search(start, true, true);
                        lowHealth = !IsPartial() && (car || lastTakeoff >= 0);
                    }
                    dropBudget = budget;
                }
                lastTakeoff = dismount = -1;
                jumps.clear();
                path.swap(original);
            }
        }
        return path;
    }

    const std::vector<JumpLeg>& JumpPlan() const { return jumps; }

    const JumpLeg* NextJump() const
    {
        for (const auto& jump : jumps)
            if (jump.stepsToGoal < path.size())
                return &jump;
        return nullptr;
    }

    int CarJumpsLeft() const
    {
        return static_cast<int>(std::count_if(jumps.begin(), jumps.end(), [&](const JumpLeg& leg) {
            return leg.stepsToGoal < path.size();
        }));
    }

    bool IsPartial() const
    {
        return !path.empty() &&
               (targetZ < 0 ? path.back() != Highest(targetX, targetY) : !AtTarget(At(path.back())));
    }

    bool LimitedByHealth() const { return lowHealth && IsPartial(); }

    bool AtParking() const
    {
        return driving && !path.empty() && path.front() == dismount;
    }

    // Number of edges before the walking section, independent of whether
    // the underlying tiles are roads, pavements or rooftops.
    size_t DrivingSteps() const
    {
        if (path.empty() || (!driving && !NeedsCarJump()))
            return 0;
        if (dismount < 0)
            return path.size() - 1;
        return std::find(path.begin(), path.end(), dismount) - path.begin();
    }

    bool NeedsCarJump() const
    {
        return !jumps.empty() && jumps.back().stepsToGoal < path.size();
    }

    bool ShortRunAhead() const
    {
        for (const auto& run : measured)
            if (run.shortRun && run.approach.front() == lastTakeoff)
                return true;
        return false;
    }

    // Distance along the remaining polyline. FollowRoute can retain one
    // preceding arrow. Project onto its segment to avoid counting it twice.
    float Remaining(float x, float y, float z) const
    {
        if (path.empty())
            return 0;
        const Node& first = At(path.front());
        const float px = x - first.x - .5f, py = y - first.y - .5f, pz = z - first.height;
        if (path.size() == 1)
            return std::sqrt(px * px + py * py + pz * pz);
        float distance = 0;
        for (size_t i = 1; i < path.size(); ++i)
        {
            const Node& a = At(path[i - 1]);
            const Node& b = At(path[i]);
            const float dx = b.x - a.x, dy = b.y - a.y, dz = b.height - a.height;
            const float length = std::sqrt(dx * dx + dy * dy + dz * dz);
            distance += length;
            if (i == 1)
            {
                const float along = (px * dx + py * dy + pz * dz) / length;
                distance -= std::min(length, std::max(0.f, along));
            }
        }
        return distance;
    }

    const Node& At(int id) const { return nodes[id]; }
};
}
