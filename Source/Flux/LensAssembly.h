#pragma once

namespace FluxGlass
{
// Each optional optic is one authored file. The final group of triangles
// belongs to the captive power indicator and is animated independently.
struct FAssembly
{
 int Total,Fixed;
 double Travel;
};
inline constexpr FAssembly Assemblies[]={
#include "LensParts.inl"
};
constexpr bool WellFormed(const FAssembly& A)
{
 return A.Fixed>0&&A.Total>A.Fixed&&A.Total<10000&&A.Total-A.Fixed<=150&&
   A.Travel>=-30.&&A.Travel<=2.&&A.Travel!=0.;
}
static_assert([](){for(const auto& A:Assemblies)if(!WellFormed(A))return false;return true;}());
}
