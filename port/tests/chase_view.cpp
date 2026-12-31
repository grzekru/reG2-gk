#include "../renderer/chase_view.hpp"
#include <cassert>
#include <cmath>

int main()
{
    for (int angle = 0; angle < 1440; angle += 9)
    {
        const float heading = angle * (6.28318530718f / 1440);
        for (int pitch = 0; pitch <= 45; ++pitch)
        {
            const float tilt = pitch * (6.28318530718f / 360);
            ChaseView view = {960, 540, 1278, -sinf(heading), -cosf(heading), sinf(tilt), cosf(tilt)};
            // A point on the optical axis stays centred through every turn.
            float x = view.cx - view.backX * view.lens * tanf(tilt);
            float y = view.cy - view.backY * view.lens * tanf(tilt);
            const float scale = view.Project(x, y);
            assert(fabsf(x - view.cx) < .001f && fabsf(y - view.cy) < .001f);
            assert(fabsf(scale - view.cosine) < .00001f);
            // Mouse rays land on the rendered point, including at the edges.
            for (int i = 0; i <= 1920; i += 240)
            {
                for (int j = 0; j <= 1080; j += 135)
                {
                    x = static_cast<float>(i);
                    y = static_cast<float>(j);
                    view.Unproject(x, y);
                    view.Project(x, y);
                    assert(fabsf(x - i) < .001f && fabsf(y - j) < .001f);
                }
            }
        }
    }
}
