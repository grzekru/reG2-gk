#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace PortMinimap
{
// Distances in map blocks, speed per physics tick. Keep the route geometry
// independent of the vehicle so changing cars needs no new map search.
struct JumpLeg
{
    size_t stepsToGoal;
    float run, span, slope, drop;
    bool continuous;
    float dirX = 0, dirY = 0;
    float required = 0;

    bool FastEnough(float vx, float vy) const
    {
        return vx * dirX + vy * dirY >= required;
    }
};

struct JumpCar
{
    float mass, thrust, topSpeed, rearStability;
    float gear1, gear2, gear3, shift2, shift3;
    bool turbo;
    float condition = 1.f;
};

struct JumpEstimate
{
    int failed = 0; // one-based among the remaining jumps
    float margin = 1e6f;
};

// The span starts at the centre of the last supporting tile. As the
// rear wheels leave the lip, the car centre is about one block beyond it.
// Use the same flight for both vehicle selection and the speed readout.
struct JumpFlight
{
    float distance, landingSpeed;
};

inline JumpFlight SimulateJump(const JumpLeg& leg, float speed)
{
    float distance = 1.f;
    float z = leg.drop + leg.slope;
    float vertical = speed * leg.slope;
    // A higher roof must be cleared at its near edge, even on ascent.
    bool blocked = distance >= leg.span && z < 0;
    for (int tick = 0; tick < 128 && (vertical > 0 || z >= 0); ++tick)
    {
        if (distance < leg.span && distance + speed >= leg.span && z < 0 &&
            z + vertical * ((leg.span - distance) / speed) < 0)
            blocked = true;
        distance += speed;
        speed *= .985f;
        z += vertical;
        if (vertical > -.125f)
            vertical -= 1.f / 64;
    }
    return {blocked ? 0.f : distance, speed};
}

// Search once per planned jump, not once per HUD frame. One block per
// tick is above the top speed of all stock vehicles.
inline float RequiredJumpSpeed(const JumpLeg& leg)
{
    float low = 0, high = 1;
    if (SimulateJump(leg, high).distance < leg.span)
        return INFINITY;
    for (int i = 0; i < 16; ++i)
    {
        const float mid = (low + high) * .5f;
        if (SimulateJump(leg, mid).distance >= leg.span)
            high = mid;
        else
            low = mid;
    }
    return high;
}

// Straight, full-throttle estimate from CarPhysics, without world collisions.
// Compare the whole sequence for one vehicle, never swapping cars on a roof.
inline JumpEstimate EstimateJumps(const std::vector<JumpLeg>& legs, size_t remaining, const JumpCar& car)
{
    JumpEstimate result;
    float speed = 0, pedal = 0, overshoot = 0;
    int number = 0;
    for (const auto& leg : legs)
    {
        if (!leg.continuous)
            speed = pedal = overshoot = 0;
        const auto drive = [&](bool ground) {
            pedal = std::min(pedal + .25f, 5.f);
            const float gear = speed > car.shift3 ? car.gear3 : speed > car.shift2 ? car.gear2 : car.gear1;
            const float boost = car.turbo && pedal >= 3 ? 2.f : 1.f;
            const float power = .5f + .2f * pedal * boost * (speed > car.shift2 ? car.condition : 1.f);
            const float drag = ground ? .139f * (1 + car.rearStability) * speed : 0.f;
            speed += (car.thrust * power * gear - drag) / car.mass;
            speed = std::clamp(speed * (ground ? .97f : 1.f), 0.f, car.topSpeed);
        };
        // A long flight uses up part of the next runway before touchdown.
        for (int tick = 0; overshoot < leg.run && tick < 512; ++tick)
        {
            drive(true);
            overshoot += speed;
        }
        // The rear wheels remain on the lip briefly after the car centre
        // crosses it. Approximate the transition with three unbraked ticks.
        for (int i = 0; i < 3; ++i)
            drive(false);
        const auto flight = SimulateJump(leg, speed);
        speed = flight.landingSpeed;
        const float distance = flight.distance;
        overshoot = std::max(0.f, distance - leg.span);
        // Keep momentum from earlier jumps, but never warn about a jump
        // already cleared. The span ends at the near edge of the roof.
        if (leg.stepsToGoal >= remaining)
            continue;
        ++number;
        result.margin = std::min(result.margin, distance - leg.span);
        if (distance < leg.span)
        {
            result.failed = number;
            break;
        }
    }
    return result;
}
}
