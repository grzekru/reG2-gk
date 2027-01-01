#pragma once
#include "gps.hpp"
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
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
    // The game owns idle. The worker exclusively owns active from the
    // notification until it publishes ready. No lock is held during Find.
    std::unique_ptr<Result> idle, active;
    std::mutex mutex;
    std::condition_variable wake;
    std::thread worker;
    std::atomic<bool> ready{false};
    bool queued = false, stopping = false;
    Origin origin{};
    std::vector<Token> targets;
    unsigned submitted = 0;
    static constexpr int direct = std::numeric_limits<int>::max();
    bool hunt = false;
    struct Gate { int x, y, z, face; bool open; };
    std::vector<Gate> changedGates;

    void Run()
    {
        for (;;)
        {
            {
                std::unique_lock<std::mutex> lock(mutex);
                wake.wait(lock, [&] { return queued || stopping; });
                if (stopping)
                    return;
                queued = false;
            }
            *active = Find(std::move(active->route), origin, std::move(targets), submitted);
            ready.store(true);
        }
    }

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
    // Lock before the worker starts. Even a discarded route (e.g. a
    // vehicle change during calculation) must not change the pickup.
    static Token SelectToken(Origin from, const std::vector<Token>& remaining, int current)
    {
        Token selected{-1, 0, 0, 0};
        float nearest = std::numeric_limits<float>::infinity();
        for (const Token& token : remaining)
        {
            if (token.id == current)
                return token;
            const float dx = token.x - from.x, dy = token.y - from.y;
            const float distance = dx * dx + dy * dy;
            if (distance < nearest)
            {
                selected = token;
                nearest = distance;
            }
        }
        return selected;
    }

    ~TokenGPS()
    {
        Cancel();
        if (worker.joinable())
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                stopping = true;
            }
            wake.notify_one();
            worker.join();
        }
    }
    void Cancel() { ++generation; }
    void CancelHunt() { if (hunt) Cancel(); }
    bool Busy() const { return active != nullptr; }

    // Snapshot the graph at level load. Reuse it for successive searches.
    void Prepare(const RoadMap& roads)
    {
        Cancel();
        changedGates.clear();
        idle = std::make_unique<Result>();
        idle->route = roads;
        if (!worker.joinable())
            worker = std::thread(&TokenGPS::Run, this);
    }

    // A gate can change during a search. Apply it only to an idle
    // snapshot, never to the graph currently being read by the worker.
    void SetGate(RoadMap& roads, int x, int y, int z, int face, bool open)
    {
        const auto revision = roads.GateRevision();
        roads.SetGate(x, y, z, face, open);
        if (revision == roads.GateRevision())
            return;
        if (idle)
            idle->route.SetGate(x, y, z, face, open);
        else if (active)
            changedGates.push_back({x, y, z, face, open});
    }

    void Start(const RoadMap& roads, Origin from, std::vector<Token> tokens)
    {
        if (Busy() || tokens.empty())
            return;
        if (!idle || idle->route.GateRevision() != roads.GateRevision())
            Prepare(roads);
        hunt = tokens.front().id != direct;
        active = std::move(idle);
        origin = from;
        targets = std::move(tokens);
        submitted = generation.load();
        {
            std::lock_guard<std::mutex> lock(mutex);
            queued = true;
        }
        wake.notify_one();
    }

    // The returned result belongs to the game until Start or Prepare.
    Result* Poll(const RoadMap& roads)
    {
        if (!Busy() || !ready.load())
            return nullptr;
        ready.store(false);
        if (idle) // a different level was prepared during this search
        {
            active.reset();
            return nullptr;
        }
        idle = std::move(active);
        for (const Gate& gate : changedGates)
            idle->route.SetGate(gate.x, gate.y, gate.z, gate.face, gate.open);
        changedGates.clear();
        return idle->generation == generation.load() && idle->gates == roads.GateRevision() &&
               idle->token.id >= 0 ? idle.get() : nullptr;
    }

    // A single destination shares the hunt worker. Check against the live
    // target and player before replacing the route currently being drawn.
    bool Update(RoadMap& roads, Origin from, float x, float y, float z)
    {
        Result* result = Poll(roads);
        if (result && result->token.id == direct && result->route.Targets(x, y, z) &&
            result->route.Advance(from.x, from.y, from.z, from.car, from.health))
        {
            roads.TakeRoute(result->route);
            return true;
        }
        if (roads.Targets(x, y, z) && roads.Advance(from.x, from.y, from.z, from.car, from.health))
            return true;
        if (!Busy())
            Start(roads, from, {{direct, x, y, z}});
        return false;
    }
};
}
