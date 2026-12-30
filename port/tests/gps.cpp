#include "../src/gps.hpp"
#include <cassert>

int main()
{
    PortMinimap::RoadMap map;
    auto length = [&](int x, int y, int z, int tx, int ty, int tz, bool car = false) {
        return map.Route(x + .5f, y + .5f, z, tx + .5f, ty + .5f, tz, car).size();
    };
    map.Reset();
    assert(length(0, 0, 1, 1, 1, -1) == 0);
    map.Add(0, 0, 0);
    map.Add(1, 0, 0);
    map.Add(1, 1, 0);
    map.Add(2, 0, 0);
    assert(length(0, 0, 1, 1, 1, -1) == 3);
    assert(length(2, 0, 1, 1, 1, -1) == 3);
    assert(length(1, 1, 1, 1, 0, -1) == 2);
    map.Reset();
    map.Add(255, 0, 0);
    map.Add(0, 1, 0);
    assert(length(255, 0, 1, 0, 1, 1) == 1);
    for (bool ramp : {false, true})
    {
        map.Reset();
        map.Add(0, 0, 0);
        map.Add(1, 0, 1, true, 0, 0, ramp ? .5f : 1.f, ramp ? 1.f : 0.f);
        assert(length(0, 0, 1, 1, 0, 2) == (ramp ? 2u : 1u));
    }
    // A long walk from a road and a disconnected pin beyond the end.
    map.Reset();
    for (int x = 0; x <= 40; ++x)
        map.Add(x, 0, 0, x < 5);
    map.Add(42, 0, 0);
    assert(length(0, 0, 1, 40, 0, -1, true) == 41);
    assert(length(20, 0, 1, 40, 0, -1, true) == 21);
    assert(length(0, 0, 1, 42, 0, -1) == 41);
    assert(length(40, 0, 1, 0, 0, -1) == 41);
    // In a car take the longer street around the footpath. A wall also forces a detour on foot.
    for (unsigned wall : {0u, 1u})
    {
        map.Reset();
        for (int x = 0; x < 3; ++x)
        {
            map.Add(x, 0, 0, x != 1, x == 1 ? wall : 0);
            map.Add(x, 1, 0);
        }
        assert(length(0, 0, 1, 2, 0, -1, true) == 5);
        assert(length(0, 0, 1, 2, 0, -1) == (wall ? 5u : 3u));
    }
    // Two one-way streets with unmarked intersections. Cars take the loop, walkers go straight.
    for (unsigned shift : {0u, 4u})
    {
        map.Reset();
        for (int x = 0; x < 5; ++x)
        {
            const bool junction = x == 0 || x == 4;
            map.Add(x, 0, 0, true, 0, junction ? 0 : 2u << shift);
            map.Add(x, 2, 0, true, 0, junction ? 0 : 1u << shift);
        }
        map.Add(4, 1, 0, true, 0, 8u << shift);
        map.Add(0, 1, 0, true, 0, 4u << shift);
        assert(length(0, 0, 1, 4, 0, -1, true) == 5);
        assert(length(4, 0, 1, 0, 0, -1, true) == 9);
        assert(length(4, 0, 1, 0, 0, -1) == 5);
        assert(length(0, 0, 1, 0, 2, -1, true) == 11);
        assert(length(3, 0, 1, 1, 0, -1, true) == 11);
    }

    // Stay on the original route up to, but not including, five blocks away.
    map.Reset();
    for (int x = 0; x <= 10; ++x)
        map.Add(x, 0, 0);
    for (int y = 1; y <= 6; ++y)
        map.Add(2, y, 0);
    assert(length(0, 0, 1, 10, 0, -1) == 11);
    assert(length(2, 0, 1, 10, 0, -1) == 9);
    assert(map.Route(2.5f, 5.49f, 1, 10.5f, .5f, -1, false).size() == 9);
    assert(length(2, 5, 1, 10, 0, -1) == 14);
    assert(length(2, 4, 1, 10, 0, -1) == 13);
    assert(length(2, 4, 1, 2, 6, -1) == 3);

    // A 55-block drive one lane over must keep the original destination and
    // advance the visible route without repeatedly searching from the other lane.
    map.Reset();
    for (int x = 88; x <= 143; ++x)
    {
        map.Add(x, 53, 0);
        map.Add(x, 54, 0);
    }
    assert(length(88, 53, 1, 143, 53, -1, true) == 56);
    for (int x = 89; x <= 140; ++x)
    {
        const auto& route = map.Route(x + .5f, 54.5f, 1, 143.5f, 53.5f, -1, true);
        assert(route.size() == unsigned(145 - x));
        assert(map.At(route[1]).x == x && map.At(route[1]).y == 53);
        assert(map.At(route.back()).x == 143);
    }

    // From below the bridge, reach its upper deck via a two-block ramp.
    map.Reset();
    map.Add(0, 0, 0);
    map.Add(0, 1, 0);
    map.Add(1, 1, 1, true, 0, 0, .25f, .5f);
    map.Add(2, 1, 1, true, 0, 0, .75f, .5f);
    map.Add(3, 1, 1);
    for (int x = 0; x <= 3; ++x)
        map.Add(x, 0, 1);
    assert(length(0, 0, 1, 0, 0, -1) == 9);
    assert(length(0, 0, 1, 0, 0, 1) == 1);
    assert(length(0, 0, 1, 0, 0, 2) == 9);
    assert(length(0, 0, 2, 0, 0, 2) == 1);
    assert(length(0, 0, 2, 0, 0, 1) == 9);
    // Bridge with two shallow ramps and support walls below the deck.
    assert(map.SurfaceWalls(true, 1, 2) == 3);
    assert(map.SurfaceWalls(false, 8, 4) == 4);
    for (bool blocked : {false, true})
    {
        map.Reset();
        map.Add(0, 0, 0);
        map.Add(0, 24, 0);
        for (int i = 0; i < 8; ++i)
        {
            float centre = (i + .5f) / 8;
            map.Add(0, 1 + i, 1, true, 0, 0, centre, 0, .125f);
            map.Add(0, 23 - i, 1, true, 0, 0, centre, 0, -.125f);
        }
        for (int y = 9; y <= 15; ++y)
        {
            unsigned support = y == 9 ? 8 : y == 15 ? 4 : 0;
            unsigned barrier = blocked && y == 9 ? 8 : 0;
            map.Add(0, y, 1, true, map.SurfaceWalls(false, support, barrier));
        }
        assert(length(0, 0, 1, 0, 24, -1, true) == (blocked ? 10u : 25u));
        assert(length(0, 24, 1, 0, 0, -1) == (blocked ? 15u : 25u));
    }
    // A disconnected roof cannot be chosen over the reachable ground.
    map.Reset();
    map.Add(0, 0, 0);
    map.Add(1, 0, 0);
    map.Add(1, 0, 3);
    const auto& path = map.Route(.5f, .5f, 1, 1.5f, .5f, -1, false);
    assert(path.size() == 2 && map.At(path.back()).height == 1);
}
