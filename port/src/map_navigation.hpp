#pragma once
#include "gps.hpp"
#include <cstring>

namespace PortMinimap
{
// The map is built before water animation starts. Residential tile 670
// carries the water flag but is a traversable shallow sewer floor.
inline bool IsDeepWater(bool water, int tile, bool residential)
{
    return water && !(residential && tile == 670);
}

// Additional approaches measured with accelerating cars in the
// stock cities. Each link is available to any destination beyond it.
// Start x/y/z, last supporting tile along the run, landing tile and height.
// For a pickup crossed in flight the last point is the intercept instead.
inline void LoadCityFlights(RoadMap& map, const char* script)
{
    if (!std::strcmp(script, "data\\wil.scr"))
    {
        map.AddFlight(156, 98, 3, 88, 81, 5, true);
    }
    else if (!std::strcmp(script, "data\\ste.scr"))
    {
        // Mobile RV Park. GT24640 from (19.5, 54.5), heading 1328/1440.
        // Cross the bridge diagonally, roll over the flat roof and stop
        // on the west roof. The rest of the route is walkable.
        map.AddRun({{19, 54, 5}, {19, 55, 5}, {18, 56, 5}, {18, 57, 5},
                    {17, 58, 5}, {17, 59, 5}, {16, 60, 5}, {16, 61, 5}, {11, 70, 3.25f}}, true);
        // Keep the two-flight approach for roofs across the courtyard.
        std::vector<RoadMap::Checkpoint> roofs;
        for (int y = 46; y <= 61; ++y)
            roofs.push_back({17, y, 5});
        roofs.insert(roofs.end(), {{17, 68, 3.75f}, {17, 78, 3.25f}});
        map.AddRun(roofs);
        map.AddRun({{35, 12, 5}, {36, 11, 5}, {36, 10, 5}, {37, 9, 5}, {40, 4, 3}});
        map.AddFlight(32, 3, 2, 48, 57, 2);
        map.AddFlight(14, 202, 2, 9, 3, 2);
        // A GT-A1 accelerating from the junction clears the barrier and
        // lands under the bridge. A full run-up hits the deck overhead.
        for (int lane : {50, 51})
            map.AddFlight(64, lane, 2, 54, 61, 2, true, false, true);
        map.AddFlight(137, 61, 5, 54, 43, 4, true);
        map.AddFlight(173, 184, 4, 192, 202, 5, true);
        map.AddFlight(173, 146, 4, 132, 121, 6, true);
        // Tank platform. GT24640 from rest at (35.5, 166.5), heading
        // 1340/1440. Coast after takeoff, park on the roof and walk north.
        map.AddRun({{35, 166, 6}, {35, 167, 6}, {34, 168, 6}, {34, 169, 6},
                    {33, 170, 6.25f}, {33, 171, 6.75f}, {29, 179, 5}}, true);
        // The eastern rooftop has a hump and a second launch. A ZCX5
        // lands near Y=85 from rest or Y=88 carrying speed from Y=56.
        for (int x : {246, 247})
            map.AddFlight(x, 64, 4, 74, 88, 3, true);
    }
    else if (!std::strcmp(script, "data\\bil.scr"))
    {
        // GT24640 from (177.5, 88.5), heading 735/1440. The left
        // edge of the first ramp deflects the car onto the second one.
        std::vector<RoadMap::Checkpoint> run;
        for (int y = 88; y >= 69; --y)
            run.push_back({y > 80 ? 177 : 176, y, 2});
        for (int y = 68; y >= 63; --y)
            run.push_back({176, y, 2.25f + .5f * (68 - y)});
        run.insert(run.end(), {{178, 49, 4.25f}, {178, 48, 4.25f}, {179, 47, 4.75f},
                               {179, 46, 4.75f}, {180, 45, 4.75f}, {181, 42, 4}});
        map.AddRun(run);
        // Short northbound run across the gap. Release the throttle
        // on takeoff to stop before the far wall (tested with a ZCX5).
        for (int x : {34, 35})
            map.AddFlight(x, 46, 3, 44, 37, 3, true, false, true);
        // Quay. A patrol car from (130.5, 5.55), heading 1064/1440,
        // clears the crates on the approach and lands on the far stack.
        std::vector<RoadMap::Checkpoint> quay;
        for (int x = 130; x >= 119; --x)
            quay.push_back({x, x >= 123 ? 5 : 4, 2});
        for (int x = 118; x >= 115; --x)
            quay.push_back({x, 4, 2.25f + .5f * (118 - x)});
        quay.push_back({104, 3, 3});
        map.AddRun(quay);
        map.AddFlight(99, 3, 2, 91, 81, 2);
        map.AddFlight(181, 5, 2, 173, 165, 2);
        map.AddFlight(164, 9, 2, 154, 141, 2);
        map.AddFlight(76, 45, 2, 25, 10, 2, true);
        map.AddFlight(31, 3, 3, 16, 22, 4, true, true);
        map.AddFlight(101, 70, 2, 76, 62, 4);
        map.AddFlight(102, 112, 2, 84, 72, 4.25f);
        map.AddFlight(128, 167, 3, 148, 163, 3.25f);
        map.AddFlight(127, 185, 7, 125, 122, 5);
        map.AddRun({{71, 204, 4.75f}, {70, 204, 4.75f}, {69, 204, 4.75f}, {66, 204, 4}});
        map.AddRun({{56, 204, 5}, {55, 204, 5}, {53, 202, 5}});
        map.AddFlight(88, 184, 6, 85, 78, 4);
        map.AddFlight(195, 201, 3, 181, 166, 3, false, true);
        for (int x = 69; x <= 71; ++x)
            map.AddFlight(x, 181, 2, 204, 217, 5, true);
    }
    map.ExtendFlights();
}
}
