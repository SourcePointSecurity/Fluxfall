#include "HandRig.h"
#include "PilotBrace.h"
#include "WorkshopRig.h"
#include "Wardrobe.h"
#include "SurfaceFinish.h"
#include "ReceiverMotion.h"
#include "Gunplay.h"
#include "StudioMotion.h"
#include "Argent.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Field.h"
#include "Hero.h"
#include "Finish.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace FluxHands
{
using Rig = FFluxHandRig;
static const TCHAR* const Names[] = {
    TEXT("hand_right"),TEXT("hand_trigger"),TEXT("sleeve_left"),TEXT("sleeve_right"),
    TEXT("hand_vertical"),TEXT("hand_cradle"),TEXT("hand_pair"),TEXT("hand_box"),TEXT("hand_load"),
    TEXT("hand_cast"),TEXT("hand_cup"),TEXT("hand_point"),TEXT("hand_ready"),
    TEXT("meter"),TEXT("hand_cast_index"),TEXT("hand_cup_index"),TEXT("hand_point_index")
};
static_assert(UE_ARRAY_COUNT(Names)==Rig::Capacity);
struct FHandAnchor
{
    Rig::EPart Grip;
    FVector Rest;
    FRotator Rotation;
    Rig::EPart Load;
    FVector Socket;
    FRotator Offset;
};
// Load is local to the magazine. The two integral-feed weapons use receiver space.
static const FHandAnchor HandAnchors[] = {
 {Rig::Vertical,FVector(15.4,-5.22,-6.14),FRotator(-2,0,0),Rig::Load,FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 0 rifle
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),Rig::Load,FVector(-5.2,0,-15.33),FRotator(0,0,-90)}, // 1 pistol
 {Rig::Cradle,FVector(32,-9.2,-5.04),FRotator(1,0,0),Rig::Load,FVector(7,-5.6,-9.4),FRotator(7,0,0)}, // 2 shotgun
 {Rig::Cradle,FVector(28,-9.06,-4.5),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-12.53,-15.17),FRotator(0.0,0.0,0.0)}, // 3 lmg
 {Rig::Vertical,FVector(15.4,-5.22,-6.14),FRotator(-2,0,0),Rig::Load,FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 4 smg
 {Rig::Cradle,FVector(33,-9.2,-4.31),FRotator(0.0,0.0,0.0),Rig::Load,FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 5 sniper
 {Rig::Cradle,FVector(27,-9.2,-4.31),FRotator(0.0,0.0,0.0),Rig::Load,FVector(10.187,-4.945,-12.871),FRotator(0.0,0.0,0.0)}, // 6 ak
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),Rig::Load,FVector(2.8,-6.283,1.68),FRotator(0.0,0.0,0.0)}, // 7 revolver
 {Rig::Cradle,FVector(32,-9.2,-5.45),FRotator(0.0,0.0,0.0),Rig::Box,FVector(14.0,-12.33,-15.17),FRotator(0.0,0.0,0.0)}, // 8 scatter
 {Rig::Cradle,FVector(33,-9.2,-5.31),FRotator(0.0,0.0,0.0),Rig::Load,FVector(8.312,-5.275,-12.143),FRotator(0.0,0.0,0.0)}, // 9 coil
 {Rig::Cradle,FVector(28,-8.65,-8.86),FRotator(0.0,0.0,0.0),Rig::Box,FVector(11.0,-15.67,-17.87),FRotator(0.0,0.0,0.0)}, // 10 rotary
 {Rig::Vertical,FVector(15.43,-5.03,-6.12),FRotator(-2,0,0),Rig::Load,FVector(6.094,-5.275,-13.05),FRotator(0.0,0.0,0.0)}, // 11 vector
 {Rig::Vertical,FVector(15.32,-5.23,-6.14),FRotator(-4,0,0),Rig::Load,FVector(8.666,-5.275,-12.501),FRotator(0.0,0.0,0.0)}, // 12 pulse
 {Rig::Cradle,FVector(33,-8.31,-5.48),FRotator(0.0,0.0,0.0),Rig::Load,FVector(5.62,-5.865,-9.42),FRotator(0.0,0.0,0.0)}, // 13 lance
 {Rig::Cradle,FVector(32,-8.7,-5.37),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-12.13,-15.54),FRotator(0.0,0.0,0.0)}, // 14 hammer
 {Rig::Vertical,FVector(15.72,-5.43,-7.48),FRotator(-1,0,0),Rig::Load,FVector(10.661,-4.985,-15.744),FRotator(0.0,0.0,0.0)}, // 15 fang
 {Rig::Cradle,FVector(28,-9.77,-7.27),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-14.75,-17.37),FRotator(0.0,0.0,0.0)}, // 16 cannon
 {Rig::Vertical,FVector(15.21,-5.25,-6.36),FRotator(-3,0,0),Rig::Load,FVector(6.38,-6.3,-9.67),FRotator(0.0,0.0,0.0)}, // 17 prism
 {Rig::Vertical,FVector(15.72,-5.43,-7.48),FRotator(-1,0,0),Rig::Load,FVector(6.99,-5.63,-11.37),FRotator(0.0,0.0,0.0)}, // 18 vortex
 {Rig::Cradle,FVector(32,-8.88,-6.92),FRotator(0.0,0.0,0.0),Rig::Box,FVector(10.0,-12.015,-17.935),FRotator(0.0,0.0,0.0)}, // 19 breaker
 {Rig::Cradle,FVector(33,-9.1,-3.73),FRotator(0.0,0.0,0.0),Rig::Load,FVector(6.62,-6.125,-9.42),FRotator(0.0,0.0,0.0)}, // 20 needle
 {Rig::Cradle,FVector(27.11,-9.62,-10.12),FRotator(0.0,0.0,0.0),Rig::Box,FVector(10.0,-16.71,-18.14),FRotator(0.0,0.0,0.0)}, // 21 cyclone
 {Rig::Vertical,FVector(15.74,-5.25,-6.93),FRotator(-1,0,0),Rig::Load,FVector(-18.804,-6.227,-13.626),FRotator(0.0,0.0,0.0)}, // 22 bullpup
 {Rig::Cradle,FVector(32,-8.6,-6.22),FRotator(-2,0,0),Rig::Box,FVector(12.0,-11.902,-18.205),FRotator(0.0,0.0,0.0)}, // 23 breach
 {Rig::Vertical,FVector(15.74,-5.25,-6.93),FRotator(-1,0,0),Rig::Load,FVector(6.115,-6.62,-10.985),FRotator(0.0,0.0,0.0)}, // 24 ion
 {Rig::Cradle,FVector(28,-9.11,-4.54),FRotator(0.0,0.0,0.0),Rig::Box,FVector(13.0,-11.212,-18.615),FRotator(0.0,0.0,0.0)}, // 25 harpoon
 {Rig::Vertical,FVector(15.67,-5.31,-6.87),FRotator(-2.0,0.0,0.0),Rig::Load,FVector(6.97,-5.72,-11.03),FRotator(0.0,0.0,0.0)}, // 26 recurve
 {Rig::Cradle,FVector(34.7,-8.83,-6.39),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-13.91,-18.55),FRotator(0.0,0.0,0.0)}, // 27 rampart
 {Rig::Vertical,FVector(15.68,-5.33,-6.87),FRotator(-2.0,0.0,0.0),Rig::Load,FVector(7.04,-6.32,-12.28),FRotator(0.0,0.0,0.0)}, // 28 dynamo
 {Rig::Cradle,FVector(32.0,-9.0,-8.68),FRotator(0.0,0.0,0.0),Rig::Box,FVector(13.0,-14.0,-17.15),FRotator(0.0,0.0,0.0)}, // 29 skipper
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),Rig::Load,FVector(-4.8,-5.8,-15.31),FRotator(0.0,0.0,0.0)}, // 30 cadence
 {Rig::Cradle,FVector(31.25,-9.37,-8.34),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-13.6,-20.3),FRotator(0.0,0.0,0.0)}, // 31 bellows
 {Rig::Cradle,FVector(30.25,-8.9,-7.32),FRotator(0.0,0.0,0.0),Rig::Box,FVector(13.0,-12.52,-19.1),FRotator(0.0,0.0,0.0)}, // 32 cleaver
 {Rig::Vertical,FVector(16.43,-6.16,-7.91),FRotator(-2.0,0.0,0.0),Rig::Load,FVector(6.29,-5.88,-11.21),FRotator(0.0,0.0,0.0)}, // 33 trident
 {Rig::Cradle,FVector(31.75,-8.69,-10.2),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-14.4,-21.5),FRotator(0.0,0.0,0.0)}, // 34 pitch
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),Rig::Load,FVector(-4.8,-5.8,-15.31),FRotator(0.0,0.0,0.0)}, // 35 duet
 {Rig::Cradle,FVector(31.75,-8.69,-10.2),FRotator(0.0,0.0,0.0),Rig::Box,FVector(12.0,-14.4,-21.32),FRotator(0.0,0.0,0.0)}, // 36 hailstone
 {Rig::Vertical,FVector(16.43,-6.16,-7.91),FRotator(-2,0,0),Rig::Load,FVector(6.29,-5.88,-11.21),FRotator(0.0,0.0,0.0)}, // 37 shiver
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),Rig::Load,FVector(-6.88,0,-19.66),FRotator(0,0,-90)}, // 38 diadem
 {Rig::Vertical,FVector(16.58,-5.99,-7.07),FRotator(-2,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 39 Sundog
 {Rig::Cradle,FVector(32,-8.51,-5.495),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.15,-8.43),FRotator(0,0,0)}, // 40 Chasm
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 41 Bellvine
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Box,FVector(12,-14.38,-17.05),FRotator(0,0,0)}, // 42 Krait
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 43 Bobbin
 {Rig::Cradle,FVector(32,-8.51,-5.495),FRotator(0,0,0),Rig::Box,FVector(12,-14.38,-17.05),FRotator(0,0,0)}, // 44 Ratchet
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Box,FVector(12,-14.38,-17.05),FRotator(0,0,0)}, // 45 Accord
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.8,-15.31),FRotator(0,0,0)}, // 46 Shrike
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 47 Fanlight
 {Rig::Cradle,FVector(32,-8.51,-5.495),FRotator(0,0,0),Rig::Load,FVector(8.23,-5.23,-11.98),FRotator(0,0,0)}, // 48 Tapper
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 49 Stoker
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 50 Longspur
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Box,FVector(12,-14.38,-17.56),FRotator(0,0,0)}, // 51 Cicada
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 52 Tine
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 53 Mainspring
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 54 Turnstile
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 55 Crosstie
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 56 Palisade
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 57 Gannet
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 58 Killick
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 59 Snowline
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 60 Thresher
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 61 Fulmar
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 62 Catspaw
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 63 Polestar
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 64 Cutwater
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 65 Helmsman
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 66 Shearwater
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 67 Tocsin
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 68 Caroler
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 69 Calliope
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 70 Dulcet
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 71 Campana
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 72 Rattlepin
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 73 Timbrel
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 74 Octave
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 75 Chancery
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 76 Bellowsong
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 77 Chorister
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 78 Sorrel
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 79 Nectar
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 80 Briar
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 81 Sundew
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 82 Morel
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 83 Kumquat
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 84 Hazel
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 85 Wisteria
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 86 Croton
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 87 Snappea
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 88 Nightshade
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 89 Tuyere
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 90 Quench
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 91 Riser
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 92 Striker
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 93 Cruet
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 94 Kettle
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 95 Gritter
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 96 Bessemer
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 97 Hardpan
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 98 Swage
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 99 Dross
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 100 Nautilus
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 101 Skate
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 102 Barbel
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 103 Murex
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 104 Pipefish
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 105 Clawfoot
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 106 Petrel
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 107 Whalefall
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 108 Abyssal
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 109 Mackerel
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 110 Corsair
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 111 Cowrie
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 112 Remora
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 113 Paddle
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 114 Trawler
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 115 Narwhal
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 116 Oarfish
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 117 Orison
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 118 Scarab
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 119 Estrella
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 120 Janus
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 121 Lunette
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 122 Obelisk
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 123 Serpentis
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 124 Sundial
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 125 Nebula
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 126 Gemina
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 127 Analemma
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 128 Khepri
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 129 Equinox
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 130 Coronet
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 131 Ananke
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.98,-11.98),FRotator(0,0,0)}, // 132 Meteora
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 133 Celestine
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 134 Gantline
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 135 Lanyard
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 136 Hawser
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 137 Marline
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 138 Rigger
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 139 Bowline
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 140 Splice
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 141 Ratline
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 142 Halyard
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 143 Carrick
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 144 Bower
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 145 Shackle
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 146 Deadeye
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 147 Clipper
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 148 Bobstay
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 149 Flemish
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 150 Sailmaker
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 151 Rimeguard
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 152 Floe
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 153 Albedo
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 154 Moraine
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 155 Niveus
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 156 Icefall
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 157 Firn
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 158 Nunatak
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 159 Glissade
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 160 Snowcap
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 161 Vitrice
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 162 Rookery
 {Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator(0,0,0),Rig::Load,FVector(-4.8,-5.68,-15.31),FRotator(0,0,0)}, // 163 Facet
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 164 Driftglass
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-6.06,-11.98),FRotator(0,0,0)}, // 165 Halite
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 166 Skater
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.18,-11.98),FRotator(0,0,0)}, // 167 Whiteout
};
static_assert(UE_ARRAY_COUNT(HandAnchors)==168);
static_assert(UE_ARRAY_COUNT(HandAnchors)==UE_ARRAY_COUNT(FluxSurfaceFinish::Families),
    "Every first-person weapon needs both hand anchors and a finish profile");
static FVector FiringWrist(int32 ModelId)
{
    return FVector(ModelId==21?-7.15:-6.,4.,-9.);
}
struct FPose
{
    Rig::EPart Slot;
    FVector Wrist;
    FQuat Rotation;
};
static FPose GestureEnd(Rig::EPart Type)
{
    switch(Type)
    {
    case Rig::CastOpen: return {Type,{38,-12,-11},FRotator(49,-31,39).Quaternion()};
    case Rig::Cup:      return {Type,{34,-14,-13},FRotator(23,7,-63).Quaternion()};
    case Rig::Point:    return {Type,{39,-13,-11},FRotator(23,8,29).Quaternion()};
    default:            return {Rig::Withdraw,{30,-16,-18},FRotator(25,-9,33).Quaternion()};
    }
}

// These offsets belong only to the removable-magazine service frames.
// Keep legacy anchors intact when the complete replacement set is absent.
static const FHandAnchor ServiceHands[] = {
 {Rig::Cradle,FVector(32,-8.51,-5.495),FRotator(0,0,0),Rig::Load,FVector(8.42,-5.15,-8.43),FRotator(0,0,0)}, // Reed
 {Rig::Cradle,FVector(32,-8.415,-4.86),FRotator(0,0,0),Rig::Box,FVector(12,-14.38,-17.05),FRotator(0,0,0)}, // Ox
 {Rig::Vertical,FVector(16.58,-5.99,-7.07),FRotator(-2,0,0),Rig::Load,FVector(6.46,-5.04,-11.98),FRotator(0,0,0)} // Kite
};
static bool ServiceEnabled(int32 Id)
{
    return Id>=2&&Id<=4&&Enamel::ServiceReady(Id);
}
static const FHandAnchor& Seat(int32 Id,bool UseService,bool Cassette=false)
{
    if(Id==1&&Cassette)
    {
        static const FHandAnchor Courier={Rig::Pair,FVector(-5.88,-7.18,-7.93),FRotator::ZeroRotator,
            Rig::Load,FVector(-9.5,0,-21.6),FRotator(10,0,-90)};
        return Courier;
    }
    return UseService&&Id>=2&&Id<=4?ServiceHands[Id-2]:HandAnchors[Id];
}

// Return a receiver-local transform. Keep the pose changes away from both
// contact endpoints, so the hand never changes shape on a seated magazine.
static FPose Solve(int32 ModelId, const FTransform& Gun, const FTransform& Magazine,
                   float T, float CastRemaining, Rig::EPart Gesture, float PumpTravel=0.f,
                   bool UseService=false,const FTransform& Support=FTransform::Identity,bool Cassette=false,bool Motion=true)
{
    const FHandAnchor& A=Seat(ModelId,UseService,Cassette);
    FPose Result{A.Grip,A.Rest,A.Rotation.Quaternion()};
    // Pump before blending. At full grasp the hand follows only the socket.
    if(ModelId==27)Result.Wrist.X-=PumpTravel;
    if(UseService)
    {
        Result.Wrist=Support.TransformPosition(A.Rest);
        Result.Rotation=Support.GetRotation()*Result.Rotation;
    }
    if (T>0.f)
    {
        const bool Fixed=(ModelId==1&&!Cassette) || (ModelId==2&&!UseService);
        const float Grip=Fixed
            ? FMath::SmoothStep(.04f,.24f,T)*(1-FMath::SmoothStep(.64f,.88f,T))
            : FMath::SmoothStep(ModelId==22?.01f:.03f,.16f,T)*(1-FMath::SmoothStep(.70f,.94f,T));
        const float Arc=FMath::Sin(PI*Grip);
        const FVector Target=Fixed
            ? A.Socket+FVector(0,0,-10*(1-FMath::SmoothStep(.25f,.47f,T)))
            : Magazine.TransformPosition(A.Socket);
        const FQuat TargetRotation=Fixed ? A.Offset.Quaternion() : Magazine.GetRotation()*A.Offset.Quaternion();
        // Disengage the cradle from below before pulling sideways past the
        // stock. Kite clears the vertical grip to the front of the wrist.
        const FVector Lift=UseService?((ModelId==4||ModelId==39)?FVector(3,-12.8,-10):FVector(-1.6,-4,-16.5)):FVector(-1.6,-12.8,-5);
        float WristTurn=Grip,ArcBias=Arc;
        if(Cassette)
        {
            // Leave the two-hand grip laterally, cup the collector from
            // below and finish along its normal. Keep the charge strip visible.
            const double U=Grip,V=1.-U;
            Result.Wrist=A.Rest*(V*V*V)+FVector(-6,-20,-7.93)*(3*U*V*V)
                +(Target+FVector(2.084,0,-11.818))*(3*U*U*V)+Target*(U*U*U);
            WristTurn=FMath::SmoothStep(.06f,.75f,Grip);
            ArcBias*=1-FMath::SmoothStep(.42f,.76f,Grip);
        }
        else Result.Wrist=FMath::Lerp(Result.Wrist,Target,double(Grip))+Lift*Arc;
        FRotator Angles=FQuat::Slerp(Result.Rotation,TargetRotation,WristTurn).Rotator();
        Angles.Yaw-=9*ArcBias;
        Angles.Roll-=7*ArcBias;
        if(Motion&&!Fixed){
            // Free wrist travel differs on the way out and back. The entire
            // seated interval is still driven directly by the feed socket.
            const auto Extra=ReceiverMotion::Reach(ModelId,Grip,T>.50f);
            Result.Wrist+=FVector(Extra.Forward,Extra.Outside,Extra.Lower);
            Angles.Yaw+=Extra.Yaw;Angles.Roll+=Extra.Roll;
        }
        Result.Rotation=Angles.Quaternion();
        if(Grip>=.48f)Result.Slot=A.Load;
    }
    else if (CastRemaining>0.f && Gesture!=Rig::Withdraw)
    {
        const float U=FMath::Clamp(1-CastRemaining/.4f,0.f,1.f);
        const float Reach=FMath::SmoothStep(0.f,.23f,U)*(1-FMath::SmoothStep(.6f,1.f,U));
        const FPose End=GestureEnd(Gesture);
        const FVector Wrist=FMath::Lerp(Gun.TransformPosition(Result.Wrist),End.Wrist,double(Reach))
            +FVector(0,-9,-3)*FMath::Sin(PI*Reach);
        Result.Wrist=Gun.InverseTransformPosition(Wrist);
        Result.Rotation=FQuat::Slerp(Result.Rotation,Gun.GetRotation().Inverse()*End.Rotation,Reach);
        if(Reach>.19f)Result.Slot=Reach>=.5f?End.Slot:Rig::Withdraw;
    }
    return Result;
}

static void Sleeve(UProceduralMeshComponent* Mesh, const FTransform& Gun, FVector Wrist, FVector Guide,float Roll=0.f)
{
    const FVector Axis=Gun.TransformPosition(Wrist)-Guide;
    FRotator Turn=Axis.Rotation();
    Turn.Roll=Roll;
    const FQuat Rotation=Gun.GetRotation().Inverse()*Turn.Quaternion();
    const FVector Scale(FMath::Clamp(Axis.Size()/32.,.91,1.55),1.,1.);
    Mesh->SetRelativeTransform(FTransform(Rotation,Wrist,Scale));
}
}

const TCHAR* FFluxHandRig::Asset(int32 Slot)
{
    return Slot>=0&&Slot<Capacity?FluxHands::Names[Slot]:TEXT("");
}
namespace FluxHands
{
static FString GloveFile(int32 Style,int32 Id)
{
    if(Style==INDEX_NONE)return FString(Rig::Asset(Id));
    return FString(Style==0?TEXT("lens_g_"):Style==1?TEXT("lens_m_"):TEXT("lens_a_"))+Rig::Asset(Id);
}
static bool Complete(int32 Style)
{
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicGloves"));
    if(Classic||!Lens::Valid(Style))return false;
    // This is only touched on the game thread, never by material workers.
    static int32 Status[3]={};
    if(!Status[Style])
    {
        Status[Style]=1;
        for(int32 Id=0;Id<Rig::Capacity;++Id)
        {
            const FString Path=FPaths::ProjectContentDir()/TEXT("Models")/(GloveFile(Style,Id)+TEXT(".tri"));
            if(IFileManager::Get().FileSize(*Path)<=0){Status[Style]=-1;break;}
        }
    }
    return Status[Style]>0;
}
static float Curl(float U,int32 Style)
{
    const float Apex=Style==1?.325f:Style==2?.215f:.265f;
    const float Gather=FMath::SmoothStep(.06f,Apex,U)*(1-FMath::SmoothStep(Apex,Apex+.16f,U));
    const float Pulse=FMath::SmoothStep(.49f,.57f,U)*(1-FMath::SmoothStep(.57f,.78f,U));
    return FMath::Clamp(Gather+.42f*Pulse,0.f,1.f);
}
}
int32 FFluxHandRig::Parent(int32 Slot)
{
    if(Slot==Trigger)return Right;
    if(Slot==Meter)return LeftSleeve;
    return Slot>=CastIndex&&Slot<=PointIndex?CastOpen+Slot-CastIndex:INDEX_NONE;
}
bool FFluxHandRig::Shown(int32 Slot)const
{
    if(Slot<Count)return Slot<Vertical||Slot==Active;
    return Style!=INDEX_NONE&&(Slot==Meter||Parent(Slot)==Active);
}

void FFluxHandRig::Dress(AField& Field,bool OnBind)
{
    Requested=Field.P?Field.P->Spec:INDEX_NONE;
    const int32 Next=FluxHands::Complete(Requested)?Requested:INDEX_NONE;
    const bool Dual=Field.GlassView.Paired();
    const bool Upgrade=Argent::Complete(Next);
    const int32 NextOutfit=FluxWardrobe::Worn(Field.P.Get());
    const bool Changed=Upgrade!=Premium||Next!=Style||Outfit!=NextOutfit||Field.HandParts[Right]->GetNumSections()==0;
    Outfit=NextOutfit;
    auto Put=[&](UProceduralMeshComponent* Part,int32 Slot)
    {
        const FString File=Premium?Argent::File(Style,Asset(Slot)):FluxHands::GloveFile(Style,Slot);
        FluxLoadGlove(Part,*File,*this);
        return Part->GetNumSections()>0;
    };
    auto Fit=[&](bool All)
    {
        bool Ok=true;
        if(All)
        {
            for(int32 Id=0;Id<Capacity;++Id)
            {
                auto* Part=Field.HandParts[Id].Get();
                if(Style==INDEX_NONE&&Id>=Count)
                {
                    Part->ClearAllMeshSections();
                    Part->SetVisibility(false);
                    continue;
                }
                Ok&=Put(Part,Dual&&Id==Pair?int32(Right):Id);
            }
        }
        else if(Dual!=PairIsRight)Ok&=Put(Field.HandParts[Pair].Get(),Dual?Right:Pair);
        // Nightglass binds its independent offhand trigger just before Hands.Bind.
        if(Dual&&(All||OnBind))Ok&=Put(Field.VectorParts[3].Get(),Trigger);
        return Ok;
    };
    Style=Next;
    Premium=Upgrade;
    bool Good=Fit(Changed);
    if(Changed)Good&=Argent::Mount(Field,Premium?Style:INDEX_NONE);
    if(!Good&&Premium)
    {
        Premium=false;
        Argent::Mount(Field,INDEX_NONE);
        Good=Fit(true);
    }
    if(!Good&&Style!=INDEX_NONE)
    {
        Style=INDEX_NONE;
        Fit(true);
    }
    if(PairIsRight!=Dual)Field.HandParts[Pair]->SetRelativeTransform(FTransform::Identity);
    PairIsRight=Dual;
    if(Changed||Style!=Next)
    {
        Hero=INDEX_NONE;
        Tint(Field.P->Hero);
        if(Style!=INDEX_NONE)
        {
            Field.HandParts[Meter]->SetRelativeLocation(FVector(-16,0,6.82));
            for(int32 Id=CastIndex;Id<=PointIndex;++Id)Field.HandParts[Id]->SetRelativeLocation(FVector(7,.55,3.2));
        }
        if(!OnBind)RestoreVisibility(Field);
    }
}
void FFluxHandRig::AnimateGlove(AField& Field,float Remaining)
{
    const bool Enabled=Field.Technique.Enabled(Field);
    const float Charge=Enabled?FMath::Clamp(Field.Technique.Dial(Field),0.f,1.f):0.f;
    const bool Ready=Enabled&&Field.Technique.Ready(Field);
    const bool Live=Enabled&&Field.Technique.Live(Field);
    const float Flash=Enabled?FMath::Clamp(Field.Technique.Flash*3.57f,0.f,1.f):0.f;
    const float Wave=.5f+.5f*FMath::Sin(Field.Clock*(Live?15.f:6.f));
    const float U=FMath::Clamp(1.f-Remaining/.4f,0.f,1.f);
    const float P=FluxHands::Curl(U,Style);
    if(Premium)Argent::Drive(Field,Active,Finger,FluxHands::Curl(FMath::Max(0.f,U-.047f),Style),Charge);
    Field.HandParts[Meter]->SetRelativeRotation(FRotator(0,-60+120*Charge,0));
    if(Active>=CastOpen&&Active<=Point)
    {
        auto* Index=Field.HandParts[CastIndex+Active-CastOpen].Get();
        const bool Visible=Field.HandParts[Active]->IsVisible();
        if(Index->IsVisible()!=Visible)Index->SetVisibility(Visible);
        Index->SetRelativeRotation(FRotator(2*P,12*P,0));
    }
    const float Level=(Live?4.6f+Wave:Ready?3.5f+1.4f*Wave:Enabled?2.1f+Charge:1.9f)+2*Flash+1.1f*P;
    const int32 Step=FMath::RoundToInt(Level*10);
    if(Step!=SignalStep&&Signal.IsValid())
    {
        SignalStep=Step;
        Signal->SetVectorParameterValue(TEXT("Color"),Crew::Color(Hero)*(.1f*Step)+FLinearColor(.15f,.15f,.16f,0.f));
    }
}

bool FFluxHandRig::Supports(int32 ModelId)
{
    return ModelId>=0 && ModelId<int32(UE_ARRAY_COUNT(FluxHands::HandAnchors));
}
// Read the very same wrist measurements that seat the first-person glove.
// The dress model has a full magazine, so its heel is in receiver space.
PilotBrace::FContacts PilotBrace::Family(int Model)
{
    const int32 Id=FFluxHandRig::Supports(Model)?Model:0;
    const auto& Socket=FluxHands::Seat(Id,FluxHands::ServiceEnabled(Id));
    const auto AsPoint=[](const FVector& P){return PilotBrace::V{P.X,P.Y,P.Z};};
    const FVector Heel=FWorkshopRig::Socket(Id,FWorkshopRig::Magazine).GetLocation();
    return {AsPoint(Socket.Rest),AsPoint(FluxHands::FiringWrist(Id)),AsPoint(Heel),
            Socket.Grip==FFluxHandRig::Pair,Socket.Grip==FFluxHandRig::Vertical};
}
void FFluxHandRig::Tint(int32 HeroId)
{
    if(Hero==HeroId || !Trim.IsValid() || !Signal.IsValid())return;
    Hero=HeroId;SignalStep=INDEX_NONE;
    const FLinearColor Color=Crew::Color(Hero);
    Trim->SetVectorParameterValue(TEXT("Color"),Color*.68f);
    Signal->SetVectorParameterValue(TEXT("Color"),Color*3.f+FLinearColor(.15f,.15f,.16f,0.f));
}
void FFluxHandRig::Cue(EPart Pose,int32 Intent)
{
    Shuttle.Cue(Intent);
    Gesture=Pose==Cup||Pose==Point||Pose==CastOpen ? Pose : Withdraw;
}
void FFluxHandRig::RestoreVisibility(AField& Field) const
{
    const bool Show=Bound!=INDEX_NONE && Field.Weapon->IsVisible();
    for(int32 I=0;I<Field.HandParts.Num();++I)
        Field.HandParts[I]->SetVisibility(Show && Shown(I));
    Argent::Visible(Field,Show&&Premium,PairIsRight,Active);
    Field.WearFocus();
    Trophy.Restore(Field,Show);
    Shuttle.Hide();
}
void FFluxHandRig::Bind(AField& Field, int32 ModelId)
{
    check(Field.HandParts.Num()==Capacity);
    if(Supports(ModelId))Dress(Field,true);
    Bound=Supports(ModelId)?ModelId:INDEX_NONE;
    Tint(Field.P->Hero);
    Reset(Field);
}
void FFluxHandRig::Reset(AField& Field)
{
    Shuttle.Reset();
    Finger=0;
    Glance=Quiet=0;
    Gesture=Withdraw;
    Active=INDEX_NONE;
    if(Bound!=INDEX_NONE)
    {
        Field.HandParts[Right]->SetRelativeLocation(FluxHands::FiringWrist(Bound));
        Field.HandParts[Trigger]->SetRelativeLocation(FVector(7,-.55,3.2));
        Apply(Field,0.f,0.f);
    }
    RestoreVisibility(Field);
}
void FFluxHandRig::Move(AField& Field, float ReloadFraction, float Dt)
{
    if(Bound==INDEX_NONE)return;
    if(Field.P&&(Requested!=Field.P->Spec||Outfit!=FluxWardrobe::Worn(Field.P.Get())))Dress(Field,false);
    const float Presentation=Field.OperatorArt.GestureTime(Field,Field.Cast,!PairIsRight&&ReloadFraction<=0.f);
    if(Field.Reload>0 || Field.Swap>0 || Presentation<=0)
    {
        Gesture=Withdraw;
        Shuttle.Cue(INDEX_NONE);
    }
    const bool Ready=Field.Reload<=0 && Field.Swap<=0 && !Field.Dead;
    const float Pressed=Ready && (Field.Firing || (Bound==28 && Field.Vector.Charge>.01f)) ? 1.f : 0.f;
    const float Target=PairIsRight?(Ready&&Field.Glass.Recoil(0)>.12f?1.f:0.f):
        Pressed*(1.f-Field.RivetFX.Support().Finger);
    Finger=FMath::FInterpTo(Finger,Target,Dt,Target>0?47.f:24.f);
    // One short idle check per full Lens. Leave combat and all input timing
    // independent. Never interrupt casting, aimed fire or the two-pistol grip.
    const bool Charged=Style!=INDEX_NONE&&Field.Technique.Ready(Field);
    if(!Charged)SeenReady=false;
    bool Calm=Charged&&!SeenReady&&Ready&&!PairIsRight&&!Field.Firing&&Field.Fire<=0&&
        Field.SinceHit>1.45f&&Field.Hurt<=0&&Field.Aim<.04f&&Field.Slide<=0&&Field.Cast<=0&&
        Field.GetVelocity().SizeSquared()<64.&&Field.Kick<.04f&&!Field.Dead&&!Field.Clear;
    if(Calm)for(const auto& B:Field.Bots)
        if(B.HP>0&&FVector::DistSquared(B.Pos,Field.GetActorLocation())<1500.*1500.){Calm=false;break;}
    if(Calm)
    {
        Quiet+=Dt;
        Glance=FMath::SmoothStep(.91f,1.24f,Quiet)*(1.f-FMath::SmoothStep(1.97f,2.28f,Quiet));
        if(Quiet>=2.28f)SeenReady=true;
    }
    else
    {
        if(Glance>.8f)SeenReady=true;
        Quiet=0;
        Glance=Ready&&Field.Cast<=0&&!Field.Firing?FMath::Max(0.f,Glance-9.f*Dt):0.f;
    }
    Apply(Field,ReloadFraction,Presentation);
}
void FFluxHandRig::Apply(AField& Field, float T, float SpellRemaining)
{
    const FTransform Gun=Field.Weapon->GetRelativeTransform();
    const bool UseService=FluxHands::ServiceEnabled(Bound)||Lodestar::Handles(Bound)||Brassline::Handles(Bound)||AuroraBook::Handles(Bound)||Highwater::SharedRig(Bound);
    FTransform Support=FTransform::Identity;
    if(UseService&&Bound==2)Support.SetTranslation(FVector(Field.Service.Pump(),0,0));
    if(UseService&&Bound==4)Support=Field.Service.Fold();
    if(Bound==Brassline::Ratchet)Support.SetTranslation({Field.BrassView.Cradle,0,0});
    if(Bound==AuroraBook::Tapper)Support.SetTranslation({Field.AuroraView.Cradle,0,0});
    if(Bound==Lodestar::Chasm)Support.SetTranslation({Field.LodeView.Cradle,0,0});
    FluxHands::FPose Pose=FluxHands::Solve(Bound,Gun,Field.ReloadMag->GetRelativeTransform(),PairIsRight?0.f:T,SpellRemaining,Gesture,Field.VectorView.PumpTravel(),UseService,Support,
        Bound==1&&Field.ReloadMag->GetNumSections()>0,
        Field.Tune[6]>.5f&&!Gunplay::Classic()&&!FRivetAction::Classic()&&!StudioMotion::Legacy());
    // A lowered second pistol leaves the gloved casting hand free. The
    // mirrored palm holds its grip until the stow animation has taken it away.
    if(Style!=INDEX_NONE&&PairIsRight&&SpellRemaining>0.f&&Gesture!=Withdraw)
    {
        const float U=FMath::Clamp(1-SpellRemaining/.4f,0.f,1.f);
        const float Reach=FMath::SmoothStep(.08f,.26f,U)*(1-FMath::SmoothStep(.69f,.93f,U));
        const auto End=FluxHands::GestureEnd(Gesture);
        const float Lower=FMath::SmoothStep(0.f,.2f,1-U)*(1-FMath::SmoothStep(.80f,1.f,1-U));
        Pose.Slot=Lower<.42f?Pair:Reach<.5f?Withdraw:Gesture;
        if(Pose.Slot!=Pair)
        {
            // Keep a positive scale throughout the reflected-to-open swap.
            const FVector Low(27,-20,-32);
            Pose.Wrist=Gun.InverseTransformPosition(FMath::Lerp(Low,End.Wrist,double(Reach)));
            Pose.Rotation=Gun.GetRotation().Inverse()*FQuat::Slerp(FRotator(27,-8,28).Quaternion(),End.Rotation,Reach);
        }
    }
    const float Inspect=Style!=INDEX_NONE&&T<=0&&SpellRemaining<=0&&!PairIsRight?Glance:0.f;
    if(Inspect>0)
    {
        const double Q=Inspect;
        const FVector Lift=FMath::Lerp(Gun.TransformPosition(Pose.Wrist),FVector(51,-10.5,-6.4),Q)
            +FVector(-2,-7,-6)*FMath::Sin(PI*Q);
        Pose.Wrist=Gun.InverseTransformPosition(Lift);
        Pose.Rotation=FQuat::Slerp(Pose.Rotation,Gun.GetRotation().Inverse()*FRotator(-1,43,41).Quaternion(),Inspect);
        if(Inspect>.16f)Pose.Slot=Withdraw;
    }
    const bool Mirrored=PairIsRight&&Pose.Slot==Pair;
    if(Mirrored)
    {
        const auto Grip=Field.GlassView.Support();
        Pose.Wrist=Grip.GetLocation();
        Pose.Rotation=Grip.GetRotation();
    }
    if(Active!=Pose.Slot)
    {
        if(Active!=INDEX_NONE)Field.HandParts[Active]->SetVisibility(false);
        if(Active>=CastOpen&&Active<=Point)Field.HandParts[CastIndex+Active-CastOpen]->SetVisibility(false);
        Active=Pose.Slot;
        Field.HandParts[Active]->SetVisibility(Field.Weapon->IsVisible());
    }
    if(Style!=INDEX_NONE)AnimateGlove(Field,SpellRemaining);
    if(Premium&&Active>=CastOpen&&Active<=Point&&T<=0.f&&SpellRemaining>0.f)
    {
        Shuttle.Pose(Field,Active-CastOpen,Style,PairIsRight,SpellRemaining,Pose.Wrist,Pose.Rotation,
                     Field.HandParts[CastIndex+Active-CastOpen].Get());
    }
    else Shuttle.Hide();
    Field.HandParts[Active]->SetRelativeTransform(FTransform(Pose.Rotation,Pose.Wrist,FVector(1,Mirrored?-1:1,1)));
    Field.HandParts[Trigger]->SetRelativeRotation(FRotator(0,-10*Finger,0));
    if(Field.BrassView.Active())Field.BrassView.Pull(Field,Finger);
    if(Field.AuroraView.Active())Field.AuroraView.Pull(Field,Finger);
    if(Field.AfterstormView.Active())Field.AfterstormView.Pull(Field,Finger);
    // Camera pitch, gun kick, sprint and slide already drive the weapon.
    // Arm guides add elbow compression while the hands stay locked on the gun.
    const float Sprint=FMath::Clamp(Field.Carry,0.f,1.f);
    const float Duck=FMath::Clamp(Field.Slide/.35f,0.f,1.f);
    const double Raise=FMath::Sin(PI*Duck)*4.-2.25*Sprint;
    const double Tuck=2.*Sprint+1.5*Field.Aim;
    const auto& Pull=Field.RivetFX.Support();
    const FVector Guide=FMath::Lerp(FVector(6-Pull.SupportElbow,-25+Tuck-Pull.Settle,
        -42+Raise+.52*Pull.SupportElbow-Pull.Settle),FVector(32,-33,-13.3),double(Inspect));
    FluxHands::Sleeve(Field.HandParts[LeftSleeve].Get(),Gun,Pose.Wrist,Guide,41.f*Inspect);
    FluxHands::Sleeve(Field.HandParts[RightSleeve].Get(),Gun,FluxHands::FiringWrist(Bound),
        FVector(6-Pull.FireElbow,28-Tuck+.42*Pull.FireElbow,-42+Raise+.53*Pull.Settle));
    Trophy.Pose(Field,Bound,Active,T,SpellRemaining,Inspect);
}

#if !UE_BUILD_SHIPPING
void FFluxHandRig::DebugPose(AField& Field,float ReloadFraction,float CastRemaining,float Pull)
{
    if(Bound==INDEX_NONE)return;
    Finger=FMath::Clamp(Pull,0.f,1.f);
    if(CastRemaining>0 && Gesture==Withdraw)Cue(CastOpen);
    Apply(Field,FMath::Clamp(ReloadFraction,0.f,1.f),CastRemaining);
}
FFluxHandRig::FReport FFluxHandRig::DebugState(const AField& Field) const
{
    FReport Out;
    Out.PremiumActive=Premium;
    Out.Model=Bound;
    if(!Supports(Bound)||Active<Vertical||Active>=Count||Field.HandParts.Num()!=Capacity)return Out;
    Out.Style=Style;
    for(int32 J=0;J<Capacity;++J)
    {
        const auto& Part=Field.HandParts[J];
        if(Part&&Part->GetNumSections()>0){if(J<Count)++Out.Built;else ++Out.Extras;}
        if(!Part||Part->IsVisible()!=(Field.Weapon->IsVisible()&&Shown(J)))return Out;
        if(J==Meter){Out.MeterVisible=Part->IsVisible();Out.MeterAngle=Part->GetRelativeRotation().Yaw;}
        if(J>=CastIndex&&Part->IsVisible()){++Out.Fingers;Out.FingerAngle=Part->GetRelativeRotation().Yaw;}
        if(Part && Part->IsVisible())++Out.VisibleMeshes;
    }
    Out.LeftMesh=Asset(Active);
    Out.TriggerYaw=Field.HandParts[Trigger]->GetRelativeRotation().Yaw;
    const FVector Local=Field.HandParts[Active]->GetRelativeLocation();
    Out.Wrist=Field.Weapon->GetRelativeTransform().TransformPosition(Local);
    const FVector Contact=Field.ReloadMag->GetRelativeTransform().TransformPosition(FluxHands::Seat(Bound,FluxHands::ServiceEnabled(Bound),
        Bound==1&&Field.ReloadMag->GetNumSections()>0).Socket);
    Out.ContactError=FVector::Dist(Local,Contact);
    const int32 Extra=Style==INDEX_NONE?0:1+int32(Active>=CastOpen&&Active<=Point);
    Out.Valid=Out.Built==Count && Out.Extras==(Style==INDEX_NONE?0:Capacity-Count)&&
        Out.VisibleMeshes==(Field.Weapon->IsVisible()?5+Extra:0) &&
        Trim.IsValid() && Signal.IsValid() && !Out.Wrist.ContainsNaN();
    return Out;
}
#endif

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHighlineHandsTest,"Flux.Highline.Hands",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
    EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FHighlineHandsTest::RunTest(const FString& Parameters)
{
    using namespace FluxHands;
    TestFalse(TEXT("Negative model rejected"),Rig::Supports(-1));
    TestFalse(TEXT("End of table rejected"),Rig::Supports(int32(UE_ARRAY_COUNT(HandAnchors))));
    TSet<FString> Unique;
    for(int32 Slot=0;Slot<Rig::Capacity;++Slot)Unique.Add(Rig::Asset(Slot));
    TestEqual(TEXT("Every part has a distinct mesh"),Unique.Num(),int32(Rig::Capacity));
    for(int32 I=0;I<int32(UE_ARRAY_COUNT(HandAnchors));++I)
    {
        const FHandAnchor& A=HandAnchors[I];
        const FTransform Hip(FRotator(0,-4,0),FVector(38,16,-16));
        const FTransform Ads(FQuat::Identity,FVector(38,0,(I==5||I==9||I==13||I==20)?-18:-11));
        const FTransform Mag(FRotator(-18,9,-12),FVector(-6,3,-27));
        const FPose Rest=Solve(I,Ads,Mag,0,0,Rig::Withdraw);
        if(I>=2&&I<=4)
        {
            const FHandAnchor& ServiceSeat=Seat(I,true);
            const FVector Pivot(20,0,-1.5);
            for(int32 K=0;K<=10;++K)
            {
                const double Alpha=K*.1;
                const FQuat Joint=FRotator(I==4?6.*Alpha:0.,0.,0.).Quaternion();
                const FTransform Support(Joint,I==2?FVector(-8.8*Alpha,0,0):Pivot-Joint.RotateVector(Pivot));
                const auto Grip=Solve(I,Hip,Mag,0,0,Rig::Withdraw,0,true,Support);
                TestTrue(TEXT("Service wrist follows moving contact"),Grip.Slot==ServiceSeat.Grip&&
                    Grip.Wrist.Equals(Support.TransformPosition(ServiceSeat.Rest),.001)&&
                    Grip.Rotation.Equals(Joint*ServiceSeat.Rotation.Quaternion(),.001));
                const auto Locked=Solve(I,Hip,Mag,.43f,0,Rig::Withdraw,0,true,Support);
                TestTrue(TEXT("Gripper follows removable magazine independently"),Locked.Slot==ServiceSeat.Load&&
                    Locked.Wrist.Equals(Mag.TransformPosition(ServiceSeat.Socket),.001)&&
                    Locked.Rotation.Equals(Mag.GetRotation()*ServiceSeat.Offset.Quaternion(),.001));
            }
        }
        if(I==27)
        {
            const FPose Pulled=Solve(I,Ads,Mag,0,0,Rig::Withdraw,4.5f);
            TestTrue(TEXT("Pump follows slide"),Pulled.Wrist.Equals(A.Rest-FVector(4.5,0,0),.001));
            const FPose HeldMag=Solve(I,Ads,Mag,.3f,0,Rig::Withdraw,4.5f);
            TestTrue(TEXT("Magazine takes over from pump"),HeldMag.Wrist.Equals(Mag.TransformPosition(A.Socket),.001));
        }
        TestTrue(TEXT("Support wrist seated below the sight"),Rest.Slot==A.Grip &&
            Rest.Wrist.Equals(A.Rest,.001) && Ads.TransformPosition(Rest.Wrist).Z<-10);
        for(int32 Step=0;Step<=100;++Step)
        {
            const float T=Step/100.f;
            const FPose L=Solve(I,Hip,Mag,T,0,Rig::Withdraw);
            if(L.Wrist.ContainsNaN()||!L.Rotation.IsNormalized())
            {
                AddError(FString::Printf(TEXT("Non-finite pose for model %d at %d"),I,Step));
                return false;
            }
            if(I!=1 && I!=2 && Step>=16 && Step<=70 &&
               (L.Slot!=A.Load || !L.Wrist.Equals(Mag.TransformPosition(A.Socket),.001) ||
                !L.Rotation.Equals(Mag.GetRotation()*A.Offset.Quaternion(),.001)))
            {
                AddError(FString::Printf(TEXT("Lost magazine contact for model %d at %d"),I,Step));
                return false;
            }
        }
        TestTrue(TEXT("Reload releases grip to magazine before spell"),Solve(I,Hip,Mag,.4f,.2f,Rig::Point).Slot==A.Load);
        TestTrue(TEXT("Recovery reaches exact rest anchor"),Solve(I,Hip,Mag,1,0,Rig::Withdraw).Wrist.Equals(A.Rest,.001));
        for(auto Pose:{Rig::Cup,Rig::CastOpen,Rig::Point})
        {
            const FPose Held=Solve(I,Hip,Mag,0,.2f,Pose);
            TestTrue(TEXT("Cast wrist is camera-relative"),
                Held.Slot==Pose && Hip.TransformPosition(Held.Wrist).Equals(GestureEnd(Pose).Wrist,.001));
            TestTrue(TEXT("Transition uses partially open hand"),Solve(I,Hip,Mag,0,.36f,Pose).Slot==Rig::Withdraw);
        }
    }
    return true;
}
#endif
