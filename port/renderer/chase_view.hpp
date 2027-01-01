#pragma once

// Rotate a ray from the displaced eye into camera space. The engine submits
// screen coordinates and reciprocal depth, so the lens cancels out of x/y.
struct ChaseView
{
    float cx, cy, lens, backX, backY;
    float sine, cosine;
    bool freeCamera = false;

    float Project(float& x, float& y) const
    {
        const float dx = x - cx, dy = y - cy;
        const float back = dx * backX + dy * backY;
        const float depth = cosine - sine * back / lens;
        const float inv = 1.0f / (depth > 0.01f ? depth : 0.01f);
        x = cx + (dx * backY - dy * backX) * inv;
        y = cy + (back * cosine + lens * sine) * inv;
        return inv;
    }

    void Unproject(float& x, float& y) const
    {
        const float dx = x - cx, dy = y - cy;
        const float inv = 1.0f / (cosine + sine * dy / lens);
        const float back = dy * cosine - lens * sine;
        x = cx + (dx * backY + back * backX) * inv;
        y = cy + (back * backY - dx * backX) * inv;
    }
};

// Only set while submitting world geometry, never while drawing the HUD.
inline const ChaseView* gChaseView = nullptr;
