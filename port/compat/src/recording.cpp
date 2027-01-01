#include "recording.hpp"
#include "../../renderer/gl_renderer.hpp"
#include <SDL3/SDL.h>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <string>
#include <vector>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#endif

namespace PortRecording
{
namespace
{
constexpr Uint64 kNsPerTick = 1000; // Microsecond presentation timestamps
struct Frame
{
    Uint64 pts, audioStart;
    std::vector<Uint8> pixels;
    std::vector<float> audio;
};

std::mutex sMutex;
std::condition_variable sWake;
std::deque<Frame> sFrames;
std::vector<float> sAudio;
std::atomic<bool> sActive, sDone;
SDL_Thread* sWorker;
Uint64 sStart, sEnd, sAudioStart;
int sWidth, sHeight;
std::string sFile;
const wchar_t* sNotice;
Uint64 sNoticeUntil;
bool sSaved;

void Notify(const wchar_t* text)
{
    sNotice = text;
    sNoticeUntil = SDL_GetTicks() + 8500;
}

bool Finish(SDL_Process* process)
{
    if (!process)
        return false;
    int status = -1;
    const bool ok = SDL_WaitProcess(process, true, &status) && status == 0;
    SDL_DestroyProcess(process);
    return ok;
}

bool WriteBytes(SDL_IOStream* pipe, const std::vector<Uint8>& bytes)
{
    size_t sent = 0;
    while (sent < bytes.size())
    {
        const size_t n = SDL_WriteIO(pipe, bytes.data() + sent, bytes.size() - sent);
        sent += n;
        if (!n)
        {
            if (SDL_GetIOStatus(pipe) != SDL_IO_STATUS_NOT_READY)
                return false;
            SDL_DelayNS(100000);
        }
    }
    return true;
}

// A rawvideo pipe has no timestamps. Stream uncompressed RGBA in Matroska
// instead, so FFmpeg sees the time of each game frame, even when encoding lags.
struct Ebml : std::vector<Uint8>
{
    void Number(Uint64 value, int bytes)
    {
        for (int i = bytes - 1; i >= 0; --i)
            push_back(static_cast<Uint8>(value >> (8 * i)));
    }

    void Header(Uint32 id, size_t size)
    {
        Number(id, id > 0xffffff ? 4 : id > 0xffff ? 3 : id > 0xff ? 2 : 1);
        // Four-byte variable-length size for payloads up to 256 MiB.
        Number(0x10000000 | size, 4);
    }

    void Integer(Uint32 id, Uint64 value)
    {
        const int bytes = value < 256 ? 1 : value <= 0xffffffff ? 4 : 8;
        Header(id, bytes);
        Number(value, bytes);
    }

    void Text(Uint32 id, const char* text)
    {
        const size_t size = SDL_strlen(text);
        Header(id, size);
        insert(end(), text, text + size);
    }

    void Element(Uint32 id, const Ebml& data)
    {
        Header(id, data.size());
        insert(end(), data.begin(), data.end());
    }
};

Ebml StreamHeader()
{
    Ebml stream, header, info, video, track, tracks;
    header.Text(0x4282, "matroska");
    header.Integer(0x4287, 4);
    header.Integer(0x4285, 2);
    stream.Element(0x1a45dfa3, header);
    stream.Number(0x18538067, 4); // Segment of unknown length
    stream.push_back(0xff);
    info.Integer(0x2ad7b1, kNsPerTick);
    info.Text(0x4d80, "reG2");
    info.Text(0x5741, "reG2");
    stream.Element(0x1549a966, info);
    video.Integer(0xb0, sWidth);
    video.Integer(0xba, sHeight);
    video.Text(0x2eb524, "RGBA");
    track.Integer(0xd7, 1);
    track.Integer(0x73c5, 1);
    track.Integer(0x83, 1);
    track.Text(0x86, "V_UNCOMPRESSED");
    track.Element(0xe0, video);
    tracks.Element(0xae, track);
    stream.Element(0x1654ae6b, tracks);
    return stream;
}

bool WriteVideo(SDL_IOStream* pipe, const Frame& frame, Uint64 end)
{
    // One cluster per frame. Send the headers separately to avoid copying pixels.
    Ebml group, cluster, packet;
    group.Integer(0x9b, end > frame.pts ? end - frame.pts : 1); // BlockDuration
    group.Header(0xa1, 4 + frame.pixels.size());
    group.Number(0x81000000, 4); // Track 1, relative time 0, no lacing
    cluster.Integer(0xe7, frame.pts);
    cluster.Header(0xa0, group.size() + frame.pixels.size());
    packet.Header(0x1f43b675, cluster.size() + group.size() + frame.pixels.size());
    packet.insert(packet.end(), cluster.begin(), cluster.end());
    packet.insert(packet.end(), group.begin(), group.end());
    return WriteBytes(pipe, packet) && WriteBytes(pipe, frame.pixels);
}

bool Encode()
{
    const std::string video = sFile + ".video.mp4";
    const std::string pcm = sFile + ".pcm";
    // 4:2:0 needs even dimensions. Keep odd-sized windows pixel-exact, too.
    const char* format = (sWidth % 2 || sHeight % 2) ? "yuv444p" : "yuv420p";
    const char* args[] = {"ffmpeg", "-nostdin", "-loglevel", "error", "-n", "-f", "matroska", "-i", "pipe:0",
                          "-fps_mode", "passthrough", "-enc_time_base", "1:90000", "-c:v", "libx264",
                          "-threads", "4", "-preset", "ultrafast", "-crf", "19", "-pix_fmt", format, video.c_str(), nullptr};
    SDL_Process* encoder = SDL_CreateProcess(args, true);
    if (!encoder)
    {
        SDL_Log("Recording: cannot start FFmpeg: %s", SDL_GetError());
        return false;
    }
    SDL_IOStream* pipe = SDL_GetProcessInput(encoder);
#if defined(__unix__) || defined(__APPLE__)
    // SDL pipes are nonblocking. Allow large writes to sleep on the worker.
    if (pipe)
    {
        int fd = SDL_GetNumberProperty(SDL_GetIOProperties(pipe), SDL_PROP_IOSTREAM_FILE_DESCRIPTOR_NUMBER, -1);
        if (fd >= 0)
            fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
    }
#endif
    SDL_IOStream* sound = SDL_IOFromFile(pcm.c_str(), "wb");
    bool ok = pipe && sound && WriteBytes(pipe, StreamHeader());
    bool hasAudio = false;
    Uint64 written = 0, audioFrames = 0;
    Frame previous{};
    while (ok)
    {
        Frame frame;
        bool last;
        {
            std::unique_lock<std::mutex> lock(sMutex);
            sWake.wait(lock, [] { return !sFrames.empty() || !sActive; });
            last = sFrames.empty();
            if (last)
            {
                frame.pts = sEnd;
                frame.audioStart = sAudioStart;
                frame.audio.swap(sAudio);
            }
            else
            {
                frame = std::move(sFrames.front());
                sFrames.pop_front();
                sWake.notify_one();
            }
        }
        if (!frame.audio.empty())
        {
            const size_t bytes = frame.audio.size() * sizeof(float);
            hasAudio = true;
            // The mixer can stop while the window is unfocused. Leave silence
            // in that gap instead of moving later sounds ahead of the picture.
            if (frame.audioStart > audioFrames + kRate / 10)
            {
                audioFrames = frame.audioStart;
                ok = SDL_SeekIO(sound, audioFrames * 2 * sizeof(float), SDL_IO_SEEK_SET) >= 0;
            }
            ok = ok && SDL_WriteIO(sound, frame.audio.data(), bytes) == bytes;
            audioFrames += frame.audio.size() / 2;
        }
        if (ok && !previous.pixels.empty())
        {
            ok = WriteVideo(pipe, previous, frame.pts);
            ++written;
        }
        if (last)
            break;
        previous.pts = frame.pts;
        previous.pixels.swap(frame.pixels);
    }
    if (pipe)
        SDL_CloseIO(pipe);
    if (sound)
        ok = SDL_CloseIO(sound) && ok;
    ok = Finish(encoder) && ok && written > 0;
    if (ok && hasAudio)
    {
        const std::string rate = std::to_string(kRate);
        const char* mux[] = {"ffmpeg", "-nostdin", "-loglevel", "error", "-n", "-i", video.c_str(),
                             "-f", "f32le", "-ar", rate.c_str(), "-ac", "2", "-i", pcm.c_str(),
                             "-c:v", "copy", "-c:a", "aac", "-b:a", "160k", "-af", "apad", "-shortest",
                             "-movflags", "+faststart", sFile.c_str(), nullptr};
        ok = Finish(SDL_CreateProcess(mux, false));
        if (ok)
            SDL_RemovePath(video.c_str());
    }
    else if (ok)
        ok = SDL_RenamePath(video.c_str(), sFile.c_str());
    else
        SDL_RemovePath(video.c_str());
    SDL_RemovePath(pcm.c_str());
    return ok;
}

int SDLCALL Run(void*)
{
    const bool saved = Encode();
    SDL_Log("Recording %s: %s", saved ? "saved" : "failed", sFile.c_str());
    std::lock_guard<std::mutex> lock(sMutex);
    sDone = true;
    sWake.notify_one();
    return saved ? 0 : 1;
}

void Collect()
{
    if (!sWorker)
        return;
    int status;
    SDL_WaitThread(sWorker, &status);
    sWorker = nullptr;
    sDone = false;
    sActive = false;
    sSaved = status == 0;
    Notify(sSaved ? L"VIDEO SAVED" : L"RECORDING FAILED - CHECK FFMPEG AND DISK SPACE");
    sFrames.clear();
}
}

void Stop()
{
    std::lock_guard<std::mutex> lock(sMutex);
    if (sActive)
    {
        sEnd = (SDL_GetTicksNS() - sStart) / kNsPerTick;
        sActive = false;
        sWake.notify_one();
    }
}

void Shutdown()
{
    Stop();
    Collect();
}

void Toggle()
{
    if (sDone)
        Collect();
    if (sActive)
    {
        Stop();
        return;
    }
    if (sWorker)
        return;
    sSaved = false;
    sNotice = nullptr;
    sDone = false;
    sStart = SDL_GetTicksNS();
    SDL_Time now;
    SDL_DateTime date;
    char* cwd = SDL_GetCurrentDirectory();
    if (!cwd || !SDL_CreateDirectory("recordings") || !SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &date, true))
    {
        SDL_free(cwd);
        Notify(L"RECORDING FAILED - CHECK FFMPEG AND DISK SPACE");
        return;
    }
    char name[96];
    SDL_snprintf(name, sizeof(name), "recordings/GTA2-%04d%02d%02d-%02d%02d%02d-%03d.mp4",
                 date.year, date.month, date.day, date.hour, date.minute, date.second, date.nanosecond / 1000000);
    sFile = std::string(cwd) + name;
    SDL_free(cwd);
    if (SDL_GetPathInfo(sFile.c_str(), nullptr) || SDL_GetPathInfo((sFile + ".video.mp4").c_str(), nullptr) ||
        SDL_GetPathInfo((sFile + ".pcm").c_str(), nullptr))
    {
        Notify(L"RECORDING FAILED - CHECK FFMPEG AND DISK SPACE");
        return;
    }
    std::lock_guard<std::mutex> lock(sMutex);
    sAudio.clear();
    sActive = true;
}

void Audio(const float* stereo, int frames)
{
    if (!sActive)
        return;
    std::lock_guard<std::mutex> lock(sMutex);
    if (sActive && sAudio.size() < kRate * 4)
    {
        if (sAudio.empty())
            sAudioStart = (SDL_GetTicksNS() - sStart) * kRate / 1000000000;
        sAudio.insert(sAudio.end(), stereo, stereo + frames * 2);
    }
}

bool Capture(GLRenderer& renderer)
{
    if (sDone)
        Collect();
    const int width = renderer.TargetWidth();
    const int height = renderer.TargetHeight();
    if (!sActive || width <= 0 || height <= 0)
        return false;
    if (!sWorker)
    {
        sWidth = width;
        sHeight = height;
        sWorker = SDL_CreateThread(Run, "recording", nullptr);
        if (!sWorker)
        {
            Stop();
            Notify(L"RECORDING FAILED - CHECK FFMPEG AND DISK SPACE");
            return false;
        }
    }
    if (width != sWidth || height != sHeight)
    {
        Stop();
        return false;
    }
    Frame frame;
    frame.pts = (SDL_GetTicksNS() - sStart) / kNsPerTick;
    renderer.ReadLogical(frame.pixels);
    // Keep the queue bounded without silently discarding rendered frames.
    std::unique_lock<std::mutex> lock(sMutex);
    sWake.wait(lock, [] { return sFrames.size() < 3 || sDone; });
    if (sDone)
        return false;
    frame.audioStart = sAudioStart;
    frame.audio.swap(sAudio);
    sFrames.push_back(std::move(frame));
    sWake.notify_one();
    return true;
}

const wchar_t* Notice(const char*& path)
{
    path = nullptr;
    if (sWorker && !sActive)
        return L"SAVING VIDEO";
    if (!sNotice || SDL_GetTicks() >= sNoticeUntil)
        return nullptr;
    if (sSaved)
        path = sFile.c_str();
    return sNotice;
}
}
