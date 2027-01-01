#include "missions.hpp"
#include "Game.hpp"
#include "GameSession.hpp"
#include "Gang.hpp"
#include "Ped.hpp"
#include "Player.hpp"
#include "ScriptManager.hpp"
#include "ScriptThread.hpp"
#include "retry.hpp"
#include "settings.hpp"
#include "winmain.hpp"
#include <stdio.h>
#include <string.h>

namespace PortMissions
{
namespace
{
Job pending;
char returnFile[64];
bool repeating;
}

bool ResetGangRespect()
{
    if (IsNetworkGame() || PortSaves::Replaying() || !gGangPool_CA8 || !gGame_0x40 || !gGame_0x40->mLocalPlayer)
        return false;

    const u8 player = gGame_0x40->mLocalPlayer->get_idx();
    for (Gang& gang : gGangPool_CA8->mGangList)
    {
        if (!gang.mUsed)
            continue;
        gang.SetRespect(player, 0);
        gang.mHasHighRespect = false;
    }
    return true;
}

bool Ready()
{
    if (!gGangPool_CA8 || !gScriptManager || !gScriptManager->mbPreloadMissionScripts || !gScriptManager->mMissionFlag ||
        IsNetworkGame() || PortSaves::Replaying() || gGameSession.IsBonusStage() || !gGame_0x40 ||
        gScriptManager->IsOnMission() || gScriptManager->IsKillFrenzyActive() || repeating ||
        !miss2_0x11C_Pool || !miss2_0x11C_Pool->mPool.mpStart)
        return false;
    Player* player = gGame_0x40->mLocalPlayer;
    return player && player->mPlayerPed && !player->mWastedOrBusted && player->mPlayerPed->get_health() > 0 &&
           PortRetry::CanLaunchJob();
}

namespace
{
SCR_POINTER* Counter(u16 id)
{
    auto* cmd = gScriptManager->GetBasePointer(id);
    return cmd && (cmd->mType == SCRCMD_COUNTER_SAVE || cmd->mType == SCRCMD_COUNTER_SET_SAVE)
               ? static_cast<SCR_POINTER*>(cmd) : nullptr;
}

// Read titles without loading a mission over the live script. Each preloaded
// script has 1536 offsets relative to the main script's address space.
bool Describe(Job& job, const SCR_PHONE_TEMPLATE& phone, bool second)
{
    auto* entry = gScriptManager->FindStringById(job.script);
    if (!entry || entry->mType != 21 || entry->mZoneIdx < 0 || entry->mZoneIdx >= 31)
        return false;
    int slot = entry->mZoneIdx;
    const u8* offsets = &gScriptManager->mMissionBasePointers[3072 * slot];
    const u8* data = &gScriptManager->mMissionScriptData[20000 * slot];
    u32 size = gScriptManager->mMissionScriptDataLen[slot];
    if (size > 20000)
        return false;
    u16 base;
    memcpy(&base, offsets, sizeof(base));
    job.passed = second ? 0 : phone.mCounter1;
    for (int i = 0; i < 3072; i += 2)
    {
        u16 offset;
        memcpy(&offset, offsets + i, sizeof(offset));
        if (!offset || offset < base || offset - base + sizeof(SCR_TWO_PARAMS) > size)
            continue;
        SCR_TWO_PARAMS cmd;
        memcpy(&cmd, data + (offset - base), sizeof(cmd));
        if (cmd.mType == SCRCMD_DISPLAY_MESSAGE && !cmd.mUnsigned2 && !job.name.mTitle)
            job.name.mTitle = cmd.mUnsigned1;
        // The three cities store follow-up pass flags after the first
        // job's flag and before the phone's busy flag. Reject ambiguity.
        if (second && cmd.mType == SCRCMD_SET_COUNTER_INT && cmd.mUnsigned2 == 1 &&
            cmd.mUnsigned1 > phone.mCounter1 && cmd.mUnsigned1 < phone.mCounter3b && Counter(cmd.mUnsigned1))
        {
            if (job.passed && job.passed != cmd.mUnsigned1)
                return false;
            job.passed = cmd.mUnsigned1;
        }
    }
    const auto* passed = Counter(job.passed);
    if (!passed || !job.name.mTitle)
        return false;
    job.complete = passed->mCounter > 0;
    return true;
}
}

int List(Job* jobs)
{
    if (!Ready())
        return 0;
    int count = 0;
    for (u16 i = 1; i < GTA2_COUNTOF(gScriptManager->mBasePointers) && count < kMaxJobs; ++i)
    {
        const auto* cmd = gScriptManager->GetBasePointer(i);
        if (!cmd || (cmd->mType != SCRCMD_DO_EASY_PHONE && cmd->mType != SCRCMD_PHONE_TEMPLATE))
            continue;
        const auto& phone = *static_cast<const SCR_PHONE_TEMPLATE*>(cmd);
        auto* name = gScriptManager->FindStringById(phone.mGangname);
        const Gang* gang = name ? gGangPool_CA8->FindGangByName(name->get_name()) : nullptr;
        const auto* first = Counter(phone.mCounter1);
        if (!gang || !first)
            continue;
        const int respect = gang->GetRespectForPlayer(gGame_0x40->mLocalPlayer->get_idx()) / 20;
        const auto* failed = Counter(phone.mCounter2);
        const bool alternate = failed && failed->mCounter > 0;
        for (int j = 0; j < 2 && count < kMaxJobs; ++j)
        {
            if (j && (cmd->mType != SCRCMD_PHONE_TEMPLATE || (!first->mCounter && !alternate)))
                continue;
            if (!j && alternate && !first->mCounter)
                continue;
            Job job = {};
            job.phone = i;
            job.script = j ? phone.mMission2 : phone.mMission1;
            job.name.mGang = gang->mArrowColour;
            if (!Describe(job, phone, j != 0) || (!job.complete && !PortSettings::NoJobRespect() && respect < int(phone.mRespect)))
                continue;
            int k = 0;
            while (k < count && jobs[k].passed != job.passed)
                ++k;
            if (k == count)
                jobs[count++] = job;
        }
    }
    return count;
}

bool Select(const Job& job)
{
    if (!Ready() || pending.script)
        return false;
    pending = job;
    return true;
}

void StartLevel()
{
    pending = {};
    repeating = false;
}

bool Repeating() { return repeating; }

void ReturnToCampaign()
{
    if (repeating && !PortRetry::Retrying())
        PortRetry::Retry(returnFile);
}

void AfterStep()
{
    if (!pending.script || gGame_0x40->IsPaused() || PortRetry::LevelSettingUp())
        return;
    Job selected = pending;
    pending = {};
    Job jobs[kMaxJobs];
    int count = List(jobs);
    for (int i = 0; i < count; ++i)
    {
        const Job& job = jobs[i];
        if (job.script != selected.script || job.complete != selected.complete)
            continue;
        auto* phone = static_cast<SCR_PHONE_TEMPLATE*>(gScriptManager->GetBasePointer(job.phone));
        auto* name = gScriptManager->FindStringById(job.script);
        if (job.complete)
        {
            snprintf(returnFile, sizeof(returnFile), "player\\plyslot%d_before_replay.svg", gGameSession.GetPlySlotIdx());
            if (!PortSaves::SaveReturnPoint(returnFile))
                return;
            repeating = true;
            Counter(job.passed)->mCounter = 0;
        }
        gScriptManager->mDeathArrestFlag = false;
        // Keep the phone's continuation: the city script cleans up its
        // flags and unlocks subsequent jobs when the mission returns.
        gScriptManager->SpawnThread(job.phone, 0)->launch_mission(phone, name->get_name());
        return;
    }
}
}
