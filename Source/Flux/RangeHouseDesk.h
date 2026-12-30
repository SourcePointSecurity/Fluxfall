#pragma once
#include "TitleActions.h"

namespace RangeDesk
{
using FluxTitle::FRect;
// One reference grid for pointer hit testing and the 16:9 phone-safe canvas.
constexpr FRect Lane(int I){return {70,125+46.f*I,267,42};}
constexpr FRect Distance(int I){return {908+102.f*I,137,97,42};}
constexpr FRect Model(int I){return {365+54.f*I+(I>=2?300.f:0.f),137,49,42};}
constexpr FRect Variant(int I){return {365+54.f*I,188,49,34};}
constexpr FRect Leave{906,46,304,43};
constexpr FRect Garden{70,540,267,28};
 constexpr FRect Wings{365,542,845,26};
constexpr FRect ClassLab{673,46,216,43};
constexpr FRect LabArrow(int Row,int Side){return {75+455.f*Side,148+79.f*Row,49,69};}
constexpr FRect Plot(int Row,int Side){return {80+453.f*Side,178+88.f*Row,52,68};}
constexpr FRect Begin{70,573,307,54},Switch{388,573,262,54},Again{661,573,261,54},Resume{933,573,277,54};
constexpr bool Inside(const FluxTitle::FPointer& P,FRect R){return P.X>=R.X&&P.X<R.X+R.W&&P.Y>=R.Y&&P.Y<R.Y+R.H;}
inline bool Hit(const FluxTitle::FPointer& P,FRect R){return P.Pressed&&Inside(P,R);}
}
