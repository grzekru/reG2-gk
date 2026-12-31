#pragma once
#include "gps.hpp"
#include <atomic>
#include <chrono>
#include <future>
#include <limits>

namespace PortMinimap
{
class TokenGPS
{
  public:
    struct Token { int id; float x, y, z; };
    struct Origin { float x, y, z; bool car; int health; };
    struct Result
    {
        Token token{-1, 0, 0, 0};
        RoadMap route;
        unsigned gates = 0;
        unsigned generation = 0;
    };

  private:
    std::atomic<unsigned> generation{0};
    std::future<Result> pending;

    Result Find(RoadMap roads, Origin from, std::vector<Token> tokens, unsigned request) const
    {
        Result best;
        best.gates = roads.GateRevision();
        best.generation = request;
        // Discard the previous route, including any progress from another start.
        best.route.TakeRoute(roads);
        const auto planar = [&](const Token& t) {
            return std::hypot(int(t.x) + .5f - from.x, int(t.y) + .5f - from.y);
        };
        std::stable_sort(tokens.begin(), tokens.end(), [&](const Token& a, const Token& b) {
            return planar(a) < planar(b);
        });
        float shortest = std::numeric_limits<float>::infinity();
        float slack = 0;
        for (const Token& token : tokens)
        {
            if (generation.load() != request || planar(token) > shortest + slack)
                break;
            const auto& path = roads.Route(from.x, from.y, from.z, token.x, token.y, token.z, from.car, from.health);
            if (path.empty())
                continue;
            const auto& start = roads.At(path.front());
            // Remaining projects the player onto the first segment. Allow for
            // both the start offset and that projection before pruning.
            slack = 2 * std::hypot(start.x + .5f - from.x, start.y + .5f - from.y, start.height - from.z);
            if (roads.IsPartial())
            {
                if (best.token.id >= 0)
                    continue;
            }
            else
            {
                const float length = roads.Remaining(from.x, from.y, from.z);
                if (length >= shortest)
                    continue;
                shortest = length;
            }
            best.token = token;
            best.route.TakeRoute(roads);
        }
        // The game may have moved during the search. Keep the matching
        // geometry for Advance until the game thread accepts the route.
        roads.TakeRoute(best.route);
        best.route = std::move(roads);
        return best;
    }

  public:
    ~TokenGPS() { Cancel(); }
    void Cancel() { ++generation; }
    bool Busy() const { return pending.valid(); }

    // Only the game thread submits and polls. The worker owns its map and
    // coordinates, never pointers to live sprites, doors or the player.
    void Start(const RoadMap& roads, Origin from, std::vector<Token> tokens)
    {
        if (!Busy() && !tokens.empty())
            pending = std::async(std::launch::async, &TokenGPS::Find, this, roads, from, std::move(tokens), generation.load());
    }

    bool Poll(const RoadMap& roads, Result& result)
    {
        if (!Busy() || pending.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return false;
        result = pending.get();
        return result.generation == generation.load() && result.gates == roads.GateRevision() && result.token.id >= 0;
    }
};
}
