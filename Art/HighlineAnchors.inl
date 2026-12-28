// Weapon-local wrists. Load wrist is magazine-local for models with magazines.
struct FHandAnchor { const TCHAR* Grip; FVector Rest; FRotator Rotation; const TCHAR* Load; FVector Socket; FRotator Offset; };
static const FHandAnchor HandAnchors[] = {
 {TEXT("hand_vertical"),FVector(15.4,-5.22,-6.14),FRotator(-2,0,0),TEXT("hand_load"),FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 0 rifle
 {TEXT("hand_pair"),FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(1,-5.4,-16.8),FRotator(-24,3,0)}, // 1 pistol
 {TEXT("hand_cradle"),FVector(32,-9.2,-5.04),FRotator(1,0,0),TEXT("hand_load"),FVector(7,-5.6,-9.4),FRotator(7,0,0)}, // 2 shotgun
 {TEXT("hand_cradle"),FVector(28,-9.06,-4.5),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(12.0,-12.53,-15.17),FRotator(0.0,0.0,0.0)}, // 3 lmg
 {TEXT("hand_vertical"),FVector(15.4,-5.22,-6.14),FRotator(-2,0,0),TEXT("hand_load"),FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 4 smg
 {TEXT("hand_cradle"),FVector(33,-9.2,-4.31),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(8.421,-4.945,-11.815),FRotator(0.0,0.0,0.0)}, // 5 sniper
 {TEXT("hand_cradle"),FVector(27,-9.2,-4.31),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(10.187,-4.945,-12.871),FRotator(0.0,0.0,0.0)}, // 6 ak
 {TEXT("hand_pair"),FVector(-5.88,-7.18,-7.93),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(2.8,-6.503,1.6),FRotator(0.0,0.0,0.0)}, // 7 revolver
 {TEXT("hand_cradle"),FVector(32,-9.2,-5.45),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(14.0,-12.33,-15.17),FRotator(0.0,0.0,0.0)}, // 8 scatter
 {TEXT("hand_cradle"),FVector(33,-9.2,-5.31),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(8.312,-5.275,-12.143),FRotator(0.0,0.0,0.0)}, // 9 coil
 {TEXT("hand_cradle"),FVector(28,-8.65,-8.86),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(11.0,-15.67,-17.87),FRotator(0.0,0.0,0.0)}, // 10 rotary
 {TEXT("hand_vertical"),FVector(15.43,-5.03,-6.12),FRotator(-2,0,0),TEXT("hand_load"),FVector(6.094,-5.275,-13.05),FRotator(0.0,0.0,0.0)}, // 11 vector
 {TEXT("hand_vertical"),FVector(15.32,-5.23,-6.14),FRotator(-4,0,0),TEXT("hand_load"),FVector(8.666,-5.275,-12.501),FRotator(0.0,0.0,0.0)}, // 12 pulse
 {TEXT("hand_cradle"),FVector(33,-8.31,-5.48),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(5.62,-5.865,-9.42),FRotator(0.0,0.0,0.0)}, // 13 lance
 {TEXT("hand_cradle"),FVector(32,-8.7,-5.37),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(12.0,-12.13,-15.54),FRotator(0.0,0.0,0.0)}, // 14 hammer
 {TEXT("hand_vertical"),FVector(15.72,-5.43,-7.48),FRotator(-1,0,0),TEXT("hand_load"),FVector(10.661,-4.985,-15.744),FRotator(0.0,0.0,0.0)}, // 15 fang
 {TEXT("hand_cradle"),FVector(28,-9.77,-7.27),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(12.0,-14.75,-17.37),FRotator(0.0,0.0,0.0)}, // 16 cannon
 {TEXT("hand_vertical"),FVector(15.21,-5.25,-6.36),FRotator(-3,0,0),TEXT("hand_load"),FVector(6.38,-6.3,-9.67),FRotator(0.0,0.0,0.0)}, // 17 prism
 {TEXT("hand_vertical"),FVector(15.72,-5.43,-7.48),FRotator(-1,0,0),TEXT("hand_load"),FVector(6.99,-5.63,-11.37),FRotator(0.0,0.0,0.0)}, // 18 vortex
 {TEXT("hand_cradle"),FVector(32,-8.88,-6.92),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(10.0,-12.015,-17.935),FRotator(0.0,0.0,0.0)}, // 19 breaker
 {TEXT("hand_cradle"),FVector(33,-9.1,-3.73),FRotator(0.0,0.0,0.0),TEXT("hand_load"),FVector(6.62,-6.125,-9.42),FRotator(0.0,0.0,0.0)}, // 20 needle
 {TEXT("hand_cradle"),FVector(27.11,-9.62,-10.12),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(10.0,-16.71,-18.14),FRotator(0.0,0.0,0.0)}, // 21 cyclone
 {TEXT("hand_vertical"),FVector(15.74,-5.25,-6.93),FRotator(-1,0,0),TEXT("hand_load"),FVector(-18.804,-6.227,-13.626),FRotator(0.0,0.0,0.0)}, // 22 bullpup
 {TEXT("hand_cradle"),FVector(32,-8.6,-6.22),FRotator(-2,0,0),TEXT("hand_box"),FVector(12.0,-11.902,-18.205),FRotator(0.0,0.0,0.0)}, // 23 breach
 {TEXT("hand_vertical"),FVector(15.74,-5.25,-6.93),FRotator(-1,0,0),TEXT("hand_load"),FVector(6.115,-6.62,-10.985),FRotator(0.0,0.0,0.0)}, // 24 ion
 {TEXT("hand_cradle"),FVector(28,-9.11,-4.54),FRotator(0.0,0.0,0.0),TEXT("hand_box"),FVector(13.0,-11.212,-18.615),FRotator(0.0,0.0,0.0)}, // 25 harpoon
};
static_assert(UE_ARRAY_COUNT(HandAnchors)==26);
