#include "Field.h"
#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Chasing.h"
#include "SilverLayer.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void FluxRetireStudioIron(UProceduralMeshComponent& Mesh,int32 Model);

// A disposable live range pass. Check the result of the previous frame's
// automatic binding before touching the next weapon or pressing the trigger.
void FluxWorkshopTrial(AField& F,APlayerController& PC,float Before)
{
 using Rig=FWorkshopRig;
 constexpr int Gallery[]={0,1,6,10,14,21,24,26,32,35,37,40,47,53,57,58,59,60};
 constexpr int Models[]={0,57,58,6};
 constexpr int Seats=Highwater::ModelCount*Rig::Count;
 constexpr float KitDuration=2.95f,StrikeDuration=1.77f;
 // One frame per model, another per view and surplus time for queued captures.
 constexpr float Deadline=.26f+.05f*(Highwater::ModelCount+UE_ARRAY_COUNT(Gallery)+1)
  +UE_ARRAY_COUNT(Models)*(KitDuration+.05f)+StrikeDuration+8.f;
 struct FRun
 {
  TWeakObjectPtr<AField> Owner;
  int Checks=0,Family=-1,Stage=0,Views=0,Ammo=0,Fired=0,Kit=-1,Contacts=0;
  int Swings=0,ReloadFrames=0,Shots=0,LightFrames=0,ADSFrames=0;
  int Recut=0,Reactions=0,Coatings=0,Studios=0;
  bool Seen[Rig::Count][Rig::Variants]{};
  bool SeenAux[Rig::AuxCount][Rig::Variants]{};
  bool TriggerMoves=false,SpringMoves=false,LeverMoves=false;
  bool Started=false,Closed=false,Exchanged=false,Recoil=false,Shutter=false,Seated=false;
  float Start=0;
 };
 static FRun S;
 if(S.Owner.Get()!=&F||Before<=0){S=FRun{};S.Owner=&F;}
 if(S.Closed)return;
 auto& View=F.WorkshopRig;
 const float Time=F.Clock;
 auto Check=[&](bool Valid,const TCHAR* What){
  ++S.Checks;
  if(Valid||F.TrialFail)return;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("WorkshopRig failure %s model=%d stage=%d t=%.3f elapsed=%.3f visible=%d aim=%.3f reload=%.3f kick=%.3f melee=%d"),
   What,S.Family,S.Stage,Time,Time-S.Start,View.VisibleCount(),F.Aim,F.Reload,F.Kick,int(F.Blades.Active()));
 };
 auto Finish=[&](){
  S.Closed=true;
  UE_LOG(LogTemp,Display,TEXT("WorkshopRig detail active=%d signals=%d finishes=%d studio=%d"),S.Recut,S.Reactions,S.Coatings,S.Studios);
  UE_LOG(LogTemp,Display,TEXT("WorkshopRig complete %s checks=%d families=%d contacts=%d shots=%d reports=%d ADS=%d reload=%d lights=%d blade=%d views=%d"),
    F.TrialFail?TEXT("FAIL"):TEXT("PASS"),S.Checks,S.Family,S.Contacts,S.Fired,S.Shots,S.ADSFrames,S.ReloadFrames,S.LightFrames,S.Swings,S.Views);
  FPlatformMisc::RequestExit(false);
 };
 auto Snap=[&](const FString& Name){
  if(S.Stage==1&&S.Kit==3)return;
  if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots"))){
   Check(!FScreenshotRequest::IsScreenshotRequested(),TEXT("separate capture frames"));
   FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Gunsmith")+Name+TEXT(".png")),false,false);
  }
  ++S.Views;
 };
 Check(F.Test&&F.TrialMode&&F.P&&FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Time<Deadline,TEXT("offscreen loaner run"));
 if(F.TrialFail){Finish();return;}
 if(Time<.26f)return;
 if(!S.Started){
  F.Proof.Enter(F,true);F.Menu=F.Tree=F.Proof.Console=false;
  F.Proof.Setup.Lane=3;F.Proof.Setup.Distance=1;F.Proof.Restart(F);
  Check(F.Proof.Active&&F.Proof.Loan&&F.P!=F.Story&&F.Weapon&&F.ReloadMag,TEXT("isolated range"));
  if(F.TrialFail){Finish();return;}
  F.P->Bench.Range();F.P->Edges.Layout=0;F.P->QuickEnabled=false;
  S.Started=true;
 }
 auto& P=*F.P;
 const bool Detail=FluxChasing::Enabled()&&FluxSilver::Enabled()&&!FParse::Param(FCommandLine::Get(),TEXT("NoSurfaceFinish"));
 auto Equip=[&](int Model,int64 Code){
  int Gun=0;
  while(Gun<P.GunCount()&&P.Gun(Gun).Model!=Model)++Gun;
  Check(Gun<P.GunCount()&&BenchRules::Spend(Code)<=BenchRules::Cap&&P.Bench.Fit(P,Gun,Code)&&P.Equip(Gun),TEXT("fit within allowance"));
  if(F.TrialFail)return;
  F.Equip();F.FillMag();
  F.Swap=F.Cast=F.Kick=F.Fire=F.Reload=F.Aim=F.Rebound=0;
  F.BlockTrigger=false;F.ToastTime=0;F.Cursor=P.Owned.IndexOfByKey(Gun);
  PC.SetControlRotation(FRotator::ZeroRotator);
  S.Ammo=F.Ammo;
 };
 auto Project=[&](int Model){
  const int Prime=Model%Rig::Count;
  int64 Code=0;
  for(int Part=0;Part<Rig::Count;++Part){
   const int Item=Part==Prime?1+Model/Rig::Count%8:1+(Model+Part)%3;
   Code=BenchRules::Set(Code,Part,Item);
  }
  return BenchRules::Set(Code,BenchRules::Legacy+Model%Rig::AuxCount,1+Model/Rig::AuxCount%8);
 };
 constexpr auto Working=[](int Item,int Mag,int Lens){
  int64 Code=0;
  const int Parts[Rig::Count]={Item,2,1,Mag,Mag==5?5:2,Lens};
  for(int Part=0;Part<Rig::Count;++Part)Code=BenchRules::Set(Code,Part,Parts[Part]);
  return Code;
 };
 if(!S.Stage){
  if(S.Family>=0){
   const int Model=S.Family;
   const int64 Code=Project(Model);
   if(!S.Shutter){
    if(FluxChasing::Legacy(Model)){
     struct FRail {double X,Z;int32 Group;};
     // Factory rail axes recorded before the optional rebuild.
     static constexpr FRail Reference[]={
       {3,15.4,2},{10,13.95,1},{16,12.6,0},{10,13.5,0},{3,17.4,2},{10,14.45,1},
       {10,12.35,0},{10,13.55,1},{3,16.6,2},{5,13.85,0},{14,12.45,0},{10,13.6,1},
       {-2,16.95,2},{28,12.7,1},{10,14.65,0},{3,16.7,2},{10,13.35,1}};
     const auto& Fit=Reference[Model-FluxChasing::First];
     const FVector Center=F.Weapon->GetComponentTransform().InverseTransformPosition(F.Sights.Center());
     Check(F.Hardware.Receiver==Model&&!F.Optic.Ring.High&&F.Sights.Group(Model)==Fit.Group,TEXT("factory receiver and optic mode"));
     if(!FOpticMount::Classic())Check(F.Sights.Ready()&&Center.Equals(FVector(Fit.X,0,Fit.Z),.005),TEXT("visible calibrated rail on refreshed model"));
     if(FluxChasing::Enabled()){
      Check(View.Witness.Ink.IsValid()&&View.Witness.Model==Model,TEXT("safety flag bind"));
      ++S.Recut;
     }
    }
    if(F.DisplayGun){
     F.VectorView.Preview(F,Model,0,P.Equipped);
     auto VisibleIndices=[&](){
      int32 Total=0;
      for(int32 J=0;J<F.DisplayGun->GetNumSections();++J){
       const auto* Q=F.DisplayGun->GetProcMeshSection(J);
       if(Q&&Q->bSectionVisible)Total+=Q->ProcIndexBuffer.Num();
      }
      return Total;
     };
     const int32 Full=VisibleIndices();
     FluxRetireStudioIron(*F.DisplayGun,Model);
     const int32 After=VisibleIndices();
     FluxRetireStudioIron(*F.DisplayGun,Model);
     constexpr int32 Plain[]={1,6,7,8,10,11,12,14,16,19,21,38};
     bool Fixed=true;
     for(int32 Id:Plain)if(Id==Model)Fixed=false;
     Check(After>0&&(Fixed?After<Full:After==Full)&&VisibleIndices()==After,TEXT("studio removes only original irons once"));
     ++S.Studios;
    }
   }
   Check(View.BoundModel()==Model&&View.VisibleCount()==Rig::Count&&P.Bench.Get(P.Equipped)==Code,TEXT("six mounted modules"));
   for(int I=0;I<Rig::AuxCount;++I){
    const auto& Module=View.Aux[I];
    const int Choice=BenchRules::Read(Code,BenchRules::Legacy+I);
    auto* Part=Module.Piece.Get();
    if(!Choice){
     Check(!Part||!Part->IsVisible(),TEXT("empty side socket stays clear"));
     continue;
    }
    const auto Anchor=Rig::AuxSocket(Model,I);
    Check(Module.Item==Choice&&Part&&Part->GetNumSections()>=3&&Part->IsVisible()&&Module.Glow.IsValid()&&
        Part->GetAttachParent()==F.Weapon.Get()&&Part->IsFirstPersonRelevant()==F.Weapon->IsFirstPersonRelevant()&&
        !Part->IsCollisionEnabled()&&!Part->CastShadow&&Part->GetRelativeLocation().Equals(Anchor.GetLocation(),.002)&&
        !Part->GetComponentTransform().ContainsNaN(),TEXT("moving mechanism mount"));
    if(Model==35)Check(Module.Twin.IsValid()&&Module.Twin->IsVisible()&&Module.Mirror.IsValid(),TEXT("offhand mechanism"));
    else Check(!Module.Twin.IsValid()||!Module.Twin->IsVisible(),TEXT("no stray offhand mount"));
    S.SeenAux[I][Choice-1]=true;
   }
   for(int Part=0;Part<Rig::Count;++Part){
    auto* Component=View.Modules[Part].Get();
    const int Item=BenchRules::Read(Code,Part);
    Check(Component&&View.VariantAt(Part)==Item&&Component->GetNumSections()>=2&&Component->IsVisible()&&
     Component->GetAttachParent()==(Part==Rig::Magazine?F.ReloadMag.Get():F.Weapon.Get()),TEXT("mesh and animation parent"));
    if(F.TrialFail){Finish();return;}
    Check(Component->IsFirstPersonRelevant()==F.Weapon->IsFirstPersonRelevant(),TEXT("receiver depth match"));
    if(Detail&&!S.Shutter){
     int Painted=0;
     for(int32 J=0;J<Component->GetNumSections();++J){
      auto* Mat=Cast<UMaterialInstanceDynamic>(Component->GetMaterial(J));
      if(Mat&&Mat==View.Lamps[Part].Get())continue;
      const auto* Section=Component->GetProcMeshSection(J);
      const float Depth=Mat?Mat->K2_GetScalarParameterValue(TEXT("WorkshopDepth")):0.f;
      Check(Mat&&Depth>.68f&&Depth<1.f&&Section&&Section->ProcVertexBuffer.Num()&&
       Section->ProcVertexBuffer[0].Color!=FColor::White&&Section->ProcVertexBuffer[0].Normal.IsNormalized(),
       TEXT("metal and grip detail"));
      ++Painted;
     }
     Check(Painted==Component->GetNumSections()-1,TEXT("inlay remains independent"));
     ++S.Coatings;
    }
    const auto Seat=Rig::FittedSocket(Model,Part,Item);
    if(Part==Rig::Grip||Part==Rig::Magazine)
     Check(Component->GetRelativeRotation().Quaternion().Equals(Seat.GetRotation(),.001),TEXT("grip and magazine pitch"));
    Check(Component->GetRelativeLocation().Equals(Seat.GetLocation(),.01)&&!Component->GetComponentTransform().ContainsNaN(),
       TEXT("receiver positioning"));
    Check(View.Lamps[Part].IsValid()&&View.Lamps[Part]->K2_GetVectorParameterValue(TEXT("Color")).GetMax()>1.f,TEXT("charged inlays"));
    if(Model==35)Check(View.Paired[Part].IsValid()&&View.Paired[Part]->IsVisible(),TEXT("independent left pistol"));
    if(Model>35)Check(!View.Paired[Part].IsValid()||!View.Paired[Part]->IsVisible(),TEXT("left pistol teardown"));
    S.Seen[Part][Item-1]=true;++S.Contacts;
   }
   if(F.TrialFail){Finish();return;}
   bool Picture=false;
   for(int M:Gallery)if(M==Model)Picture=true;
   if(Picture&&!S.Shutter){
    if(FScreenshotRequest::IsScreenshotRequested()){S.Contacts-=Rig::Count;return;}
    Snap(FString::Printf(TEXT("Model%02d"),Model));S.Shutter=true;S.Contacts-=Rig::Count;return;
   }
   S.Shutter=false;
  }
  ++S.Family;
  if(S.Family<Highwater::ModelCount){Equip(S.Family,Project(S.Family));return;}
  for(auto& Row:S.Seen)for(bool Hit:Row)Check(Hit,TEXT("all variants exercised"));
  for(auto& Row:S.SeenAux)for(bool Hit:Row)Check(Hit,TEXT("all forty moving mechanisms"));
  Check(S.Contacts==Seats&&S.Views==int(UE_ARRAY_COUNT(Gallery))&&S.Studios==Highwater::ModelCount&&(!Detail||S.Coatings==Seats)&&
    (!FluxChasing::Enabled()||S.Recut==17),TEXT("complete gallery"));
  S.Stage=1;
 }
 if(S.Stage==1){
  // Four budgets, including a full 12 point kit and two suppressors.
  if(S.Kit<0){
   S.Kit=0;S.Start=Time;
   constexpr auto Full=BenchRules::Set(Working(2,5,5),BenchRules::TriggerGroup,4);
   static_assert(BenchRules::Spend(Full)==BenchRules::Cap&&BenchRules::Spend(BenchRules::Set(Full,0,8))>BenchRules::Cap);
   Equip(Models[0],Full);
   Check(BenchRules::Spend(Full)==12&&!P.Bench.Fit(P,P.Equipped,BenchRules::Set(Full,0,8))&&
    P.Bench.Get(P.Equipped)==Full,TEXT("preserve full legal build on overflow"));
   S.Shots=F.BenchFX.Shots;
   return;
  }
  const float T=Time-S.Start;
  auto Due=[&](float When){return Before-S.Start<When&&T>=When;};
  const auto Device=FInputDeviceId::CreateFromInternalId(0);
  auto Axis=[&](FKey Key,bool Down){PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,Down?1.f:0.f,Time-Before,1,FPlatformTime::Cycles64()));};
  auto Tap=[&](FKey Key,float At){
   if(Due(At)||Due(At+.075f))PC.InputKey(FInputKeyEventArgs(nullptr,Device,Key,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  };
  Axis(EKeys::Gamepad_LeftTriggerAxis,T>.39f&&T<2.27f);
  Axis(EKeys::Gamepad_RightTriggerAxis,T>1.f&&T<(S.Kit==3?1.21f:2.12f));
  if(S.Kit==3&&FluxChasing::Enabled()){
   if(Due(.23f)){
    auto* Flag=View.Witness.Ink.Get();
    const auto Tone=Flag?Flag->K2_GetVectorParameterValue(TEXT("Color")):FLinearColor::Black;
    Check(Flag&&Tone.R>Tone.G,TEXT("copper low-charge indication"));
   }
   if(View.Witness.Impulse>.2f&&T>1.f)S.Reactions|=1;
   if(F.Reload>0&&View.Witness.Loading)S.Reactions|=2;
  }
  Tap(EKeys::Gamepad_FaceButton_Left,2.53f);
  if(T>.11f&&T<.34f){
   Check(View.VisibleCount()==6,TEXT("ready pose"));
   if(View.Light.IsValid()&&View.Light->IsVisible())++S.LightFrames;
   if(S.Kit==1)Check(View.Beam.IsValid()&&View.Beam->IsVisible()&&View.Ray.IsValid()&&
      !View.Beam->IsFirstPersonRelevant()&&View.Dot.IsValid()&&!View.Dot->IsFirstPersonRelevant(),TEXT("projected laser in world space"));
  }
  if(Due(.31f))Snap(FString::Printf(TEXT("Lamp%d"),S.Kit));
  if(T>.86f&&T<1.97f){
   if(F.Aim>.95f)++S.ADSFrames;
   Check(F.Aim>.81f&&View.VisibleCount()==6&&(!View.Beam.IsValid()||!View.Beam->IsVisible()),TEXT("aim without beam glare"));
  }
  if(Due(.94f))Snap(FString::Printf(TEXT("Scope%d"),S.Kit));
  if(T>1.f&&F.Kick>.03f&&View.Modules[Rig::Muzzle].IsValid()){
   const auto X=Rig::Socket(Models[S.Kit],Rig::Muzzle).GetLocation().X;
   S.Recoil|=View.Modules[Rig::Muzzle]->GetRelativeLocation().X<X-.005;
  }
  if(T>.5f){
   if(S.Kit==0&&View.Aux[0].Piece.IsValid())S.TriggerMoves|=View.Aux[0].Piece->GetRelativeRotation().Pitch<-.08;
   if(S.Kit==1&&View.Aux[4].Piece.IsValid())S.LeverMoves|=View.Aux[4].Piece->GetRelativeRotation().Pitch>16.;
   if(S.Kit==2&&View.Aux[2].Piece.IsValid())
    S.SpringMoves|=View.Aux[2].Piece->GetRelativeScale3D().X<Rig::AuxSocket(Models[S.Kit],2).GetScale3D().X-.001;
  }
  if(Due(2.39f)){
   Check(F.Ammo<S.Ammo&&S.Recoil,TEXT("live ammunition and muzzle travel"));
   S.Fired+=S.Ammo-F.Ammo;
  }
  if(F.Reload>0){
   auto* Part=View.Modules[Rig::Magazine].Get();
   const double Moved=F.ReloadMag->GetRelativeLocation().Size();
   if(Moved>1.){
    ++S.ReloadFrames;
    Check(Part&&Part->GetAttachParent()==F.ReloadMag.Get()&&Part->IsVisible()==F.ReloadMag->IsVisible(),
       TEXT("reload follower"));
    if(Part){
     const FVector Goal=F.ReloadMag->GetComponentTransform().TransformPosition(Part->GetRelativeLocation());
     Check(Part->GetComponentLocation().Equals(Goal,.02),TEXT("feed remains seated"));
    }
   }
   if(!S.Exchanged&&Moved>5.){Snap(FString::Printf(TEXT("Reload%d"),S.Kit));S.Exchanged=true;}
  }else if(T>KitDuration){
   Check(S.Exchanged&&F.Ammo==P.Magazine(),TEXT("manual reload complete"));
   S.Recoil=S.Exchanged=false;
   S.Start=Time;
   if(++S.Kit<int(UE_ARRAY_COUNT(Models))){
    if(S.Kit==1)Equip(Models[1],BenchRules::Set(BenchRules::Set(Working(6,2,8),BenchRules::Sling,1),BenchRules::ThrowLever,4));
    else if(S.Kit==2)Equip(Models[2],BenchRules::Set(Working(8,1,6),BenchRules::Spring,8));
    else{
     Equip(Models[3],BenchRules::Set(Working(1,4,5),BenchRules::Sensor,4));
     S.Ammo=F.Ammo=FMath::Max(1,P.Magazine()/5);
    }
   }else{
    S.Shots=F.BenchFX.Shots-S.Shots;
    Check(F.Tune[6]<=.01f||(S.TriggerMoves&&S.SpringMoves&&S.LeverMoves),TEXT("trigger movement, spring recoil and ADS pivot"));
    Check(!FluxChasing::Enabled()||S.Reactions==3,TEXT("weapon-mounted signal responds to fire and reload"));
    Check(S.Fired>=12&&S.Shots>=12&&S.ADSFrames>=12&&S.ReloadFrames>=9&&S.LightFrames>=9,TEXT("live reporting and spotlight"));
    S.Stage=2;
   }
  }
  return;
 }
 if(S.Stage==2){
  const float T=Time-S.Start;
  auto Due=[&](float When){return Before-S.Start<When&&T>=When;};
  if(Due(.27f)||Due(.34f)){
   const auto Device=FInputDeviceId::CreateFromInternalId(0);
   PC.InputKey(FInputKeyEventArgs(nullptr,Device,EKeys::Gamepad_RightThumbstick,Due(.27f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
  }
  if(F.Blades.Active()){
   const bool Stowed=F.BladeView.Holstered();
   Check(F.BladeView.Visible()&&Stowed==bool(F.Weapon->bHiddenInGame)&&Stowed!=F.Weapon->IsVisible(),TEXT("weapon tracks handoff"));
   if(F.Blades.Playback>=.16f&&F.Blades.Playback<=.81f)
    Check(Stowed&&!View.VisibleCount(),TEXT("receiver and modules hidden across contact"));
   ++S.Swings;
   if(!S.Seated&&F.Blades.Playback>=.34f){Snap(TEXT("Cutlass"));S.Seated=true;}
  }
  if(Due(1.16f)){
   Check(S.Swings>=6&&S.Seated&&!F.BladeView.Visible()&&F.Weapon->IsVisible()&&View.VisibleCount()==6,TEXT("restore following strike"));
   F.Proof.Console=true;
  }
  if(Due(1.29f)){
   Check(!View.VisibleCount(),TEXT("range menu suppression"));F.Proof.Console=false;
  }
  if(Due(1.49f)){
   Check(View.VisibleCount()==6,TEXT("range menu closes"));Snap(TEXT("Restored"));
   Check(P.Bench.Fit(P,P.Equipped,0),TEXT("factory reset"));
  }
  if(T>StrikeDuration&&!FScreenshotRequest::IsScreenshotRequested()){
   Check(!View.VisibleCount()&&(!View.Light.IsValid()||!View.Light->IsVisible())&&
     (!View.Beam.IsValid()||!View.Beam->IsVisible())&&!P.SaveRevision()&&S.Views==29,TEXT("clean teardown"));
   Finish();
  }
 }
}
#endif
