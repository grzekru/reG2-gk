#include "../src/token_gps.hpp"
#include <cassert>
#include <chrono>
#include <thread>

using namespace PortMinimap;

int main()
{
    RoadMap map;
    map.Reset();
    // Two blocks across the gap on foot, twelve by car around the U.
    for (int y = 0; y <= 5; ++y)
    {
        map.Add(4, y, 0);
        map.Add(6, y, 0);
    }
    map.Add(5, 5, 0);
    for (int x = 0; x < 4; ++x)
        map.Add(x, 0, 0);
    map.Add(4, 0, 5, false); // unreachable token directly above the player
    const TokenGPS::Token near{1, 6.5f, .5f, 1}, far{2, 1.5f, .5f, 1}, roof{3, 4.5f, .5f, 6};
    TokenGPS::Origin from{4.5f, .5f, 1, true, 100};
    TokenGPS gps;
    TokenGPS::Result* result = nullptr;
    auto finish = [&]() {
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (gps.Busy() && std::chrono::steady_clock::now() < limit)
        {
            if ((result = gps.Poll(map)))
                return true;
            std::this_thread::yield();
        }
        assert(!gps.Busy());
        return false;
    };

    // Token tracking chooses by map distance, even for a long detour.
    auto target = TokenGPS::SelectToken(from, {far, near}, -1);
    assert(target.id == near.id);
    gps.Start(map, from, {target});
    assert(finish() && result->route.DrivingSteps() == 12);
    // Passing the other token, changing vehicles and collecting it early
    // must all preserve the original target.
    const TokenGPS::Origin moved{1.5f, .5f, 1, false, 100};
    target = TokenGPS::SelectToken(moved, {far, near}, target.id);
    assert(target.id == near.id);
    gps.Start(map, moved, {target});
    assert(finish() && result->token.id == near.id);
    assert(TokenGPS::SelectToken(moved, {near}, target.id).id == near.id);
    assert(TokenGPS::SelectToken(moved, {far}, target.id).id == far.id);
    assert(TokenGPS::SelectToken(moved, {}, target.id).id == -1);
    assert(TokenGPS::SelectToken(from, {near, roof}, -1).id == roof.id);

    // Multi-target route comparison remains available to Wang Cars.
    map.Route(4.5f, .5f, 1, 6.5f, .5f, 1, true, 100);
    const auto previous = map.Path();
    gps.Start(map, from, {roof, near, far});
    gps.Start(map, from, {near}); // cannot replace an outstanding request
    assert(finish() && result->token.id == far.id);
    assert(map.Path() == previous);
    assert(result->route.Advance(3.5f, .5f, 1, true, 100));
    map.TakeRoute(result->route);
    assert(map.DrivingSteps() == 2 && !map.IsPartial());
    assert(!map.Advance(3.5f, .5f, 1, false, 100));

    from.car = false;
    gps.Start(map, from, {roof, far, near});
    assert(finish() && result->token.id == near.id);
    assert(result->route.Remaining(4.5f, .5f, 1) == 2);
    gps.Start(map, from, {roof});
    assert(finish() && result->token.id == roof.id && result->route.IsPartial());

    gps.Start(map, from, {near});
    gps.Cancel();
    assert(!finish());
    gps.Start(map, from, {near});
    map.SetGate(4, 0, 1, 2, false);
    assert(!finish());
    gps.Start(map, from, {near, far});
    assert(finish() && result->token.id == far.id);

    // Change the requested destination before polling. Never publish the
    // obsolete path, even if the worker has already finished computing it.
    auto update = [&](const TokenGPS::Token& goal) {
        return gps.Update(map, from, goal.x, goal.y, goal.z);
    };
    auto waitFor = [&](const TokenGPS::Token& goal) {
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (!update(goal))
        {
            assert(std::chrono::steady_clock::now() < limit);
            std::this_thread::yield();
        }
        assert(map.Targets(goal.x, goal.y, goal.z));
        assert(!gps.Busy());
    };
    const auto old = map.Path();
    assert(!update(roof) && gps.Busy());
    assert(!update(near) && map.Path() == old);
    gps.SetGate(map, 4, 0, 1, 2, true);
    waitFor(near);
    assert(map.Path().size() == 2 && !map.IsPartial());
    assert(update(near) && !gps.Busy());

    // A vehicle change invalidates both cached and outstanding results.
    assert(!update(far));
    from.car = true;
    waitFor(far);
    assert(map.DrivingSteps() == 3);
    waitFor(near);
    assert(map.DrivingSteps() == 12);

    // Replacing a level keeps the old graph alive only for the in-flight job.
    assert(!update(roof));
    map.Reset();
    map.Add(4, 0, 0);
    map.Add(5, 0, 0);
    map.Add(6, 0, 0);
    gps.Prepare(map);
    waitFor(near);
    assert(map.DrivingSteps() == 2);
    gps.Start(map, from, {near}); // destruction joins a pending worker safely
}
