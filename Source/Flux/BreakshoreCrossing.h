#pragma once
// Fresh profiles only. The probe uses the ordinary campaign selector and
// the game checks the resulting map, host and title after sector creation.
namespace BreakshoreCrossing
{
struct FPairing {int Rival,Seed,Plan,Host,Coast;};
inline constexpr int Wave=8;
inline constexpr FPairing Pairs[]={
    {36,215,35,5,0}, {37,189,14,6,0}, {38,153,21,11,0},
    {39,1549,420,12,1}, {40,18163,354,13,2}, {41,10480,358,14,3}
};
inline constexpr int Duels=int(sizeof(Pairs)/sizeof(Pairs[0]));
}
