// The drawn view's projection between the ground and the screen, for TWIN STICK's aim.
#pragma once

#include "types.hpp"

class Fix16;
class Ang16;

namespace PortView
{
// Before a game draw, once the camera is where the frame shows it.
void BeginDraw();
void EndWorld();
bool Chasing();
s32 HeadingOffset();
void SetFreeAim(bool aiming);
void TransformMarker(Fix16& x, Fix16& y, Ang16& rotation);
void LayerBounds(f32 depth, s32& left, s32& top, s32& right, s32& bottom);

// The last frame's projection between the ground at height z and the screen, in the game's screen pixels.
void GroundToScreen(f32 x, f32 y, f32 z, f32* pX, f32* pY);
void ScreenToGround(f32 x, f32 y, f32 z, f32* pX, f32* pY);
} // namespace PortView
