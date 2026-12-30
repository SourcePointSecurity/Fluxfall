#include "FluxGlass.h"
#include "Progress.h"

namespace FluxGlass
{
int Selected(const UFluxSave& P,int Gun){return P.Bench.Part(Gun,BenchRules::Optic);}
int Pattern(const UFluxSave& P,int Gun){return P.Bench.Part(Gun,BenchRules::Reticle);}
int Color(const UFluxSave& P,int Gun){return P.Bench.Part(Gun,BenchRules::Tint);}
#if !UE_BUILD_SHIPPING
bool TrialFit(UFluxSave& P,int Gun,int Optic,int ReticleId,int TintId)
{
 if(!BenchRules::Valid(BenchRules::Optic,Optic)||!BenchRules::Valid(BenchRules::Reticle,ReticleId)||
    !BenchRules::Valid(BenchRules::Tint,TintId)||!P.Owned.Contains(Gun))return false;
 P.Bench.Range();
 int64 Code=BenchRules::Set(0,BenchRules::Optic,Optic);
 Code=BenchRules::Set(Code,BenchRules::Reticle,ReticleId);
 Code=BenchRules::Set(Code,BenchRules::Tint,TintId);
 return P.Bench.Fit(P,Gun,Code);
}
#endif
}
