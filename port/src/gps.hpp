#pragma once
#include <algorithm>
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
    // A flat road lies above its supporting walls. Ramps pass through
    // their own block, where the side faces can obstruct the player.
    static unsigned SurfaceWalls(bool ramp, unsigned support, unsigned above)
    {
        return above | (ramp ? support : 0u);
    }

    void Reset()
    {
        nodes.clear();
        path.clear();
        index.assign(area * 8, -1);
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

    const Node& At(int id) const { return nodes[id]; }
};
}
