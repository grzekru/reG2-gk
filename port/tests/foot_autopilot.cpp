#include "../src/foot_autopilot.hpp"
#include <cassert>

int main()
{
    using namespace PortMinimap;
    RoadMap map;
    map.Reset();
    for (int x = 1; x <= 4; ++x)
        map.Add(x, 1, 1);
    map.Add(4, 2, 1);
    map.Add(4, 4, 1);
    FootAutopilot driver;
    driver.enabled = true;
    const auto step = [&](float x, float y) {
        map.Route(x, y, 2, 4.5f, 4.5f, 2, false, 100);
        driver.Follow(map, x, y, 4.5f, 4.5f);
        assert(driver.Moving());
    };
    for (int i = 0; i < 48; ++i)
    {
        step(1.5f + i / 16.f, 1.5f);
        assert(driver.x > 0 || driver.y > 0);
        assert(!driver.jump);
    }
    step(4.5f, 1.5f);
    assert(driver.y > 0);
    step(4.5f, 2.5f);
    assert(!driver.jump);
    step(4.5f, 2.84f);
    assert(driver.jump);
    step(4.5f, 2.90f);
    assert(!driver.jump);
    map.Reset();
    map.Add(1, 1, 1);
    map.Add(10, 1, 1);
    map.Route(1.5f, 1.5f, 2, 10.5f, 1.5f, 2, false, 100);
    driver.Follow(map, 1.5f, 1.5f, 10.5f, 1.5f);
    assert(!driver.Moving() && !driver.jump);

    // A complete route with a car jump is unsafe even on its first walking tile.
    map.Reset();
    for (int x = 0; x <= 6; ++x)
        map.Add(x, 0, 0, true);
    map.Add(10, 0, 0);
    map.AddFlight(0, 0, 1, 6, 10, 1);
    map.Route(.5f, .5f, 1, 10.5f, .5f, 1, false, 100);
    assert(!map.IsPartial() && map.NeedsCarJump());
    driver.x = 1;
    driver.jump = true;
    driver.Follow(map, .5f, .5f, 10.5f, .5f);
    assert(!driver.Moving() && !driver.jump);
}
