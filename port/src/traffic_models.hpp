#pragma once
#include <bitset>

namespace PortTraffic
{
// The game's traffic lists repeat each model according to its spawn
// weight. Only the populated prefix belongs to the current district.
struct TrafficModels
{
    std::bitset<256> available;

    void Add(const int* models, int count, int suppressed)
    {
        for (int i = 0; i < count; ++i)
        {
            const int id = models[i];
            if (id >= 0 && id < 256 && id != suppressed)
                available.set(id);
        }
    }
};

TrafficModels DistrictModels();
}
