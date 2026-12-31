#pragma once

// One local voice stream follows the visible HUD brief, including replays.
namespace BriefVoice
{
void Start(const char* script, const char* key, int volume);
void SetVolume(int volume);
void Stop();
// -1 for an unvoiced brief, 0 when playback has ended.
int RemainingMs();
}
