#include "Field.h"

#if !UE_BUILD_SHIPPING
#include "Campaign.h"
#include "Wildhunt.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace Pilgrimage
{
struct FRecord
{
 TArray<int32> Owned,XP,Study;
 int32 Lane=0,Hall=0,Target=-1,Seals=0,Paid=0,Track=0,Spells[2]{},Tier[2]{},Books[2]{},Gear=0;
 int32 Sector=0,Kills=0,Level=0,Points=0,Currency=0,Marks=0,Claims=0,Equip=0,Rolls=0,Skill=0;
 void Save(const UFluxSave& P){
  Lane=P.TrekLane;Hall=P.TrekHall;Target=P.TrekGun;Seals=P.TrekSeals;Paid=P.TrekPaid;
  Track=P.WakeTrack;Study=P.WakeStudy;Gear=P.Rarity(P.Equipped);
  for(int I=0;I<2;++I){Spells[I]=P.SpellProgress(I);Tier[I]=P.SpellMK(I);Books[I]=P.TomeRank(I);}
  Owned=P.Owned;XP=P.GunXP;Sector=P.Wave;Kills=P.Kills;Level=P.Level;Points=P.XP;
  Currency=P.Alloy;Marks=P.TempestDraft().Sparks;Claims=P.CacheMask;Equip=P.Equipped;
  Rolls=P.TempestDraft().LastRoll;Skill=P.Rank(0);
 }
 bool Same(const UFluxSave& P)const{
  for(int I=0;I<2;++I)if(Spells[I]!=P.SpellProgress(I)||Tier[I]!=P.SpellMK(I)||Books[I]!=P.TomeRank(I))return false;
  return Lane==P.TrekLane&&Hall==P.TrekHall&&Target==P.TrekGun&&Seals==P.TrekSeals&&Paid==P.TrekPaid&&
   Track==P.WakeTrack&&Study==P.WakeStudy&&Gear==P.Rarity(P.Equipped)&&Owned==P.Owned&&XP==P.GunXP&&Sector==P.Wave&&Kills==P.Kills&&Level==P.Level&&Points==P.XP&&
   Currency==P.Alloy&&Marks==P.TempestDraft().Sparks&&Claims==P.CacheMask&&Equip==P.Equipped&&
   Rolls==P.TempestDraft().LastRoll&&Skill==P.Rank(0);
 }
};

struct FJourney
{
 bool PadOnly=false;
 int32 PadButtons=0,PadAxes=0,CastMask=0;
 TWeakObjectPtr<UFluxSave> Story,Parked;
 int32 Prize=INDEX_NONE,Expected[4]{},Seals=0,Checkpoints=0,RetryProof=0,Received=INDEX_NONE;
 int32 Gates=0,Openings=0,Cover=0,AutoAim=0,Head=0;
 float Arrival=0;
 bool WardenPhoto=false,Turning=false;
 FRecord Empty,Loss;
 FFluxNav Route;
 FVector PreviousLocation=FVector::ZeroVector,Course=FVector::ZeroVector;
 FString Area;
 int32 HuntLog=0,First=0,Sector=0,Observed=0,Reported=0,LastKills=0,Deaths=0,Shots=0,Spells=0,PriorSpells=0;
 int32 PreviousAmmo=-1,Layout=0,Views=0;
 float LastProgress=0,Travel=0,NextRoute=0,Died=0,NextReport=0,Special=0;
 bool Done=false,ShotsRequested=false,BossSeen=false,Retry=false,Progressed=false,Skill=false;
 const TCHAR* Phase=TEXT("title");

 void Report(const AField& F,const TCHAR* Label)const
 {
  const auto& P=*F.P;
  const int32 Id=P.Equipped;
  const auto Draft=P.TempestDraft();
  UE_LOG(LogTemp,Display,TEXT("Pilgrimage %s time=%.2f wave=%d district=%s level=%d xp=%d/%d ordinary=%d boss=%d gun=%d mk=%d mastery=%d grade=%d guns=%d rolls=%d alloy=%d sparks=%d chipA=%d chipB=%d"),
   Label,F.Clock,P.Wave,*F.District,P.Level,P.XP,P.NextXP(),P.Kills-P.BossKills,P.BossKills,Id,P.GunLevel(Id),P.GunXP[Id],P.Rarity(Id),
   P.Owned.Num(),Draft.LastRoll,P.Alloy,Draft.Sparks,int(P.ForgeLock(Id,0).IsEmpty()),int(P.ForgeLock(Id,3).IsEmpty()));
 }
 void Diagnose(const AField& F)const
 {
  UE_LOG(LogTemp,Display,TEXT("Pilgrimage state phase=%s time=%.2f wave=%d noProgress=%.1f title=%d menu=%d tree=%d practice=%d wait=%.2f dead=%d hp=%.1f live=%d left=%d pending=%d ammo=%d reload=%.2f pos=%s moved=%.0f"),
   Phase,F.Clock,F.P->Wave,F.Clock-LastProgress,int(!F.Ready),int(F.Menu),int(F.Tree),int(F.Practice),F.Wait,int(F.Dead),F.HP,
   F.Bots.Num(),F.Left,int(F.BossPending),F.Ammo,F.Reload,*F.GetActorLocation().ToCompactString(),Travel);
  int32 Count=0;
  for(const auto& B:F.Bots){
   if(++Count>4)break;
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage hostile type=%d hp=%.1f range=%.0f pos=%s"),B.Type,B.HP,FVector::Dist(F.GetActorLocation(),B.Pos),*B.Pos.ToCompactString());
  }
 }
 void End(AField& F,const TCHAR* Reason)
 {
  Done=true;
  if(Reason){
   F.TrialFail=true;if(F.P)Diagnose(F);
   UE_LOG(LogTemp,Error,TEXT("Pilgrimage FAIL %s"),Reason);
  }else{
   Report(F,TEXT("finish"));
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage route sectors=%d signed=%d receipt=%d seals=%d doorways=%d clearLanes=%d coverFrames=%d assistFrames=%d"),
    Checkpoints,Prize,Received,Seals,Gates,Openings,Cover,AutoAim);
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage complete PASS seed=%d wardenWave=%d kills=%d retries=%d shots=%d spells=%d movementCm=%.0f captures=%d time=%.1f"),
    F.Seed,First,F.P->Kills,Deaths,Shots,Spells,Travel,Views,F.Clock);
  }
  FPlatformMisc::RequestExit(false);
 }
 void Capture(const TCHAR* Name)
 {
  if(!ShotsRequested)return;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
  ++Views;
  UE_LOG(LogTemp,Display,TEXT("Pilgrimage capture %s"),Name);
 }
};
}

void FluxPilgrimageTrial(AField& F,float Previous)
{
 using namespace Pilgrimage;
 static FJourney J;
 if(J.Done)return;
 auto* PC=Cast<APlayerController>(F.GetController());
 const float T=F.Clock,Dt=T-Previous;
 if(!F.Test||!F.TrialMode||!FParse::Param(FCommandLine::Get(),TEXT("FluxPilgrimage"))||!PC||!F.P||F.Automation||F.TrialFail||!FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))||
    !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||!FParse::Param(FCommandLine::Get(),TEXT("FluxTrial"))){
  J.End(F,TEXT("requires offscreen disposable profile"));return;
 }
 if(T>470.f){J.End(F,TEXT("470s Expedition timeout"));return;}
 auto& P=*F.P;
 if(J.First==0)J.PadOnly=FParse::Param(FCommandLine::Get(),TEXT("FluxPadOnlyKeep"));
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Axis=[&](FKey Key,float V){
  if(J.PadOnly&&!Key.IsGamepadKey()){J.End(F,TEXT("non-pad axis in controller run"));return;}
  if(J.PadOnly&&V!=0)++J.PadAxes;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,Key,V,Dt,1,FPlatformTime::Cycles64()));};
 auto Tap=[&](float At){return Previous<At&&T>=At;};
 auto Key=[&](FKey K,bool Down){
  if(J.PadOnly&&!K.IsGamepadKey()){J.End(F,TEXT("non-pad button in controller run"));return;}
  if(J.PadOnly&&Down)++J.PadButtons;
  PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,Down?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));};
 auto Button=[&](float At,FKey K){if(Tap(At)||Tap(At+.085f))Key(K,Tap(At));};
 auto Held=[&](FKey K,bool Want){if(PC->IsInputKeyDown(K)!=Want)Key(K,Want);};
 auto Require=[&](bool Good,const TCHAR* Label){if(!Good)J.End(F,Label);return Good;};
 if(Tap(.18f)){
  J.First=4;J.ShotsRequested=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
  if(!Require(!F.Ready&&!F.Practice&&F.Deck.Visible&&P.JourneyId==0,TEXT("clean campaign title")))return;
  J.Parked=&P;J.Empty.Save(P);
 }
 if(T<5.f){
  const auto& Hub=F.Journey.Screen;
  Button(.36f,EKeys::Gamepad_DPad_Up);
  Button(.70f,EKeys::Gamepad_DPad_Right);
  if(Tap(.97f)){
   if(!Require(Hub.Open&&Hub.Selected==1&&F.JourneyFiles.IsValidIndex(1)&&F.JourneyFiles[1]&&
       !F.JourneyFiles[1]->CampaignSeed&&J.Parked.Get()==&P,TEXT("separate blank expedition preview")))return;
   J.Capture(TEXT("PilgrimageMode"));
  }
  Button(1.12f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(1.45f)){
   if(!Require(!Hub.Open&&!F.Ready&&F.Deck.Visible&&P.JourneyId==1&&P.CampaignSeed==758&&F.Seed==P.CampaignSeed&&
       P.Wave==1&&P.Level==1&&!P.XP&&!P.Kills&&!P.BossKills&&!P.Alloy&&P.SaveRevision()==0&&!P.ReadOnly()&&
       P.Owned.Num()==2&&P.Owned.Contains(0)&&P.Owned.Contains(1)&&P.Equipped==0&&P.GunXP.IsValidIndex(0)&&
       P.GunXP[0]==0&&P.Points()>0&&!P.Rank(0)&&P.SpellSlot(0)==0&&P.SpellSlot(1)==1&&
       !P.TrekPaid&&!P.TrekHall&&!P.WakeWorn&&P.Findings.Count==0,TEXT("stock Expedition comes from the actual journey picker")))return;
   J.Story=&P;J.Report(F,TEXT("stock"));
   Driftbound::FPlan Plan;
   for(int W=1;W<=4;++W){
    Plan.Deal(P.CampaignSeed,W);
    J.Expected[W-1]=FluxRun::BossOrder[Plan.Foe(Driftbound::Collection)];
   }
  }
  Button(1.59f,EKeys::Gamepad_RightShoulder);
  if(Tap(1.89f)){
   if(!Require(F.Deck.Selected==1&&!P.Hero&&!F.Ready,TEXT("preview Moss without committing")))return;
   J.Capture(TEXT("PilgrimageMoss"));
  }
  Button(2.03f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(2.33f)&&!Require(F.Ready&&P.Hero==1&&F.Trek.Choosing(F)&&F.Trek.Neutral&&!Driftbound::Signed(P),
     TEXT("deploy leads to the unsigned junction")))return;
  // Read both contract cards, direct the research on the right stick.
  Button(2.40f,EKeys::Gamepad_DPad_Right);
  if(Tap(2.61f)&&!Require(F.Trek.Lane==Driftbound::Temper&&!P.TrekHall,TEXT("browse training without signing")))return;
  Button(2.72f,EKeys::Gamepad_DPad_Left);
  Axis(EKeys::Gamepad_RightX,T>2.92f&&T<3.18f?.98f:0.f);
  if(Tap(3.30f)){
   J.Prize=F.Trek.Find;
   if(!Require(F.Trek.Lane==Driftbound::Collection&&F.Trek.Wake.Pick==2&&J.Prize>=0&&!P.Owned.Contains(J.Prize)&&
       !P.TrekHall&&!P.WakeWorn&&!F.Menu,TEXT("discovery and Screen preview")))return;
   J.Capture(TEXT("PilgrimageOffer"));
  }
  Button(3.47f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(3.72f)&&!Require(!F.Trek.Pending&&P.TrekHall==1&&P.TrekGun==J.Prize&&P.TrekLane==Driftbound::Collection&&
    P.WakeTrack==2&&!P.WakeWorn&&!F.Menu,TEXT("explicit signup retains both choices")))return;
  Button(3.82f,J.PadOnly?EKeys::Gamepad_DPad_Up:EKeys::K);
  if(Tap(4.02f)&&!Require(F.Tree&&F.Menu&&F.Node==0,TEXT("open skills after signing")))return;
  Button(4.12f,EKeys::Gamepad_FaceButton_Bottom);
  if(Tap(4.32f)){
   if(!Require(P.Rank(0)==1&&P.Points()==0,TEXT("buy rank using exactly the starter point")))return;
   J.Skill=true;
  }
  Button(4.41f,EKeys::Gamepad_FaceButton_Right);
  if(Tap(4.61f)&&!Require(F.Menu&&!F.Tree,TEXT("return to armory")))return;
  Button(4.73f,J.PadOnly?EKeys::Gamepad_Special_Right:EKeys::Tab);
  return;
 }
 if(!Require(F.Ready&&!F.Menu&&!F.Practice&&!F.Proof.Active&&J.Story.Get()==&P&&P.JourneyId==1&&P.Hero==1&&
     P.Equipped==0&&P.Owned.Contains(0)&&P.Rank(0)==1,TEXT("active Expedition after menu")))return;
 if(!J.Progressed){J.Progressed=true;UE_LOG(LogTemp,Display,TEXT("Pilgrimage menu return PASS"));}
 auto Rest=[&](){
  Axis(EKeys::Gamepad_RightX,0);Axis(EKeys::Gamepad_RightY,0);
  Axis(EKeys::Gamepad_LeftX,0);Axis(EKeys::Gamepad_LeftY,0);Axis(EKeys::Gamepad_RightTriggerAxis,0);Axis(EKeys::Gamepad_LeftTriggerAxis,0);
  Held(EKeys::Gamepad_FaceButton_Bottom,false);
  if(J.PadOnly){
   Held(EKeys::Gamepad_LeftShoulder,false);Held(EKeys::Gamepad_RightShoulder,false);
   Held(EKeys::Gamepad_DPad_Down,false);Held(EKeys::Gamepad_FaceButton_Left,false);Held(EKeys::Gamepad_FaceButton_Right,false);
  }else{
   Held(EKeys::One,false);Held(EKeys::Two,false);Held(EKeys::E,false);Held(EKeys::F,false);
   Held(EKeys::Z,false);Held(EKeys::R,false);Held(EKeys::LeftControl,false);
  }
 };
 if(F.Pursuers.Active()&&J.HuntLog!=P.Wave&&P.Equipped==0){
   const int32 Id=0;J.HuntLog=P.Wave;
   UE_LOG(LogTemp,Display,TEXT("ThunderGear wave=%d level=%d mark=%d grade=%d item=%d power=%.6f delay=%.6f reload=%.6f mag=%d"),
    P.Wave,P.Level,P.GunLevel(Id),P.Rarity(Id),P.Roll(Id).ItemLevel,P.DamageFor(Id),P.IntervalFor(Id),P.ReloadFor(Id),P.MagazineFor(Id));
 }
 if(T>=J.NextReport){J.Diagnose(F);J.NextReport=T+15.f;}
 if(P.Kills!=J.LastKills||P.Findings.Head!=J.Head){
  J.LastProgress=T;
  J.Report(F,TEXT("earn"));
  J.LastKills=P.Kills;
  // The history ring eventually fills. A new receipt still advances Head.
  for(int I=VaultTrail::Wrap(J.Head-P.Findings.Head,VaultTrail::Limit)-1;I>=0;--I){
   if(const auto* Entry=P.Findings.At(I))
    UE_LOG(LogTemp,Display,TEXT("Pilgrimage drop time=%.2f wave=%d gun=%d source=%d new=%d grade=%d alloy=%d sparks=%d"),
      T,Entry->Sector,Entry->Id,int(Entry->Source),int(Entry->Fresh),Entry->NewGrade,Entry->Alloy,Entry->Sparks);
  }
  J.Head=P.Findings.Head;
 }
 if(F.Dead||F.Clear||F.Wait>0){
  Rest();
  if(F.Dead&&!J.Died){
   ++J.Deaths;J.Died=T;J.Loss.Save(P);J.Phase=TEXT("down");
   if(!Require(F.GetActorLocation().Z>=-300&&F.HP<=0&&J.Deaths<=7,TEXT("genuine hostile death within retry budget")))return;
   J.Report(F,TEXT("death"));
   if(J.Sector==2&&!J.Retry)J.Capture(TEXT("PilgrimageDown"));
  }
  if(F.Clear&&P.Wave>J.Reported){
   J.Reported=P.Wave;J.Phase=TEXT("clear");
   J.Report(F,TEXT("cleared"));
   if(!Require(P.Wave==J.Sector+1&&P.Alloy>=P.Kills+10*(P.Wave-1)&&P.Level>=2&&P.GunLevel(0)>=2&&P.Findings.Count>0,TEXT("clear credits and gun progression")))return;
   const int Hunt=Thunder::Scheduled(uint32(P.CampaignSeed),J.Sector,J.First);
   if(Hunt){
    if(!Require(F.Pursuers.Victory&&F.Pursuers.Kind==Hunt,TEXT("actual mid-sector victory")))return;
    UE_LOG(LogTemp,Display,TEXT("%s hunt PASS wave=%d species=%d"),TEXT("Pilgrimage"),J.Sector,Hunt);
   }
   if(!Require(J.Observed==J.Sector&&P.EliteRewardWave==J.Sector&&P.BossKills==int(J.Sector==J.First),TEXT("distinct district reward and warden track")))return;
   if(P.Wave==2){
    if(!Require(P.Owned.Num()>2&&P.ForgeLock(0,0).IsEmpty(),TEXT("first sector gun reward and affordable chip")))return;
    J.Capture(TEXT("PilgrimageEarned"));
   }
   ++J.Checkpoints;
   if(!Require(P.TrekPaid==int(J.Sector==4)&&!F.Trek.Receipt.IsEmpty(),TEXT("one chapter reward only after the warden")))return;
   if(J.Sector<4){
    J.Seals=Driftbound::Count(P.TrekSeals);
    if(!Require((P.TrekSeals&~Driftbound::Before(P.Wave))==0,TEXT("no future seals")))return;
   }else{
    // A newly discovered prize can drop through ordinary loot before
    // settlement. Verify the actual paid ID and the original promise.
    for(int I=0;I<P.Findings.Count;++I){
     const auto& E=*P.Findings.At(I);
     if(E.Sector!=4||E.Source!=VaultTrail::ESource::Keep||E.XP<=0)continue;
     if(!Require(J.Received==INDEX_NONE&&E.XP==100+80*J.Seals&&E.Alloy==25+15*J.Seals&&
          P.Owned.Contains(E.Id)&&E.NewGrade>=3&&P.GunXP.IsValidIndex(E.Id)&&P.GunXP[E.Id]>=E.XP,TEXT("single paid keep receipt and mastery")))return;
     J.Received=E.Id;
    }
    if(!Require(J.Received>=0&&P.Owned.Contains(J.Prize)&&P.Rarity(J.Prize)>=3&&Wakecraft::Study(P,1)==3+J.Seals&&
       !P.WakeWorn&&!F.Trek.Wake.Prize.IsEmpty(),TEXT("promised gun, earned Wake study and no automatic equip")))return;
    J.Capture(TEXT("PilgrimageVictory"));
   }
  }
  return;
 }
 const bool Redeploy=J.Died>0;
 if(Redeploy){
  if(!Require(J.Loss.Same(P)&&F.HP>0&&F.LayoutSeed==J.Layout&&F.District==J.Area&&T-J.Died>=2.45f&&T-J.Died<2.8f,TEXT("retained XP, gear, claims and same map after death")))return;
  UE_LOG(LogTemp,Display,TEXT("Pilgrimage retry PASS elapsed=%.3f wave=%d kills=%d hp=%.1f"),T-J.Died,P.Wave,P.Kills,F.HP);
  J.Died=0;
  if(J.Sector==2&&!J.Retry){
   if(!Require(P.Owned.Num()>2&&P.GunXP[0]>0&&Driftbound::Signed(P)&&P.TrekGun==J.Prize&&P.TrekPaid==0,
      TEXT("real goods on hand before and after the fall")))return;
   J.Retry=true;J.RetryProof=J.Deaths;
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage retention PASS wave=%d drops=%d mastery=%d study=%d"),P.Wave,P.Owned.Num(),P.GunXP[0],P.WakeStudy[1]);
  }
 }
 if(P.Wave>J.First){
  J.Phase=TEXT("second junction");
  if(!J.Arrival)J.Arrival=T;
  const float Age=T-J.Arrival;
  if(!Require(J.Skill&&J.RetryProof>0&&J.Checkpoints==4&&J.BossSeen&&J.Turning&&J.Shots>0&&J.Travel>350&&J.Spells>0&&
      P.BossKills==1&&P.LastRewardedBossWave==4&&P.EliteRewardWave==4&&P.Relic>0&&P.Shards>0&&P.Level>1&&P.GunLevel(0)>1&&
      P.Owned.Contains(0)&&P.Owned.Contains(1)&&P.Owned.Contains(J.Prize)&&P.Owned.Contains(J.Received)&&
      P.Wave==5&&P.TrekPaid==1&&P.SaveRevision()==0&&F.Trek.Choosing(F)&&!Driftbound::Signed(P)&&
      F.Trek.Wake.Pick==2&&Wakecraft::Study(P,1)==3+J.Seals&&J.Parked.IsValid()&&J.Empty.Same(*J.Parked.Get()),
      TEXT("earned clear with same expedition, pending second keep, parked campaign intact")))return;
  if(Tap(J.Arrival+.24f)){
   if(!Require(!P.WakeWorn,TEXT("no auto-equip")))return;
   J.Capture(TEXT("PilgrimageReturn"));
  }
  Axis(EKeys::Gamepad_LeftTriggerAxis,Age>.41f&&Age<.72f?1.f:0.f);
  if(Tap(J.Arrival+.89f)){
   if(!Require(P.WakeWorn==2&&F.Trek.Neutral&&!F.Menu,TEXT("held LT wears the learned pattern once and leaves route open")))return;
   J.Capture(TEXT("PilgrimageWear"));
  }
  if(Age>1.25f){
   if(!Require(P.WakeWorn==2&&(!J.ShotsRequested||J.Views==9),TEXT("worn choice and complete gallery")))return;
   if(J.PadOnly){
    if(!Require(J.PadButtons>20&&J.PadAxes>500&&J.CastMask==3,TEXT("both spell slots used with controller input")))return;
    UE_LOG(LogTemp,Display,TEXT("Pilgrimage pad PASS buttons=%d axes=%d castMask=%d"),J.PadButtons,J.PadAxes,J.CastMask);
   }
   J.End(F,nullptr);
  }
  return;
 }
 if(!Require(P.Wave>0&&P.Wave<=4&&P.TrekPaid==0&&P.TrekGun==J.Prize&&P.WakeTrack==2&&P.TrekLane==Driftbound::Collection&&
    Driftbound::Signed(P)&&!F.Trek.Pending&&F.Trek.Room==P.Wave,TEXT("same signed keep in every district")))return;
 if(J.Sector!=P.Wave||Redeploy){
  J.Phase=TEXT("combat");
  J.Sector=P.Wave;J.Area=F.District;J.Layout=F.LayoutSeed;J.LastProgress=T;J.NextRoute=0;
  J.PreviousLocation=F.GetActorLocation();J.PreviousAmmo=F.Ammo;J.PriorSpells=0;J.Course=FVector::ZeroVector;
  J.Route.Init(F.GetWorld());J.Report(F,Redeploy?TEXT("retry"):TEXT("enter"));
  if(!Require(F.HasBoss==(P.Wave==J.First)&&F.BossType==J.Expected[P.Wave-1],TEXT("announced keep schedule")))return;
  // Room map stamps include windows. Probe navigation and actual world
  // occlusion through the doors selected by the live tactics director.
  int ClearLanes=0;
  for(const auto& G:F.Doorways.Gates){
   if(!Require(!G.Center.ContainsNaN()&&G.Half>=64.&&G.Half<=512.&&G.Out.IsNormalized()&&G.Tangent.IsNormalized(),
      TEXT("invalid physical doorway")))return;
   bool Clear=false;
   for(int Side:{-1,1}){
    const FVector Center=G.Center+G.Tangent*(32.*Side);
    bool Pass=true;
    for(int Sample=-3;Sample<=3;++Sample)Pass&=F.Nav.Walkable(Center+G.Out*(60.*Sample));
    const FVector Sight=Center+FVector(0,0,135);
    if(Pass&&!F.GetWorld()->LineTraceTestByChannel(Sight-G.Out*162.,Sight+G.Out*162.,ECC_Visibility,
       FCollisionQueryParams(NAME_None,false,&F))){Clear=true;break;}
   }
   ClearLanes+=int(Clear);
  }
  if(!Redeploy){
   J.Gates+=F.Doorways.Gates.Num();J.Openings+=ClearLanes;
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage doors district=%s portals=%d sightlines=%d"),*F.District,F.Doorways.Gates.Num(),ClearLanes);
  }
  if(!Require(F.Doorways.Gates.IsEmpty()||ClearLanes>0,TEXT("every advertised door in this district is occluded")))return;
 }
 const FVector Here=F.GetActorLocation(),Eye=F.Eye->GetComponentLocation();
 J.Travel+=float(FMath::Min(90.,FVector::Dist2D(Here,J.PreviousLocation)));
 J.PreviousLocation=Here;
 if(F.Ammo<J.PreviousAmmo)J.Shots+=J.PreviousAmmo-F.Ammo;
 J.PreviousAmmo=F.Ammo;
 if(F.Magic.Casts[0]>0)J.CastMask|=1;
 if(F.Magic.Casts[1]>0)J.CastMask|=2;
 const int32 Casts=F.Magic.Casts[0]+F.Magic.Casts[1];
 J.Spells+=FMath::Max(0,Casts-J.PriorSpells);J.PriorSpells=Casts;
 if(T-J.LastProgress>65.f){J.End(F,TEXT("65s without an earned kill or receipt"));return;}
 if(!J.Retry&&P.Wave==2){
  // The first district earned actual loot. Let the second patrol defeat us.
  J.Phase=TEXT("wait for enemy deathblow");Rest();return;
 }
 int32 Near=0,Target=INDEX_NONE,Chase=INDEX_NONE;
 double Best=1.e9,Closest=1.e9,Range=1.e9;
 FVector Aim=FVector::ZeroVector;
 for(int32 I=0;I<F.Bots.Num();++I){
  const auto& B=F.Bots[I];
  if(B.Principal()&&J.Observed!=P.Wave&&P.Wave<J.First){
   if(!Require(!F.HasBoss&&!F.BossPending&&F.BossType==B.Type&&B.Type==J.Expected[P.Wave-1]&&J.Observed==P.Wave-1,TEXT("closing district boss physically present")))return;
   J.Observed=P.Wave;
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage district boss wave=%d type=%d"),P.Wave,B.Type);
  }
  if(B.Principal()&&!J.BossSeen&&P.Wave==J.First){
   if(!Require(F.HasBoss&&P.Wave==J.First&&F.BossType==B.Type&&B.Type==J.Expected[3],TEXT("scheduled boss physically present")))return;
   J.Observed=P.Wave;J.BossSeen=true;
   UE_LOG(LogTemp,Display,TEXT("Pilgrimage warden wave=%d type=%d max=%.1f"),P.Wave,B.Type,B.Max);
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
 if(!Visible&&Chase!=INDEX_NONE)++J.Cover;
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
 // Analog controller feedback only. The camera, aim assist, recoil,
 // gamepad filtering and trigger latch all remain in production code.
 const FRotator Look=F.GetControlRotation();
 const bool Leader=Visible&&F.Bots[Target].Boss();
 bool Aligned=false;
 float Horizontal=0,Vertical=0;
 if(Visible||Chase!=INDEX_NONE){
  const FRotator Need=Visible?(Aim-Eye).Rotation():Walk.Rotation();
  auto Steer=[&](double Error,double Rate)->float{
   const double Width=FMath::Max(3.,Rate*FMath::Max(.03,double(Dt)*1.75))*(1.-.4*F.Aim);
   const double Magnitude=FMath::Abs(Error);
   if(Magnitude<.16)return 0.f;
   return float(FMath::Sign(Error)*(.40+.60*FMath::Min(1.,Magnitude/Width)));
  };
  Horizontal=Steer(FRotator::NormalizeAxis(Need.Yaw-Look.Yaw),225.);
  Vertical=Steer(FRotator::NormalizeAxis(Need.Pitch-Look.Pitch),165.);
  J.Turning|=FMath::Abs(Horizontal)>.5f&&FMath::Abs(Look.Yaw)>.01;
  Aligned=Visible&&(Look.Vector()|Need.Vector())>.9993;
 }
 Axis(EKeys::Gamepad_RightX,Horizontal);Axis(EKeys::Gamepad_RightY,Vertical);
 J.AutoAim+=int(F.PadFeel.Assisted);
 if(Leader&&J.BossSeen&&!J.WardenPhoto&&(Look.Vector()|(Aim-Eye).GetSafeNormal())>.975){
  J.WardenPhoto=true;J.Capture(TEXT("PilgrimageWarden"));
 }
 const auto Heading=FRotator(0,Look.Yaw,0);
 if(Visible){
  const double Advance=Range<780?-.7:Range>2100?.72:.02;
  const double Side=(int(T/1.85f)%2?1.:-1.)*.87;
  Walk=Heading.RotateVector(FVector(Advance,Side,0));
  if(Here.Size2D()>3600)Walk+=-Here.GetSafeNormal2D()*.75;
 }
 const auto Move=Heading.UnrotateVector(Walk.GetClampedToMaxSize(1.));
 Axis(EKeys::Gamepad_LeftY,float(Move.X));Axis(EKeys::Gamepad_LeftX,float(Move.Y));
 // React to the Orrery's visible low sweep using an ordinary jump edge.
 const bool LowSweep=F.Meridian.Phase==FMeridian::EPhase::Sweep&&F.Meridian.Remaining<.82f&&
   F.Meridian.Remaining>.68f&&FVector::Dist2D(Here,F.Meridian.Origin)<FMeridian::Reach;
 Held(EKeys::Gamepad_FaceButton_Bottom,LowSweep);
 const bool HoldAim=!LowSweep&&Aligned&&Range>850;
 Axis(EKeys::Gamepad_RightTriggerAxis,Aligned?1.f:0.f);
 Held(J.PadOnly?EKeys::Gamepad_FaceButton_Left:EKeys::R,!Visible&&F.Ammo<P.Magazine()/2&&F.Reload<=0);
 const bool Skill=T>=J.Special;
 const bool Heal=Skill&&F.HP<.65f*P.MaxHP()&&F.Heal<=0;
 const bool Blast=Skill&&!Heal&&F.Pulse<=0&&(Near>=2||Closest<430);
 const bool Lightning=Skill&&!Heal&&!Blast&&Aligned&&F.Magic.Cooldown[0]<=0&&F.Magic.Mana>=P.Spell(0).Cost;
 const bool Fireball=Skill&&!Heal&&!Blast&&!Lightning&&Aligned&&F.Magic.Cooldown[1]<=0&&F.Magic.Mana>=P.Spell(1).Cost;
 const bool Power=Skill&&!Heal&&!Blast&&!Lightning&&!Fireball&&Aligned&&F.HeroCD<=0&&(Leader||Near>=2);
 // Spells and support actions share the bumpers. Send exactly one
 // trigger sample for the frame so the ordinary chord logic selects the slot.
 const bool AimDown=J.PadOnly?(Lightning||Fireball||(!Heal&&!Blast&&HoldAim)):HoldAim;
 Axis(EKeys::Gamepad_LeftTriggerAxis,AimDown?1.f:0.f);
 if(J.PadOnly){
  Held(EKeys::Gamepad_LeftShoulder,Heal||Lightning);
  Held(EKeys::Gamepad_RightShoulder,Blast||Fireball);
  Held(EKeys::Gamepad_DPad_Down,Power);
 }else{
  Held(EKeys::E,Heal);Held(EKeys::F,Blast);Held(EKeys::One,Lightning);Held(EKeys::Two,Fireball);Held(EKeys::Z,Power);
 }
 Held(J.PadOnly?EKeys::Gamepad_FaceButton_Right:EKeys::LeftControl,F.DashCD<=0&&Visible&&(Range<460||(Leader&&F.Bots[Target].Wind>.1f)));
 if(Heal||Blast||Lightning||Fireball||Power)J.Special=T+.37f;
}
#endif
