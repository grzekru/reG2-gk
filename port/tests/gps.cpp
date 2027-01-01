#include "../src/map_navigation.hpp"
#include "../src/traffic_models.hpp"
#include <cassert>

int main()
{
    // A district change leaves old entries past the current spawn counts.
    // Neither those models nor a script-suppressed car can be recommended.
    const int good[] = {50, 50, 46, 19, 83};
    const int average[] = {18};
    PortTraffic::TrafficModels traffic;
    traffic.Add(good, 3, 46);
    traffic.Add(average, 1, 46);
    assert(traffic.available.count() == 2 && traffic.available[50] && traffic.available[18]);
    assert(!traffic.available[19] && !traffic.available[83] && !traffic.available[46]);
    PortTraffic::TrafficModels other;
    other.Add(good, 5, -1);
    assert(other.available[19] && other.available[83] && !other.available[18]);

    // Check the speed threshold against the flight model on flat and
    // sloped takeoffs, varying the gap and elevation independently.
    const auto minimum = [](float span, float slope, float drop) {
        PortMinimap::JumpLeg leg{1, 0, span, slope, drop, false};
        const float v = RequiredJumpSpeed(leg);
        assert(std::isfinite(v) && SimulateJump(leg, v).distance >= span);
        assert(SimulateJump(leg, v - .0001f).distance < span);
        return v;
    };
    assert(minimum(7, .5f, 1) < minimum(7, .125f, 1));
    assert(minimum(7, .5f, 1) < minimum(9, .5f, 1));
    assert(minimum(7, .5f, 1) < minimum(7, .5f, -1));
    assert(minimum(6, 0, 3) < minimum(6, 0, 2));
    assert(!std::isfinite(PortMinimap::RequiredJumpSpeed({1, 0, 3, 0, -1, false})));

    // A flat takeoff above a lower roof, followed by a short ramp.
    // The second gap needs the speed carried from the first landing.
    const PortMinimap::JumpCar shark{17 * 1.155f, .23f, .36f, 1, .5f, .6f, 1, .125f, .22f, false};
    const PortMinimap::JumpCar gt{14.5f * 1.155f, .175f, .45f, 1.25f, .55f, .725f, 1, .225f, .35f, true};
    std::vector<PortMinimap::JumpLeg> legs{{4, 3.5f, 6.5f, 0, 3, false}, {1, 3.f, 7.5f, .5f, 1, true}};
    assert(EstimateJumps(legs, 8, shark).failed == 1);
    assert(!EstimateJumps(legs, 8, gt).failed);
    assert(!EstimateJumps(legs, 4, gt).failed);
    legs[1].continuous = false;
    assert(EstimateJumps(legs, 8, gt).failed == 2);
    legs[1].continuous = true;
    legs[0].run = 6.5f;
    assert(EstimateJumps(legs, 8, shark).failed == 2);
    assert(EstimateJumps(legs, 4, shark).failed == 1);
    assert(!EstimateJumps(legs, 1, shark).failed);
    assert(!EstimateJumps(legs, 8, gt).failed);

    PortMinimap::RoadMap map;
    auto length = [&](int x, int y, int z, int tx, int ty, int tz, bool car = false) {
        return map.Route(x + .5f, y + .5f, z, tx + .5f, ty + .5f, tz, car).size();
    };
    // Industrial: a patrol car clears the near edge. The token is one
    // row behind the landing and must not extend the required flight.
    const PortMinimap::JumpCar patrol{14.5f * 1.155f, .15f, .415f, 1.25f, .55f, .68f, 1, .18f, .29f, true};
    map.Reset();
    map.Add(88, 184, 5, false);
    map.Add(87, 184, 6, false, 8, 0, .25f, -.5f);
    map.Add(86, 184, 6, false, 8, 0, .75f, -.5f);
    map.Add(85, 184, 6, false);
    for (int x = 78; x <= 83; ++x)
        map.Add(x, 184, 1);
    map.Add(78, 184, 3, false);
    map.Add(78, 185, 3, false);
    PortMinimap::LoadCityFlights(map, "data\\bil.scr");
    length(88, 184, 6, 78, 185, 4, true);
    assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
    assert(map.JumpPlan()[0].span == 6.5f);
    const auto* jump = map.NextJump();
    assert(jump && std::abs(jump->required * 30 - 6.9745f) < .001f);
    // Measured first airborne ticks heading west. Sideways and reverse
    // velocity cannot substitute for speed towards the roof.
    assert(jump->FastEnough(-7.189f / 30, 0));
    assert(!jump->FastEnough(-5.991f / 30, .3f));
    assert(!jump->FastEnough(.3f, 0));
    assert(!EstimateJumps(map.JumpPlan(), map.Path().size(), patrol).failed);
    assert(EstimateJumps(map.JumpPlan(), map.Path().size(), shark).failed == 1);

    // Checkpoints deeper on the same roof need the same flight. A
    // detached platform at the same height is not part of that roof.
    for (int goal : {10, 12})
    {
        map.Reset();
        for (int x = 0; x <= 3; ++x)
            map.Add(x, 0, 6, false);
        map.Add(8, 0, 3, false);
        for (int x = 10; x <= 12; ++x)
            map.Add(x, 0, 3, false);
        map.AddFlight(0, 0, 7, 3, goal, 4);
        length(0, 0, 7, goal, 0, 4, true);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
        assert(map.JumpPlan()[0].span == 6.5f);
        assert(!EstimateJumps(map.JumpPlan(), map.Path().size(), patrol).failed);
        assert(map.At(map.Path().back()).x == goal);
    }

    // A coordinate arrow floats above a courtyard. Keep the requested
    // level inside a multi-storey space or above an obstruction.
    map.Reset();
    map.Add(4, 6, 2, false);
    assert(map.ArrowHeight(4, 6, 4) == 3);
    assert(map.ArrowHeight(4, 6, 5) == 5);
    assert(map.ArrowHeight(4, 6, -1) == -1);
    map.SetFaces(4, 6, 3, 1);
    assert(map.ArrowHeight(4, 6, 4) == 4);
    map.SetFaces(4, 6, 3, 0);
    map.Add(4, 6, 5, false);
    assert(map.ArrowHeight(4, 6, 4) == 4);

    // Continue an eastbound landing across an isolated rail and a shallow
    // ramp. The car clears a parapet but needs room to land beyond it.
    for (int obstacle : {0, 1, 2, 3, 4})
    {
        map.Reset();
        for (int x = 0; x <= 2; ++x)
            map.Add(x, 8, 2, false);
        map.Add(8, 8, 2, false);
        map.Add(9, 8, 1);
        map.BlockTrack(9, 8, 2, 15, obstacle == 1);
        for (int x = 10; x < 18; ++x)
            map.Add(x, 8, 2, false);
        for (int x = 18; x < 26; ++x)
            map.Add(x, 8, 3, false, 0, 0, (x - 18 + .5f) / 8, .125f);
        map.Add(30, 8, 3, false);
        for (int x = 31; x <= (obstacle == 2 ? 33 : 35); ++x)
            map.Add(x, 8, 1, false);
        if (obstacle == 3) map.SetFaces(30, 8, 4, 1);
        if (obstacle == 4) map.SetFaces(9, 8, 3, 2);
        map.AddFlight(0, 8, 3, 2, 8, 3);
        map.ExtendFlights();
        length(0, 8, 3, 32, 8, 2, true);
        assert(map.IsPartial() == (obstacle != 0));
        if (!obstacle)
        {
            assert(map.CarJumpsLeft() == 2);
            length(9, 8, 3, 33, 8, 2, true);
            assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
            length(9, 8, 2, 33, 8, 2, true);
            assert(map.IsPartial());
        }
    }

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
    assert(length(0, 0, 1, 42, 0, -1, true) == 42);
    assert(length(40, 0, 1, 42, 0, -1, true) == 2 && map.AtParking());
    assert(map.DrivingSteps() == 0 && map.Remaining(40.5f, .5f, 1) == 2);
    // Keep driving instead of getting out. Discard the cached parking
    // point even though the next road is inside the five-tile radius.
    assert(length(42, 0, 1, 42, 0, -1, true) == 1 && !map.AtParking());
    assert(length(0, 0, 1, 42, 0, -1) == 42);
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
        assert(length(0, 0, 1, 2, 0, -1) == (wall ? 4u : 3u));
    }
    // Jump from one crate to the next, then clear the low railing.
    // The same railing extended to flight height must still block it.
    for (bool tall : {false, true})
    {
        map.Reset();
        for (int x : {238, 239, 241})
        {
            map.Add(x, 220, 3, false);
            map.SetFaces(x, 220, 3, 15);
        }
        map.Add(240, 220, 2, false);
        map.Add(241, 219, 2, false);
        map.Add(241, 218, 2, false, 10);
        map.SetFaces(241, 218, 3, 10);
        if (tall)
            map.SetFaces(241, 218, 4, 8);
        map.Add(241, 217, 2, false);
        length(238, 220, 4, 241, 217, 3);
        assert(map.IsPartial() == tall);
        if (!tall)
        {
            const auto& route = map.Path();
            assert(route.size() == 5);
            for (int i : {1, 2})
            {
                const auto& a = map.At(route[i]);
                const auto& b = map.At(route[i + 1]);
                assert(map.IsJump(a, b) && map.StreetArrowCount(a, b, true) == 1);
            }
        }
    }

    // Recalculate on either live rail without snapping to the street.
    map.Reset();
    for (int x = 241; x <= 244; ++x)
    {
        map.Add(x, 231, 1);
        if (x == 242 || x == 243)
            map.BlockTrack(x, 231, 2, 0);
        else
            map.Add(x, 231, 2, false);
    }
    for (int x : {244, 243, 242})
    {
        const int bank = x == 243 ? 244 : 241;
        assert(length(x, 231, 3, bank, 231, 3) == 2 && !map.IsPartial());
        const auto& a = map.At(map.Path().front());
        const auto& b = map.At(map.Path().back());
        assert(a.height == 3 && a.x == x && !map.IsJump(a, b));
        assert(map.StreetArrowCount(a, b, false) == std::abs(x - bank));
    }
    assert(length(243, 231, 2, 241, 231, 2) == 3 && !map.IsPartial());

    // Rails are crossed on foot, never used as parking or jump targets.
    // Keep the street below and the footbridge above at the same XY.
    for (bool car : {false, true})
    {
        map.Reset();
        for (int x : {0, 1, 2})
        {
            map.Add(x, 0, 0);
            map.Add(x, 0, 5, false);
            if (x != 1)
                map.Add(x, 0, 3, false);
        }
        map.BlockTrack(1, 0, 3, 0);
        map.SetGate(1, 0, 3, 1, false);
        map.SetGate(1, 0, 3, 1, true);
        assert(length(0, 0, 4, 2, 0, 4, car) == 2);
        assert(!map.IsPartial() && !map.NeedsCarJump() && map.DrivingSteps() == 0);
        assert(!map.IsJump(map.At(map.Path().front()), map.At(map.Path().back())));
        assert(length(0, 0, 1, 2, 0, 1, car) == 3 && !map.IsPartial());
        assert(length(0, 0, 6, 2, 0, 6, car) == 3 && !map.IsPartial());

        // A driver keeps the road detour. A pedestrian can cross directly.
        map.Reset();
        for (int y = 0; y <= 4; ++y)
        {
            map.Add(0, y, 1);
            map.Add(2, y, 1);
            if (y < 4)
                map.BlockTrack(1, y, 1, 0);
        }
        map.Add(1, 4, 1);
        const auto& route = map.Route(.5f, .5f, 2, 2.5f, .5f, 2, car, 100);
        assert(!map.IsPartial());
        assert(route.size() == (car ? 11u : 2u));
        for (int id : route)
            assert(map.At(id).x != 1 || map.At(id).y == 4);
    }

    for (int width = 1; width <= 5; ++width)
    {
        map.Reset();
        map.Add(4, 0, 1, false);
        map.Add(4, width + 1, 1, false);
        for (int y = 1; y <= width; ++y)
            map.BlockTrack(4, y, 1, 0);
        for (int y = 1; y <= width; ++y)
        {
            assert(map.CrossingTrack(4, y, 1, 0, -1) == (width <= 4));
            assert(!map.CrossingTrack(4, y, 1, 1, 0));
            assert(!map.CrossingTrack(4, y, 1, 0, 0));
        }
        for (int start : {0, width + 1})
        {
            length(4, start, 2, 4, width + 1 - start, 2);
            assert(map.IsPartial() == (width > 4));
            if (width <= 4)
                assert(!map.IsJump(map.At(map.Path().front()), map.At(map.Path().back())));
        }
        map.SetGate(4, 1, 2, 3, false);
        assert(!map.CrossingTrack(4, 1, 1, 0, 1));
        length(4, 0, 2, 4, width + 1, 2);
        assert(map.IsPartial());
    }

    // Both endpoints are on pavement. Use the parallel road even for a
    // short drive (15 vs 48), and leave it only at the destination.
    map.Reset();
    for (int x = 0; x <= 6; ++x)
    {
        map.Add(x, 0, 0, false);
        map.Add(x, 1, 0);
    }
    const auto& parallel = map.Route(.5f, .5f, 1, 6.5f, .5f, 1, true);
    assert(parallel.size() == 9 && map.DrivingSteps() == 8);
    for (size_t i = 1; i + 1 < parallel.size(); ++i)
        assert(map.At(parallel[i]).road);
    assert(length(0, 0, 1, 6, 0, 1) == 7);

    // A clear square is walkable in all four diagonal directions.
    // Cars still follow the orthogonal edges. A fence on either side
    // of the corner forces the walker around the remaining open side.
    for (int dx : {-1, 1})
    for (int dy : {-1, 1})
    for (int fence : {0, 1, 2})
    {
        map.Reset();
        map.Add(4, 4, 1);
        map.Add(4 + dx, 4, 1, true, fence == 1 ? (dy > 0 ? 8 : 4) : 0);
        map.Add(4, 4 + dy, 1, true, fence == 2 ? (dx > 0 ? 2 : 1) : 0);
        map.Add(4 + dx, 4 + dy, 1);
        assert(length(4, 4, 2, 4 + dx, 4 + dy, 2, true) == 3);
        assert(length(4, 4, 2, 4 + dx, 4 + dy, 2) == (fence ? 3u : 2u));
        if (!fence)
        {
            assert(!map.IsJump(map.At(0), map.At(3)));
            assert(std::abs(map.Remaining(4.5f, 4.5f, 2) - std::sqrt(2.f)) < .001f);
        }
    }
    // A ramp two tiles wide allows a diagonal across the transition.
    // A lower walkway beneath one side cannot substitute for that ramp.
    for (bool lower : {false, true})
    {
        map.Reset();
        map.Add(0, 0, 1);
        map.Add(0, 1, 1);
        if (lower)
            map.Add(1, 0, 0);
        else
            map.Add(1, 0, 2, false, 0, 0, .25f, .5f);
        map.Add(1, 1, 2, false, 0, 0, .25f, .5f);
        assert(length(0, 0, 2, 1, 1, -1) == (lower ? 3u : 2u));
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

    // Cross directly to the opposite lane to turn around, but never drive
    // backwards along the original lane. A divider still blocks the crossing.
    for (bool divider : {false, true})
    {
        map.Reset();
        for (int y = 0; y < 4; ++y)
        {
            map.Add(0, y, 0, true, divider && y == 2 ? 2 : 0, 8);
            map.Add(1, y, 0, true, 0, 4);
        }
        assert(length(0, 2, 1, 0, 0, 1, true) == (divider ? 7u : 5u));
        assert(map.DrivingSteps() == (divider ? 6 : 4));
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
    // Walk off the open edge, but drive down the ramp.
    assert(length(0, 0, 2, 0, 0, 1) == 3);
    assert(length(0, 0, 2, 0, 0, 1, true) == 9);
    // Bridge with two shallow ramps and support walls below the deck.
    assert(map.SurfaceWalls(1, 2, .5f, 0, 1) == 3);
    assert(map.SurfaceWalls(8, 4, 1, 0, 0) == 4);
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
            map.Add(0, y, 1, true, map.SurfaceWalls(support, barrier, 1, 0, 0));
        }
        assert(length(0, 0, 1, 0, 24, -1, true) == (blocked ? 10u : 25u));
        assert(length(0, 24, 1, 0, 0, -1) == (blocked ? 15u : 25u));
    }
    // Downtown token 22. Leave a sloped roof at its south edge, turn
    // west up the metal ramp, then approach the pickup from the west.
    assert(map.SurfaceWalls(15, 0, .75f, -.5f, 0) == 14);
    assert(map.SurfaceWalls(15, 0, .75f, .5f, 0) == 13);
    assert(map.SurfaceWalls(15, 0, .75f, 0, -.5f) == 11);
    assert(map.SurfaceWalls(15, 0, .75f, 0, .5f) == 7);
    assert(map.SurfaceWalls(15, 0, .25f, 0, .5f) == 15);
    for (unsigned barrier : {0u, 8u})
    {
        map.Reset();
        map.Add(160, 129, 3, false, 6);
        map.Add(160, 130, 4, false, 0, 0, .25f, 0, .5f);
        map.Add(160, 131, 4, false, map.SurfaceWalls(8, barrier, .75f, 0, .5f), 0, .75f, 0, .5f);
        map.Add(160, 132, 4, false, 10);
        map.Add(159, 132, 5, false, 0, 0, .25f, -.5f);
        map.Add(158, 132, 5, false, 8, 0, .75f, -.5f);
        map.Add(157, 132, 5, false, 9);
        map.Add(157, 131, 5, false, 1);
        map.Add(158, 131, 5, false, 8);
        map.Add(159, 131, 5, false, 10);
        assert(length(160, 129, 4, 159, 131, 6) == (barrier ? 3u : 10u));
        if (!barrier)
            assert(length(159, 131, 6, 160, 129, 4) == 10);
    }

    // Industrial. Drop south onto the boxes beside the tracks, then
    // north from the second roof. A fence above either lip blocks it.
    for (int dy : {-1, 1})
    for (bool fence : {false, true})
    for (bool upper : {false, true})
    {
        map.Reset();
        const unsigned wall = dy > 0 ? 8u : 4u;
        const float centre = upper ? .75f : .25f;
        map.SetFaces(34, 56, 4, wall);
        map.SetFaces(34, 56, 5, fence ? wall : 0);
        map.Add(34, 56, 4, false, wall, 0, centre, -.5f * dy);
        for (int i = 1; i <= 3; ++i)
            map.Add(34, 56 + i * dy, 3, false);
        length(34, 56, 4, 34, 56 + 3 * dy, 4);
        assert(map.IsPartial() == (fence || !upper));
        length(34, 56 + 3 * dy, 4, 34, 56, 5);
        assert(map.IsPartial());
    }

    // Industrial docks. Jump west from the side of the rising walkway
    // directly onto the roof. Only the supporting wall ends below the jump.
    for (int obstacle = 0; obstacle < 5; ++obstacle)
    {
        map.Reset();
        map.SetFaces(124, 185, 4, 1);
        map.SetFaces(122, 185, 4, 10);
        if (obstacle == 1) map.SetFaces(124, 185, 5, 1);
        if (obstacle == 2) map.SetFaces(123, 185, 5, 2);
        if (obstacle == 3) map.SetFaces(122, 185, 5, 2);
        map.Add(124, 185, 4, false, 1, 0, obstacle == 4 ? .25f : .75f, 0, .5f);
        map.Add(123, 185, 1, false);
        map.Add(122, 185, 4, false);
        map.Add(121, 185, 4, false);
        const auto& walk = map.Route(124.5063f, 185.0797f, 4.5397f, 121.5f, 185.5f, 5, false, 100);
        assert(map.IsPartial() == (obstacle != 0));
        if (!obstacle)
        {
            assert(walk.size() == 3 && !map.NeedsCarJump());
            assert(map.At(walk[1]).x == 122 && map.IsJump(map.At(walk[0]), map.At(walk[1])));
        }
    }

    // Downtown token 23. One empty tile separates the high roof from
    // the landing. Drivers must get out to jump. The opposite climb is impossible.
    for (bool fence : {false, true})
    {
        map.Reset();
        map.Add(162, 118, 5, false, 4);
        map.Add(161, 118, 1);
        map.Add(160, 118, 4, false, 4);
        map.Add(159, 118, 4, false, 5);
        if (fence)
            map.SetFaces(161, 118, 6, 1);
        assert(length(162, 118, 6, 159, 118, 5, true) == (fence ? 1u : 3u));
        assert(map.AtParking() == !fence && !map.NeedsCarJump());
        assert(length(162, 118, 6, 159, 118, 5) == (fence ? 1u : 3u));
        assert(length(160, 118, 5, 162, 118, 6) == 1);
    }
    map.Reset();
    map.Add(160, 124, 5, false, 4);
    map.Add(161, 124, 4, false, 4);
    map.Add(164, 124, 4, false);
    assert(length(160, 124, 6, 161, 124, 5) == 2);
    assert(length(161, 124, 5, 164, 124, 5) == 1);
    assert(length(161, 124, 5, 160, 124, 6) == 1);

    map.Reset();
    map.Add(0, 0, 2, false, 2);
    map.Add(2, 0, 2, false);
    assert(length(0, 0, 3, 2, 0, 3) == 1);
    map.Reset();
    map.Add(0, 0, 2, false);
    map.Add(1, 0, 3, false);
    map.Add(2, 0, 2, false);
    assert(length(0, 0, 3, 2, 0, 3) == 1);
    map.Reset();
    map.Add(0, 0, 2, false, 0, 0, .5f, -1.f);
    map.Add(1, 0, 1, false, 0, 0, .5f, -1.f);
    assert(!map.IsJump(map.At(0), map.At(1)));

    // A corner jump from a roof or ramp. Rotate the test through all
    // quadrants and put a fence on each of the two possible side cells.
    for (int dx : {-1, 1})
    for (int dy : {-1, 1})
    for (int side : {0, 1, 2})
    for (bool slope : {false, true})
    {
        map.Reset();
        map.Add(4, 4, slope ? 5 : 4, false, 0, 0, slope ? .25f : 1.f, slope ? -.5f * dx : 0);
        map.Add(4 + dx, 4 + dy, 3, false);
        if (side == 1)
            map.SetFaces(4 + dx, 4, 5, dy > 0 ? 8 : 4);
        if (side == 2)
            map.SetFaces(4, 4 + dy, 5, dx > 0 ? 2 : 1);
        assert(length(4, 4, 5, 4 + dx, 4 + dy, 4, true) == (side ? 1u : 2u));
        assert(map.AtParking() == !side && !map.NeedsCarJump());
        assert(length(4, 4, 5, 4 + dx, 4 + dy, 4) == (side ? 1u : 2u));
        assert(map.IsJump(map.At(0), map.At(1)));
    }
    // Corner blocked by a building. No diagonal shortcut through its side.
    map.Reset();
    map.Add(4, 4, 4, false);
    map.Add(5, 4, 5, false);
    map.Add(5, 5, 3, false);
    assert(length(4, 4, 5, 5, 5, 4) == 1);

    // Downtown: jump west at the lower end of a ramp across one tile.
    map.Reset();
    map.Add(164, 107, 4, false, 0, 0, .25f, .5f);
    map.Add(163, 107, 1, false);
    map.Add(162, 107, 2, false);
    assert(length(164, 107, 4, 162, 107, 3) == 2);
    assert(length(162, 107, 3, 164, 107, 4) == 1);

    // The landing ramp must be reachable at its near edge.
    for (float rise : {-.5f, .5f})
    {
        map.Reset();
        map.Add(10, 10, 4, false);
        map.Add(11, 10, 4, false, 0, 0, .75f, rise);
        assert(length(10, 10, 5, 11, 10, 5) == 2);
        assert(map.IsJump(map.At(0), map.At(1)) == (rise > 0));
    }
    map.Reset();
    map.Add(0, 0, 4, false);
    map.Add(1, 0, 5, false, 0, 0, .25f, -.5f);
    assert(length(0, 0, 5, 1, 0, 5) == 1);

    // Residential token 38. Roll west onto the northbound street. The
    // driver must have room to land before turning, regardless of HP.
    for (int depth : {1, 2})
    for (int obstacle = 0; obstacle <= 5; ++obstacle)
    {
        map.Reset();
        map.Add(148, 179, 3, false);
        map.Add(147, 179, 3, false);
        const int end = 147 - depth - 2;
        for (int x = 146; x >= end; --x)
            map.Add(x, 179, 3 - depth, x <= 144, obstacle == 1 && x == end ? 2 : 0,
                    obstacle == 2 && x == end ? 2 : 4);
        map.Add(end, 178, 3 - depth);
        if (obstacle == 3) map.SetFaces(146, 179, 3, 2);
        if (obstacle == 4) map.SetFaces(145, 179, 3 - depth, 0, true);
        if (obstacle == 5) map.Add(145, 179, 4, false);
        const auto& route = map.Route(148.5f, 179.5f, 4, end + .5f, 178.5f, 4 - depth, true, 1);
        assert(!map.NeedsCarJump());
        if (obstacle)
            assert(map.IsPartial() || map.DrivingSteps() < route.size() - 1);
        else
        {
            assert(!map.IsPartial() && map.DrivingSteps() == size_t(depth + 4));
            for (int i = 0; i <= depth + 3; ++i)
                assert(map.At(route[i]).x == 148 - i && map.At(route[i]).y == 179);
        }
    }

    // Three blocks straight off a ledge beat five via the parallel slope.
    // The drop itself adds no cost, but a blocked landing forces the detour.
    for (bool blocked : {false, true})
    {
        map.Reset();
        for (int y : {0, 1})
        {
            map.Add(0, y, 1);
            map.Add(2, y, 0);
            map.Add(3, y, 0);
        }
        map.Add(1, 0, 0, true, blocked ? 1 : 0);
        map.Add(1, 1, 1, true, 0, 0, .5f, -1.f);
        const auto& route = map.Route(.5f, .5f, 2, 3.5f, .5f, 1, true);
        assert(!map.IsPartial() && route.size() == (blocked ? 6 : 4));
        assert(map.At(route[1]).y == int(blocked));
    }

    // The shorter two-jump drive wins even if a single jump is possible.
    // This also applies when a pedestrian must first find a car.
    for (bool car : {true, false})
    {
        map.Reset();
        for (int x : {0, 4, 8})
            map.Add(x, 0, 0);
        map.Add(0, 1, 0);
        map.AddRun({{0, 0, 1}, {0, 1, 1}, {8, 0, 1}});
        map.AddRun({{0, 0, 1}, {4, 0, 1}, {8, 0, 1}});
        length(0, 0, 1, 8, 0, 1, car);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 2);
    }

    // A single pavement tile on the run-up costs eight like normal driving.
    // The four-point detour wins unless blocked or the whole run-up is road.
    for (bool paved : {false, true})
    for (bool blocked : {false, true})
    {
        map.Reset();
        map.Add(0, 0, 0);
        for (int x = 1; x <= 4; ++x)
            map.Add(x, 0, 0, paved || x != 3);
        map.Add(5, 0, 1, true, 0, 0, .25f, .5f);
        map.Add(6, 0, 1, true, 0, 0, .75f, .5f);
        map.Add(10, 0, 0);
        for (int x = 0; x <= 10; ++x)
            map.Add(x, 1, 0, true, blocked && x == 8 ? 2 : 0);
        map.AddFlight(0, 0, 1, 6, 10, 1);
        length(0, 0, 1, 10, 0, 1, true);
        assert(!map.IsPartial() && map.NeedsCarJump() == (paved || blocked));
        if (!paved && !blocked)
            assert(map.Remaining(.5f, .5f, 1) == 12);
    }

    // Two ramp jumps save less than one block over the diagonal approach.
    // No launch surcharge, regardless of the landing height. The HUD
    // still reports physical distance for the whole run.
    for (bool lower : {false, true})
    {
        map.Reset();
        const float goal = lower ? 2.f : 3.f;
        map.Add(0, 0, 1, true, 0, 0, .75f, .5f);
        map.Add(1, 1, 1, true, 0, 0, .75f, .5f);
        map.Add(4, 0, 2, true, 0, 0, .75f, .5f);
        map.Add(8, 0, int(goal) - 1);
        map.AddRun({{0, 0, 1.75f}, {1, 1, 1.75f}, {8, 0, goal}});
        map.AddRun({{0, 0, 1.75f}, {4, 0, 2.75f}, {8, 0, goal}});
        const auto& route = map.Route(.5f, .5f, 1.75f, 8.5f, .5f, goal, true);
        assert(!map.IsPartial() && route.size() == 3);
        assert(map.CarJumpsLeft() == 2);
        const double distance = std::sqrt(17.) + std::hypot(4., goal - 2.75);
        assert(std::abs(map.Remaining(.5f, .5f, 1.75f) - distance) < .001);
    }

    // Cars can roll off every level, including the top of the map.
    // A blocked landing must not expose a road hidden underneath.
    for (int depth = 3; depth <= 7; ++depth)
    for (bool blocked : {false, true})
    {
        map.Reset();
        map.Add(4, 0, depth, false);
        for (int y = 1; y <= 4; ++y)
            map.Add(4, y, 0);
        if (blocked)
            map.Add(4, 1, 2, false);
        const auto& route = map.Route(4.5f, .5f, depth + 1, 4.5f, 4.5f, 1, true, 1);
        assert(map.IsPartial() == blocked);
        if (!blocked)
            assert(route.size() == 5 && map.DrivingSteps() == 4 && !map.NeedsCarJump());
        map.Route(4.5f, .5f, depth + 1, 4.5f, 4.5f, 1, false, 1);
        assert(map.IsPartial());
    }

    // A flat two-level drop costs a health reserve. Re-evaluate the same
    // target when the player loses health, including consecutive drops.
    map.Reset();
    map.Add(0, 0, 5, false);
    map.Add(1, 0, 3, false);
    map.Add(2, 0, 1, false);
    auto descend = [&](int health, bool car = false) {
        return map.Route(.5f, .5f, 6, 2.5f, .5f, 2, car, health).size();
    };
    assert(descend(100, true) == 3 && map.AtParking() && !map.NeedsCarJump());
    assert(descend(64, true) == 1 && map.LimitedByHealth());
    assert(!map.AtParking() && !map.NeedsCarJump());
    assert(descend(65, true) == 3 && map.AtParking() && !map.LimitedByHealth());
    assert(descend(65) == 3);
    assert(descend(64) == 2 && map.LimitedByHealth());
    assert(descend(33) == 2);
    assert(descend(32) == 1 && map.LimitedByHealth());
    PortMinimap::RoadMap published = map;
    published.TakeRoute(map);
    assert(published.LimitedByHealth() && published.Advance(.5f, .5f, 6, false, 32));
    assert(!published.Advance(.5f, .5f, 6, false, 33));
    assert(map.DamagingDrop(map.At(0), map.At(1)));
    assert(length(2, 0, 2, 0, 0, 6) == 1);

    // A disconnected target remains unreachable even with full health.
    map.Reset();
    map.Add(0, 0, 5, false);
    map.Add(1, 0, 3, false);
    map.Add(9, 0, 3, false);
    map.Route(.5f, .5f, 6, 9.5f, .5f, 4, false, 10);
    assert(map.IsPartial() && !map.LimitedByHealth());

    // Reject lethal drops, fences at intermediate height and unsafe ground.
    for (int type = 0; type < 3; ++type)
    {
        map.Reset();
        map.Add(0, 0, 5, false);
        map.Add(1, 0, type == 0 ? 2 : 3, false);
        if (type == 1)
            map.SetFaces(1, 0, 5, 1);
        if (type == 2)
            map.SetFaces(1, 0, 3, 0, true);
        assert(map.Route(.5f, .5f, 6, 1.5f, .5f, 4, false, 100).size() == 1);
    }

    // Prefer two safe drops even with enough health for the shortcut.
    map.Reset();
    map.Add(0, 0, 4, false);
    map.Add(1, 0, 2, false);
    map.Add(0, 1, 3, false);
    map.Add(1, 1, 3, false);
    assert(map.Route(.5f, .5f, 5, 1.5f, .5f, 3, false, 33).size() == 3);
    const auto& safe = map.Route(.5f, .5f, 5, 1.5f, .5f, 3, false, 32);
    assert(safe.size() == 3);
    for (size_t i = 1; i < safe.size(); ++i)
        assert(!map.DamagingDrop(map.At(safe[i-1]), map.At(safe[i])));

    // Both routes meet at the same ledge. Only the last drop
    // should cost health, even when both are survivable.
    map.Add(2, 0, 0, false);
    const auto& detour = map.Route(.5f, .5f, 5, 2.5f, .5f, 1, false, 64);
    assert(detour.size() == 4 && map.At(detour.back()).height == 1);
    assert(map.Route(.5f, .5f, 5, 2.5f, .5f, 1, false, 65).size() == 4);

    // Five extra blocks cannot justify a long detour, unless the fall is lethal.
    for (bool car : {false, true})
    {
        map.Reset();
        for (int x = 1; x <= 100; ++x)
        {
            map.Add(x, 10, 4);
            map.Add(x, 11, 2, false);
        }
        map.Add(101, 10, 3, false);
        map.Add(101, 11, 3, false);
        const auto& direct = map.Route(1.5f, 10.5f, 5, 1.5f, 11.5f, 3, car, 100);
        assert(!map.IsPartial() && direct.size() == 2);
        assert(map.DamagingDrop(map.At(direct.front()), map.At(direct.back())));
        assert(std::abs(map.Remaining(1.5f, 10.5f, 5) - std::sqrt(5.f)) < .001f);
        const auto& detourLowHP = map.Route(1.5f, 10.5f, 5, 1.5f, 11.5f, 3, car, 32);
        assert(!map.IsPartial() && detourLowHP.size() > 190);
        for (size_t i = 1; i < detourLowHP.size(); ++i)
            assert(!map.DamagingDrop(map.At(detourLowHP[i - 1]), map.At(detourLowHP[i])));
    }

    // A two-block detour avoids three jumps. One jump still beats the detour.
    for (int end : {2, 6})
    {
        map.Reset();
        for (int x = 0; x <= end; ++x)
        {
            if (x % 2 == 0)
                map.Add(x, 0, 0);
            map.Add(x, 1, 0);
        }
        const auto& route = map.Route(.5f, .5f, 1, end + .5f, .5f, 1, false);
        assert(!map.IsPartial());
        assert(map.At(route[1]).y == (end == 6 ? 1 : 0));
        assert(map.Remaining(.5f, .5f, 1) == (end == 6 ? 8 : 2));
    }

    // The zigzag is eight blocks with seven turns. Going around the
    // left edge takes ten blocks with two turns. Only distance is shown.
    map.Reset();
    for (int y = 0; y <= 4; ++y)
    {
        map.Add(0, y, 0);
        map.Add(1 + y, y, 0);
        if (y < 4)
            map.Add(2 + y, y, 0);
    }
    for (int x = 1; x < 5; ++x)
        map.Add(x, 4, 0);
    const auto& smooth = map.Route(1.5f, .5f, 1, 5.5f, 4.5f, 1, true);
    assert(!map.IsPartial() && smooth.size() == 11);
    assert(map.At(smooth[1]).x == 0);
    assert(map.Remaining(1.5f, .5f, 1) == 10);

    // Keep both equally priced arrivals at the intersection. The final
    // stretch decides which approach saves a turn.
    for (bool east : {true, false})
    {
        map.Reset();
        map.Add(0, 0, 0);
        map.Add(0, 1, 0);
        map.Add(1, 0, 0);
        map.Add(1, 1, 0);
        map.Add(east ? 2 : 1, east ? 1 : 2, 0);
        assert(length(0, 0, 1, east ? 2 : 1, east ? 1 : 2, 1, true) == 4);
        assert(map.At(map.Path()[1]).x == (east ? 0 : 1));
    }

    // Remaining distance follows turns and advances between block centres.
    map.Reset();
    assert(map.Remaining(.5f, .5f, 1) == 0);
    map.Add(0, 0, 0);
    map.Add(1, 0, 0);
    map.Add(1, 1, 0);
    assert(length(0, 0, 1, 1, 1, 1) == 3);
    assert(map.Remaining(.5f, .5f, 1) == 2);
    assert(map.Remaining(.75f, .5f, 1) == 1.75f);
    assert(length(1, 0, 1, 1, 1, 1) == 2);
    assert(map.Remaining(1.5f, .5f, 1) == 1);
    assert(length(1, 1, 1, 1, 1, 1) == 1);
    assert(map.Remaining(1.5f, 1.5f, 1) == 0);
    map.Reset();
    map.Add(0, 0, 2, false);
    map.Add(1, 1, 1, false);
    assert(length(0, 0, 3, 1, 1, 2) == 2);
    assert(std::abs(map.Remaining(.5f, .5f, 3) - std::sqrt(3.f)) < .001f);

    // Jump the gap on foot, keep the full detour for a car.
    map.Reset();
    for (int y = 0; y <= 80; ++y)
    {
        map.Add(0, y, 2, false);
        map.Add(2, y, 2, false);
    }
    map.Add(1, 80, 2, false);
    assert(length(0, 0, 3, 2, 0, 3) == 2);
    assert(length(0, 0, 3, 2, 0, 3, true) == 163);

    // Residential, Wang Car 4. The road directly north of the car runs
    // above the tunnel. A route must enter from the east and pass below it.
    assert(PortMinimap::IsDeepWater(true, 608, true));
    assert(PortMinimap::IsDeepWater(true, 670, false));
    for (bool car : {true, false})
    {
        map.Reset();
        const auto sewer = [&](int x, int y, int tile) {
            const bool blocked = PortMinimap::IsDeepWater(tile != 0, tile, true);
            map.SetFaces(x, y, 0, 0, blocked);
            if (!blocked)
                map.Add(x, y, 0, false);
        };
        for (int x = 139; x <= 180; ++x)
            map.Add(x, 244, 1, true, 0, 2);
        for (int x : {139, 141})
        {
            map.Add(x, 245, 1, true, 0, 2);
            map.Add(x, 246, 1, true, 0, 2);
            map.Add(x, 247, 1, false);
        }
        map.Add(180, 243, 1, false);
        map.Add(179, 243, 1, false, 8, 0, .75f, .5f);
        map.Add(178, 243, 1, false, 8, 0, .25f, .5f);
        for (int x = 139; x <= 177; ++x)
            sewer(x, 243, 670);
        for (int y = 244; y <= 250; ++y)
            sewer(139, y, y == 245 || y == 246 ? 0 : 670);
        map.SetFaces(139, 248, 2, 4); // Fence at street level above the tunnel.
        map.Add(139, 251, 1, false, 0, 0, .25f, 0, .5f);
        map.Add(139, 252, 1, false, 0, 0, .75f, 0, .5f);
        map.Add(139, 253, 1, false);
        map.Add(139, 254, 1, false, 8);

        const auto& route = map.Route(141.96f, 247.13f, 2, 139, 254, 2, car, 80);
        assert(!route.empty() && !map.IsPartial() && !map.NeedsCarJump());
        assert(!car || map.DrivingSteps() == route.size() - 1);
        const auto& end = map.At(route.back());
        assert(end.x == 139 && end.y == 254 && end.height == 2);
        assert(std::any_of(route.begin(), route.end(), [&](int id) {
            const auto& n = map.At(id);
            return n.x == 139 && n.y == 246 && n.height == 1;
        }));
    }

    // Residential token 8. Three off-road approach tiles make the short
    // street detour cheaper. Keep the jump if the street is interrupted
    // by a pedestrian gap or the detour is long.
    for (int crossing : {14, 58})
    for (bool gap : {true, false})
    {
        map.Reset();
        for (int x = crossing; x <= 64; ++x)
        {
            map.Add(x, 51, 1);
            if (!gap || x != 60)
                map.Add(x, 61, 1);
        }
        for (int y = 52; y < 61; ++y)
            map.Add(crossing, y, 1);
        map.Add(64, 52, 1, false);
        map.Add(64, 53, 2, false, 3, 0, .25f, 0, .5f);
        map.Add(64, 54, 2, false, 3, 0, .75f, 0, .5f);
        for (int y = 58; y <= 61; ++y)
            map.Add(64, y, 4);
        PortMinimap::LoadCityFlights(map, "data\\ste.scr");
        const auto& route = map.Route(63.5f, 51.5f, 2, 64.5f, 61.5f, 2, true, 100);
        const bool jump = gap || crossing == 14;
        assert(!map.IsPartial() && map.NeedsCarJump() == jump);
        assert(map.ShortRunAhead() == jump);
        assert(route.size() == (jump ? 6 : 22));
        assert(map.At(route.back()).height == 2);
        assert(length(63, 51, 2, 64, 61, 2) >= (crossing == 14 ? 100 : 20) && !map.NeedsCarJump());
    }

    // A diagonal jump has fewer recorded points than the road but
    // travels farther. Count the flight itself when comparing routes.
    map.Reset();
    for (int x = 0; x <= 10; ++x)
        map.Add(x, 0, 0);
    map.Add(0, 1, 0);
    map.AddRun({{0, 0, 1}, {0, 1, 1}, {10, 0, 1}});
    assert(length(0, 0, 1, 10, 0, 1, true) == 11);
    assert(!map.NeedsCarJump());

    // Mobile RV Park token 9. Prefer a single diagonal drive off the
    // bridge, then walk along the west roof and off its high edge.
    for (bool car : {false, true})
    {
        map.Reset();
        for (int y = 46; y <= 61; ++y)
            for (int x = 16; x <= 19; ++x)
                map.Add(x, y, 4);
        map.Add(17, 68, 3, false, 0, 0, .75f, 0, .5f);
        map.Add(17, 78, 3, false, 0, 0, .25f, 0, -.5f);
        for (int y = 70; y <= 76; ++y)
        {
            map.Add(11, y, 3, false, 0, 0, .25f, .5f);
            map.Add(12, y, 3, false, 0, 0, .75f, .5f);
        }
        map.Add(13, 76, 2, false);
        map.Add(14, 76, 2, false);
        PortMinimap::LoadCityFlights(map, "data\\ste.scr");
        const auto& route = map.Route(17.5f, 46.5f, 5, 14.5f, 76.5f, 3, car, 100);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
        const auto park = map.DrivingSteps();
        assert(map.At(route[park]).x == 11 && map.At(route[park]).y == 70);
        for (size_t i = park + 1; i < route.size(); ++i)
            assert(!map.IsJump(map.At(route[i - 1]), map.At(route[i])));
    }

    // Without the west landing the first roof launches the car again.
    // If already on foot there, the high corners meet above the side walls.
    for (int fence : {0, 1, 2})
    {
        map.Reset();
        for (int y = 46; y <= 61; ++y)
            map.Add(17, y, 4);
        for (int x = 13; x <= 17; ++x)
            map.Add(x, 68, 3, false, x == 13 ? 1 : 0, 0, .75f, 0, .5f);
        for (int y = 69; y <= 76; ++y)
            map.Add(12, y, 3, false, y == 69 ? 4 : 0, 0, .75f, .5f);
        for (int x = 14; x <= 17; ++x)
        {
            map.Add(x, 78, 3, false, 0, 0, .25f, 0, -.5f);
            map.Add(x, 77, 3, false, 0, 0, .75f, 0, -.5f);
        }
        map.Add(13, 76, 2, false);
        map.Add(14, 76, 2, false);
        if (fence == 1) map.SetFaces(13, 68, 4, 1);
        if (fence == 2) map.SetFaces(12, 69, 4, 4);
        PortMinimap::LoadCityFlights(map, "data\\ste.scr");
        map.Route(17.5f, 46.5f, 5, 14.5f, 76.5f, 3, true, 100);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 2);
        const auto& walk = map.Route(13.4f, 68.6f, 3.8f, 14.5f, 76.5f, 3, false, 100);
        assert(map.IsPartial() == (fence != 0));
        if (!fence)
        {
            assert(map.At(walk[1]).x == 12 && map.At(walk[1]).y == 69);
            assert(map.IsJump(map.At(walk[0]), map.At(walk[1])));
            assert(map.At(walk.back()).height == 3);
        }
    }

    // Residential tank on a raised platform above street level.
    // Land on the south roof and leave the car before the two-level drop.
    for (bool car : {false, true})
    {
        map.Reset();
        for (int y = 166; y <= 169; ++y)
            for (int x = 33; x <= 35; ++x)
                map.Add(x, y, 5, false);
        map.Add(33, 170, 6, false, 1, 0, .25f, 0, .5f);
        map.Add(33, 171, 6, false, 1, 0, .75f, 0, .5f);
        map.Add(29, 179, 4, false);
        map.Add(29, 178, 2, false);
        PortMinimap::LoadCityFlights(map, "data\\ste.scr");
        map.Route(35.5f, 166.5f, 6, 29, 178, 3, car, 32);
        assert(map.IsPartial() && map.LimitedByHealth());
        const auto& route = map.Route(35.5f, 166.5f, 6, 29, 178, 3, car, 33);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
        assert(map.DrivingSteps() + 2 == route.size());
        assert(map.At(route[map.DrivingSteps()]).height == 5);
        assert(map.At(route.back()).height == 3);
    }

    // Residential token 12. Drive north off the bridge onto the lower
    // roof. The pedestrian route cuts diagonally to the edge instead.
    map.Reset();
    for (int x : {137, 138})
    {
        map.Add(x, 59, 4, x == 137);
        map.Add(x, 58, 4, false);
    }
    for (int y = 54; y <= 57; ++y)
        map.Add(138, y, 3, false);
    map.Add(137, 57, 5, false, 3, 0, .25f, 0, -.5f);
    const auto& drive = map.Route(137.5f, 59.5f, 5, 138.5f, 54.5f, 4, true, 100);
    assert(drive.size() == 7 && !map.AtParking() && !map.IsPartial());
    assert(map.At(drive[2]).x == 138 && map.At(drive[2]).height == 5);
    assert(map.At(drive[3]).y == 57 && map.At(drive[3]).height == 4);
    assert(map.Route(137.5f, 59.5f, 5, 138.5f, 54.5f, 4, false, 100).size() == 5);
    assert(map.Route(137.5f, 59.5f, 5, 138.5f, 54.5f, 4, true, 100).size() == 7);

    // Residential, eastern rooftops. The ramp beyond the first landing
    // rises back to takeoff height. It must not hide a clear lower deck.
    for (bool blocked : {false, true})
    {
        map.Reset();
        for (int y = 36; y <= 52; ++y)
            map.Add(246, y, 2, false);
        for (int y = 53; y <= 56; ++y)
            map.Add(246, y, y < 55 ? 3 : 4, false, 1, 0, y % 2 ? .25f : .75f, 0, .5f);
        for (int y = 61; y <= 64; ++y)
            map.Add(246, y, 3, false);
        if (blocked)
            map.SetFaces(246, 63, 3, 0, true);
        for (int y : {65, 66, 68, 69, 73, 74})
        {
            const bool downhill = y == 68 || y == 69;
            map.Add(246, y, 4, false, 0, 0, y % 2 ? .25f : .75f, 0, downhill ? -.5f : .5f);
        }
        map.Add(246, 67, 4, false);
        for (int y = 70; y <= 72; ++y)
            map.Add(246, y, 3, false);
        for (int y = 79; y <= 90; ++y)
            map.Add(246, y, 2, false);
        PortMinimap::LoadCityFlights(map, "data\\ste.scr");
        map.Route(246.5f, 55.94f, 4.47f, 246.5f, 64.5f, 4, true);
        assert(map.IsPartial() == blocked);
        assert(map.CarJumpsLeft() == (blocked ? 0 : 1));
        map.Route(246.5f, 55.94f, 4.47f, 246.5f, 88.5f, 3, true);
        assert(map.IsPartial() == blocked);
        assert(map.CarJumpsLeft() == (blocked ? 0 : 2));
    }

    // Industrial docks. Leave the island westbound, cross south from
    // a flat lip and return on a diagonal approach to the upper crates.
    for (bool blocked : {false, true})
    {
        map.Reset();
        map.Add(95, 2, 1, false);
        for (int x = 93; x <= 101; ++x)
            map.Add(x, 3, 1, false);
        for (int x = 91; x <= 92; ++x)
            map.Add(x, 3, 2, false, 0, 0, x == 91 ? .75f : .25f, -.5f);
        for (int x = 77; x <= 84; ++x)
            map.Add(x, 3, 1, false);
        for (int y = 4; y <= 6; ++y)
            map.Add(77, y, 1, false);
        for (int y = 6; y <= 9; ++y)
            map.Add(78, y, 1, false);
        map.Add(78, 10, 2, false, 0, 0, .25f, 0, .5f);
        map.Add(78, 11, 2, false, 0, 0, .75f, 0, .5f);
        map.Add(78, 12, 2, false, blocked ? 8 : 0);
        for (int y = 16; y <= 19; ++y)
            map.Add(78, y, 1, false);
        for (int x = 79; x <= 126; ++x)
            map.Add(x, 19, 1);
        for (int y = 6; y <= 18; ++y)
            map.Add(126, y, 1);
        for (int x = 119; x <= 130; ++x)
            for (int y : {4, 5})
                map.Add(x, y, 1, false);
        for (int x = 115; x <= 118; ++x)
            map.Add(x, 4, x < 117 ? 3 : 2, false, 8, 0, x % 2 ? .75f : .25f, -.5f);
        for (int x = 102; x <= 104; ++x)
            map.Add(x, 3, 2, false);
        PortMinimap::LoadCityFlights(map, "data\\bil.scr");
        const auto& quay = map.Route(95.8f, 2.37f, 2, 103.5f, 3.5f, 3, true, 100);
        assert(map.IsPartial() == blocked);
        if (!blocked)
        {
            assert(map.CarJumpsLeft() == 3);
            const auto& legs = map.JumpPlan();
            assert(legs[0].dirX == -1 && legs[1].dirY == 1 && legs[2].dirX < 0);
            assert(legs[1].slope == 0 && legs[1].span == 3.5f && legs[1].drop == 1);
            assert(!EstimateJumps(legs, quay.size(), patrol).failed);
        }
    }

    // Industrial. Both lanes have room for a short run-up only.
    for (int x : {34, 35})
    {
        map.Reset();
        map.Add(x, 46, 2, false);
        map.Add(x, 45, 3, false, 0, 0, .25f, 0, -.5f);
        map.Add(x, 44, 3, false, 0, 0, .75f, 0, -.5f);
        for (int y = 36; y <= 40; ++y)
            map.Add(x, y, 2, false);
        PortMinimap::LoadCityFlights(map, "data\\bil.scr");
        length(x, 46, 3, x, 37, 3, true);
        assert(!map.IsPartial() && map.CarJumpsLeft() == 1);
    }

    // Residential token 17. Enter from the side near the ramp, then
    // drive back to the start of the approach. The deck is a level lower.
    for (int obstacle = 0; obstacle < 4; ++obstacle)
    {
        map.Reset();
        for (int x = 89; x <= 105; ++x)
        {
            map.Add(x, 204, 1, false);
            map.Add(x, 205, 1, true);
        }
        for (int x = 85; x <= 88; ++x)
            map.Add(x, 204, x >= 87 ? 2 : 3, false, 0, 0, x % 2 ? .75f : .25f, -.5f);
        for (int x = 74; x <= (obstacle == 1 ? 76 : 78); ++x)
            map.Add(x, 204, 2, false);
        map.Add(73, 204, 3, false, 0, 0, .25f, -.5f);
        map.Add(72, 204, 3, false, 0, 0, .75f, -.5f);
        for (int x = 68; x <= 71; ++x)
            map.Add(x, 204, 3, false);
        if (obstacle == 2)
            map.SetFaces(76, 204, 2, 0, true);
        if (obstacle == 3)
            map.SetFaces(81, 204, 4, 1);
        for (bool car : {true, false})
        {
            const auto& route = map.Route(91.5f, 205.5f, 2, 68.5f, 204.5f, 4, car);
            assert(map.NeedsCarJump() == !obstacle);
            if (obstacle)
                continue;
            const auto lip = std::find_if(route.begin(), route.end(), [&](int id) { return map.At(id).x == 85; });
            assert(lip != route.end() && lip - route.begin() >= 20);
            for (int k = 0; k <= 20; ++k)
                assert(map.At(lip[-k]).x == 85 + k && map.At(lip[-k]).y == 204);
            assert(map.At(lip[1]).x == 78 && map.At(route.back()).height == 4);
        }

        // Token 18 continues in the same lane after token 17. There
        // are only 17 tiles between the first landing and the next lip.
        for (int x : {67, 66, 62, 61})
            map.Add(x, 204, x >= 66 ? 4 : 5, false, 0, 0, (x == 67 || x == 62) ? .25f : .75f, -.5f);
        for (int x = 63; x <= 65; ++x)
            map.Add(x, 204, 4, false);
        for (int x = 49; x <= 52; ++x)
            for (int y = 202; y <= 204; ++y)
                map.Add(x, y, 4, false);
        for (bool car : {true, false})
        {
            const auto& route = map.Route(91.5f, 205.5f, 2, 52.5f, 202.5f, 5, car);
            assert(map.CarJumpsLeft() == (obstacle ? 0 : 2));
            if (!obstacle)
            {
                assert(map.JumpPlan().size() == 2 && map.JumpPlan()[1].continuous);
                assert(map.NextJump() == &map.JumpPlan().front());
                const float secondSpeed = map.JumpPlan()[1].required;
                assert(secondSpeed > map.NextJump()->required);
                const PortMinimap::JumpCar slow{16.5f * 1.155f, .152f, .245f, 1.25f, .55f, .68f, 1, .107f, .165f, false};
                assert(EstimateJumps(map.JumpPlan(), route.size(), slow).failed == 2);
                assert(!EstimateJumps(map.JumpPlan(), route.size(), gt).failed);
                const auto& end = map.At(route.back());
                assert(end.x == 52 && end.y == 202 && end.height == 5);
                map.Route(68.5f, 204.5f, 4, 52.5f, 202.5f, 5, car);
                assert(map.CarJumpsLeft() == 1);
                assert(map.NextJump() && map.NextJump()->required == secondSpeed);
                assert(EstimateJumps(map.JumpPlan(), map.Path().size(), slow).failed == 1);
            }
        }
        if (!obstacle)
        {
            // New target while already on the middle deck.
            map.Route(68.5f, 204.5f, 4, 68.5f, 204.5f, 4, true);
            map.Route(68.5f, 204.5f, 4, 52.5f, 202.5f, 5, true);
            assert(map.CarJumpsLeft() == 1);
            map.Route(49.5f, 204.5f, 5, 52.5f, 202.5f, 5, true);
            assert(!map.NeedsCarJump());
            map.Route(91.5f, 205.5f, 2, 52.5f, 202.5f, -1, true);
            assert(map.CarJumpsLeft() == 2);
            map.SetFaces(57, 204, 6, 1);
            map.Route(91.5f, 205.5f, 2, 52.5f, 202.5f, 5, true);
            assert(!map.NeedsCarJump());
        }
    }

    // Residential token 48: the pavement under the pickup is four levels
    // too low. A car can drop onto the approach and clear a five-tile gap.
    for (int obstruction = 0; obstruction <= 4; ++obstruction)
    {
        map.Reset();
        for (int x = 116; x <= 126; ++x)
        {
            map.Add(x, 237, 1, false);
            if (x == 124 && obstruction == 2)
                continue;
            if (x <= 121)
                map.Add(x, 237, 6, false, 0, 0, (x - 114 + .5f) / 8, .125f);
            else
                map.Add(x, 237, 6, false);
        }
        for (int x = 132; x < 136; ++x)
            map.Add(x, 237, x < 134 ? 6 : 5, false, 0, 0, x % 2 ? .25f : .75f, -.5f);
        for (int x = 136; x < 158; ++x)
            map.Add(x, 237, 4, false, obstruction == 1 && x == 145 ? 1 : 0);
        map.Add(158, 237, 5, false);
        if (obstruction == 3)
            map.SetFaces(129, 237, 7, 2);
        if (obstruction == 4)
            map.SetFaces(126, 237, 6, 0, true);
        for (bool car : {false, true})
        {
            const auto& route = map.Route(158.5f, 237.5f, 6, 116.5f, 237.5f, 6.3136f, car, 56);
            assert(map.NeedsCarJump() == !obstruction);
            if (obstruction)
                continue;
            assert(map.At(route.back()).height == 6.3125f);
            assert(map.At(route[26]).x == 132 && map.At(route[27]).x == 126);
            map.Route(126.5f, 237.5f, 7, 116.5f, 237.5f, 6.3136f, car, 56);
            assert(!map.NeedsCarJump());
        }
    }

    // A disconnected roof cannot be chosen over the reachable ground.
    map.Reset();
    map.Add(0, 0, 0);
    map.Add(1, 0, 0);
    map.Add(1, 0, 3);
    const auto& path = map.Route(.5f, .5f, 1, 1.5f, .5f, -1, false);
    assert(path.size() == 2 && map.At(path.back()).height == 1);

    // Gate opens and closes without moving the player or the waypoint.
    map.Reset();
    map.Add(0, 0, 1);
    map.Add(1, 0, 1, false, 1);
    map.SetFaces(1, 0, 2, 1);
    assert(length(0, 0, 2, 1, 0, 2) == 1 && map.IsPartial());
    map.SetGate(1, 0, 2, 1, true);
    assert(length(0, 0, 2, 1, 0, 2) == 2 && !map.IsPartial());
    map.SetGate(1, 0, 2, 1, false);
    assert(length(0, 0, 2, 1, 0, 2) == 1 && map.IsPartial());

    // An airborne token cannot be reached by walking underneath it.
    map.Reset();
    for (int x = 0; x <= 20; ++x)
        map.Add(x, 0, 1);
    map.AddFlight(0, 0, 2, 4, 20, 4, false, true);
    assert(length(0, 0, 2, 20, 0, 2) == 21 && !map.NeedsCarJump());
    assert(length(0, 0, 2, 20, 0, 4, true) == 6 && map.NeedsCarJump());
    assert(map.JumpPlan()[0].span == 16);
    assert(length(12, 0, 6, 20, 0, 4, true) == 6 && !map.IsPartial());
    assert(length(20, 0, 2, 20, 0, 2) == 1);

    // A curved double jump and a final gap only a pedestrian can cross.
    map.Reset();
    map.Add(0, 0, 1);
    map.Add(2, 3, 3);
    map.Add(5, 6, 4);
    map.Add(7, 6, 4);
    map.AddRun({{0, 0, 2}, {2, 3, 4}, {5, 6, 5}});
    assert(length(0, 0, 2, 7, 6, 5, true) == 4 && map.CarJumpsLeft() == 2);
    assert(length(5, 6, 5, 7, 6, 5, true) == 2 && map.AtParking());
    assert(!map.NeedsCarJump() && !map.IsPartial());

    // Industrial factory. Land at the low edge, then drop across a gap.
    map.Reset();
    map.Add(0, 0, 3);
    map.Add(2, 0, 4, false, 0, 0, .25f, .5f);
    assert(length(0, 0, 4, 2, 0, 4) == 2);
    map.Reset();
    map.Add(0, 0, 4);
    map.Add(2, 0, 2);
    assert(map.Route(.5f, .5f, 5, 2.5f, .5f, 3, false, 32).size() == 1);
    assert(map.Route(.5f, .5f, 5, 2.5f, .5f, 3, false, 33).size() == 2);

    // Downtown token 30. The closest parking tile (28,103) faces
    // a wall. Stay in the car up to the open crossing at (28,101).
    map.Reset();
    for (int y = 101; y <= 103; ++y)
    {
        for (int x = 28; x <= 30; ++x)
            map.Add(x, y, 4, false, x == 28 && y > 101 ? 1 : 0);
        map.Add(27, y, 1);
        for (int x = 24; x <= 26; ++x)
            map.Add(x, y, 4, false, x == 26 && y > 101 ? 2 : 0);
    }
    for (int level : {-1, 5})
    {
        assert(length(30, 101, 5, 24, 103, level, true) == 6);
        assert(!map.IsPartial() && !map.NeedsCarJump() && !map.AtParking());
        assert(map.DrivingSteps() == 2);
        assert(length(28, 101, 5, 24, 103, level, true) == 4);
        assert(map.AtParking() && !map.NeedsCarJump() && map.DrivingSteps() == 0);
        // Crossing the gap in a vehicle must not reuse the diagonal foot preview.
        assert(length(26, 101, 5, 24, 103, level, true) == 5);
        assert(map.DrivingSteps() == 4 && !map.AtParking());
        assert(length(28, 101, 5, 24, 103, level) == 4);
        assert(map.DrivingSteps() == 0);
        assert(!map.AtParking() && !map.IsPartial());
        assert(length(26, 101, 5, 24, 103, level) == 3);
    }

    // Industrial crates. One clear side allows a level diagonal jump.
    map.Reset();
    map.Add(6, 45, 2);
    map.Add(5, 45, 2, false, 15);
    map.Add(5, 45, 3);
    map.Add(6, 44, 1);
    map.Add(5, 44, 2);
    assert(length(6, 45, 3, 5, 44, 3) == 2);

    // Residential, heading to token 40. Jump around the tower from
    // (64.7, 124.3), keeping clear of its east and north walls.
    for (bool blocked : {false, true})
    {
        map.Reset();
        map.Add(64, 124, 4, false);
        map.Add(63, 123, 4, false);
        map.Add(63, 124, 6, false);
        map.SetFaces(63, 124, 5, 6);
        map.SetFaces(63, 124, 6, 6);
        map.Add(64, 123, 1, false);
        if (blocked)
            map.SetFaces(64, 123, 5, 8);
        assert(length(64, 124, 5, 63, 123, 5) == (blocked ? 1u : 2u));
        assert(map.IsPartial() == blocked);
        assert(map.IsJump(map.At(0), map.At(1)));
        assert(map.CornerOffset(map.At(0), map.At(1)) == (blocked ? 0.f : -.2f));
        assert(map.CornerOffset(map.At(1), map.At(0)) == (blocked ? 0.f : .2f));
    }

    // Xenoton: a two-tile walkway crosses above the existing pavement.
    map.Reset();
    map.Add(154, 79, 5, false);
    for (int y : {80, 81})
    {
        map.Add(154, y, 1, false);
        map.Add(154, y, 5, false);
    }
    map.Add(154, 82, 5, false);
    const auto& bridge = map.Route(154.5f, 79.5f, 6, 154.5f, 82.5f, 6, false);
    assert(bridge.size() == 4 && !map.IsPartial());
    for (size_t i = 1; i < bridge.size(); ++i)
        assert(!map.IsJump(map.At(bridge[i - 1]), map.At(bridge[i])));
    assert(length(154, 80, 2, 154, 81, 2) == 2 && !map.IsPartial());

    // Residential token 26: park at the lip, clear the gap to the lower
    // roof, then turn north for a second, one-level descent.
    map.Reset();
    map.Add(195, 175, 6);
    map.Add(196, 175, 6);
    map.Add(198, 175, 4, false);
    map.Add(198, 174, 3, false);
    map.Add(199, 173, 3, false);
    auto rooftop = [&](int x, int hp) {
        return map.Route(x + .5f, 175.5f, 7, 199.5f, 173.5f, 4, true, hp).size();
    };
    assert(rooftop(195, 32) == 2 && map.IsPartial());
    assert(rooftop(195, 33) == 5 && !map.IsPartial() && !map.AtParking());
    assert(rooftop(196, 33) == 4 && map.AtParking() && !map.NeedsCarJump());
    assert(map.Route(196.5f, 175.5f, 7, 199.5f, 173.5f, 4, false, 33).size() == 4);
    assert(!map.AtParking() && !map.IsPartial());
}
