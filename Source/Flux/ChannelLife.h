#pragma once
#include "CoreMinimal.h"
class AActor;
class AField;
namespace Breakshore { struct FSite; }
namespace ChannelLife
{
struct FFlock;
TSharedPtr<FFlock> Build(AActor* Along,const Breakshore::FSite& Sites);
void Gather(const TSharedPtr<FFlock>& Flock,const Breakshore::FSite& Sites,const AField& F,double Time);
void Scatter(const TSharedPtr<FFlock>& Flock,int Channel);
#if !UE_BUILD_SHIPPING
bool Observe(const TSharedPtr<FFlock>& Flock,int Channel,FVector& Target);
bool Review(const TSharedPtr<FFlock>& Flock,int Channel,bool Quiet,int& Faces,int& Movements,double& Worst);
#endif
}
