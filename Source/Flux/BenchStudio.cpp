#include "BenchStudio.h"
#include "BenchDesk.h"
#include "BenchGuide.h"
#include "Field.h"
#include "AudioFX.h"
#include "FluxGlass.h"
#include "Finish.h"
#include "Type.h"
#include "OpticMount.h"
#include "OutputRules.h"
#include "StudioProjection.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

void FluxRetireStudioIron(UProceduralMeshComponent& Mesh,int32 Model);
namespace BenchShelf {FString SharedPerk(int64 Fit,int Here);}

namespace BenchInspect
{
 static double Slope(AField& F){
  return StudioProjection::Slope(F.Eye.Get(),Cast<APlayerController>(F.GetController()),80.);
 }
 static bool Mechanism(int Slot){return Slot>=BenchRules::Legacy&&Slot<BenchRules::Functional;}
 static float Facing(int Slot){return Mechanism(Slot)?-82.f:77.f;}
 struct FMarker {
  float L=0,T=0,R=0,B=0;
  bool Visible=false,Reverse=false;
 };
 // DisplayGun is parented to the eye, with its own 80-degree inspection
 // lens. Project the fitted mesh's eight corners using the live pivot,
 // pitch, scale and aspect. Never draw a marker across the reverse face.
 static FMarker Locate(const FTransform& Placement,const FBox& Local,double Step){
  FMarker Result;
  if(!Local.IsValid||!FMath::IsFinite(Step)||Step<=0.||Placement.ContainsNaN())return Result;
  const auto Mid=Local.GetCenter(),Extent=Local.GetExtent();
  const auto Ray=Placement.TransformPosition(Mid).GetSafeNormal();
  if((Placement.GetUnitAxis(EAxis::Y)|Ray)<.14){
   Result.Reverse=true;return Result;
  }
  double Left=1.e6,Right=-1.e6,Top=1.e6,Bottom=-1.e6;
  const double Focal=1./Step;
  for(int J=0;J<8;++J){
   const auto P=Placement.TransformPosition(Mid+Extent*FVector(J&1?1:-1,J&2?1:-1,J&4?1:-1));
   if(P.X<2.||P.ContainsNaN())return Result;
   const double X=640.+P.Y*Focal/P.X,Y=360.-P.Z*Focal/P.X;
   Left=FMath::Min(Left,X);Right=FMath::Max(Right,X);
   Top=FMath::Min(Top,Y);Bottom=FMath::Max(Bottom,Y);
  }
  if(Left<114||Right>1166||Top<120||Bottom>541)return Result;
  Result.L=float(Left)-5;Result.T=float(Top)-5;Result.R=float(Right)+5;Result.B=float(Bottom)+5;
  Result.Visible=true;
  return Result;
 }
}

void FBenchStudio::Enter(AField& F)
{
 if(Active||!F.P||!F.DisplayGun||!F.Weapon)return;
 *this=FBenchStudio{};
 auto& D=F.BenchDesk;
 D.Showroom.Pause(F);
 Yaw=BenchInspect::Facing(D.Slot);
 D.Notice.Reset();
 F.VectorView.Preview(F,F.P->Gun(D.Gun).Model,Enamel::Index(F.P,D.Gun),D.Gun);
 if(!F.DisplayGun->GetNumSections()){D.Notice=TEXT("This model has no preview.");return;}
 Mount(F,true);
 F.Hardware.Inspect(F,D.Gun);
 Fit(F,D.Proposal);Pose(F,0);
 FluxSoundAtGain(F.GetWorld(),1138,.38f);
}
void FBenchStudio::Mount(AField& F,bool Hardware)
{
 if(Active)return;
 OriginalFov=F.Eye->FieldOfView;
 Active=true;
 // The arms and the off-hand may have their own visibility. Record only
 // changes made by this view, so a stowed part cannot appear on exit.
 TArray<USceneComponent*> Children;
 F.Weapon->GetChildrenComponents(true,Children);Children.Add(F.Weapon);
 for(auto* C:Children)if(C&&C->IsVisible()){Hidden.Add(C);C->SetVisibility(false);}
 F.FlashLight->SetIntensity(0);F.Eye->SetFieldOfView(80);
 if(auto* Wall=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall"))))Wall->SetVisibility(true);
 F.DisplayGun->SetVisibility(true);
 if(Hardware)for(auto& Ref:Parts){
  auto* Piece=NewObject<UProceduralMeshComponent>(&F);
  Piece->SetupAttachment(F.DisplayGun);
  Piece->SetCastShadow(false);Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Piece->SetCanEverAffectNavigation(false);Piece->SetVisibility(false);Piece->RegisterComponent();
  Ref=Piece;
 }
 F.Bench->SetIntensity(310);
 auto* Lamp=NewObject<UPointLightComponent>(&F);
 Lamp->SetupAttachment(F.Eye);
 Lamp->SetLightColor(FLinearColor(.25f,.71f,1.f));
 Lamp->SetRelativeLocation(FVector(30,14,11));Lamp->SetCastShadows(false);
 Lamp->SetVolumetricScatteringIntensity(0.f);Lamp->SetAttenuationRadius(72);
 Lamp->SetIntensity(135);Lamp->RegisterComponent();Rim=Lamp;
}
void FBenchStudio::End(AField& F,bool Silent)
{
 if(!Active)return;
 Active=false;Compare=Demonstrating=false;Travel=0;SensorGlow.Reset();Pendulum.Close();
 for(auto& Ref:Parts)if(Ref.IsValid())Ref->DestroyComponent();
 if(Rim.IsValid())Rim->DestroyComponent();
 if(auto* Wall=Cast<UStaticMeshComponent>(F.GetDefaultSubobjectByName(TEXT("StudioWall"))))Wall->SetVisibility(false);
 F.DisplayGun->SetVisibility(false);
 F.Hardware.Exit(F);F.Bench->SetIntensity(0);F.Eye->SetFieldOfView(OriginalFov);
 for(const auto& Ref:Hidden)if(Ref.IsValid())Ref->SetVisibility(true);
 Hidden.Reset();
 if(this==&F.BenchDesk.Studio)F.BenchDesk.Notice.Reset();
 F.BlockTrigger=true;F.PadFeel.TriggerHeld=false;
 if(!Silent)FluxSoundAtGain(F.GetWorld(),959,.34f);
}
void FBenchStudio::Fit(AField& F,int64 Code,int32 Item)
{
 if(Code==Showing)return;
 using namespace BenchRules;
 const int Gun=Item==INDEX_NONE?F.BenchDesk.Gun:Item,Model=F.P->Gun(Gun).Model;
 for(int S=0;S<FWorkshopRig::Count;++S){
  if(Showing>=0&&Read(Showing,S)==Read(Code,S))continue;
  FWorkshopRig::MountDisplay(Parts[S].Get(),Model,S,Read(Code,S));
 }
 static_assert(UE_ARRAY_COUNT(Parts)==8+FWorkshopRig::AuxCount);
 for(int S=0;S<FWorkshopRig::AuxCount;++S){
  const int Part=Read(Code,BenchRules::Legacy+S);
  if(Showing>=0&&Read(Showing,BenchRules::Legacy+S)==Part)continue;
  auto* Glow=FWorkshopRig::AuxDisplay(Parts[8+S].Get(),Model,S,Part);
  if(S==BenchRules::Sensor-BenchRules::Legacy){
   SensorGlow=Glow;
   if(Glow)LampBase=Glow->K2_GetVectorParameterValue(TEXT("Color"));
  }
 }
 if(Showing<0||Read(Code,Optic)!=Read(Showing,Optic)||Read(Code,Tint)!=Read(Showing,Tint)){
  const bool Prism=F.P->PrismPart(Gun,0)!=0;
  const bool Mounted=Prism||FOpticMount::Display(*Parts[6].Get(),*Parts[7].Get(),Model,Read(Code,Optic),Read(Code,Tint));
  if(Showing<0&&Mounted)FluxRetireStudioIron(*F.DisplayGun.Get(),Model);
 }
 Showing=Code;
 Limits=F.DisplayGun->CalcBounds(FTransform::Identity).GetBox();
 auto Include=[&](UProceduralMeshComponent* Part){
  if(Part&&Part->IsVisible()&&Part->GetNumSections())Limits+=Part->CalcBounds(Part->GetRelativeTransform()).GetBox();
 };
 for(const auto& Part:Parts)Include(Part.Get());
 for(int I=PrismHardware::Bench;I<PrismHardware::Count;++I)Include(F.Fittings[I]);
}
void FBenchStudio::Pose(AField& F,float Dt)
{
 const int S=F.BenchDesk.Slot;
 const FVector Mid=Limits.GetCenter(),Size=Limits.GetExtent();
 FVector Target=Mid;
 if(Focus){
  const int K=S==BenchRules::Charm?int(BenchRules::Charm):S>=BenchRules::Reticle?int(BenchRules::Optic):S;
  if(K==BenchRules::Charm)Target=Mid+FVector(-Size.X*.2,0,-Size.Z*.37);
  if(BenchInspect::Mechanism(K)){
   const int Station=K-BenchRules::Legacy;
   const auto* Part=Parts[8+Station].Get();
   if(Part&&Part->IsVisible()&&Part->GetNumSections())Target=Part->CalcBounds(Part->GetRelativeTransform()).Origin;
   else Target=FWorkshopRig::AuxSocket(F.P->Gun(F.BenchDesk.Gun).Model,Station).GetLocation();
  }
  if(K<=BenchRules::Optic){
   auto* Part=Parts[K].Get();
   if(Part&&Part->IsVisible()&&Part->GetNumSections())Target=Part->CalcBounds(Part->GetRelativeTransform()).Origin;
   else if(K<BenchRules::Optic)Target=FWorkshopRig::Socket(F.P->Gun(F.BenchDesk.Gun).Model,K).GetLocation();
   else Target=Mid+FVector(0,0,Size.Z*.44);
  }
 }
 if(!Dt)Pivot=Mid;
 const bool Motion=F.Tune[6]>.5f;
 Pivot=Motion?FMath::VInterpTo(Pivot,Target,Dt,10):Target;
 Zoom=Motion?FMath::FInterpTo(Zoom,Focus?1.f:0.f,Dt,9):Focus?1.f:0.f;
 constexpr double Depth=21.;
 const double Step=BenchInspect::Slope(F);
 const double X=.822*640.*Step,Y=.525*360.*Step;
 const double Offset=Depth*Y*.10;
 const FRotator Rotation(0,Yaw,Roll);
 // Fit the complete assembly, including fitted extensions. When focused,
 // zoom toward the chosen socket and keep the entire model off the near plane.
 double Scale=Depth*X/FMath::Max(1.,Size.X);
 double Bound=1.e6;
 for(int I=0;I<8;++I){
  const FVector D=Rotation.RotateVector(Size*FVector(I&1?1:-1,I&2?1:-1,I&4?1:-1));
  Scale=FMath::Min3(Scale,Depth*X/FMath::Max(.01,FMath::Abs(D.Y)-D.X*X),
   (Depth*Y-Offset)/FMath::Max(.01,FMath::Abs(D.Z)-D.X*Y));
  const FVector R=D+Rotation.RotateVector(Mid-Pivot);
  Bound=FMath::Min(Bound,17.9/FMath::Max(.001,FMath::Abs(R.X)));
 }
 Scale=FMath::Min(Bound,Scale*(1.+1.55*Zoom));
 F.DisplayGun->SetRelativeScale3D(FVector(Scale));
 Pendulum.Tick(F,Motion?Dt:0.f,F.P->Gun(F.BenchDesk.Gun).Model,BenchRules::Read(Showing,BenchRules::Charm),F.DisplayGun.Get(),
   Focus&&S==BenchRules::Charm);
 F.DisplayGun->SetRelativeLocationAndRotation(FVector(Depth,0,Offset)-Rotation.RotateVector(Pivot*Scale),Rotation);
}

void FBenchStudio::Input(AField& F,APlayerController& PC,bool Accept,bool Trigger)
{
 auto& D=F.BenchDesk;
 const auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const auto Hit=[&](float X,float Y,float W,float H){return F.Pointer.Hit(X,Y,W,H);};
 if(Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::I)||
    PC.WasInputKeyJustPressed(EKeys::Tab)||Hit(1064,28,173,44)){End(F);return;}
 const bool Catalog=D.Plans||D.Ideas;
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||Hit(1175,317,60,68))
             -int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||Hit(45,317,60,68));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||Tap(EKeys::Gamepad_RightShoulder,EKeys::E)||Hit(172,639,122,44))
             -int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Hit(45,639,121,44));
 auto Move=[&](){
  Compare=false;D.Notice.Reset();D.Refresh(F);
  FluxSoundAtGain(F.GetWorld(),959,.26f);
 };
 if(DX||DY){
  if(D.Ideas)D.Idea=(D.Idea+DX+DY+BenchGuide::Roles)%BenchGuide::Roles;
  else if(D.Plans)D.Page=(D.Page+DX+DY+BenchRules::Plans)%BenchRules::Plans;
  else if(DY){
   const int Previous=D.Slot;
   D.Slot=(D.Slot+DY+BenchRules::Sockets)%BenchRules::Sockets;
   if(!BenchInspect::Mechanism(Previous)&&BenchInspect::Mechanism(D.Slot)&&Yaw>0&&Yaw<180)
    Yaw=BenchInspect::Facing(D.Slot);
   D.Item=BenchRules::Read(D.Draft,D.Slot);
  }else D.Item=(D.Item+DX+9)%9;
  Move();
 }else if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Hit(632,639,204,44)){
  Compare=!Compare;D.Notice.Reset();
  FluxSoundAtGain(F.GetWorld(),1138,.3f);
 }else if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::Z)||Hit(841,639,172,44)){
  Focus=!Focus;
 }else if(Accept||Hit(1018,639,218,44)){
  if(Catalog){End(F);return;}
  if(Compare){Compare=false;D.Notice=TEXT("Preview restored. Press A to edit the draft.");}
  else D.TogglePart(F);
 }
 if(PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))Focus=false;
 if(PC.WasInputKeyJustPressed(EKeys::MouseScrollUp))Focus=true;
 const float Dt=FMath::Clamp(F.GetWorld()->GetDeltaSeconds(),.00025f,.0667f);
 auto Stick=[&](FKey Key){
  const float V=F.Rejoin.BlockPad?0.f:PC.GetInputAnalogKeyState(Key);
  const float Dead=FMath::Clamp(F.Tune[3],.08f,.36f);
  return FMath::Sign(V)*FMath::Max(0.f,(FMath::Abs(V)-Dead)/(1.f-Dead));
 };
 auto Held=[&](FKey Key){return int(PC.IsInputKeyDown(Key));};
 const auto& Cursor=F.Pointer;
 if(Hit(106,112,1068,438)){Dragging=true;DragX=Cursor.X;DragY=Cursor.Y;}
 else if(!Cursor.Over(0,0,1280,720)||!Held(EKeys::LeftMouseButton))Dragging=false;
 if(Dragging){
  Yaw=FRotator::NormalizeAxis(Yaw+(Cursor.X-DragX)*.49f);
  Roll=FRotator::NormalizeAxis(Roll+(DragY-Cursor.Y)*.42f);
  DragX=Cursor.X;DragY=Cursor.Y;Turn=Tilt=0;
 }else{
  const auto Smooth=[&](float V,float To){return F.Tune[6]>.5f?FMath::FInterpTo(V,To,Dt,12.f):To;};
  Turn=Smooth(Turn,Stick(EKeys::Gamepad_RightX)+Held(EKeys::D)-Held(EKeys::A));
  Tilt=Smooth(Tilt,Stick(EKeys::Gamepad_RightY)+Held(EKeys::W)-Held(EKeys::S));
  Yaw=FRotator::NormalizeAxis(Yaw+Dt*Turn*121.f);
  Roll=FRotator::NormalizeAxis(Roll+Dt*Tilt*105.f);
 }
 const bool Reset=Tap(EKeys::Gamepad_RightThumbstick,EKeys::R)||Hit(301,639,163,44);
 if(Reset){Turn=Tilt=0;Roll=-11;Yaw=BenchInspect::Facing(D.Slot);Focus=false;}
 const int64 Previous=Showing;
 Fit(F,Compare?F.P->Bench.Get(D.Gun):D.Proposal);
 // Show both endpoints of each physical mechanism. The regular control
 // router owns trigger gating, so a held or reconnecting pad cannot cycle it.
 if(Reset||Compare||Showing<BenchRules::Extension)Demonstrating=false;
 else if(Trigger||PC.WasInputKeyJustPressed(EKeys::T)||Hit(472,639,151,44))Demonstrating=!Demonstrating;
 const float Start=Travel,Target=Demonstrating?1.f:0.f;
 Travel=!Compare&&F.Tune[6]>.5f?FMath::FInterpTo(Travel,Target,Dt,12.f):Target;
 if(FMath::Abs(Travel-Target)<.001f)Travel=Target;
 if(Start!=Travel||(Previous!=Showing&&Travel>0)){
  const int Model=F.P->Gun(D.Gun).Model;
  for(int S=0;S<FWorkshopRig::AuxCount;++S){
   auto* Mesh=Parts[8+S].Get();
   if(!Mesh||!Mesh->IsVisible())continue;
   const FTransform MountPose=FWorkshopRig::AuxSocket(Model,S,Travel,Travel,8*Travel);
   if(!Mesh->GetRelativeTransform().Equals(MountPose,.0001))Mesh->SetRelativeTransform(MountPose);
  }
  if(SensorGlow.IsValid())SensorGlow->SetVectorParameterValue(TEXT("Color"),
      LampBase*(1.f+.72f*Travel*FluxOutput::Lamp(F.OutputCab.Applied.Flash)));
 }
 Pose(F,Dt);
}

void FBenchStudio::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)
{
 const auto& D=F.BenchDesk;
 const auto& P=*F.P;
 const auto& B=P.Bench;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.003f,.008f,.016f,.96f),Sheet(.015f,.037f,.062f),Edge(.10f,.24f,.31f),
  White(.93f,.97f,1),Faint(.51f,.68f,.77f),Gold(1,.67f,.22f),Mint(.2f,.98f,.8f),
  Pick(.022f,.134f,.156f),Red(1,.32f,.23f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Label=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Middle=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Middle);
 };
 auto Button=[&](float X,float Y,float W,float H,const FString& S,FLinearColor C,bool Hot=false){
  const bool Selected=Hot||F.Pointer.Over(X,Y,W,H);
  Box(X,Y,W,H,Selected?Pick:Sheet);
  if(Selected)Box(X,Y+H-3,W,3,C);
  Label(S,X+W*.5f,Y+H*.5f-10,17,C,true);
 };
 const bool Catalog=D.Plans||D.Ideas;
 const int Grade=B.Tier(D.Slot,D.Item);
 const int Points=BenchRules::Spend(Showing),Capacity=B.Capacity(P,D.Gun);
 const bool Actual=Compare||Showing==B.Get(D.Gun);
 const bool Hardware=!Catalog&&D.Slot<BenchRules::Functional&&D.Item>0;
 const bool Charm=!Catalog&&D.Slot==BenchRules::Charm;
 const bool Scoping=Catalog||D.Slot==BenchRules::Optic||D.Slot==BenchRules::Reticle||D.Slot==BenchRules::Tint;
 const bool Taken=D.Item>0&&D.Item==BenchRules::Read(D.Draft,D.Slot);
 const auto Name=Catalog?D.Ideas?FString(BenchGuide::Role(D.Idea)):FString::Printf(TEXT("Design %02d"),D.Page+1):
  BenchText::Name(D.Slot,BenchRules::Read(Showing,D.Slot));
 const FLinearColor Color=(Hardware||Charm)&&!Compare&&Grade?BenchText::Color(Grade):White;
 const float Side=X0/U,Margin=Y0/U;
 Box(-Side,-Margin,1280+2*Side,103+Margin,Ink);
 Box(-Side,551,1280+2*Side,169+Margin,Ink);
 Box(44,27,4,51,Gold);
 Label(TEXT("INSPECT"),62,28,24,White);
 Label(Compare?TEXT("INSTALLED"):Actual?TEXT("CURRENT FIT"):TEXT("PREVIEW"),63,60,14,Actual?Mint:Gold);
 Label(P.Gun(D.Gun).Name,269,28,24,P.LootColor(D.Gun));
 Label(FString::Printf(TEXT("MK %d    /    %s    /    %d of %d points"),P.GunLevel(D.Gun),P.RarityName(D.Gun),Points,Capacity),
   269,60,15,Points>Capacity?Red:Faint);
 Label(TEXT("Right stick  /  WASD  /  Drag to rotate"),735,44,15,Faint);
 Button(1064,28,173,44,TEXT("B / Esc   Back"),Mint);
 const float W=1192.f/int(BenchRules::Sockets);
 for(int S=0;S<BenchRules::Sockets;S++){
  const int I=BenchRules::Read(Showing,S);
  const bool Here=S==D.Slot&&!Catalog;
  Box(44+W*S,107,W-3,Here?5:2,Here?Mint:I?BenchText::Color(B.Tier(S,I)):Edge);
 }
 Button(45,317,60,68,TEXT("<"),White);
 Button(1175,317,60,68,TEXT(">"),White);
 BenchInspect::FMarker Mark;
 if(Hardware&&!Compare&&BenchInspect::Mechanism(D.Slot)&&F.DisplayGun){
  const auto* Mesh=Parts[8+D.Slot-BenchRules::Legacy].Get();
  if(Mesh&&Mesh->IsVisible()&&Mesh->GetNumSections()){
   Mark=BenchInspect::Locate(Mesh->GetRelativeTransform()*F.DisplayGun->GetRelativeTransform(),
      Mesh->CalcBounds(FTransform::Identity).GetBox(),BenchInspect::Slope(F));
   if(Mark.Visible){
    // Small two-tone ticks leave the actual finish and moving parts clear.
    const float Arm=FMath::Clamp(FMath::Min(Mark.R-Mark.L,Mark.B-Mark.T)*.26f,5.f,9.f);
    for(int I=0;I<4;++I){
     const float X=I&1?Mark.R:Mark.L,Y=I&2?Mark.B:Mark.T;
     const float X1=I&1?X-Arm+2:X,Y1=I&2?Y-Arm+2:Y;
     Box(X1-1,Y-1,Arm+2,4,Ink);Box(X-1,Y1-1,4,Arm+2,Ink);
     Box(X1,Y,Arm,2,Mint);Box(X,Y1,2,Arm,Mint);
    }
   }
  }
 }
 if(Scoping)FluxGlass::Preview(HUD,Canvas,BenchRules::Read(Showing,BenchRules::Optic),BenchRules::Read(Showing,BenchRules::Reticle),
   BenchRules::Read(Showing,BenchRules::Tint),FVector2D(X0+1169*U,Y0+180*U),49*U);
 Label(Catalog?D.Ideas?TEXT("BUILD IDEAS"):TEXT("SAVED DESIGN"):BenchText::Slot(D.Slot),46,562,16,Mint);
 Label(Name,45,585,24,Color);
 FString Detail=TEXT("Factory hardware");
 FString Hint=D.Notice;
 if(Compare){
  Detail=TEXT("Installed gun");
  Hint=TEXT("Y / C   Compare with the preview");
 }else if(Catalog){
  Detail=D.Ideas?BenchGuide::Advice(D.Idea):TEXT("Saved design preview");
  Hint=TEXT("Return to Gunsmith to load or change this design.");
 }else if(Charm){
  const int G=Grade?Grade:Keepsakes::Base(D.Item);
  Detail=D.Item?BenchText::TokenBonus(D.Item,G):TEXT("No charm equipped");
  if(Hint.IsEmpty())Hint=TEXT("Land hits, then reload to activate this charm. X / Z previews its glow.");
 }else if(Hardware){
  const auto& Part=BenchRules::Guide[D.Slot][D.Item-1];
  Detail=FString::Printf(TEXT("%s     /     %d pt     /     +%d%% %s     /     -%d%% %s"),BenchText::Grade(Grade),Part.Cost,
   BenchRules::GradeBonus(Part,Grade?Grade:BenchRules::GradeFloor(D.Item)),BenchText::Axis(Part.Gain),Part.Drawback,BenchText::Axis(Part.Lose));
  if(Hint.IsEmpty()){
   Hint=BenchText::Event(Part.Effect);
   Hint+=BenchShelf::SharedPerk(Showing,D.Slot);
  }
 }else if(D.Slot>=BenchRules::Reticle)Detail=TEXT("No point cost");
 if(Hint.IsEmpty())Hint=TEXT("Use left / right to browse parts. Changes stay in your draft.");
 Label(Detail,373,564,17,White);Label(Hint,373,592,16,Faint);
 Button(45,639,121,44,TEXT("LB / Q   Prev"),Faint);
 Button(172,639,122,44,TEXT("RB / E   Next"),Faint);
 Button(301,639,163,44,Mark.Reverse?TEXT("R3 / R   Reveal"):TEXT("R3 / R   Reset"),Mark.Reverse?Gold:Faint,Mark.Reverse);
 if(Showing>=BenchRules::Extension&&!Compare)
  Button(472,639,151,44,Demonstrating?TEXT("RT / T   Rest"):TEXT("RT / T   Cycle"),Gold,Demonstrating);
 else Label(Catalog?TEXT("Change build"):TEXT("Change socket"),480,651,14,Faint);
 Button(632,639,204,44,TEXT("Y / C   Compare"),Gold,Compare);
 Button(841,639,172,44,Focus?TEXT("X / Z   Zoom out"):TEXT("X / Z   Zoom in"),Faint,Focus);
 Button(1018,639,218,44,Catalog?TEXT("A    Return"):Compare?TEXT("A    Preview"):Taken?TEXT("A    Remove"):TEXT("A / Enter   Add"),Mint,true);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGunPartVisibility,"Flux.Gunsmith.PartVisibility",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FGunPartVisibility::RunTest(const FString&)
{
 const auto Bounds=FBox::BuildAABB(FVector::ZeroVector,FVector(1.32,.51,.93));
 const double Spread=2.*FMath::Tan(FMath::DegreesToRadians(40.));
 for(const double Step:{Spread/1280.,Spread/1680.,Spread/2560.})for(const int Angle:{-82,-105,-57,77,115,65})
  for(const int Bank:{-11,23})for(const double Scale:{.25,.45,.8}){
   const FTransform Pose(FRotator(0,Angle,Bank),FVector(21,0,0),FVector(Scale));
   const auto V=BenchInspect::Locate(Pose,Bounds,Step);
   if(Angle<0){
    if(!V.Visible||V.Reverse||V.L>=640||V.R<=640||V.T>=360||V.B<=360)
     return TestTrue(TEXT("Visible mechanism bracketed on both axes"),false);
    // An incorrect lens can still bracket the exact centre of the screen.
    const FTransform Shifted(FRotator(0,Angle,Bank),FVector(21,21*Step*310,-21*Step*75),FVector(Scale));
    const auto Mark=BenchInspect::Locate(Shifted,Bounds,Step);
    if(!Mark.Visible||Mark.L>=950||Mark.R<=950||Mark.T>=435||Mark.B<=435)
     return TestTrue(TEXT("Offset mechanism follows the projected socket"),false);
   }else if(V.Visible||!V.Reverse)return TestTrue(TEXT("No mark through a receiver"),false);
  }
 const FTransform Offscreen(FRotator(0,-82,-11),FVector(21,42,0));
 TestFalse(TEXT("No marker on a HUD control"),BenchInspect::Locate(Offscreen,Bounds,Spread/1280.).Visible);
 namespace R=BenchRules;
 int Checked=0;
 for(int A=0;A<R::Functional;++A)for(int B=A+1;B<R::Functional;++B)
  for(int I=1;I<=R::Items;++I)for(int J=1;J<=R::Items;++J){
   const int64 Pair=R::Set(R::Set(0,A,I),B,J);
   const auto Effect=R::Guide[A][I-1].Effect;
   const bool Shared=Effect!=R::Plain&&Effect==R::Guide[B][J-1].Effect;
   if(Shared==BenchShelf::SharedPerk(Pair,A).IsEmpty()||Shared==BenchShelf::SharedPerk(Pair,B).IsEmpty())
    return TestTrue(TEXT("Only repeated gameplay effects get a warning"),false);
   ++Checked;
  }
 TestEqual(TEXT("All pairs of different hardware sockets"),Checked,6720);
 return !HasAnyErrors();
}
#endif
