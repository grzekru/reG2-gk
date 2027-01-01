#pragma once

class GLRenderer;

namespace PortRecording
{
constexpr int kRate = 44100;
void Toggle();
void Stop();
void Shutdown();
bool Capture(GLRenderer& renderer);
void Audio(const float* stereo, int frames);
const wchar_t* Notice(const char*& path);
}
