#pragma once
#include "GameSession.hpp"
#include "ScriptManager.hpp"
#include "ScriptThread.hpp"
#include "enums.hpp"
#include <cstring>

namespace PortWangCars
{
// Both stock versions of ste.scr pair each hidden car with a saved flag.
// The cars unlocked at the dealership use a separate set of script slots.
constexpr int FirstCar = 166, FirstFlag = 348, FirstReward = 532, FirstSpawn = 765, Count = 8;

void UpdateShowroom();

// Use the original bay even while the player is driving its reward.
inline SCR_CAR_DATA_DEC* RewardSpawn(int bay)
{
    auto* cmd = gScriptManager->GetBasePointer(FirstSpawn + bay);
    if (!cmd || cmd->mType != SCRCMD_CREATE_CAR_3D)
        return nullptr;
    auto* spawn = static_cast<SCR_CAR_DATA_DEC*>(cmd);
    return spawn->mCarIdx == FirstReward + bay ? spawn : nullptr;
}

inline const SCR_POINTER* Flag(int slot)
{
    const auto* cmd = gScriptManager->GetBasePointer(FirstFlag + slot);
    return cmd && (cmd->mType == SCRCMD_COUNTER_SET_SAVE || cmd->mType == SCRCMD_COUNTER_SAVE)
               ? static_cast<const SCR_POINTER*>(cmd) : nullptr;
}

inline bool Supported()
{
    if (!gScriptManager || std::strcmp(gGameSession.GetScriptName(), "data\\ste.scr"))
        return false;
    for (int i = 0; i < Count; ++i)
    {
        const auto* cmd = gScriptManager->GetBasePointer(FirstCar + i);
        if (!cmd || cmd->mType != SCRCMD_CAR_DECSET_2D || !Flag(i) ||
            static_cast<const SCR_CAR_DATA_DEC*>(cmd)->mCarId != car_model_enum::GT24640)
            return false;
    }
    return true;
}

inline unsigned CollectedMask()
{
    unsigned mask = 0;
    if (Supported())
        for (int i = 0; i < Count; ++i)
            if (Flag(i)->mCounter)
                mask |= 1u << i;
    return mask;
}
}
