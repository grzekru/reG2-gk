#pragma once
#include "saves.hpp"

namespace PortMissions
{
const int kMaxJobs = 21; // Seven phone jobs per gang in the original cities.
struct Job
{
    PortSaves::JobName name;
    u16 phone, script, passed;
    bool complete;
};

bool Ready();
bool ResetGangRespect();
int List(Job* jobs);
bool Select(const Job& job);
void StartLevel();
void AfterStep();
bool Repeating();
void ReturnToCampaign();
}
