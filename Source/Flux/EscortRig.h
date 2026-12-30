#pragma once
#include "CoreMinimal.h"

// Root is +X facing, +Y right, Z up. Ground actors are at foot level
// (terrain tilt owned by the escort), sky actors at the hovering body centre.
// All distances in cm and angles in degrees. No world queries needed in Pose.
struct FEscortPose
{
    int32 Id=0,Bond=1,Tier=0; // Tier 0, 1 (6+) and 2 (12+)
    float Time=0,Dt=0,Speed=0,Distance=0; // seconds, seconds, cm/s, distance to eye
    float Move=0,Stride=0,Air=0,Settle=0; // 0..1 gait, distance cycle, airborne, idle
    float Pivot=0; // signed fraction of 4.1 cycles/s around root, positive toward +Y
    float FootZ[6]={}; // residual local height per pair, front to rear, -Y then +Y
    float Yaw=0,Pitch=0; // local gaze with respect to already rotated root
    float Wind=0,Strike=0,Joy=0,Call=0; // raise to 1, decay 1..0, decay, decay
    float LinkLeft=0,AnswerLeft=0; // spell assist charge and release timers
    float ArtLoad=0,ArtPulse=0; // charged Bond Art envelope
    float Flash=1; // 0..1 setting
    bool Reduced=false,Low=false; // reduced motion, low detail
};
