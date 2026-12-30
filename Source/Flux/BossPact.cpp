#include "BossPact.h"
#include "KeepTempo.h"
#include "Tactics.h"
#include "Field.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

namespace FluxContact {
 bool Path(AField*,FVector,FVector);
 bool GroundPath(AField*,FVector,FVector);
}
namespace BossPact
{
 static bool Inside(const AField& F)
 {
  const auto Here=F.GetActorLocation();
  for(auto& Z:F.Zones)if(Z.PactId&&F.BossPact.Live(Z.PactId)&&
    FVector::DistSquared2D(Here,Z.Pos)<FMath::Square(Z.Radius+9.f))return true;
  return false;
 }
 static bool Floor(AField& F,FVector Point,FVector Here,FVector& Result)
 {
  const auto Surface=F.Nav.OnFloor(Point);
  if(!F.Nav.Walkable(Surface)||FMath::Abs(Here.Z-98.-Surface.Z)>95.)return false;
  const FVector Origin=Surface+FVector(0,0,65);
  FHitResult Hit;
  if(!F.GetWorld()->LineTraceSingleByChannel(Hit,Origin,Surface-FVector(0,0,28),ECC_Visibility,
    FCollisionQueryParams(NAME_None,false,&F))||Hit.bStartPenetrating||
    FMath::Abs(Hit.ImpactPoint.Z-Surface.Z)>28.||Hit.ImpactNormal.Z<.67)return false;
  Result=Hit.ImpactPoint+FVector(0,0,28);
  return FluxContact::Path(&F,Here,Origin);
 }
}

bool FBossPact::Eligible(const AField& F)
{
 return F.P&&!F.Story&&!F.Practice&&!F.Proof.Active&&!F.Aviary.Active()&&
  !F.Dungeon.Active()&&!F.Summit.Active()&&!F.Lantern.Active()&&!F.Estuary.Active()&&
  !F.Opera.Active()&&!F.Passage.Active()&&!F.Redoubt.Active()&&!F.Vigil.Active;
}
void FBossPact::Begin(AField& F,FHostile& B)
{
 if(!B.Principal()||B.Moon.Active||B.CrownFight||!Eligible(F))return;
 Pennants.Release();
 Prize.Release();
 *this={};
 Target=B.Actor;Main=true;Warden=F.HasBoss;
 const bool Regular=Warden&&B.Type==F.BossType&&F.Trek.RegularWarden(F);
 const float Growth=BossPact::Extra(F.P->Wave,Warden)*(Regular?KeepTempo::Lift(F.P->Wave,B.Type):1.f);
 B.Max*=Growth;
 // Production Expedition districts share the opening lesson's sustained
 // output reference. Exclude optional challenges and unsigned legacy runs.
 if(F.Opening.Siege.Enabled&&B.Type==F.BossType&&F.P->Wave>1&&F.Trek.Mode(F)&&
    Driftbound::Signed(*F.P)&&!F.Trek.Pending&&(!Warden||Regular)){
  const float Rated=F.P->DPSFor(F.P->Equipped);
  B.Max=BrassIsles::Hull(B.Max,Rated,F.P->Wave,Warden,B.Island.IsValid());
 }
 B.HP=B.Max;
 Flank.Begin(F,B);
 Score.Goal=BossPact::Windows(F.P->Wave,Warden);
 ReadyAt=F.Age+1.1f;
 Guard.Start(F.Age,Regular,F.P->Wave);
 if(Regular)Prize.Arm(F);
 if(Regular&&F.Trek.Crown.Active())F.Trek.Crown.Awaken(F,B);
}

bool FBossPact::Warn(AField& F,FHostile& B)
{
 const FVector Here=F.GetActorLocation();
 const auto Mouth=B.At(122);
 if(!FluxContact::Path(&F,Mouth,Here)||FVector::DistSquared2D(Here,B.Pos)>4100.*4100.)return false;
 FVector Floor;
 if(!BossPact::Floor(F,Here,Here,Floor))return false;
 const int32 Wave=F.P->Wave;
 Electric=BossPact::Storm(uint32(F.Seed),Wave,Score.Placed);
 const int32 N=BossPact::Lanes(Wave,Warden,Score.Placed);
 const float Delay=BossPact::Delay(Wave,Warden);
 auto Axis=(Here-B.Pos).GetSafeNormal2D();
 if(Axis.IsNearlyZero())Axis=FVector::ForwardVector;
 if(Electric)Axis=FVector::CrossProduct(Axis,FVector::UpVector);
 Score.Start(BossPact::Crits(Wave,Warden));++MarkId;
 EndTime=F.Age+Delay;LastCrit=-1;
 if(F.Trek.Crown.Awake)F.Trek.Crown.Begin(F,B,Axis);
 for(int32 I=0;I<N;++I){
  FVector At=Floor;
  if(I&&(!BossPact::Floor(F,Here+F.Trek.Crown.Offset(Axis,I),Here,At)||
    !FluxContact::GroundPath(&F,Floor,At)))continue;
  F.Zone(At,BossPact::Radius(Electric),BossPact::Power(Wave,Warden),Delay);
  auto& Z=F.Zones.Last();
  Z.BossStrike=true;
  Z.Element=Electric?Sunforge::EMark::Storm:Sunforge::EMark::Fire;
  Z.PactId=MarkId;
  const auto Contact=At+FVector(0,0,26);
  if(Electric)F.Pyro.Arc(F,Mouth,Contact,1.31f);
  else F.Flare(Contact,FLinearColor(2,.29f,.04f),128,.31f,2,1.76f,true);
 }
 // No extra direct shot is allowed to begin in this response window.
 B.Attack=FMath::Max(B.Attack,Delay+.31f);
 Prize.Begin(F,B.Actor,Here,B.Pos,Axis);
 FluxSoundAtGain(F.GetWorld(),Electric?849:848,.64f);
 return true;
}
void FBossPact::Resolve(AField& F,bool Stopped)
{
 if(!Score.Live)return;
 const bool Good=!Score.Tagged;
 if(F.Trek.Crown.Awake)F.Trek.Crown.Resolve(F,Good,Stopped);
 const bool Shattered=Guard.Clear(F.Age,Good);
 const bool Stamped=Prize.Press.Close(Good,Stopped);
 Prize.Release();
 Score.End(Stopped);
 ShowUntil=F.Age+1.46f;
 ReadyAt=F.Age+KeepTempo::Reset(Warden&&KeepTempo::Ranked(F.Trek.RegularWarden(F),F.P->Wave));
 Call=!Good?TEXT("Blast hit    /    Base reward kept"):Stopped?
    TEXT("Interrupted    /    Clean break"):TEXT("Dodged    /    Clean break");
 if(Shattered)Call=Guard.Remaining(F.Age)?TEXT("Sigil broken   /   1 left"):TEXT("Both sigils broken");
 if(Stamped)Call=FString::Printf(TEXT("Prizewind    /    %d of 2 stamped"),Prize.Press.Stamps);
 if(Good)FluxSoundAtGain(F.GetWorld(),Stopped?851:850,.46f);
}
void FBossPact::Tick(AField& F,float Dt)
{
 if(F.Trek.Crown.Active())F.Trek.Crown.Visit(F,Dt);
 if(!Main||(!Score.Goal&&!Flank.Drive.Enabled)||!F.P||F.HP<=0||Dt<=0||F.Dead||F.Clear||!F.Ready||F.Menu||F.Wait>0)return;
 const auto* Actor=Target.Get();
 if(!Actor||!Eligible(F)){Pennants.Release();return;}
 auto* B=F.Bots.FindByPredicate([&](const FHostile& E){return E.Actor==Actor;});
 if(!B||B->HP<=0){Pennants.Release();return;}
 if(F.Trek.Crown.Awake)F.Trek.Crown.Animate(F,*B,Dt);
 if(Flank.Drive.Enabled){Flank.Tick(F,*B,Dt);return;}
 if(Guard.Layers){
  const bool Bolt=BossPact::Storm(uint32(F.Seed),F.P->Wave,FMath::Min(1,Score.Resolved));
  Pennants.Frame(F,*B,Guard.Remaining(F.Age),Bolt,Guard.Pulse(F.Age));
 }
 if(Score.Live){
  if(Prize.Press.InPlay)
   Prize.Update(F,(EndTime-F.Age)/BossPact::Delay(F.P->Wave,true),F.Age<=EndTime);
  if(!F.Zones.ContainsByPredicate([&](const FZone& Z){return MarkId==Z.PactId;}))Resolve(F,false);
  return;
 }
 const bool RankedKeep=Warden&&KeepTempo::Ranked(F.Trek.RegularWarden(F),F.P->Wave);
 if(Score.Placed>=Score.Goal||B->HP>B->Max*KeepTempo::At(Score.Goal,Score.Placed,RankedKeep)||
  F.Age<ReadyAt||B->Wind>0||B->Dash>0||B->Strike>0||B->Stun>0||B->Disrupt>0||B->Exposure>0||
  B->Cloaked||!F.Zones.IsEmpty()||F.BeamTime>0||F.Bolts.Num()>=7)return;
 if(!Warn(F,*B))ReadyAt=F.Age+.27f;
}
void FBossPact::Hit(AField& F,const FHostile& B,bool Critical)
{
 if(!Main||!Score.Live||Target.Get()!=B.Actor||B.HP<=0)return;
 if(Prize.Press.InPlay&&!Prize.Press.Done&&F.Age<=EndTime&&!Score.Tagged)
  Prize.Press.Hit(F.Age,Prize.Press.Tool==Prizewind::ETool::Bellows&&!BossPact::Inside(F));
 if(!Critical||F.Age-LastCrit<.061f)return;
 // Multiple pellets in the same shot count once.
 LastCrit=F.Age;
 if(Score.Hit()){
  Resolve(F,true);
  F.Flare(B.At(156),FLinearColor(.27f,1.4f,1.7f),131,.24f,2,1.58f);
 }else FluxSoundAtGain(F.GetWorld(),852,.37f);
}
void FBossPact::Hurt(int32 Id)
{
 if(Live(Id))Score.Tagged=true;
}
void FBossPact::Knockout(AField& F,const FHostile& B)
{
 if(!Main||Target.Get()!=B.Actor)return;
 if(Flank.Drive.Enabled)Flank.Finish();
 if(Score.Live)Resolve(F,true);
 if(F.Trek.Crown.Awake)F.Trek.Crown.Knockout(F,B);
 Pennants.Release();
 Target.Reset();Defeated=true;
}
int32 FBossPact::Reward(AField& F,int32 SourceGun)
{
 if(!Defeated||Paid||!Main||!Eligible(F)||F.P->ReadOnly()||F.P->EliteRewardWave==F.P->Wave)return 0;
 Paid=true;
 auto& P=*F.P;
 const auto Kit=KeepTempo::Pay(P.Wave,Warden,Score.Clean(),F.Trek.RegularWarden(F));
 const int32 Id=SourceGun>=0&&P.Owned.Contains(SourceGun)?SourceGun:P.Equipped;
 const int32 Before=P.GunXP[Id],Stock=P.Alloy;
 {
  TGuardValue<int32> Chosen(P.Equipped,Id);
  P.AwardMastery(Kit.Mastery);
 }
 P.GrantAlloy(Kit.Alloy);
 const int32 Sparks=P.GrantStudySparks(Kit.Sparks);
 Grade=Kit.Grade;
 if(Prize.Press.Active&&Prize.Wave==P.Wave&&Prizewind::Milestone(P))
  Grade=FMath::Max(Grade,Prizewind::Floor(P.Level,Prize.Press.Stamps));
 Report=FString::Printf(TEXT("%s     /     +%d alloy     +%d mastery"),
  Score.Clean()?TEXT("CLEAN BREAK"):Warden?TEXT("WARDEN"):TEXT("DISTRICT BOSS"),P.Alloy-Stock,P.GunXP[Id]-Before);
 if(Sparks)Report+=FString::Printf(TEXT("     +%d %s"),Sparks,Sparks>1?TEXT("sparks"):TEXT("spark"));
 if(Score.Clean())FluxSoundAtGain(F.GetWorld(),853,.47f);
 return Grade;
}

bool FBossPact::Prompt(const AField& F)const
{
 if(!Main||Defeated||F.Menu||F.Clear||F.Dead||F.Wait>0||!F.Ready)return false;
 return Score.Live||(F.Age<ShowUntil&&!Call.IsEmpty())||
   (Prize.Press.Active&&!Prize.Press.Offered&&F.Age<Prize.ShowTo&&!F.Chart)||
   (Guard.Remaining(F.Age)>0&&Guard.End-F.Age>StormWard::Span*2-2.6f&&!F.Chart);
}

void FBossPact::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!Main||F.Menu||F.Dead||!F.Ready||!F.P)return;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 if(U<=0)return;
 const float C=Canvas.SizeX/(2*U),M=Canvas.SizeY/(2*U);
 const FLinearColor Slate(.003f,.011f,.026f,.95f),Gold(1,.66f,.2f),Ice(.15f,.94f,.93f),White(.92f,.97f,1);
 auto Box=[&](float X,float Y,float A,float B,FLinearColor Tint){HUD.DrawRect(Tint,X*U,Y*U,A*U,B*U);};
 auto Label=[&](FString S,float X,float Y,float Size,FLinearColor Tint){FluxText(&Canvas,S,X*U,Y*U,Size*U,Tint,true);};
 if(F.Clear&&F.Wait>0&&!Report.IsEmpty()){
  Box(C-366,M-124,732,36,Slate);Label(Report,C,M-118,17,Score.Clean()?Ice:Gold);
  return;
 }
 if(F.Clear||F.Wait>0||Defeated)return;
 if(Flank.Drive.Enabled){Flank.Draw(HUD,F,Canvas);return;}
 // Co-locate with the other dodge messages, away from flying weak points.
 const bool OtherDanger=F.Zones.ContainsByPredicate([&](const FZone& Z){
  const double Gap=FVector::Dist2D(F.GetActorLocation(),Z.Pos);
  if(Z.Wave)return !Z.Spent&&FluxTactics::QuakeLead(Z.Life,Gap)>=0;
  return !Z.PactId&&Gap<Z.Radius;
 });
 // Keep the near edge of the safe lane in view below the prompt.
 // Follow the sight down smoothly to keep the optical aperture clear.
 const float Y=OtherDanger?M+49.f:M+64.f+48.f*FMath::SmoothStep(.22f,.84f,F.Aim);
 if(Score.Live){
  const auto Tint=Electric?Ice:Gold;
  const bool Risk=BossPact::Inside(F);
  const float Left=FMath::Max(0.f,EndTime-F.Age);
  Box(C-232,Y,464,51,Slate);
  const auto Action=Risk?(F.DashCD>0?TEXT("MOVE OUT"):TEXT("EVADE")):TEXT("SAFE");
  if(F.Trek.Crown.Awake){
   const auto Name=F.Trek.Crown.Danger(Electric);
   const TCHAR* Escape=Risk?F.Trek.Crown.Direction(F,Action):Action;
   Label(FString::Printf(TEXT("%s   /   %s   /   %.1fs"),*Name,Escape,Left),C,Y+2,16,Tint);
  }else{
   const auto Name=Electric?TEXT("THUNDER"):TEXT("FIRE");
   Label(FString::Printf(TEXT("%s      /      %s      /      %.1fs"),Name,Action,Left),C,Y+2,16,Tint);
  }
  if(Prize.Press.InPlay)
   Label(FString::Printf(TEXT("%s   /   or %d of %d crits"),*Prize.Cue(Electric),Score.Marks,Score.Need),C,Y+23,15,White);
  else Label(FString::Printf(TEXT("Dodge or hit weak points    /    %d of %d    /    Bonus loot"),Score.Marks,Score.Need),C,Y+23,15,White);
  Box(C-232,Y+47,464.f*FMath::Clamp(Left/BossPact::Delay(F.P->Wave,Warden),0.f,1.f),4,Tint);
 }else if(Prize.Press.Active&&!Prize.Press.Offered&&F.Age<Prize.ShowTo&&!OtherDanger&&!F.Chart){
  Box(C-234,Y,468,47,Slate);
  Label(Prize.Intro(),C,Y+3,15,Gold);
  Label(TEXT("Dodge and follow the cue or interrupt to stamp"),C,Y+24,14,White);
 }else if(F.Age<ShowUntil&&!Call.IsEmpty()){
  Box(C-191,Y,382,31,Slate);Label(Call,C,Y+5,16,Score.Tagged?Gold:Ice);
 }else if(Guard.Remaining(F.Age)>0&&Guard.End-F.Age>StormWard::Span*2-2.6f&&!F.Chart&&!OtherDanger){
  Box(C-225,Y,450,32,Slate);Label(TEXT("Dodge or interrupt each call to break a sigil"),C,Y+5,16,Ice);
 }
}
