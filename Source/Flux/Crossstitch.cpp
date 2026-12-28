#include "Crossstitch.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Type.h"

namespace StitchScene
{
 static bool Live(const AField& F){
  return F.Trek.Mode(F)&&F.Ready&&!F.Menu&&!F.Clear&&!F.Dead&&F.HP>0;
 }
 static bool Free(AField& F,const FVector& Start,const FVector& End){
  if(Start.ContainsNaN()||End.ContainsNaN())return false;
  const FVector Gap=End-Start;
  const double Dist=Gap.Size();
  if(Dist<.01)return true;
  if(F.Squad.PanelHit(Start,Gap/Dist,float(Dist))>=0)return false;
  return !F.GetWorld()->LineTraceTestByChannel(Start,End,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F));
 }
 static void Pin(AField& F,const FVector& At,bool Seal,float Life){
  const FVector Z(0,0,10);
  const FVector Side=(F.Eye->GetRightVector())*6.;
  if(Seal){
   F.TraceLight(At-Z,At+Side,1,1.65f,Life);
   F.TraceLight(At-Z,At-Side,1,1.65f,Life);
  }
  F.TraceLight(At+Z,At+Side,1,1.65f,Life);
  F.TraceLight(At+Z,At-Side,1,1.65f,Life);
 }
}

void FThreadField::Hit(AField& F,FHostile& Target,int Id,uint32 Trigger)
{
 if(!StitchScene::Live(F)||Time.Lock>0||Target.HP<=0||!IsValid(Target.Actor)||
    !Trigger||Trigger!=F.Prism.Session||F.P->Equipped!=Id||Target.StitchProtected)return;
 // Closed paired boss bars do not count as real openings.
 if(Target.Boss()&&F.Summit.Pair.Active())return;
 if(Target.CrownFight&&SummitCombat::Limit(Target,1.f)<=0)return;
 const int Rank=F.P->PrecisionRank(Id);
 if(!Crossstitch::Tier(Rank))return;
 // A line hangs at chest height. A head visible over low cover can still
 // earn Precision progress but cannot thread the panel beneath it.
 const FVector End=Target.At(108);
 const FVector Eye=F.Eye->GetComponentLocation();
 if(!StitchScene::Free(F,Eye,End))return;
 if(Gun!=Id||Session!=Trigger)Time.ClearMark();
 const bool Same=First.Get()==Target.Actor;
 const bool Connect=Time.Primed>0&&!Same&&Crossstitch::Fits(A,End)&&
  StitchScene::Free(F,Eye,A)&&StitchScene::Free(F,A,End);
 const auto Reply=Time.Strike(Rank,Same,Connect);
 if(Reply==Crossstitch::EReply::Ignore)return;
 Gun=Id;Session=Trigger;
 if(Reply!=Crossstitch::EReply::Form){
  First=Target.Actor;A=End;
  if(Reply==Crossstitch::EReply::Prime){
   Paint=0;Feedback=Introduced?0:1.4f;
   if(!Introduced){Introduced=true;FluxSoundAtGain(F.GetWorld(),725,.22f);}
  }
  return;
 }
 First.Reset();B=End;Paint=0;Feedback=Explained?0:1.35f;Explained=true;
 for(auto& Entry:Slowed)Entry.Reset();
 FluxWorldSound(F.GetWorld(),722,(A+B)*.5,.49f);
#if !UE_BUILD_SHIPPING
 ++Lines;
#endif
}

void FThreadField::Tick(AField& F,float Dt)
{
 if(!StitchScene::Live(F)||!(Dt>0))return;
 Time.Step(Dt);
 Feedback=FMath::Max(0.f,Feedback-Dt);
 Quiet=FMath::Max(0.f,Quiet-Dt);
 if(Time.Primed>0&&(F.P->Equipped!=Gun||Session!=F.Prism.Session))Time.ClearMark();
 if(Time.Field>0&&!StitchScene::Free(F,A,B))Time.Trim();
 if(Time.Field<=0&&Time.Primed<=0)return;
 Paint-=Dt;
 if(Paint>0)return;
 const bool Line=Time.Field>0;
 Paint=Line?.095f:.19f;
 const float Life=Paint+.035f;
 // Real depth-tested strips. No actor outline, offscreen direction or
 // tracking of a creature after it leaves the originally hit position.
 if(!Line&&!StitchScene::Free(F,F.Eye->GetComponentLocation(),A))return;
 StitchScene::Pin(F,A,Line,Life);
 if(!Line)return;
 StitchScene::Pin(F,B,true,Life);
 F.TraceLight(A,B,1,1.3f,Life);
 const FVector Span=B-A;
 const FVector Head=A+Span*double(1.f-Time.Field/Crossstitch::Live);
 F.TraceLight(Head,Head+Span*FMath::Min(.067,double(Time.Field/Crossstitch::Live)),5,2.25f,Life);
 if(Time.Guard)StitchScene::Pin(F,(A+B)*.5,true,Life);
}

float FThreadField::Pace(AField& F,const FHostile& Target,float Factor)
{
 if(!Time.Tagged&&Time.Field<=0)return Factor;
 if(!StitchScene::Live(F)||!Crossstitch::Allowed(Target.Boss(),Target.Patrol.Kind,Target.StitchProtected)||
    Target.HP<=0||!IsValid(Target.Actor))return Factor;
 for(int I=0;I<Time.Tagged;++I)if(Slowed[I].Get()==Target.Actor)
  return Time.Hold[I]>0?FMath::Min(Factor,Crossstitch::Speed):Factor;
 if(Time.Field<=0||Time.Tagged>=Crossstitch::Limit||Factor<=Crossstitch::Speed)return Factor;
 const FVector Point=Target.At(108);
 FVector Foot;
 if(!Crossstitch::Touch(A,B,Point,Foot)||!StitchScene::Free(F,Point,Foot))return Factor;
 const int Slot=Time.TouchSlot();
 if(Slot<0)return Factor;
 Slowed[Slot]=Target.Actor;
 if(Quiet<=0){FluxWorldSound(F.GetWorld(),724,Point,.30f);Quiet=.32f;}
 F.TraceLight(Point,Foot,5,2,.16f);
 StitchScene::Pin(F,Point-FVector(0,0,50),false,.20f);
 return Crossstitch::Speed;
}

bool FThreadField::Intercept(AField& F,const FVolley& Round,FVector End,FVector Player)
{
 if(!Time.Guard||Round.StitchProtected||!StitchScene::Live(F)||
    ((End-Round.Pos)|(Player-Round.Pos))<=0)return false;
 FVector Impact,Nearest;
 if(!Crossstitch::Intersects(A,B,Round.Pos,End,Impact,Nearest)||
    !StitchScene::Free(F,Impact,Nearest)||!Time.Cut())return false;
 F.Burst(Impact,5,true);
 FluxWorldSound(F.GetWorld(),723,Impact,.45f);
#if !UE_BUILD_SHIPPING
 ++Cuts;
#endif
 return true;
}

void FThreadField::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,bool Compact)const
{
 const bool Mark=Time.Primed>0,Line=Time.Field>0;
 if((!Mark&&!Line&&Time.Lock<=0)||!StitchScene::Live(F))return;
 if(!Mark&&!Line&&F.P->Equipped!=Gun)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float C=Canvas.SizeX*.5f,M=Canvas.SizeY*.5f;
 const bool Aim=F.Aim>.35f;
 const float X=C-47*U,Y=M+19*U;
 const FLinearColor Dark(.006f,.016f,.024f,.87f),Lit(.31f,1.f,.83f,Aim?.73f:1.f),
  Gold(1.f,.74f,.34f,Aim?.73f:1.f),Dim(.61f,.78f,.84f,.63f);
 auto Ink=[&](float SX,float SY,float EX,float EY,FLinearColor Color){
  HUD.DrawLine(X+SX*U,Y+SY*U,X+EX*U,Y+EY*U,Dark,3.4f*U);
  HUD.DrawLine(X+SX*U,Y+SY*U,X+EX*U,Y+EY*U,Color,1.55f*U);
 };
 if(Mark||Line){
  for(int I=0;I<(Line?2:1);++I){
   const float D=-12.f*I;
   Ink(D-4,0,D,-4,Lit);Ink(D,-4,D+4,0,Lit);
   if(Line){Ink(D-4,0,D,4,Lit);Ink(D,4,D+4,0,Lit);}
  }
  if(Line&&Time.Guard)Ink(-6,-4,-6,4,Gold);
 }
 const float Part=Mark?Time.Primed/Crossstitch::Span:Line?Time.Field/Crossstitch::Live:1-Time.Lock/Crossstitch::Recovery;
 Ink(-16,8,-16+20*Part,8,Mark?Lit:Line?Gold:Dim);
 // Reward pins use the same upper sight lane. Restrict coaching copy
 // to the first ordinary room link. The two geometric indicators persist.
 if(Compact||Aim||Feedback<=0||(!Mark&&!Line)||F.Hurt>0||F.HasBoss||
    F.Dungeon.Active()||F.Lantern.Active()||F.Opera.Active()||F.Estuary.Active()||
    F.Passage.Active()||F.Vigil.Active)return;
 const TCHAR* Tip=Mark?TEXT("Crit a second foe   /   2–13 m"):Time.Guard?TEXT("Crossstitch   /   Slow + bolt guard"):TEXT("Crossstitch   /   Slow");
 HUD.DrawRect(Dark,C-129*U,M-83*U,258*U,23*U);
 FluxText(&Canvas,Tip,C,M-80*U,15*U,Lit,true);
}
