#pragma once

// IDs and unlock levels are append-only. The first four blueprints teach the
// four mechanical trims in every family. Their late variants keep those trims.
namespace AfterstormBook
{
constexpr int First=448, Models=4, Variants=8, End=First+Models*Variants;
constexpr int Mainspring=53, Turnstile=54, Crosstie=55, Palisade=56;
constexpr bool Handles(int Model){return Model>=Mainspring&&Model<=Palisade;}
constexpr bool Gun(int Id){return Id>=First&&Id<End;}
constexpr int Family(int Id){return Gun(Id)?(Id-First)/Variants:-1;}
constexpr int Variant(int Id){return Gun(Id)?(Id-First)%Variants:-1;}
constexpr int Tune(int Id){return Gun(Id)?Variant(Id)%4:-1;}
constexpr int ModelFor(int Id){return Gun(Id)?Mainspring+Family(Id):-1;}
constexpr float Zoom(int M){return M==Mainspring?20.f:M==Turnstile?29.f:M==Crosstie?46.f:M==Palisade?21.f:0.f;}

#if defined(TEXT)
inline const TCHAR* FamilyName(int M)
{
 return M==Mainspring?TEXT("Mainspring"):M==Turnstile?TEXT("Turnstile"):M==Crosstie?TEXT("Crosstie"):M==Palisade?TEXT("Palisade"):TEXT("");
}
inline const TCHAR* Style(int Id)
{
 static const TCHAR* Names[]={
  TEXT("Freewheel"),TEXT("Rateline"),TEXT("Clutch"),TEXT("Slipstream"),
  TEXT("Hot six"),TEXT("Outdraw"),TEXT("Counterweight"),TEXT("Last word"),
  TEXT("Full rail"),TEXT("Line drive"),TEXT("Cold bore"),TEXT("Dead straight"),
  TEXT("Barrage"),TEXT("Keel"),TEXT("Flare"),TEXT("Fold")
 };
 return Gun(Id)?Names[4*Family(Id)+Tune(Id)]:TEXT("");
}
inline const TCHAR* Effect(int Id)
{
 static const TCHAR* Help[]={
  TEXT("Strafe to wind up. Holds charge longer."),
  TEXT("Strafe to wind up. Faster at full charge."),
  TEXT("Strafe to wind up. Charges faster."),
  TEXT("Strafe to wind up. Tighter at full charge."),
  TEXT("Fan from hip or aim. Stronger sixth shot."),
  TEXT("Fan faster from hip. Aim for precision."),
  TEXT("Fan from hip. More damage when aimed."),
  TEXT("Fan or aim. Last round is always charged."),
  TEXT("Pierce a line of three with less falloff."),
  TEXT("Pierce a line of three. Quicker cycling."),
  TEXT("Pierce a line. Stronger on a full mag."),
  TEXT("Pierce a line. Perfect center when aimed."),
  TEXT("Wide fan or aimed column. Denser center."),
  TEXT("Aim to tighten the vertical column."),
  TEXT("Spread wider for stronger hip volleys."),
  TEXT("Aim or release to prime the next volley.")
 };
 return Gun(Id)?Help[4*Family(Id)+Tune(Id)]:TEXT("");
}
#endif
}
