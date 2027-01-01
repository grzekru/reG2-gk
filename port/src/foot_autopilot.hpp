#pragma once
#include "gps.hpp"
#include <cmath>

namespace PortMinimap
{
// Controller outputs only. Movement, collisions and jumps stay with the game.
struct FootAutopilot
{
    bool enabled = false;
    bool waypoint = false;
    float targetX = 0, targetY = 0, targetZ = -1;
    float x = 0, y = 0;
    float lastX = 0, lastY = 0;
    int stalled = 0, cooldown = 0;
    bool jump = false;

    bool Moving() const { return x != 0 || y != 0; }

    void ClearInput()
    {
        x = y = 0;
        jump = false;
    }

    void Follow(const RoadMap& roads, float px, float py, float tx, float ty)
    {
        ClearInput();
        const auto& path = roads.Path();
        if (path.empty() || roads.IsPartial() || roads.NeedsCarJump())
            return;
        if (cooldown > 0)
            --cooldown;
        if (std::hypot(px - lastX, py - lastY) > .08f)
        {
            lastX = px;
            lastY = py;
            stalled = 0;
        }
        else
            ++stalled;
        if (stalled > 100)
        {
            enabled = false;
            return;
        }

        // The GPS trims a tile as soon as the player crosses its boundary.
        // Round bends inside that tile instead of stopping at its centre.
        const auto& a = roads.At(path.front());
        x = a.x + .5f - px;
        y = a.y + .5f - py;
        if (path.size() == 1)
        {
            x = tx - px;
            y = ty - py;
        }
        else
        {
            const auto& b = roads.At(path[1]);
            const float dx = b.x - a.x, dy = b.y - a.y;
            const float length = std::hypot(dx, dy);
            if (length == 0)
                return;
            const float before = (x * dx + y * dy) / length;
            const float side = (x * dy - y * dx) / length;
            const bool gap = roads.IsJump(a, b);
            if (gap)
            {
                const float offset = roads.CornerOffset(a, b);
                x += dy * offset;
                y -= dx * offset;
                if (std::abs(side + length * offset) < .13f && before <= .18f)
                {
                    x = dx;
                    y = dy;
                    jump = before <= (length > 1.5f ? -.30f : .07f) && before > -.54f;
                }
            }
            else if (before < -.01f || std::abs(side) < .24f)
            {
                x += dx;
                y += dy;
            }
        }
        // Hop over a low obstacle absent from the static map.
        if (!cooldown && (jump || stalled == 9))
        {
            jump = true;
            cooldown = 32;
        }
        else
            jump = false;
    }
};
}
