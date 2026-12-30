#include "../src/mission_hints.hpp"
#include <cassert>
#include <cwchar>

using namespace PortMissionHints;

int main()
{
    State job;
    int ped = 0, car = 0, other = 0;
    job.Brief(1510, 1681);
    assert(!job.current.action);
    job.base = 1371;
    job.Brief(1510, 1681);
    assert(job.Resolve(nullptr, nullptr).model == 12);
    assert(!std::wcscmp(job.current.action, L"STEAL"));
    job.Brief(300, 1701);
    assert(job.current.model == 12);
    job.Brief(1511, 1701);
    assert(job.Resolve(nullptr, &car).model == markedCar);
    assert(!std::wcscmp(job.current.action, L"DESTROY MARKED CAR"));
    job.Brief(1512, 1255);
    assert(!std::wcscmp(job.current.action, L"PUNCH LEFTY"));
    job.Brief(1513, 1162);
    assert(!std::wcscmp(job.current.action, L"TOUCH DEALER ON FOOT"));
    job.Brief(1514, 1191);
    assert(!std::wcscmp(job.current.action, L"TAIL UNSEEN"));
    job.Brief(1515, 1253);
    assert(!job.current.action);
    job.person = {&ped, {L"PUNCH TARGET"}, 25};
    assert(!std::wcscmp(job.Resolve(&ped, nullptr).action, L"PUNCH TARGET"));
    assert(!std::wcscmp(job.Resolve(&other, nullptr).action, L"MARKED PERSON"));
    job.required = {nullptr, {L"GET", 52}, 25};
    assert(job.Resolve(nullptr, nullptr).model == 52);
    for (int tick = 0; tick < 25; ++tick)
        job.Tick();
    assert(!job.Resolve(nullptr, nullptr).action);
    assert(!std::wcscmp(job.Resolve(&ped, nullptr).action, L"MARKED PERSON"));
    assert(Lookup(2884).model == 84);
    assert(Lookup(3565).model == 52);
    assert(!std::wcscmp(Lookup(2488).action, L"DESTROY TAXI"));
    assert(!std::wcscmp(Lookup(3286).action, L"FOLLOW AND PROTECT"));
}
