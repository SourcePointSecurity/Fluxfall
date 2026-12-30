#include "Field.h"
#include "Hero.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SignatureCuts.h"
#include "SignatureMoments.h"
#include "Finish.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealClient.h"

namespace FluxSignatureCamera
{
 // The summons form up relative to controller yaw. A camera that tracks
 // them with the controller turns their formation as well, producing a spin.
 // These insert shots use an independent viewpoint in the same live range.
 struct FInsert {
  TWeakObjectPtr<ACameraActor> Camera;
  TArray<TWeakObjectPtr<UPrimitiveComponent>> Mask;
  int Samples=0;
  void Restore(AField& F,APlayerController& PC){
   if(Camera.IsValid()){
    PC.SetViewTarget(&F);
    Camera->Destroy();Camera.Reset();
   }
   for(auto& Part:Mask)PC.HiddenPrimitiveComponents.RemoveSingleSwap(Part,EAllowShrinking::No);
   Mask.Reset();
  }
  bool Place(AField& F,APlayerController& PC,int I,float Stamp){
   const auto& D=F.Calling;
   const bool Spirits=I==FluxClasses::Necromancer;
   const bool Sentry=I==FluxClasses::Engineer;
   if(D.Count!=(Spirits?3:1))return false;
   if(!Camera.IsValid()){
    Camera=F.GetWorld()->SpawnActor<ACameraActor>();
    if(!Camera.IsValid())return false;
    // Hide the player's camera-mounted arms in the reverse shot. The
    // summoned actors are attached to the pawn root and remain visible.
    TArray<USceneComponent*> Children;
    F.Eye->GetChildrenComponents(true,Children);
    for(auto* Child:Children)if(auto* Primitive=Cast<UPrimitiveComponent>(Child)){
     const TWeakObjectPtr<UPrimitiveComponent> Part(Primitive);
     if(!PC.HiddenPrimitiveComponents.Contains(Part)){
      PC.HiddenPrimitiveComponents.Add(Part);Mask.Add(Part);
     }
    }
    PC.SetViewTarget(Camera.Get());
   }
   const FVector Up=FVector::UpVector,Front=D.Forward,Right=FVector::CrossProduct(Up,Front);
   const double Phase=FMath::SmoothStep(1.,3.90,double(Stamp));
   const FVector Lead=D.Allies[0].Point;
   FVector Position,Focus;
   float Fov=0;
   const bool Portrait=Spirits&&Stamp>=2.2f;
   if(Portrait){
    // Cut from the full three-gunner formation to a single officer. This
    // angle tracks a spirit's firing position without changing control yaw.
    const double Close=FMath::SmoothStep(2.2,3.9,double(Stamp));
    Position=Lead+Front*FMath::Lerp(105.,-39.,Close)+Right*151.+Up*(82.-22.*Close);
    Focus=Lead+Front*10.+Up*41.;Fov=59.f;
   }else if(Spirits){
    const FVector Middle=(D.Allies[1].Point+D.Allies[2].Point)*.5;
    Position=Middle+Front*404.+Right*FMath::Lerp(-74.,69.,Phase)+Up*(125.-32.*Phase);
    Focus=Middle+Up*47.;Fov=76.f;
   }else if(Sentry){
    Position=Lead-Front*173.-Right*FMath::Lerp(174.,110.,Phase)+Up*(119.-28.*Phase);
    Focus=Lead+Front*74.+Up*48.;Fov=62.f;
   }else{
    Position=Lead+Front*FMath::Lerp(43.,-115.,Phase)-Right*212.+Up*(96.-21.*Phase);
    Focus=Lead+Front*33.+Up*38.;Fov=65.f;
   }
   const FRotator View=(Focus-Position).Rotation();
   // Verify actual centers stay in the safe frame, with room for their feet.
   const double Slope=FMath::Tan(FMath::DegreesToRadians(Fov*.5));
   for(int K=0;K<(Portrait?1:D.Count);++K){
    const auto Center=D.Allies[K].Point+Up*(Spirits?49.:Sentry?41.:32.);
    const FVector Local=View.UnrotateVector(Center-Position);
    if(Local.ContainsNaN()||Local.X<90.||FMath::Abs(Local.Y)>.90*Local.X*Slope||
       FMath::Abs(Local.Z)>.45*Local.X*Slope)return false;
   }
   Camera->SetActorLocationAndRotation(Position,View);
   Camera->GetCameraComponent()->SetFieldOfView(Fov);
   ++Samples;return true;
  }
 };
}

void FluxPowerReplay(AField& F,APlayerController& PC,float Before)
{
 namespace C=FluxClasses;
 namespace Cuts=FluxSignatureCuts;
 using Event=FluxTalents::EWhen;
 struct FTracker{
  int Index=-1,Casts=0,Checks=0,Closed=0,Shots=0,Views=0,Impact=0,Feedback=0,Swaps=0,Users=0;
  int First=0,Take=C::Count;
  bool Holding=false;
  FluxSignatureCamera::FInsert Insert;
  TWeakObjectPtr<UFluxSave> Slot;
  TArray<uint8> Original;
  bool Done=false;
 };
 static FTracker Run;
 if(Run.Done)return;
 auto& D=F.Calling;
 auto& Lab=F.Proof;
 const auto Args=FCommandLine::Get();
 const bool Full=FParse::Param(Args,TEXT("FluxFullCast"));
 const float Length=Full?13.9f:2.72f;
 const bool Directed=Full&&FReel::Filming();
 const bool SelectCuts=Directed&&FParse::Param(Args,TEXT("FluxCombatCuts"));
 const int Available=SelectCuts?Cuts::Count:C::Count;
 auto Stop=[&](bool OK){
  Run.Insert.Restore(F,PC);
  F.TrialFail|=!OK;Run.Done=true;
  UE_LOG(LogTemp,Display,TEXT("ClassPowers range first=%d take=%d insertTicks=%d"),Run.First,Run.Take,Run.Insert.Samples);
  UE_LOG(LogTemp,Display,TEXT("ClassPowers complete %s casts=%d natural=%d shots=%d views=%d checks=%d contacts=%d talents=%d swaps=%d full=%d"),
    OK?TEXT("PASS"):TEXT("FAIL"),Run.Casts,Run.Closed,Run.Shots,Run.Views,Run.Checks,Run.Impact,Run.Feedback,Run.Swaps,Full);
  FPlatformMisc::RequestExit(false);
 };
 auto Test=[&](bool OK,const TCHAR* Name){
  ++Run.Checks;
  if(!OK){
   UE_LOG(LogTemp,Error,TEXT("ClassPowers FAIL %s t=%.3f class=%d active=%d CD=%.2f time=%.2f span=%.2f stage=%d marks=%d charge=%d menu=%d proof=%d gun=%d hit=%d pulse=%d procs=%d damage=%.2f"),
    Name,F.Clock,Run.Index,D.Active(),D.CD,D.Time,D.Span,D.Stage,D.Marks.Num(),D.Charge,F.Menu,Lab.Active,F.P->Equipped,D.Contacts,D.Assaults,D.Procs,Lab.Current.Damage);
   Stop(false);
  }
  return OK;
 };
 if(!F.Test||F.Automation||!F.TrialMode||!F.P||F.P->SaveRevision()!=0||F.SaveFail||F.TrialFail||F.Clock>Run.Take*Length+4||
   !FParse::Param(Args,TEXT("NoGamepad"))||!FParse::Param(Args,TEXT("RenderOffscreen"))){Stop(false);return;}
 auto Bytes=[](UFluxSave* P){TArray<uint8> Data;UGameplayStatics::SaveGameToMemory(P,Data);return Data;};
 auto At=[&](float T){return Before<T&&F.Clock>=T;};
 if(At(.21f)){
  FParse::Value(Args,TEXT("FluxFirst="),Run.First);
  if(!Test(Run.First>=0&&Run.First<Available,TEXT("valid start class")))return;
  // Only the original signatures have files in the release library.
  // Explicit ranges can still request recordings of the extended classes.
  const int End=FReel::Filming()&&!SelectCuts&&Run.First<C::Original?C::Original:Available;
  Run.Take=End-Run.First;
  FParse::Value(Args,TEXT("FluxTake="),Run.Take);
  if(!Test(Run.Take>0&&Run.Take<=Available-Run.First,TEXT("valid class count")))return;
  if(!Test(!F.Ready&&!F.Practice&&!F.Story&&F.P->GetOuter()==GetTransientPackage(),TEXT("isolated title")))return;
  Run.Slot=F.P.Get();Run.Original=Bytes(F.P.Get());
  if(!Test(!Run.Original.IsEmpty(),TEXT("parked profile")))return;
  Lab.Enter(F,true);
 }
 if(At(.47f)){
  if(!Test(Lab.Active&&Lab.Console&&Lab.Loan&&F.P!=F.Story,TEXT("loan")))return;
  Lab.Setup={3,0};Lab.Restart(F);F.Menu=Lab.Console=false;
 }
 if(F.Clock<.88f)return;
 const int Slot=FMath::FloorToInt((F.Clock-.88f)/Length);
 const int Ordinal=Run.First+Slot;
 const float Base=.88f+Length*Slot;
 if(Slot>=Run.Take){
  if(Run.Index<C::Count){
   Run.Insert.Restore(F,PC);
   Run.Index=C::Count;Lab.Leave(F);
   if(!Test(!F.Practice&&!Lab.Active&&!F.Story&&F.P.Get()==Run.Slot.Get()&&Bytes(F.P.Get())==Run.Original,TEXT("save untouched")))return;
   if(!Test(Run.Casts==Run.Take&&Run.Closed==Run.Take&&Run.Shots==Run.Take&&Run.Swaps==Run.Take&&
            (Run.Take!=C::Count||(Run.Impact>=C::Count&&Run.Feedback>0)),TEXT("all selected classes resolved")))return;
   Stop(true);
  }
  return;
 }
 const int I=SelectCuts?Cuts::Selection[Ordinal]:Ordinal;
 const auto Plan=Cuts::Block(I);
 const float Age=F.Clock-Base-.08f;
 const float PowerLife=D.Id()==I&&D.Span>0?D.Span:C::Roster[I].Duration;
 if(Directed&&F.Bots.Num()!=3){Test(false,TEXT("live loan targets"));return;}
 auto& P=*F.P;
 if(FReel::Filming()){
  float Stamp=Age;
  // Hold on summoned actors instead of the distant targets. For delayed
  // effects, cut from the build-up to the release without accelerating it.
  const bool Insert=Full&&D.Id()==I&&D.Active()&&Stamp>=1.f&&Stamp<3.9f&&
    (I==C::Necromancer||I==C::Engineer||I==C::Beastmaster);
  if(Insert){
   if(!Test(Run.Insert.Place(F,PC,I,Stamp),TEXT("summoned actor framing")))return;
  }else if(Run.Insert.Camera.IsValid())Run.Insert.Restore(F,PC);
  if(Full)Stamp=Cuts::Stamp(I,Age,PowerLife);
  const int Highlight=Full?FluxSignatures::Highlights[I].Frame:7;
  FReel::Capture(F,FReel::Signature(I),Stamp,Full?84:40,18,Stamp*18>=Highlight-1);
 }
 if(Run.Index!=I){
  Run.Index=I;
  if(!Test(Lab.Active&&F.Ready&&!F.Menu&&!Lab.Picker&&F.Bots.Num()==3,TEXT("live cluster")))return;
  D.Reset(F);
  if(!Test(P.ChooseCalling(I,C::Plan(I%3,20)),TEXT("equip class")))return;
  D.Bind(F);
  P.Hero=I%Crew::Count;P.Equipped=0;P.PetSlot=0;
  F.Seed=757;F.HP=P.MaxHP()*.56f;F.Shield=0;
  F.Ammo=P.Magazine();F.Mags.Add(P.Equipped,F.Ammo);
  F.Evade=F.Fire=F.Swap=F.Reload=F.Heal=F.HeroCD=F.Pulse=F.Shock=F.Kick=0;
  if(Directed){
   // A loan kit only. Begin beside the center target for contact powers,
   // further back for lane attacks. No target or range is teleported on film.
   // Enter parks the campaign in Story and installs a fresh unslotted kit.
   if(!Test(Lab.Active&&Lab.Loan&&F.Practice&&F.Story&&F.P!=F.Story&&
      P.ProfileSlot==INDEX_NONE&&F.Bots.Num()==3,TEXT("isolated combat rehearsal")))return;
   F.Blades.Reset(F);F.Magic.Reset(F);
   // Preserve the same starter receiver and its handling while giving each
   // signature a distinct silhouette of color on the receiver and sleeve.
   static constexpr int Palette[]={3,2,5,7,5,8,9,4,5,3,6,1,7,6,10,4,9,8,11,3,1,2,1};
   static_assert(UE_ARRAY_COUNT(Palette)==C::Original);
   const int Skin=Palette[FluxAspects::Drive(I)];
   if(P.Skins.IsValidIndex(0)&&Enamel::Owned(&P,Skin))P.Skins[0]=Skin;
   F.RefreshSkin();
   F.BadgeSwap();
   F.GetCharacterMovement()->StopMovementImmediately();
   F.GetCharacterMovement()->ClearAccumulatedForces();
   F.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
   F.SetActorLocation(FVector(Plan.Front,Plan.Side,98),false,nullptr,ETeleportType::TeleportPhysics);
   F.Hit=F.Hurt=F.Kick=F.Shock=F.Roll=F.Landing=F.Cast=F.Aim=0;
   F.BlockTrigger=false;F.BindTrigger=false;Lab.MouseLatch=false;
   if(Plan.Edge>=0){
    const int Item=Plan.Edge*EdgeLaw::Variants+8;
    if(!Test(P.Edges.Equip(Item)&&P.Edges.Worn()==Item,TEXT("class melee loan")))return;
   }
   if(Plan.Spell>=0)P.EquipSpell(0,Plan.Spell);
   if(Plan.Next>=0)P.EquipSpell(1,Plan.Next);
   if(!Test((Plan.Spell<0||P.SpellSlot(0)==Plan.Spell)&&(Plan.Next<0||P.SpellSlot(1)==Plan.Next),
      TEXT("signature spell pair")))return;
  }
  F.Magic.Mana=F.Magic.MaxMana;
  for(auto& Wait:F.Magic.Cooldown)Wait=0;
  Lab.Current={};Lab.Current.Limit=Length+2;F.ProofPending=nullptr;
  Lab.Pending=false;
  for(auto& B:F.Bots){B.Stun=B.Burn=B.ChilledUntil=B.ArcUntil=0;}
  PC.SetControlRotation((F.Bots[1].At(109)-F.Eye->GetComponentLocation()).Rotation());
 }
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto Tap=[&](FKey Key,float Second){
  if(At(Base+Second)||At(Base+Second+.076f))
   PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,At(Base+Second)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 const bool Pad=(I%2)==0;
 const auto Cue=Cuts::Cue(I,Age,PowerLife);
 const float Dt=F.Clock-Before;
 auto Axis=[&](FKey Key,bool On){
   PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,On?1.f:0.f,Dt,1,FPlatformTime::Cycles64()));
 };
 Axis(EKeys::Gamepad_LeftTriggerAxis,(Pad&&F.Clock-Base<.42f)||(Directed&&Cue.Zoom));
 if(Directed){
  Axis(EKeys::Gamepad_RightTriggerAxis,Cue.Trigger);
  if(Run.Holding!=Cue.Thrust){
   Run.Holding=Cue.Thrust;
   PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightThumbstick,
     Cue.Thrust?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
  if(Age>.72f&&Age<5.f+PowerLife&&!Cuts::Partner(I)){
   const FVector Target=F.Bots[Cue.Target].At(Cue.Height);
   FRotator View=(Target-F.Eye->GetComponentLocation()).Rotation();
   if(Cue.Lower>0){
    const double Down=I==C::Medic||I==C::Bard?-41.:I==C::Chronomancer?-21.:-17.;
    View.Pitch=FMath::Lerp(View.Pitch,Down,double(Cue.Lower));
   }
   PC.SetControlRotation(FMath::RInterpTo(PC.GetControlRotation(),View,Dt,7.9f));
   if(FMath::Abs(Cue.Side)>.001f)F.AddMovementInput(FVector::RightVector,Cue.Side);
   if(I==C::Gunner)Tap(EKeys::Gamepad_FaceButton_Left,3.48f);
   if(I==C::Medic)Tap(EKeys::E,1.34f);
   if(I==C::Bard)Tap(EKeys::E,1.67f);
   if(I==C::Paladin)Tap(EKeys::F,1.28f);
   if(Plan.Spell>=0)Tap(EKeys::One,1.19f);
   if(Plan.Next>=0)Tap(EKeys::Two,2.54f);
  }
 }
 Tap(Pad?EKeys::Gamepad_FaceButton_Top:EKeys::Three,.19f);
 if(At(Base+.39f)){
  if(!Test(D.Active()&&D.Id()==I&&D.Starts==1&&D.CD>0&&P.Vocation.PoweredId==I&&P.Equipped==0&&F.HeroCD<=0&&Lab.Current.Live(),TEXT("cast via button, weapon and hero preserved")))return;
  ++Run.Casts;
  if(!Test(!D.Launch(F)&&D.Starts==1,TEXT("blocked immediate repeat")))return;
  if(I==C::Rogue&&!Test(D.Hidden(),TEXT("stealth")))return;
  if(I==C::Necromancer){D.Down(F,F.Bots[0]);D.Down(F,F.Bots[2]);}
  if(I==C::Medic)D.Down(F,F.Bots[1]);
  if(I==C::Berserker){
   // Range dummies stand outside the five-metre rush radius. Exercise
   // both sides of that condition without disturbing the following shot.
   auto& Target=F.Bots[1];
   const FVector Saved=Target.Pos;
   Target.Pos=F.GetActorLocation()+FVector(710,0,0);
   D.Down(F,Target);
   const bool Far=D.Span==D.Life();
   Target.Pos=F.GetActorLocation()+FVector(255,0,0);
   D.Down(F,Target);Target.Pos=Saved;
   if(!Test(Far&&D.Charge==1,TEXT("only nearby takedowns extend rush")))return;
  }
  if(I==C::Fighter){D.Melee(F,F.Bots[1],true);D.Signal(F,Event::Melee);}
  if(I==C::Monk){D.Signal(F,Event::Dash);D.Signal(F,Event::Melee);}
  if(I==C::Beastmaster)D.Assist(F,F.Bots[1]);
  if(I==C::Paladin||I==C::Duelist){
   const auto Reduced=D.Guard(F,32);
   if(!Test(Reduced<32&&D.Charge>0,TEXT("guard interception")))return;
  }
 }
 if(At(Base+.53f)){
  PC.SetControlRotation((F.Bots[1].At(106)-F.Eye->GetComponentLocation()).Rotation());
  F.Shoot();
  ++Run.Shots;
 }
 if(At(Base+.73f)){
  if(!Test(D.Contacts>0&&Lab.Current.Damage>0&&F.Ammo<=P.Magazine(),TEXT("gun contact")))return;
  if(I==C::Gunner||I==C::Engineer)D.Signal(F,Event::Reload);
  if(I==C::Arcanist||I==C::Sorcerer)D.Signal(F,Event::Cast,0);
  if(I==C::Ranger){D.Down(F,F.Bots[1]);}
  if(I==C::Gunslinger){D.Mark(F.Bots[0]);D.Mark(F.Bots[2]);}
  if(I==C::Bard)D.Signal(F,Event::Dash);
 }
 if(At(Base+.95f)){
  if(I==C::Arcanist||I==C::Sorcerer)D.Signal(F,Event::Cast,1);
  if(I==C::Bard)D.Signal(F,Event::Melee);
  if(I==C::Pyromancer)D.Down(F,F.Bots[1]);
  if(I==C::Warlock&&!Test(D.Charge>0,TEXT("linked damage")))return;
  if(I==C::Rogue&&!Test(!D.Hidden(),TEXT("ambush spent")))return;
  if(I==C::Necromancer&&!Test(D.Count==3,TEXT("three spirits")))return;
  if(I==C::Necromancer||I==C::Engineer||I==C::Beastmaster)
   for(int M=0;M<D.Count;++M)if(!Test(FApp::CanEverRender()?D.Rigs[M].Visible():
    (!D.Rigs[M].Visible()&&!D.Rigs[M].Muzzle().IsNearlyZero()),TEXT("mesh or headless socket summoned")))return;
  if(I==C::Berserker&&!Test(D.Span>D.Life(),TEXT("rush extension")))return;
  if(I==C::Fighter&&!Test(D.Charge>0,TEXT("combo chain")))return;
  if(I==C::Monk&&!Test(D.Charge>=3,TEXT("palm charge")))return;
  if(I==C::Paladin&&D.Charge!=1){Stop(false);return;}
 }
 if(At(Base+1.25f)&&FParse::Param(Args,TEXT("FluxShots"))){
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("Power%02d.png"),I),false,false);++Run.Views;
 }
 if(At(Base+1.72f)){
  if(!Test(D.Active()&&D.CD<=D.Period&&FMath::IsFinite(F.HP)&&F.HP>0&&F.HP<=P.MaxHP()+.01f&&
    F.Magic.Mana<=F.Magic.MaxMana+.01f&&D.Work.Num()<=48&&D.Marks.Num()<=8,TEXT("bounds")))return;
  if(!Full)D.Elapsed=D.Span-.17f;
 }
 if(At(Base+Length-.39f)){
  if(!Test(!D.Active()&&D.Ends==1&&P.Vocation.PoweredId<0&&D.Work.IsEmpty()&&D.Marks.IsEmpty(),TEXT("single natural end")))return;
  if(I==C::Demolitionist&&!Test(D.Detonations==3,TEXT("mine order")))return;
  if(I==C::Gunslinger&&!Test(D.Assaults>=3,TEXT("release painted shots")))return;
  if(Directed){
   const int Casts=(Plan.Spell<0?0:F.Magic.Casts[Plan.Spell])+(Plan.Next<0?0:F.Magic.Casts[Plan.Next]);
   UE_LOG(LogTemp,Display,TEXT("ClassCuts id=%02d rounds=%d landed=%d swings=%d edge=%d spells=%d expected=%d"),
    I,Lab.Current.Shots,Lab.Current.Hits,F.Blades.Serial,F.Blades.Hits,Casts,int(Plan.Spell>=0)+int(Plan.Next>=0));
   if(!Cuts::Partner(I)&&!Test(Lab.Current.Shots>=2&&Lab.Current.Hits>0,TEXT("follow-up attack landed")))return;
   if(Plan.Edge>=0&&!Test(F.Blades.Serial>0&&F.Blades.Hits>0,TEXT("close combat contact")))return;
   if(Plan.Spell>=0&&!Test(Casts>=1+int(Plan.Next>=0),TEXT("signature spells discharged")))return;
  }
  ++Run.Closed;Run.Impact+=D.Assaults;Run.Feedback+=D.Procs;
  UE_LOG(LogTemp,Display,TEXT("ClassPowers class %02d power=%s effects=%d contacts=%d grants=%d damage=%.1f"),I,ANSI_TO_TCHAR(C::Roster[I].Power),D.Assaults,D.Contacts,D.Procs,Lab.Current.Damage);
  const float BeforeSwap=D.CD/D.Period;
  P.ChooseCalling((I+1)%C::Count,C::Plan((I+1)%3,20));D.Bind(F);
  if(!Test(FMath::Abs(D.CD/D.Period-BeforeSwap)<.001f&&!D.Launch(F),TEXT("cooldown fraction after switch")))return;
  ++Run.Swaps;
 }
}
#endif
