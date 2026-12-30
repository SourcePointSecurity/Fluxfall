#include "Crownfall.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"

namespace FluxContact {
 bool Path(AField*,FVector,FVector);
 bool GroundPath(AField*,FVector,FVector);
}

namespace Crownfall
{
namespace Policy
{
 bool Playable(const AField& F){
  return F.P&&F.Trek.Mode(F)&&F.HasBoss&&!F.Story&&!F.P->Bench.Loan&&!F.Foundry.Heat.Work()&&
   !F.IsleRun.Active()&&FBossPact::Eligible(F)&&!F.Trek.Pending&&F.Trek.Room==F.P->Wave&&
   F.BossType==F.Trek.Boss(F.P->TrekLane);
 }
 // Pick a route with standing clearance in the CURRENT layout. A guide
 // cannot direct a player into the wall of an older, preserved district.
 bool Exit(AField& F,FVector Origin,FVector Heading){
  const auto Feet=F.Nav.OnFloor(Origin);
  if(!F.Nav.Walkable(Feet))return false;
  FVector Last=Feet;
  const auto Head=FVector(0,0,100);
  FCollisionQueryParams Q(NAME_None,false,&F);
  for(int I=1;I<=4;++I){
   const auto P=F.Nav.OnFloor(Origin+Heading*(I*62.5));
   if(!F.Nav.Walkable(P)||FMath::Abs(Last.Z-P.Z)>38.||
     F.GetWorld()->SweepTestByChannel(Last+Head,P+Head,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeCapsule(39.f,88.f),Q))
     return false;
   FHitResult Ground;
   if(!F.GetWorld()->LineTraceSingleByChannel(Ground,P+Head,P-FVector(0,0,30),ECC_Visibility,Q)||
      Ground.bStartPenetrating||Ground.ImpactNormal.Z<.67||FMath::Abs(Ground.ImpactPoint.Z-P.Z)>26.)return false;
   Last=P;
  }
  return true;
 }
}

FString Settle(UFluxSave& P,int Z,const FScore& Score,bool FullClear,bool Live)
{
 if(!Live||!FullClear||P.ReadOnly()||P.Bench.Loan||!P.Attire.Ready()||!Redeem(P,Z)||
    P.Level<1||Score.Live||Score.Act<0||Score.Act>2||Score.Won<0||Score.Won>Score.Act||
    Score.Cuts<0||Score.Cuts>Score.Won||P.Astral.Stars<0||P.Astral.Stars>0xffffff)return {};
 const FPrize Pay=Reward(P.Level,P.Astral.Stars,Z,Score);
 const int Id=Pay.Id,Max=FluxAttire::XP[FluxAttire::MaxLevel-1];
 auto& A=P.Attire;
 if(!FluxAttire::Ring(Id)||A.Stock[Id]>FluxAttire::Tiers||
    A.Experience(Id)<0||A.Experience(Id)>Max)return {};
 // This is additional gear. Never roll the normal drop stream, change
 // the worn ring, discard its dye or respend a single skill point.
 const int Before=P.Alloy,Mk=FMath::Max(A.Tier(Id),Pay.Tier),XP=FMath::Min(Pay.XP,Max-A.Experience(Id));
 P.Astral.Paid=P.TrekHall;
 P.Astral.Stars=Pay.Book;
 A.Stock[Id]=uint8(Mk+1);
 A.Earned[Id]+=XP;
 A.Update();
 P.GrantAlloy(Pay.Alloy);
 const FString Gain=XP?FString::Printf(TEXT("+%d XP"),XP):FString(TEXT("MAX XP"));
 return FString::Printf(TEXT("%s %s  /  %s  +%d Alloy  /  Court %d of 5"),
   ANSI_TO_TCHAR(FluxAttire::Grade[Mk]),ANSI_TO_TCHAR(FluxAttire::BandNames[FluxAttire::CutOf(Id)]),
   *Gain,P.Alloy-Before,Pay.After);
}

void FRun::Enter(AField& F)
{
 Reset();
 if(!Policy::Playable(F))return;
 Zone=Here(*F.P);
 if(!Active())return;
 Grade=Rank(F.P->Astral.Stars,Zone);
 if(!DrawSites(F)){Reset();return;}
 ViewUntil=F.Age+5.f;
}

void FRun::Visit(AField& F,float Dt)
{
 if(!Active()||Defeated||!F.P||Dt<=0||!F.Ready||F.Wait>0||F.HP<=0||F.Clear||F.Dead||F.Menu||
    F.Chart||F.Practice||F.Proof.Active||F.P->Bench.Loan||F.IsleRun.Active()||F.Vigil.Active)return;
 Wander(F,Dt);
 if(!Score.Open()){Near=-1;Dwell=0;return;}
 const auto HerePos=F.GetActorLocation();
 int G=-1;
 for(int I=0;I<Stations;++I){
  if(FMath::Abs(HerePos.Z-98.-Site[I].Z)<54.&&FVector::DistSquared2D(HerePos,Site[I])<=Reach[I]*Reach[I]){
   G=I;break;
  }
 }
 if(F.GetVelocity().SizeSquared2D()>148.*148.)G=-1;
 if(G<0||G!=Near){Dwell=0;Near=G;}
 if(G<0)return;
 if(Dwell<=0&&!FluxContact::Path(&F,HerePos,Site[G]+FVector(0,0,87)))return;
 Dwell+=FMath::Min(Dt,.1f);
 if(Dwell<.30f)return;
 if(Score.Touch(G))Attune(F,G);
}

void FRun::Attune(AField& F,int G)
{
 Near=-1;Dwell=0;ViewUntil=F.Age+4.1f;
 if(G==Salvo){
  const int Magazine=F.P->Magazine();
  const int Gain=(Magazine*Rounds(Grade)+99)/100;
  F.Ammo=FMath::Min(Magazine,F.Ammo+Gain);
  F.Mags.Add(F.P->Equipped,F.Ammo);
 }else if(G==Arc){
  F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+Energy(Grade));
  for(const int I:{0,1}){
   const int School=F.P->SpellSlot(I);
   if(School>=0&&School<UFluxSave::SchoolCount){
    auto& Cool=F.Magic.Cooldown[School];
    Cool=FMath::Max(0.f,Cool-Refresh(Grade));
   }
  }
 }else if(G==Lance){
  F.DashCD=FMath::Max(0.f,F.DashCD-Refresh(Grade));
  F.HP=FMath::Min(F.P->MaxHP(),F.HP+F.P->MaxHP()*Lift(Grade));
 }
 FluxWorldSound(F.GetWorld(),Audio(Zone,1),Site[G]+FVector(0,0,87),.47f,2000.f);
 Display(F);
}

float FRun::Scale(const AField& F,const FHostile& B,bool Critical)const
{
 if(!Awake||Defeated||F.BossPact.Target.Get()!=B.Actor||B.Type!=F.BossType)return 1.f;
 const int Pick=Score.Selected();
 if(Pick==Salvo&&Critical)return 1.f+Lift(Grade);
 if(Pick==Lance&&F.Blades.Applying)return 1.f+2.f*Lift(Grade);
 return 1.f;
}

void FRun::Cast(AField& F)
{
 // FStronghold::Spell is called once per paid spell. Refunding class
 // readiness changes no other school, mana cost, rank or bonus trigger.
 if(!Awake||Defeated||Score.Selected()!=Arc||F.Age<LastPermitted||!F.BossPact.Target.IsValid())return;
 LastPermitted=F.Age+1.f;
 F.HeroCD=FMath::Max(0.f,F.HeroCD-Refresh(Grade));
}

void FRun::Begin(AField& F,FHostile& B,FVector Axis)
{
 if(!Awake||Defeated||!Score.Begin())return;
 EscapeReady=false;
 const int Act=Score.Act;
 // Keep the center, radii, release deadlines, miss handling and counter
 // counts of the Warden's normal warning. Only outer circles move.
 constexpr double Tilt[Zones][2]={{90,-90},{-62,118},{132,0},{-90,74},{0,180},{35,-120}};
 const FVector Base=Axis.RotateAngleAxis(Tilt[Zone][Act],FVector::UpVector);
 const FVector Pos=F.GetActorLocation();Origin=Pos;
 for(int Angle:{0,45,-45,90,-90,135,-135,180}){
  const FVector Choice=Base.RotateAngleAxis(double(Angle),FVector::UpVector);
  if(!Policy::Exit(F,Pos,Choice))continue;
  Escape=Choice;EscapeReady=true;break;
 }
 Display(F);
 Animate(F,B,0.f);
 const auto At=B.AstralLens.IsValid()?B.AstralLens->GetComponentLocation():B.At(145);
 Voice=FluxWorldSound(F.GetWorld(),Audio(Zone,2+Act),At,.54f,4900.f);
}

FVector FRun::Offset(FVector Axis,int Lane)const
{
 if(!EscapeReady||!Score.Live||!Awake)return Axis*BossPact::Offset(Lane);
 const FCell Point=Cell(Zone,Score.Act,Lane);
 return FVector::CrossProduct(FVector::UpVector,Escape)*Point.Side-Escape*Point.Back;
}

void FRun::Resolve(AField& F,bool Good,bool Stopped)
{
 if(!Awake||Defeated||!Score.Resolve(Good,Stopped))return;
 if(auto* Playing=Voice.Get())Playing->Stop();
 Voice.Reset();
 EscapeReady=false;
 const auto* Actor=F.BossPact.Target.Get();
 if(auto* B=F.Bots.FindByPredicate([&](const FHostile& E){return E.Actor==Actor;})){
  const auto P=B->AstralLens.IsValid()?B->AstralLens->GetComponentLocation():B->At(150);
  B->AstralLens.Reset();
  FluxWorldSound(F.GetWorld(),Audio(Zone,Stopped&&Good?4:5),P,.43f,4400.f);
  if(F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>=100&&FVector::DistSquared(P,F.GetActorLocation())>360.*360.){
   F.Flare(P,Tint(Stopped&&Good?0x92ffff:Color[Zone]),68.f,.24f,2,1.82f);
  }
 }
 Near=-1;Dwell=0;ViewUntil=F.Age+3.8f;
 Display(F);
}

void FRun::Knockout(AField& F,const FHostile& B)
{
 if(!Awake||Defeated||B.Type!=F.BossType)return;
 Defeated=true;
 FluxWorldSound(F.GetWorld(),Audio(Zone,6),B.At(178),.48f,4200.f);
 Fade(F);
 Display(F);
}

void FRun::Finish(AField& F)
{
 if(!F.P||!Active()||!Defeated||!Awake||!Receipt.IsEmpty())return;
 const bool Clear=F.Clear&&F.Ready&&!F.Dead&&F.HP>0&&!F.BossPending&&F.Left==0&&F.Bots.IsEmpty()&&
  F.BossPact.Defeated&&F.BossPact.Warden&&F.Opening.Siege.Round==F.Opening.Siege.Total;
 const bool Live=!F.Automation&&!F.Test&&!F.TrialMode&&!F.Showcase&&!GIsAutomationTesting&&Policy::Playable(F);
 Receipt=Settle(*F.P,Zone,Score,Clear,Live);
 if(!Receipt.IsEmpty())FluxSoundAtGain(F.GetWorld(),Audio(Zone,7),.51f);
}
}
