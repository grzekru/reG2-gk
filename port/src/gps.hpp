#pragma once
#include <algorithm>
#include <cmath>
#include <queue>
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
    std::vector<unsigned char> faces;
    int targetX = -1, targetY = -1, targetZ = -1;
    bool driving = false;

    static float Distance(const Node& n, int x, int y, float z)
    {
        int dx = n.x - x, dy = n.y - y;
        float dz = z < 0 ? 0 : n.height - z;
        return dx * dx + dy * dy + 4 * dz * dz;
    }

    int Start(float x, float y, float z) const
    {
        float best = 1000000;
        int start = -1;
        for (int level = 0; level < 8; ++level)
        {
            int id = index[level * area + int(y) * width + int(x)];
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
        if (start >= 0)
            return start;
        for (int i = 0; i < int(nodes.size()); ++i)
        {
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
            const Node& n = nodes[*it];
            float dx = n.x + .5f - x, dy = n.y + .5f - y, dz = n.height - z;
            float distance = dx * dx + dy * dy + dz * dz;
            if (distance < 25.f)
                nearby = true;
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
        // Allow turns and lateral moves between parallel lanes travelling the same way.
        return !from.directions || !to.directions || ((from.directions | to.directions) & forward) ||
               (from.directions & to.directions);
    }

    // A diagonal crosses the shared corner of four cells. Both side
    // cells must leave room for the player's collision radius.
    bool ClearFlight(int cell, int level, unsigned walls) const
    {
        const int at = level * area + cell;
        return !(faces[at] & walls) && index[at] < 0 && index[at - area] < 0;
    }

    // Char::DoJump travels about 1.25 blocks. From the centre this reaches
    // a neighbouring tile (including diagonally). A full gap requires a
    // straight jump from the lip. Use the actual ramp edges, not tile Z.
    int Landing(const Node& n, int dx, int dy, int span) const
    {
        const int x = n.x + dx * span, y = n.y + dy * span;
        if (x < 0 || x >= width || y < 0 || y >= width)
            return -1;

        const unsigned forward = (dx < 0 ? 1u : dx > 0 ? 2u : 0u) | (dy < 0 ? 4u : dy > 0 ? 8u : 0u);
        if (n.walls & forward)
            return -1;
        const unsigned back = ((forward & 5u) << 1) | ((forward & 10u) >> 1);
        const float lip = n.Surface(dx * .5f, dy * .5f);
        const int level = int(lip);
        if (level < 1 || level >= 8)
            return -1;
        const int cell = y * width + x;
        if (faces[level * area + cell] & back)
            return -1;
        if (dx && dy)
        {
            if (!ClearFlight(n.y * width + x, level, (back & 3u) | (forward & 12u)) ||
                !ClearFlight(y * width + n.x, level, (back & 12u) | (forward & 3u)))
                return -1;
        }
        else if (span == 2 && !ClearFlight(cell - dx - dy * width, level, forward | back))
            return -1;

        // Test the first surface encountered. Reject a wall at the landing,
        // an uphill step, or a drop greater than one level. A continuous
        // shared edge is already handled by walking.
        for (int z = level; z >= 0 && z >= level - 2; --z)
        {
            const int id = index[z * area + cell];
            if (id < 0)
                continue;
            const Node& to = nodes[id];
            const float entry = to.Surface(-dx * .5f, -dy * .5f);
            if ((to.walls & back) || entry > lip || lip - entry > 1.f ||
                to.height > lip || lip - to.height > 1.f || !IsJump(n, to))
                return -1;
            return id;
        }
        return -1;
    }

    // Dijkstra from the player. Keep the closest reachable point for a pin on water or an isolated roof.
    void Search(int start)
    {
        std::vector<int> cost(nodes.size(), 10000000), parent(nodes.size(), -1);
        using Entry = std::pair<int, int>;
        std::priority_queue<Entry> queue;
        queue.push({0, start});
        cost[start] = 0;
        int goal = start;
        float best = 1000000;
        const int top = targetZ < 0 ? Highest(targetX, targetY) : -1;
        while (!queue.empty())
        {
            auto entry = queue.top();
            queue.pop();
            int from = entry.second;
            if (-entry.first != cost[from])
                continue;
            const Node& n = nodes[from];
            float d = Distance(n, targetX, targetY, targetZ);
            if (d < best || (top >= 0 && d == 0 && n.height > nodes[goal].height))
            {
                goal = from;
                best = d;
                if (from == top || (targetZ >= 0 && n.x == targetX && n.y == targetY && n.z + 1 == targetZ))
                    break;
            }
            if (!driving)
            {
                // Prefer normal walking routes and stairs to precision jumps.
                const auto tryJump = [&](int dx, int dy, int span) {
                    const int landing = Landing(n, dx, dy, span);
                    const int jumpCost = cost[from] + 80 + (span - 1) * 10;
                    if (landing >= 0 && jumpCost < cost[landing])
                    {
                        cost[landing] = jumpCost;
                        parent[landing] = from;
                        queue.push({-jumpCost, landing});
                    }
                };
                for (int sign : {-1, 1})
                {
                    tryJump(sign, 0, 1);
                    tryJump(0, sign, 1);
                    tryJump(sign, 0, 2);
                    tryJump(0, sign, 2);
                    tryJump(sign, -1, 1);
                    tryJump(sign, 1, 1);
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
                    if (driving && n.road && to.road && !CanDrive(n, to, dir))
                        continue;
                    // Prefer a legal detour to leaving the road and rejoining it a few tiles later.
                    int total = cost[from] + (driving && !to.road ? 8 : 1);
                    if (driving && n.road && !to.road)
                        total += 256;
                    if (total >= cost[id])
                        continue;
                    cost[id] = total;
                    parent[id] = from;
                    queue.push({-total, id});
                }
            }
        }
        path.clear();
        for (int id = goal; id >= 0; id = parent[id])
            path.push_back(id);
        std::reverse(path.begin(), path.end());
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
        nodes.clear();
        path.clear();
        index.assign(area * 8, -1);
        faces.assign(area * 8, 0);
    }

    void SetFaces(int x, int y, int z, unsigned mask)
    {
        faces[z * area + y * width + x] = static_cast<unsigned char>(mask);
    }

    static bool IsJump(const Node& a, const Node& b)
    {
        const int dx = b.x - a.x, dy = b.y - a.y;
        return dx * dx + dy * dy > 1 ||
               a.Surface(dx * .5f, dy * .5f) != b.Surface(-dx * .5f, -dy * .5f);
    }

    void Add(int x, int y, int z, bool road = true, unsigned walls = 0, unsigned arrows = 0,
             float centre = 1.f, float riseX = 0, float riseY = 0)
    {
        index[z * area + y * width + x] = int(nodes.size());
        nodes.push_back({x, y, z, road, walls, (arrows | (arrows >> 4)) & 15u, z + centre, riseX, riseY});
    }

    const std::vector<int>& Route(float x, float y, float z, float tx, float ty, float tz, bool car)
    {
        if (nodes.empty() || x < 0 || y < 0 || x >= width || y >= width)
        {
            path.clear();
            return path;
        }
        int start = Start(x, y, z);
        int level = tz < 0 ? -1 : int(tz + .5f);
        if (targetX == int(tx) && targetY == int(ty) && targetZ == level && car == driving)
        {
            auto it = std::find(path.begin(), path.end(), start);
            if (it != path.end())
            {
                path.erase(path.begin(), it);
                return path;
            }
            if (FollowRoute(x, y, z))
                return path;
        }
        targetX = int(tx);
        targetY = int(ty);
        targetZ = level;
        driving = car;
        Search(start);
        return path;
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
