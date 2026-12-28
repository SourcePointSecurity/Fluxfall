#pragma once
#include <cmath>

namespace Sunforge
{
constexpr float Sat(float X){return X<=0?0:X>=1?1:X;}
constexpr float Smooth(float T){const float A=Sat(T);return A*A*(3-2*A);}
// Unit step projected travel under linear air resistance. The same analytic
// expression is sampled at head and tail times, independent of frame rate.
inline float Travel(float T,float Resistance){return (1.f-std::exp(-T*Resistance))/Resistance;}
struct FEmber
{
 float Forward,Height,Opacity;
};
inline FEmber Flight(float T,float Duration,float Side,float Lift,float Size)
{
 const float S=Sat(T/Duration),Time=S*Duration;
 const float D=Travel(Time,1.95f);
 const float X=Side*Size*D;
 const float Z=Size*(Lift*D-3.95f*(Time-D)/1.95f);
 return {X,Z>0?Z:0,(1-Smooth((S-.47f)/.53f))*Smooth(Z/(Size*.13f))};
}
constexpr float Envelope(float T){return Smooth(T*8.f)*(1-Smooth((T-.24f)/.76f));}
constexpr float Spark(float T){return (1-Smooth(T))*(1-.33f*Smooth(T*3));}
constexpr float Soft(float Flash){return Flash<=0?0:.16f+.84f*Sat(Flash*.01f);}
constexpr float Width(float R){return R<18?18:R>205?205:R;}
inline float Shoulder(float F){return std::sin(3.14159265f*Sat(F));}
}
