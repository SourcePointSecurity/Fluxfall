#include "Field.h"
#include "SightlineVisual.h"
#include "SlipstreamMotion.h"
#include "BattalionMotion.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerController.h"

namespace SightlineVisual
{
namespace {
constexpr int CloseBudget=4, VisibleBudget=11;
constexpr float Close=855.f,Middle=2150.f;
bool Enabled(){
 static const bool Allowed=!FParse::Param(FCommandLine::Get(),TEXT("LegacyRigs"));
 return Allowed;
}
float Score(const FHostile& B,const FVector& Here,const FVector& Forward){
 const FVector Delta=B.At(85)-Here;
 const double D=Delta.Size();
 const float Facing=D>1.?float(Delta.Dot(Forward)/D):1.f;
 // Keep a locked silhouette near the crosshair in the detailed group.
 // Penalties only change rendering. The AI never consults this order.
 const float Outside=FMath::Clamp((.42f-Facing)*2.2f,0.f,1.f);
 const float Spacing=float(D)/FMath::Max(.7f,B.Scale)+480*Outside;
 return Spacing-(B.Wind>0?85.f:0.f)-(B.Sight.Tier==0?168.f:B.Sight.Tier==1?42.f:0.f);
}
}
bool Attach(AField& F,FHostile& B)
{
 if(B.Type<0||(B.Type>2&&!SlipstreamMotion::Supports(B.Type)&&!BattalionMotion::Supports(B.Type))||!Enabled())return false;
#if !UE_BUILD_SHIPPING
 static const bool LegacySlip=FParse::Param(FCommandLine::Get(),TEXT("LegacySlipstream"));
 if(LegacySlip&&SlipstreamMotion::Supports(B.Type))return false;
#endif
 static const bool OldBattalion=FParse::Param(FCommandLine::Get(),TEXT("LegacyBattalion"));
 if(OldBattalion&&BattalionMotion::Supports(B.Type))return false;
 int Near=0,Shown=0;
 for(const auto& Other:F.Bots){
  Near+=int(Other.Sight.Tier==0);
  Shown+=int(Other.Sight.Tier==0||Other.Sight.Tier==1);
 }
 B.Sight.Detail.Gain=FluxOutput::Signal(F.OutputCab.Applied.Flash);
 B.Sight.Detail.Select(uint32(F.Seed),B.Type,B.Phase,uint32(F.Left));
 const auto D=Score(B,F.GetActorLocation(),F.GetControlRotation().Vector());
 const int Tier=(D<Close&&Near<CloseBudget&&Shown<VisibleBudget)?0:(D<Middle&&Shown<VisibleBudget)?1:2;
 for(int T=Tier;T<=2;T++)if(Bind(B,T))return true;
 return false;
}
void Balance(AField& F,float Dt)
{
 if(!Enabled())return;
 F.LodTimer-=Dt;
 if(F.LodTimer>0)return;
 F.LodTimer=.088f;
 const FVector View=F.GetActorLocation(),Forward=F.GetControlRotation().Vector();
 struct FCandidate {int32 Index;float Metric;};
 TArray<FCandidate,TInlineAllocator<20>> Ranking;
 int Near=0,Shown=0;
 for(int I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(B.Sight.Tier==INDEX_NONE||!IsValid(B.Actor))continue;
  Ranking.Add({I,Score(B,View,Forward)});
  Near+=int(B.Sight.Tier==0);Shown+=int(B.Sight.Tier<2);
 }
 Ranking.Sort([](const FCandidate& A,const FCandidate& B){
  return A.Metric==B.Metric?A.Index<B.Index:A.Metric<B.Metric;
 });
 const auto Desired=[&](int I){
  const auto& B=F.Bots[Ranking[I].Index];
  const auto D=Ranking[I].Metric;
  if(I<CloseBudget&&D<Close)return 0;
  if(I<VisibleBudget&&D<Middle+(B.Sight.Tier==1?180.f:0.f))return 1;
  return 2;
 };
 // Rebuild at most one actor per pass. If a slot is full the farthest
 // downgrade happens first. The limiter includes the transitional frame.
 for(int I=0;I<Ranking.Num();++I){
  auto& B=F.Bots[Ranking[I].Index];const int Goal=Desired(I);
  if(Goal>=B.Sight.Tier||(Goal==0&&Near>=CloseBudget)||(B.Sight.Tier==2&&Shown>=VisibleBudget))continue;
  if(Retier(B,Goal)){F.LodTimer=.054f;return;}
 }
 for(int I=Ranking.Num()-1;I>=0;--I){
  auto& B=F.Bots[Ranking[I].Index];const int Goal=Desired(I);
  if(Goal>B.Sight.Tier&&Retier(B,Goal)){F.LodTimer=.054f;return;}
 }
}
}
