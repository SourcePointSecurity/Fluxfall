#include "GearStudio.h"
#include "GearRehearsal.h"
#include "Field.h"
#include "ArmoryPointer.h"
#include "AudioFX.h"
#include "BladeView.h"
#include "DemoReel.h"
#include "Finish.h"
#include "LootUI.h"
#include "Type.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

void FluxLoadMesh(UProceduralMeshComponent* Mesh,FString Name);
namespace TackleView {UMaterialInstanceDynamic* Finish(UProceduralMeshComponent* Mesh,int Id);}
namespace FluxArmory
{
 int32 Group(int32 Model);
 const TCHAR* FilterName(int32 Index);
 TArray<int32> Indices(const UFluxSave* P,int32 Sort,int32 Filter);
}
namespace GearTurntable
{
 static const TCHAR* Technique(int32 Id)
 {
  const int32 M=UFluxSave::Gun(Id).Model;
  if(M>=22)return UFluxSave::WeaponBehavior(Id);
  static constexpr const TCHAR* Tips[]={
   TEXT("Start with a short burst. Aim as you move to the next target."),
   TEXT("Tap for precise shots. Reload while changing targets."),
   TEXT("Close the gap before firing. Center the whole spread on one foe."),
   TEXT("Hold the lane. Sweep to the next target without lifting the trigger."),
   TEXT("Strafe across the attack line and fire from the hip at close range."),
   TEXT("Settle the sight on a weak point before each shot."),
   TEXT("Control the opening burst, then aim for the next target."),
   TEXT("Fire in pairs. Let the sight settle between shots."),
   TEXT("Move close enough to catch one target with the whole spread."),
   TEXT("Aim high and wait for the sight to settle after each shot."),
   TEXT("Use sustained fire to cover a lane. Reload between waves."),
   TEXT("Try a moving burst from the hip, then aim for the next burst."),
   TEXT("Start on center mass, then track across to the next target."),
   TEXT("Keep a clear line to the target and aim for weak points."),
   TEXT("Close in before the first shot to land more pellets."),
   TEXT("Circle a close target. Aim when the gap opens."),
   TEXT("Cover one approach with sustained fire. Watch your magazine."),
   TEXT("Keep the sight steady and pick the next target between shots."),
   TEXT("Fire in short bursts. Aim when you switch targets."),
   TEXT("Keep a close target at the center of the spread."),
   TEXT("Take a long sight line. Let the weapon settle between shots."),
   TEXT("Hold the trigger and sweep the lane as the barrel spins up.")};
  return Tips[FMath::Clamp(M,0,21)];
 }
 using FluxTitle::FRect;
 constexpr FRect Back{1084,27,151,44},Prev{44,266,52,76},Next{1184,266,52,76},
 Spin{44,630,128,47},Zoom{181,630,126,47},Reset{316,630,127,47},Match{452,630,202,47},
 Clip{663,630,208,47},Pick{880,630,356,47};
 static void Fence(AField& F,APlayerController& PC)
 {
  F.Vector.PinReady=false;F.Vector.PageHeld=0;F.ArmoryDesk.Gesture.Sign=0;
  F.Quick.Fence(F,PC);
  F.PadFeel.Exit(F,PC);
  F.BlockTrigger=true;F.PadFeel.TriggerHeld=false;
 }
 static float Axis(AField& F,APlayerController& PC,FKey Stick,FKey High,FKey Low)
 {
  const float Dead=FMath::Clamp(F.Tune[3],.08f,.36f);
  const float N=PC.GetInputAnalogKeyState(Stick);
  const float Filter=FMath::Sign(N)*FMath::Max(0.f,(FMath::Abs(N)-Dead)/(1.f-Dead));
  return FMath::Clamp(Filter+int(PC.IsInputKeyDown(High))-int(PC.IsInputKeyDown(Low)),-1.f,1.f);
 }
}
int32 FGearStudio::Item(const AField& F)const
{
 if(!F.P||!Options.IsValidIndex(Index))return INDEX_NONE;
 if(Compare)return Blade()?F.P->Edges.Worn():F.P->Equipped;
 const int32 Row=Options[Index];
 return Blade()?Row:F.P->Owned.IsValidIndex(Row)?F.P->Owned[Row]:INDEX_NONE;
}
void FGearStudio::Enter(AField& F,APlayerController& PC,ESource From)
{
 if(Active||!F.Ready||!F.Menu||!F.P||F.Dead||F.Clear||!F.Eye||!F.DisplayGun||!F.Weapon||
    F.Deck.Visible||F.BenchDesk.Active||F.Reel.Active)return;
 if(From==ESource::Melee){
  if(!F.Blades.Open||F.Blades.SkillPage||F.Blades.Confirm||!EdgeLaw::Valid(F.Blades.Choice))return;
 }else{
  if(!F.P->Owned.IsValidIndex(F.Cursor))return;
  if(From==ESource::Armory?!FluxShelf::Active(F):F.StyleView<0)return;
 }
 *this=FGearStudio{};
 Source=From;
 if(Blade()){
  for(int32 J=0;J<EdgeLaw::Count;++J)Options.Add(J);
  Index=F.Blades.Choice;
 }else{
  Options=FluxArmory::Indices(F.P,FMath::Clamp(F.LootSort,0,4),FMath::Clamp(F.LootFilter,0,LootGroupCount()-1));
  Index=Options.IndexOfByKey(F.Cursor);
  if(Index==INDEX_NONE)Index=Options.Add(F.Cursor);
  if(From==ESource::Finish){
   Draft=F.StyleView;
   F.HideStyle();
  }
 }
 Original=Index;
 Spin=F.Tune[6]>.5f;
 LeftLatch=RightLatch=true;
 Active=true;
 GearTurntable::Fence(F,PC);
 Stage.Mount(F,!Blade());
 Show(F);Pose(F,0);
 FluxSoundAtGain(F.GetWorld(),1138,.35f);
}
void FGearStudio::End(AField& F)
{
 if(!Active)return;
 Active=false;
 Stage.End(F);
 Options.Reset();
 Shown=Paint=INDEX_NONE;
}
void FGearStudio::Show(AField& F)
{
 const int32 Id=Item(F);
 if(!Active||Id<0||(!Blade()&&Id>=F.P->GunCount())||(Blade()&&!EdgeLaw::Valid(Id)))return;
 const int32 Coat=Blade()?INDEX_NONE:!Compare&&Source==ESource::Finish&&Index==Original?Draft:Enamel::Index(F.P,Id);
 if(Shown==Id&&Paint==Coat)return;
 Stage.Pendulum.Close();
 Stage.Showing=INDEX_NONE;
 for(auto& Link:Stage.Parts)if(auto* Part=Link.Get())Part->SetVisibility(false);
 if(Blade()){
  FluxLoadMesh(F.DisplayGun.Get(),FFluxBladeView::Asset(Id));
  TackleView::Finish(F.DisplayGun.Get(),Id);
  Stage.Limits=F.DisplayGun->CalcBounds(FTransform::Identity).GetBox();
 }else{
  F.VectorView.Preview(F,F.P->Gun(Id).Model,Coat,Id);
  F.Hardware.Inspect(F,Id);
  Stage.Fit(F,F.P->Bench.Get(Id),Id);
 }
 Shown=Id;Paint=Coat;
 HasArt=F.DisplayGun->GetNumSections()>0&&Stage.Limits.IsValid;
 F.DisplayGun->SetVisibility(HasArt);
}
void FGearStudio::Pose(AField& F,float Dt)
{
 if(!HasArt||Shown<0||!F.DisplayGun||!Stage.Limits.IsValid)return;
 const bool Motion=F.Tune[6]>.5f;
 const float Delta=FMath::Clamp(Dt,0.f,.075f);
 if(Spin&&Motion)Yaw=FRotator::NormalizeAxis(Yaw+Delta*19.f);
 Zoom=Motion?FMath::FInterpTo(Zoom,CloseUp?1.f:0.f,Delta,13.f):CloseUp?1.f:0.f;
 int32 W=0,H=0;
 if(auto* PC=Cast<APlayerController>(F.GetController()))PC->GetViewportSize(W,H);
 const double Unit=W>0&&H>0?FMath::Min(W/1280.,H/720.)/W:1./1280.;
 const FVector Center=Stage.Limits.GetCenter(),Extent=Stage.Limits.GetExtent();
 const double Depth=26.,Step=2.*FMath::Tan(FMath::DegreesToRadians(40.))*Unit;
 const double HSpan=Step*502,VSpan=Step*177;
 const FRotator Rot(Blade()?7.:0.,Yaw,(Blade()?12.:F.VectorView.BenchTilt)+Tilt);
 // A perspective fit for all eight corners of the assembled gun, attachments
 // included. Detail mode may crop the edge, never the camera's near plane.
 double Fit=1.e4,NearLimit=1.e4;
 for(int J=0;J<8;++J){
  const auto U=Rot.RotateVector(Extent*FVector(J&1?1.:-1.,J&2?1.:-1.,J&4?1.:-1.));
  Fit=FMath::Min3(Fit,Depth*HSpan/FMath::Max(.001,FMath::Abs(U.Y)-U.X*HSpan),
    Depth*VSpan/FMath::Max(.001,FMath::Abs(U.Z)-U.X*VSpan));
  NearLimit=FMath::Min(NearLimit,(Depth-11.)/FMath::Max(.001,-U.X));
 }
 const double Scale=FMath::Min(NearLimit,Fit*(1.+.93*Zoom));
 F.DisplayGun->SetRelativeLocationAndRotation(FVector(Depth,0,Depth*Step*43)-Rot.RotateVector(Center*Scale),Rot);
 F.DisplayGun->SetRelativeScale3D(FVector(Scale));
 if(!Blade()){
  const int Charm=BenchRules::Read(Stage.Showing,BenchRules::Charm);
  Stage.Pendulum.Tick(F,Motion?Delta:0.f,F.P->Gun(Shown).Model,Charm,F.DisplayGun.Get(),false);
 }
}

void FGearStudio::Input(AField& F,APlayerController& PC,float Dt,bool Accept)
{
 namespace Pad=GearTurntable;
 if(!Active)return;
 if(!F.P||!F.Ready||!F.Menu||F.Clear||F.Dead||Item(F)<0){End(F);return;}
 const auto& P=F.Pointer;
 auto Hit=[&](const FluxTitle::FRect& R){return P.Pressed&&R.Has(P.X,P.Y);};
 auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 auto Click=[&](){FluxSoundAtGain(F.GetWorld(),959,.23f);};
 const bool Exit=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)||
  Tap(EKeys::RightMouseButton,EKeys::I)||Hit(Pad::Back);
 const bool Left=PC.GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.45f||PC.IsInputKeyDown(EKeys::Gamepad_LeftTrigger);
 const bool Right=PC.GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.45f||PC.IsInputKeyDown(EKeys::Gamepad_RightTrigger);
 const bool Auto=PC.WasInputKeyJustPressed(EKeys::U)||Hit(Pad::Spin)||
  (!LeftLatch&&!F.PadFeel.BlockLeft&&!F.Rejoin.BlockPad&&(Left||PC.WasInputKeyJustPressed(EKeys::Gamepad_LeftTrigger)));
 const bool Movie=PC.WasInputKeyJustPressed(EKeys::P)||Hit(Pad::Clip)||
  (!RightLatch&&!F.PadFeel.BlockRight&&!F.Rejoin.BlockPad&&(Right||PC.WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger)));
 LeftLatch=Left;RightLatch=Right;
 F.OpenTrigger=Left;F.BindTrigger=Right;
 const int DX=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right)||Tap(EKeys::Gamepad_RightShoulder,EKeys::E)||
     PC.WasInputKeyJustPressed(EKeys::MouseScrollDown)||Hit(Pad::Next))
    -int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left)||Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)||
     PC.WasInputKeyJustPressed(EKeys::MouseScrollUp)||Hit(Pad::Prev));
 const int DY=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const bool Pick=(Accept&&!P.Pressed)||Hit(Pad::Pick);
 if(Exit){
  const bool Restore=Source==ESource::Finish&&F.P->Owned.IsValidIndex(F.Cursor);
  End(F);
  if(Restore){F.StyleView=Draft;F.DisplayStyle(F.P->Owned[F.Cursor]);}
  Pad::Fence(F,PC);return;
 }
 if(DX||DY){
  const int Count=Options.Num(),Jump=Blade()?EdgeLaw::Variants:FMath::Min(9,FMath::Max(1,Count-1));
  Index=(Index+Count+(DX?DX:DY*Jump))%Count;
  Compare=false;Show(F);Click();
 }else if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Hit(Pad::Match)){
  Compare=!Compare;Show(F);Click();
 }else if(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::Z)||Hit(Pad::Zoom)){
  CloseUp=!CloseUp;Click();
 }else if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::R)||Hit(Pad::Reset)){
  Turn=Lift=Tilt=Zoom=0;Yaw=84;CloseUp=Spin=Dragging=false;Click();
 }else if(Auto){
  Spin=!Spin&&F.Tune[6]>.5f;Click();
 }else if(Movie){
  const int32 Id=Item(F);
  const int32 Family=Blade()?EdgeLaw::Family(Id):F.P->Gun(Id).Model;
  const auto Key=Blade()?FReel::Edge(Family):FReel::Gun(Family);
  // A family reel can be opened from any trim, including a variant whose
  // handling differs slightly. Identify the example actually on screen.
  const int32 Example=Blade()?GearRehearsal::Example(GearRehearsal::Models+Family):
    GearRehearsal::Gun(Family,F.P->GunCount(),[](int I){return UFluxSave::Gun(I).Model;});
  if(Example<0)return;
  const FString Title=FString::Printf(TEXT("%s    /    %s"),Blade()?EdgeText::Family(Family):
    FluxArmory::FilterName(FluxArmory::Group(Family)),Blade()?EdgeText::Name(Example):F.P->Gun(Example).Name);
  const FString Hint=Blade()?FString::Printf(TEXT("Strike three times for a heavy finisher. %s"),EdgeText::Trait(Family)):
    FString(Pad::Technique(Example));
  Dragging=false;
  F.Reel.Open(F,Key,Title,Hint);return;
 }else if(Pick){
  // Commit only the inspection cursor, never an item, material, point or draft.
  if(Compare){Compare=false;Show(F);Click();}
  else{
   if(Blade()){
    F.Blades.Choice=Options[Index];F.Blades.Family=EdgeLaw::Family(F.Blades.Choice);
    F.Blades.Notice.Reset();F.Blades.Node=0;F.Blades.Picture();
   }else F.Cursor=Options[Index];
   const bool Finish=Source==ESource::Finish;
   const int32 Preview=Paint;
   End(F);
   if(Finish){F.StyleView=Preview;F.DisplayStyle(F.P->Owned[F.Cursor]);}
   Pad::Fence(F,PC);return;
  }
 }
 const float Delta=FMath::Clamp(Dt,0.f,.075f);
 const bool Motion=F.Tune[6]>.5f;
 const float X=Pad::Axis(F,PC,EKeys::Gamepad_RightX,EKeys::D,EKeys::A);
 const float Y=Pad::Axis(F,PC,EKeys::Gamepad_RightY,EKeys::W,EKeys::S);
 if(P.Hit(105,102,1070,416)){Dragging=true;LastX=P.X;LastY=P.Y;}
 if(!P.Over(0,0,1280,720)||!PC.IsInputKeyDown(EKeys::LeftMouseButton))Dragging=false;
 if(!Motion||Dragging||FMath::Abs(X)>.01f||FMath::Abs(Y)>.01f)Spin=false;
 if(Dragging){
  Yaw=FRotator::NormalizeAxis(Yaw+(P.X-LastX)*.49f);
  Tilt=FRotator::NormalizeAxis(Tilt+(LastY-P.Y)*.42f);
  LastX=P.X;LastY=P.Y;Turn=Lift=0;
 }else{
  Turn=Motion?FMath::FInterpTo(Turn,X,Delta,16.f):X;
  Lift=Motion?FMath::FInterpTo(Lift,Y,Delta,16.f):Y;
  Yaw=FRotator::NormalizeAxis(Yaw+Delta*Turn*150.f);
  Tilt=FRotator::NormalizeAxis(Tilt+Delta*Lift*116.f);
 }
 Pose(F,Delta);
}

void FGearStudio::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)const
{
 namespace Pad=GearTurntable;
 if(!Active||!F.P||Shown<0||!Options.IsValidIndex(Index))return;
 const auto& P=*F.P;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 const FLinearColor Ink(.006f,.014f,.026f),Panel(.014f,.032f,.052f),Line(.075f,.132f,.18f),
  Paper(.93f,.97f,1),Grey(.56f,.71f,.79f),Mint(.17f,.96f,.84f),Gold(1,.62f,.2f),
  Hover(.028f,.123f,.153f),Coral(1,.42f,.32f);
 const int32 Id=Shown;
 const auto Tint=Blade()?EdgeText::Color(Id):P.LootColor(Id);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD.DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float H,FLinearColor C,bool Centered=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,H*U,C,Centered);
 };
 auto Button=[&](const FluxTitle::FRect& R,const FString& S,FLinearColor C,bool Chosen=false){
  const bool Hot=R.Has(F.Pointer.X,F.Pointer.Y)||Chosen;
  Box(R.X,R.Y,R.W,R.H,Hot?Hover:Panel);
  Box(R.X,R.Y+R.H-3,R.W,3,Hot?C:Line);
  Text(S,R.Center(),R.Y+R.H*.5f-10,16,C,true);
 };
 const float Side=X0/U,Top=Y0/U;
 Box(-Side,-Top,1280+2*Side,96+Top,Ink);
 Box(-Side,529,1280+2*Side,191+Top,Ink);
 Box(-Side,94,1280+2*Side,2,Line);
 Box(-Side,527,1280+2*Side,2,Line);
 Box(44,22,5,53,Tint);
 const FString Name=Blade()?FString(EdgeText::Name(Id)):P.Gun(Id).Name;
 const FString Family=Blade()?FString(EdgeText::Family(EdgeLaw::Family(Id))):FString(FluxArmory::FilterName(FluxArmory::Group(P.Gun(Id).Model)));
 const bool Worn=Id==(Blade()?P.Edges.Worn():P.Equipped)&&
    (Blade()||Paint==Enamel::Index(&P,Id));
 const bool Collected=Blade()?P.Edges.Owned(Id):Enamel::Owned(&P,Paint);
 const FString State=Compare?TEXT("COMPARING EQUIPPED"):Worn?TEXT("EQUIPPED"):!Collected?TEXT("LOCKED PREVIEW"):TEXT("PREVIEW");
 Text(FString::Printf(TEXT("%s    /    %s"),*State,*Family),63,19,15,Compare?Gold:Mint);
 Text(Name,62,43,Name.Len()>26?22:27,Paper);
 const FString Quality=Blade()?FString::Printf(TEXT("%s    /    Temper %d"),EdgeText::Grade(Id),P.Edges.Temper(Id)):
  FString::Printf(TEXT("%s    /    MK %d"),P.RarityName(Id),P.GunLevel(Id));
 Text(Quality,519,21,18,Tint);
 if(Blade()){
  const FString Master=Collected?FString::Printf(TEXT("Family mastery  %d"),EdgeLaw::Points(P.Edges.Marks(EdgeLaw::Family(Id)))):
     FString::Printf(TEXT("Drops from level %d"),EdgeLaw::Lock(Id));
  Text(Master,519,52,16,Grey);
 }else Text(Enamel::Coats[Paint].Name,519,52,16,Grey);
 Text(FString::Printf(TEXT("%03d    /    %03d"),Index+1,Options.Num()),851,21,18,Paper);
 Text(Blade()?TEXT("Up / down    Family"):TEXT("Up / down    Page"),851,52,15,Grey);
 Button(Pad::Back,TEXT("B / Esc   Back"),Mint);
 Button(Pad::Prev,TEXT("<"),Paper);
 Button(Pad::Next,TEXT(">"),Paper);
 if(!HasArt)Text(TEXT("Model unavailable"),640,290,24,Gold,true);
 Box(44,107,238,30,Ink);Text(TEXT("LB / RB   or   Q / E     Browse"),55,113,15,Grey);
 Box(887,107,348,30,Ink);Text(TEXT("Right stick   /   WASD   /   Drag to rotate"),906,113,15,Grey);
 Box(44,484,1192,32,Ink);
 const FString Hint=Blade()?FString(EdgeText::Perk(Id)):Pad::Technique(Id);
 Text(Hint,57,491,15,Paper);
 Text(Compare?TEXT("Equipped view"):CloseUp?TEXT("Detail view"):Spin?TEXT("Rotating"):TEXT("Free view"),1150,491,15,Mint,true);
 auto Stat=[&](int K,const TCHAR* Label,double Value,double Diff,int Precision,bool Low=false){
  const float X=49+K*299;
  if(K>0)Box(X-16,552,1,53,Line);
  Text(Label,X,545,15,Grey);
  const FString Number=Precision==0?FString::Printf(TEXT("%.0f"),Value):Precision==1?
    FString::Printf(TEXT("%.1f"),Value):FString::Printf(TEXT("%.2f"),Value);
  Text(Number,X,568,25,Paper);
  if(Worn||FMath::Abs(Diff)<(Precision==0?.5:Precision==1?.05:.005))return;
  const FString Delta=Precision==0?FString::Printf(TEXT("%+.0f"),Diff):Precision==1?
    FString::Printf(TEXT("%+.1f"),Diff):FString::Printf(TEXT("%+.2f"),Diff);
  Text(Delta,X+146,576,17,(Diff<0)==Low?Mint:Coral);
 };
 if(Blade()){
  const auto A=P.Edges.Stats(Id,P.Level),B=P.Edges.Stats(P.Edges.Worn(),P.Level);
  Stat(0,TEXT("Power"),A.Power,A.Power-B.Power,0);
  Stat(1,TEXT("Recovery   /   s"),A.Seconds,A.Seconds-B.Seconds,2,true);
  Stat(2,TEXT("Reach   /   m"),A.Reach*.01,(A.Reach-B.Reach)*.01,2);
  Stat(3,TEXT("Critical   /   %"),A.Crit,A.Crit-B.Crit,0);
 }else{
  const int W=P.Equipped;
  Stat(0,TEXT("Base cycle DPS"),P.DPSFor(Id),P.DPSFor(Id)-P.DPSFor(W),0);
  Stat(1,TEXT("Rounds per minute"),60./P.IntervalFor(Id),60./P.IntervalFor(Id)-60./P.IntervalFor(W),0);
  Stat(2,TEXT("Magazine"),P.MagazineFor(Id),P.MagazineFor(Id)-P.MagazineFor(W),0);
  Stat(3,TEXT("Reload   /   s"),P.ReloadFor(Id),P.ReloadFor(Id)-P.ReloadFor(W),2,true);
 }
 Button(Pad::Spin,F.Tune[6]<.5f?TEXT("Spin off"):Spin?TEXT("LT / U   Stop"):TEXT("LT / U   Spin"),Grey,Spin);
 Button(Pad::Zoom,CloseUp?TEXT("X / Z   Fit"):TEXT("X / Z   Zoom"),Grey,CloseUp);
 Button(Pad::Reset,TEXT("R3 / R   Reset"),Grey);
 Button(Pad::Match,Compare?TEXT("Y / C   Preview"):TEXT("Y / C   Equipped"),Gold,Compare);
 Button(Pad::Clip,TEXT("RT / P   Watch action"),Paper);
 Button(Pad::Pick,Compare?TEXT("A / Enter   Return to preview"):Source==ESource::Finish?
    TEXT("A / Enter   Show in finishes"):Blade()?TEXT("A / Enter   Show in melee locker"):TEXT("A / Enter   Show in armory"),Mint,true);
 Text(TEXT("Preview only. Numbers compare with your equipped item."),640,690,14,Grey,true);
}
