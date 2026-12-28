#pragma once
#include <cstdint>


// FHostile::Pursuit. B.Turn owns actor yaw, B.Pos + world Z B.Lift owns the floor reference.
// Movement and combat own all state. The rigs sample without advancing these values.
struct FPursuitState
{
    std::int32_t Kind=0;        // 1 Furnaceback, 2 Rayvolt
    std::int32_t Pattern=0;     // 1 stomp / fan, 2 kiln / dive, 3 rush / storm
    std::int32_t Side=0;        // active vent or capacitor slot, 1 -Y or 2 +Y
    std::int32_t Breaks=0;
    float Tell=0.f;      // normalized rising charge, returns to zero on release
    float Strike=0.f;    // normalized release 1 -> 0 across .42 s
    float Broken=0.f;    // normalized stagger 1 -> 0 across 1.8 s
    float Arrival=0.f;   // normalized initial deployment 1 -> 0 over .9 s
    float Hit=0.f;       // 1 -> 0 over .16 s on weak impact
    float Rush=0.f;      // normalized travel of active rush/dive, zero at rest
    bool Enraged=false;
    bool Stormfront=false;       // This ticket only. No save or roster implications.
    bool Charging=false;         // Uses kiln / storm poses for the new floor patterns.
    bool Mapped=false,InDanger=false;
    bool Convergence=false,Fused=false,Grounded=false,Quick=false;
    float Relay=0.f; // Seconds remaining. The first .42s let the old pose finish.
};
