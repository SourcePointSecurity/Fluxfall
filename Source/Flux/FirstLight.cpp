#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Continuity.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace FirstLight
{
struct FEmpty final : FFluxStorage
{
 int Writes=0,Reads=0;
 EFluxRead Read(int32 Index,TArray<uint8>& Bytes)override
 {
  Bytes.Reset();Reads|=1<<Index;
  return EFluxRead::Missing;
 }
 bool Write(int32,const TArray<uint8>&)override{++Writes;return false;}
};
static FEmpty Storage;

struct FRecord
{
 TArray<int32> Owned,XP;
 int32 Sector=0,Kills=0,Level=0,Points=0,Currency=0,Marks=0,Claims=0,Equip=0,Rolls=0,Skill=0;
 void Save(const UFluxSave& P){
  Owned=P.Owned;XP=P.GunXP;Sector=P.Wave;Kills=P.Kills;Level=P.Level;Points=P.XP;
  Currency=P.Alloy;Marks=P.TempestDraft().Sparks;Claims=P.CacheMask;Equip=P.Equipped;
  Rolls=P.TempestDraft().LastRoll;Skill=P.Rank(0);
 }
 bool Same(const UFluxSave& P)const{
  return Owned==P.Owned&&XP==P.GunXP&&Sector==P.Wave&&Kills==P.Kills&&Level==P.Level&&Points==P.XP&&
   Currency==P.Alloy&&Marks==P.TempestDraft().Sparks&&Claims==P.CacheMask&&Equip==P.Equipped&&
   Rolls==P.TempestDraft().LastRoll&&Skill==P.Rank(0);
 }
};

struct FJourney
{
 TWeakObjectPtr<UFluxSave> Story;
 FRecord Empty,Loss;
 FFluxNav Route;
 FVector PreviousLocation=FVector::ZeroVector,Course=FVector::ZeroVector;
 FString Area;
 int32 HuntLog=0,First=0,Sector=0,Observed=0,Reported=0,LastKills=0,LastDrops=0,Deaths=0,Shots=0,Spells=0,PriorSpells=0;
 int32 PreviousAmmo=-1,Layout=0,Views=0;
 float LastProgress=0,Travel=0,NextRoute=0,Died=0,NextReport=0,Special=0;
 bool Done=false,ShotsRequested=false,BossSeen=false,Retry=false,ProofHit=false,Progressed=false,Skill=false;
 const TCHAR* Phase=TEXT("title");

 void Report(const AField& F,const TCHAR* Label)const
 {
  const auto& P=*F.P;
  const int32 Id=P.Equipped;
  const auto Draft=P.TempestDraft();
  UE_LOG(LogTemp,Display,TEXT("FirstLight %s time=%.2f wave=%d district=%s level=%d xp=%d/%d ordinary=%d boss=%d gun=%d mk=%d mastery=%d grade=%d guns=%d rolls=%d alloy=%d sparks=%d chipA=%d chipB=%d"),
   Label,F.Clock,P.Wave,*F.District,P.Level,P.XP,P.NextXP(),P.Kills-P.BossKills,P.BossKills,Id,P.GunLevel(Id),P.GunXP[Id],P.Rarity(Id),
   P.Owned.Num(),Draft.LastRoll,P.Alloy,Draft.Sparks,int(P.ForgeLock(Id,0).IsEmpty()),int(P.ForgeLock(Id,3).IsEmpty()));
 }
 void Diagnose(const AField& F)const
 {
  UE_LOG(LogTemp,Display,TEXT("FirstLight state phase=%s time=%.2f wave=%d noProgress=%.1f title=%d menu=%d tree=%d practice=%d wait=%.2f dead=%d hp=%.1f live=%d left=%d pending=%d ammo=%d reload=%.2f pos=%s moved=%.0f"),
   Phase,F.Clock,F.P->Wave,F.Clock-LastProgress,int(!F.Ready),int(F.Menu),int(F.Tree),int(F.Practice),F.Wait,int(F.Dead),F.HP,
   F.Bots.Num(),F.Left,int(F.BossPending),F.Ammo,F.Reload,*F.GetActorLocation().ToCompactString(),Travel);
  int32 Count=0;
  for(const auto& B:F.Bots){
   if(++Count>4)break;
   UE_LOG(LogTemp,Display,TEXT("FirstLight hostile type=%d hp=%.1f range=%.0f pos=%s"),B.Type,B.HP,FVector::Dist(F.GetActorLocation(),B.Pos),*B.Pos.ToCompactString());
  }
 }
 void End(AField& F,const TCHAR* Reason)
 {
  Done=true;
  if(Reason){
   F.TrialFail=true;Diagnose(F);
   UE_LOG(LogTemp,Error,TEXT("FirstLight FAIL %s"),Reason);
  }else{
   Report(F,TEXT("finish"));
   UE_LOG(LogTemp,Display,TEXT("FirstLight complete PASS seed=%d wardenWave=%d kills=%d retries=%d shots=%d spells=%d movementCm=%.0f captures=%d time=%.1f"),
    F.Seed,First,F.P->Kills,Deaths,Shots,Spells,Travel,Views,F.Clock);
  }
  FPlatformMisc::RequestExit(false);
 }
 void Capture(const TCHAR* Name)
 {
  if(!ShotsRequested)return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
  UE_LOG(LogTemp,Display,TEXT("FirstLight capture %s"),Name);
 }
};
}

UFluxSave* FluxFirstLightProfile()
{
 return FFluxContinuity::Load(FirstLight::Storage);
}

void FluxFirstLightTrial(AField& F,float Previous)
{
 using namespace FirstLight;
 static FJourney J;
 if(J.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock,Dt=T-Previous;
 if(!F.Test||!F.TrialMode||!PC||!F.P||F.Automation||F.TrialFail||Storage.Writes||Storage.Reads!=3||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxTrial"))){
  J.End(F,TEXT("requires offscreen disposable profile"));return;
 }
 if(T>260.f){J.End(F,TEXT("260s campaign timeout"));return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,float V){PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Dt,1,FPlatformTime::Cycles64()));};
 auto Tap=[&](float At){return Previous<At&&T>=At;};
 auto Key=[&](FKey K,bool Down){PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Button=[&](float At,FKey K){if(Tap(At)||Tap(At+.085f))Key(K,Tap(At));};
 auto Held=[&](FKey K,bool Want){if(PC->IsInputKeyDown(K)!=Want)Key(K,Want);};
 auto Require=[&](bool Good,const TCHAR* Label){if(!Good)J.End(F,Label);return Good;};
 if(Tap(.10f)){
  J.ShotsRequested=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
  J.First=FluxRun::NextBoss(F.Seed,1);J.Story=&P;J.Empty.Save(P);
  if(!Require(!F.Ready&&!F.Practice&&P.Wave==1&&P.Level==1&&!P.XP&&!P.Kills&&!P.BossKills&&!P.Alloy&&
     P.SaveRevision()==0&&!P.ReadOnly()&&P.Owned.Num()==2&&P.Owned.Contains(0)&&P.Owned.Contains(1)&&
     P.Equipped==0&&P.GunXP[0]==0&&P.Points()>0&&!P.Rank(0)&&!P.ForgeLock(0,0).IsEmpty()&&
     P.SpellSlot(0)==0&&P.SpellSlot(1)==1&&J.First>=3&&J.First<=5,TEXT("genuine new profile and starter scarcity")))return;
  J.Report(F,TEXT("stock"));
 }
 if(T<4.05f){
  // Practice against the static physical target. Exercise both menu paths
  // without touching a field or inventory in the parked campaign.
  Button(.25f,EKeys::Gamepad_FaceButton_Left);Button(.50f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(.68f)){
   J.Phase=TEXT("range");
   if(!Require(F.Proof.Active&&F.Proof.Loan&&F.Proof.Console&&F.Story.Get()==J.Story.Get()&&P.Owned.Num()>2,TEXT("title to loan")))return;
  }
  Button(.79f,EKeys::Gamepad_FaceButton_Right);
  Axis(EKeys::Gamepad_RightTriggerAxis,T>=1.06f&&T<1.54f?1.f:0.f);
  if(Tap(1.68f)){
   if(!Require(F.Proof.Current.Shots>0&&F.Proof.Current.Hits>0&&F.Proof.Current.Damage>0&&J.Empty.Same(*J.Story.Get()),TEXT("range hit and no parked gains")))return;
   J.ProofHit=true;
   UE_LOG(LogTemp,Display,TEXT("FirstLight range shots=%d hits=%d damage=%.1f"),F.Proof.Current.Shots,F.Proof.Current.Hits,F.Proof.Current.Damage);
  }
  Button(1.77f,EKeys::M);Button(2.01f,EKeys::BackSpace);
  if(Tap(2.26f)){
   J.Phase=TEXT("return");
   if(!Require(!F.Proof.Active&&!F.Practice&&!F.Ready&&J.Story.Get()==&P&&J.Empty.Same(P),TEXT("range to original title without rewards")))return;
   UE_LOG(LogTemp,Display,TEXT("FirstLight practice isolation PASS"));
  }
  Button(2.46f,EKeys::Gamepad_FaceButton_Bottom);
  Button(2.73f,EKeys::K);
  if(Tap(2.90f)&&!Require(F.Ready&&F.Tree&&F.Menu&&F.Node==0,TEXT("open skills by keyboard")))return;
  Button(3.03f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(3.23f)){
   if(!Require(P.Rank(0)==1&&P.Points()==0,TEXT("spend exactly one earned starter point")))return;
   J.Skill=true;J.Capture(TEXT("FirstLightSkill"));
  }
  Button(3.45f,EKeys::Gamepad_FaceButton_Right);
  if(Tap(3.64f)&&!Require(F.Menu&&!F.Tree,TEXT("skills to armory")))return;
  Button(3.77f,EKeys::Tab);
  return;
 }
 if(!Require(F.Ready&&!F.Menu&&!F.Practice&&!F.Proof.Active&&J.Story.Get()==&P&&P.Owned.Contains(P.Equipped)&&P.Rank(0)==1,TEXT("armed gameplay after menu")))return;
 if(!J.Progressed){J.Progressed=true;UE_LOG(LogTemp,Display,TEXT("FirstLight menu return PASS"));}
 auto Rest=[&](){
  Axis(EKeys::Gamepad_LeftX,0);Axis(EKeys::Gamepad_LeftY,0);Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftTriggerAxis,0);
  Held(EKeys::One,false);Held(EKeys::Two,false);Held(EKeys::E,false);Held(EKeys::F,false);Held(EKeys::Z,false);Held(EKeys::R,false);Held(EKeys::LeftControl,false);
 };
 if(F.Pursuers.Active()&&J.HuntLog!=P.Wave&&P.Equipped==0){
   const int32 Id=0;J.HuntLog=P.Wave;
   UE_LOG(LogTemp,Display,TEXT("ThunderGear wave=%d level=%d mark=%d grade=%d item=%d power=%.6f delay=%.6f reload=%.6f mag=%d"),
    P.Wave,P.Level,P.GunLevel(Id),P.Rarity(Id),P.Roll(Id).ItemLevel,P.DamageFor(Id),P.IntervalFor(Id),P.ReloadFor(Id),P.MagazineFor(Id));
 }
 if(T>=J.NextReport){J.Diagnose(F);J.NextReport=T+15.f;}
 if(P.Kills!=J.LastKills||P.Findings.Count>J.LastDrops){
  J.LastProgress=T;
  J.Report(F,TEXT("earn"));
  J.LastKills=P.Kills;
  for(int I=P.Findings.Count-J.LastDrops-1;I>=0;--I){
   if(const auto* Entry=P.Findings.At(I))
    UE_LOG(LogTemp,Display,TEXT("FirstLight drop time=%.2f wave=%d gun=%d source=%d new=%d grade=%d alloy=%d sparks=%d"),
      T,Entry->Sector,Entry->Id,int(Entry->Source),int(Entry->Fresh),Entry->NewGrade,Entry->Alloy,Entry->Sparks);
  }
  J.LastDrops=P.Findings.Count;
 }
 if(F.Dead||F.Clear||F.Wait>0){
  Rest();
  if(F.Dead&&!J.Died){
   ++J.Deaths;J.Died=T;J.Loss.Save(P);J.Phase=TEXT("down");
   if(!Require(F.GetActorLocation().Z>=-300&&F.HP<=0&&P.Kills>0&&J.Deaths<=4,TEXT("genuine hostile death within retry budget")))return;
   J.Report(F,TEXT("death"));if(J.Deaths==1)J.Capture(TEXT("FirstLightDown"));
  }
  if(F.Clear&&P.Wave>J.Reported){
   J.Reported=P.Wave;J.Phase=TEXT("clear");
   J.Report(F,TEXT("cleared"));
   if(!Require(P.Wave==J.Sector+1&&P.Alloy>=P.Kills+10*(P.Wave-1)&&P.Level>=2&&P.GunLevel(0)>=2&&P.Findings.Count>0,TEXT("clear credits and gun progression")))return;
   const int Hunt=Thunder::Scheduled(uint32(P.CampaignSeed),J.Sector,J.First);
   if(Hunt){
    if(!Require(F.Pursuers.Victory&&F.Pursuers.Kind==Hunt,TEXT("actual mid-sector victory")))return;
    UE_LOG(LogTemp,Display,TEXT("%s hunt PASS wave=%d species=%d"),TEXT("FirstLight"),J.Sector,Hunt);
   }
   if(!Require(J.Observed==J.Sector&&P.EliteRewardWave==J.Sector&&P.BossKills==int(J.Sector==J.First),TEXT("distinct district reward and warden track")))return;
   if(P.Wave==2){
    if(!Require(P.Owned.Num()>2&&P.ForgeLock(0,0).IsEmpty(),TEXT("first sector gun reward and affordable chip")))return;
    J.Capture(TEXT("FirstLightEarned"));
   }
   if(P.Wave==J.First+1)J.Capture(TEXT("FirstLightVictory"));
  }
  return;
 }
 const bool Redeploy=J.Died>0;
 if(Redeploy){
  if(!Require(J.Loss.Same(P)&&F.HP>0&&F.LayoutSeed==J.Layout&&F.District==J.Area&&T-J.Died>=2.45f&&T-J.Died<2.8f,TEXT("retained XP, gear, claims and same map after death")))return;
  UE_LOG(LogTemp,Display,TEXT("FirstLight retry PASS elapsed=%.3f wave=%d kills=%d hp=%.1f"),T-J.Died,P.Wave,P.Kills,F.HP);
  J.Died=0;J.Retry=true;
 }
 if(P.Wave>J.First){
  if(!Require(J.ProofHit&&J.Skill&&J.Retry&&J.BossSeen&&J.Shots>0&&J.Travel>350&&J.Spells>0&&P.BossKills==1&&P.LastRewardedBossWave==J.First&&
    P.EliteRewardWave==J.First&&P.Relic>0&&P.Shards>0&&P.Level>1&&P.GunLevel(0)>1&&P.Owned.Contains(0)&&P.Owned.Contains(1)&&
    P.Wave==J.First+1&&P.SaveRevision()==0&&(!J.ShotsRequested||J.Views==5),TEXT("warden reward, spell, movement and persistence witnesses")))return;
  J.End(F,nullptr);return;
 }
 if(J.Sector!=P.Wave||Redeploy){
  J.Phase=J.Retry?TEXT("combat"):TEXT("first kill");
  J.Sector=P.Wave;J.Area=F.District;J.Layout=F.LayoutSeed;J.LastProgress=T;J.NextRoute=0;
  J.PreviousLocation=F.GetActorLocation();J.PreviousAmmo=F.Ammo;J.PriorSpells=0;J.Course=FVector::ZeroVector;
  J.Route.Init(F.GetWorld());J.Report(F,Redeploy?TEXT("retry"):TEXT("enter"));
  if(!Require(F.HasBoss==(P.Wave==J.First),TEXT("warden schedule")))return;
 }
 const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
 J.Travel+=float(FMath::Min(90.,FVector::Dist2D(Here,J.PreviousLocation)));
 J.PreviousLocation=Here;
 if(F.Ammo<J.PreviousAmmo)J.Shots+=J.PreviousAmmo-F.Ammo;
 J.PreviousAmmo=F.Ammo;
 const int32 Casts=F.Magic.Casts[0]+F.Magic.Casts[1];
 J.Spells+=FMath::Max(0,Casts-J.PriorSpells);J.PriorSpells=Casts;
 if(T-J.LastProgress>65.f){J.End(F,TEXT("65s without an earned kill or receipt"));return;}
 if(!J.Retry&&P.Kills){
  // Stop fighting. Only live attackers can supply the intended death.
  J.Phase=TEXT("wait for enemy deathblow");Rest();return;
 }
 int32 Near=0,Target=INDEX_NONE,Chase=INDEX_NONE;
 double Best=1.e9,Closest=1.e9,Range=1.e9;
 FVector Aim=FVector::ZeroVector;
 for(int32 I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(B.Principal()&&J.Observed!=P.Wave&&P.Wave<J.First){
   if(!Require(!F.HasBoss&&!F.BossPending&&F.BossType==B.Type&&B.Type==FluxRun::Encounter(F.Seed,P.Wave)&&J.Observed==P.Wave-1,TEXT("closing district boss physically present")))return;
   J.Observed=P.Wave;
   UE_LOG(LogTemp,Display,TEXT("FirstLight district boss wave=%d type=%d"),P.Wave,B.Type);
  }
  if(B.Principal()&&!J.BossSeen&&P.Wave==J.First){
   if(!Require(F.HasBoss&&P.Wave==J.First&&F.BossType==B.Type&&B.Type==FluxRun::Encounter(F.Seed,J.First),TEXT("scheduled boss physically present")))return;
   J.Observed=P.Wave;J.BossSeen=true;
   UE_LOG(LogTemp,Display,TEXT("FirstLight warden wave=%d type=%d max=%.1f"),P.Wave,B.Type,B.Max);
  }
  const double D=FVector::Dist2D(Here,B.Pos);
  if(D<Closest){Closest=D;Chase=I;}
  if(D<990)++Near;
  const double Score=D*(B.Boss()&&D>580?.78:1.);
  if(Score>=Best||D>10300)continue;
  for(int Slot:{3,2,1}){
   // Prefer active counter anatomy over the shut iris or inert armour.
   const FVector Point=Slot==3&&B.Boss()?Wildhunt::Aim(B):Wildhunt::Sample(B,Slot).Center;
   if(F.GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,&F)))continue;
   Best=Score;Target=I;Range=D;Aim=Point;break;
  }
 }
 const bool Visible=Target!=INDEX_NONE;
 if(!Visible&&Chase!=INDEX_NONE&&T>=J.NextRoute){
  J.Route.Update(F.Bots[Chase].Pos);
  J.NextRoute=T+.35f;
 }
 FVector Walk=FVector::ZeroVector;
 if(!Visible&&Chase!=INDEX_NONE){
  Walk=J.Route.Direction(Here);
  if(Walk.IsNearlyZero())Walk=(F.Bots[Chase].Pos-Here).GetSafeNormal2D();
  Aim=Here+Walk*500;
 }
 // This is a reaction-bounded aiming fixture. The camera turns by script,
 // but movement, trigger, ADS, magazine, cooldowns and damage are in-game.
 FRotator Look=F.GetControlRotation();
 bool Aligned=false;
 const bool Leader=Visible&&F.Bots[Target].Boss();
 if(Visible||Chase!=INDEX_NONE){
  const FRotator Need=Visible?(Aim-Eye).Rotation():Walk.Rotation();
  Look.Yaw=FMath::FixedTurn(Look.Yaw,Need.Yaw,Dt*330.);
  Look.Pitch=FMath::FixedTurn(Look.Pitch,Need.Pitch,Dt*240.);
  Look.Roll=0;
  PC->SetControlRotation(Look);
  Aligned=Visible&&(Look.Vector()|Need.Vector())>.9985;
 }
 if(Leader&&J.BossSeen&&Aligned&&J.Views==3)J.Capture(TEXT("FirstLightWarden"));
 const auto Heading=FRotator(0,Look.Yaw,0);
 if(Visible){
  const double Advance=Range<780?-.7:Range>2100?.72:.02;
  const double Side=(int(T/1.85f)%2?1.:-1.)*(J.Retry?.87:.54);
  Walk=Heading.RotateVector(FVector(Advance,Side,0));
  if(Here.Size2D()>3600)Walk+=-Here.GetSafeNormal2D()*.75;
 }
 const auto Move=Heading.UnrotateVector(Walk.GetClampedToMaxSize(1.));
 Axis(EKeys::Gamepad_LeftY,float(Move.X));Axis(EKeys::Gamepad_LeftX,float(Move.Y));
 Axis(EKeys::Gamepad_LeftTriggerAxis,Aligned&&Range>850?1.f:0.f);
 Axis(EKeys::Gamepad_RightTriggerAxis,Aligned?1.f:0.f);
 Held(EKeys::R,!Visible&&F.Ammo<P.Magazine()/2&&F.Reload<=0);
 const bool Skill=J.Retry&&T>=J.Special;
 const bool Heal=Skill&&F.HP<.65f*P.MaxHP()&&F.Heal<=0;
 const bool Blast=Skill&&!Heal&&F.Pulse<=0&&(Near>=2||Closest<430);
 const bool Lightning=Skill&&!Heal&&!Blast&&Aligned&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost;
 const bool Fireball=Skill&&!Heal&&!Blast&&!Lightning&&Aligned&&F.Magic.Cooldown[1]<=0&&F.Magic.Mana>=P.Spell(1).Cost;
 const bool Power=Skill&&!Heal&&!Blast&&!Lightning&&!Fireball&&Aligned&&F.HeroCD<=0&&(Leader||Near>=2);
 Held(EKeys::E,Heal);Held(EKeys::F,Blast);Held(EKeys::One,Lightning);Held(EKeys::Two,Fireball);Held(EKeys::Z,Power);
 Held(EKeys::LeftControl,J.Retry&&F.DashCD<=0&&Visible&&(Range<460||(Leader&&F.Bots[Target].Wind>.1f)));
 if(Heal||Blast||Lightning||Fireball||Power)J.Special=T+.37f;
}
#endif
