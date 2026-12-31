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
    job.title = 1976;
    job.Brief(1516, 1651);
    assert(!std::wcscmp(job.current.detail, L"SHOOT BOTH BANK GUARDS"));
    job.Brief(1517, 1665);
    assert(!std::wcscmp(job.current.action, L"SHOOT BOTH BANK GUARDS"));
    job.Brief(1518, 1654);
    assert(!std::wcscmp(job.current.action, L"PICK UP HIROSHI"));
    assert(job.title == 1976);
    for (int id : {1135, 1247, 1264, 1283, 1287, 1638, 1648, 1690, 1691, 1693, 1698, 2278, 2406, 3245, 3526, 7011})
    {
        job.Brief(1519, id);
        assert(job.current.horn);
        job.CheckHorn(1520, true);
        assert(!job.current.action);
    }
    job.Brief(1521, 3254);
    job.CheckHorn(300, false);
    assert(!job.Resolve(nullptr, nullptr).horn);
    job.CheckHorn(1522, false);
    assert(job.Resolve(nullptr, nullptr).horn);
    job.Brief(1523, 3247);
    assert(!job.Resolve(nullptr, nullptr).horn);
    assert(Lookup(2884).model == 84);
    assert(Lookup(3565).model == 52);
    assert(!std::wcscmp(Lookup(2488).action, L"DESTROY TAXI"));
    assert(!std::wcscmp(Lookup(3286).action, L"FOLLOW AND PROTECT"));
}
