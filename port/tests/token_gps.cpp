#include "../src/token_gps.hpp"
#include <cassert>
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
    TokenGPS::Result result;
    auto finish = [&]() {
        const auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (gps.Busy() && std::chrono::steady_clock::now() < limit)
        {
            if (gps.Poll(map, result))
                return true;
            std::this_thread::yield();
        }
        assert(!gps.Busy());
        return false;
    };

    map.Route(4.5f, .5f, 1, 6.5f, .5f, 1, true, 100);
    const auto previous = map.Path();
    gps.Start(map, from, {roof, near, far});
    gps.Start(map, from, {near}); // cannot replace an outstanding request
    assert(finish() && result.token.id == far.id);
    assert(map.Path() == previous);
    assert(result.route.Advance(3.5f, .5f, 1, true, 100));
    map.TakeRoute(result.route);
    assert(map.DrivingSteps() == 2 && !map.IsPartial());
    assert(!map.Advance(3.5f, .5f, 1, false, 100));

    from.car = false;
    gps.Start(map, from, {roof, far, near});
    assert(finish() && result.token.id == near.id);
    assert(result.route.Remaining(4.5f, .5f, 1) == 2);
    gps.Start(map, from, {roof});
    assert(finish() && result.token.id == roof.id && result.route.IsPartial());

    gps.Start(map, from, {near});
    gps.Cancel();
    assert(!finish());
    gps.Start(map, from, {near});
    map.SetGate(4, 0, 1, 2, false);
    assert(!finish());
    gps.Start(map, from, {near, far});
    assert(finish() && result.token.id == far.id);
}
