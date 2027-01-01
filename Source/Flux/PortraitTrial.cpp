#include "Field.h"
#include "PortraitMotion.h"
#include "Hero.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
#include "TextureWitness.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPortraitArcTest,"Flux.Studio.PortraitMotion",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::EngineFilter)
bool FPortraitArcTest::RunTest(const FString& Parameters)
{
 using namespace PortraitMotion;
 for(int I=0;I<Count;I++){
  float MaxTurn=0;
  for(int Step=0;Step<600;Step++){
   const float T=Step/60.f;
   const FTake A=Sample(I,T,true,false),B=Sample(I,T,false,false);
   if(!FMath::IsFinite(A.Tool.Pitch)||FMath::Abs(A.Head.Yaw)>21.f||A.Key<0.f||A.Key>1.f||
      B.Head.Pitch!=0.f||B.Tool.Pitch!=0.f||B.Chest.Lift!=0.f)return false;
   MaxTurn=FMath::Max(MaxTurn,FMath::Abs(A.Head.Yaw));
  }
  TestTrue(TEXT("Selection turn"),MaxTurn>5.f);
 }
 return true;
}
#endif

#if !UE_BUILD_SHIPPING
void FluxPortraitTrial(AField& F,float Previous)
{
 auto* PC=CastChecked<APlayerController>(F.Controller);
 const float T=F.Clock;
 const bool Classic=FStudioPortrait::Classic();
 const auto Pad=FInputDeviceId::CreateFromInternalId(0);
 auto Due=[&](float When){return Previous<When&&T>=When;};
 auto Press=[&](FKey K,float At){
  if(Due(At)||Due(At+.077f))
   PC->InputKey(FInputKeyEventArgs(nullptr,Pad,K,Due(At)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto& Deck=F.Deck;
 auto& Rig=Deck.Portrait;
 static int32 Seen=0,Views=0;
 static TWeakObjectPtr<UProceduralMeshComponent> Pool[FStudioPortrait::Count];
 if(Previous<=0){
  Seen=Views=0;F.Tune[6]=1;
  F.P->Hero=0;F.P->Plate=INDEX_NONE;
  for(auto& Item:Pool)Item.Reset();
 }
 auto Check=[&](bool Ok,const TCHAR* Why){
  if(Ok)return true;
  F.TrialFail=true;
  UE_LOG(LogTemp,Error,TEXT("Portraits FAIL %s t=%.3f selected=%d active=%d classic=%d"),Why,T,Deck.Selected,Rig.Active,int(Classic));
  FPlatformMisc::RequestExit(false);
  return false;
 };
 auto Snap=[&](FString S){
  if(!FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))return;
  const FString Name=FString(Classic?TEXT("LegacyStudio"):TEXT("Studio"))+S;
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")),false,false);
  Views++;
 };
 auto Hidden=[&](){
  for(const auto& C:Rig.Part)if(C.IsValid()&&C->IsVisible())return false;
  return Rig.Active==INDEX_NONE;
 };
 F.Spawn=999;
 for(auto& B:F.Bots){B.Stun=99;B.Attack=99;}
 constexpr float Rate=.94f;
 for(int32 I=0;I<Crew::Count;I++){
  const float At=Rate*I;
  if(I)Press((I&1)?EKeys::Gamepad_RightShoulder:EKeys::Gamepad_DPad_Right,At+.01f);
  if(!Due(At+.64f))continue;
  if(!Check(Deck.Selected==I&&Deck.Visible&&Deck.Shown==I&&!F.Ready&&F.P->Hero==0&&
    F.DisplayGun->IsVisible()&&F.DisplayGun->GetNumSections()>=6,TEXT("isolated operator display")))return;
  if(Classic||Afterimage::Available(I)){
   if(!Check(Hidden()&&((Classic&&I<PortraitMotion::Count)||Deck.CastRig.Last==I),TEXT("legacy or successor transition")))return;
  }else{
   if(!Check(Rig.Active==I&&!Rig.Helmet.Equals(FTransform::Identity,.001),TEXT("motion unavailable")))return;
   for(int J=0;J<FStudioPortrait::Count;J++){
    auto* C=Rig.Part[J].Get();
    if(I==0)Pool[J]=C;
    if(!Check(C&&Pool[J].Get()==C&&C->IsVisible()&&C->IsRegistered()&&C->GetNumSections()>0&&
      C->GetAttachParent()==F.DisplayGun.Get()&&!C->IsCollisionEnabled()&&
      !C->GetRelativeTransform().ContainsNaN()&&C->GetRelativeTransform().GetRotation().IsNormalized(),TEXT("reusable component")))return;
   }
  }
  // Verify the components the title actually shows. Cached inactive meshes keep
  // older material slots, so only inspect sections with a current vertex buffer.
  const bool Plain=FParse::Param(FCommandLine::Get(),TEXT("ClassicLacquer"));
  int32 Layers=0,SurfaceCount=0,Accent=0,Objects=0,Triangles=0;
  auto Inspect=[&](UProceduralMeshComponent* C){
   if(!C||!C->IsVisible()||C->GetNumSections()==0)return false;
   ++Objects;
   for(int32 K=0;K<C->GetNumSections();K++){
    const auto* S=C->GetProcMeshSection(K);
    if(!S||S->ProcVertexBuffer.IsEmpty()||S->ProcIndexBuffer.IsEmpty())return false;
    Triangles+=S->ProcIndexBuffer.Num()/3;
    ++Layers;
    auto* Material=Cast<UMaterialInstanceDynamic>(C->GetMaterial(K));
    if(!Material)return false;
    auto* Tile=Cast<UTexture2D>(Material->K2_GetTextureParameterValue(TEXT("LacquerTile")));
    if(!Tile){++Accent;continue;}
    const auto* Expected=FParse::Param(FCommandLine::Get(),TEXT("ClassicThread"))?
      TEXT("/Game/Finish/T_Lacquer.T_Lacquer"):TEXT("/Game/Finish/T_OpWeave.T_OpWeave");
    if(Plain||Tile->GetPathName()!=Expected||Tile->SRGB||
       Tile->GetSizeX()!=4096||Tile->GetSizeY()!=4096||Tile->VirtualTextureStreaming)return false;
    if(SurfaceCount==0&&!FluxTextureCheck::Record(Tile,TEXT("Portrait"),I,4096))return false;
    const auto Surface=Material->K2_GetVectorParameterValue(TEXT("Surface"));
    if(Surface.R<.19f||Surface.R>.92f||Surface.G<0||Surface.G>1||Surface.B<0||Surface.B>1)return false;
    for(const auto& Vertex:S->ProcVertexBuffer){
     const auto& Axis=Vertex.Tangent.TangentX;
     if(!Axis.IsNormalized()||FMath::Abs(Axis|Vertex.Normal)>.0001)return false;
    }
    SurfaceCount++;
   }
   return true;
  };
  if(!Check(Inspect(F.DisplayGun.Get()),TEXT("coat or tangent on body")))return;
  if(Rig.Active!=INDEX_NONE){
   for(const auto& P:Rig.Part)if(!Check(Inspect(P.Get()),TEXT("coat or tangent on moving part")))return;
  }
  if(Afterimage::Available(I)){
   if(!Check(Inspect(Deck.Drive.Get()),TEXT("successor head material")))return;
   for(int J=Afterimage::Head+1;J<=(Deck.CastRig.Whole?Afterimage::JointCount:Afterimage::Waist);J++){
    if(!Check(Inspect(Deck.CastRig.Part[J].Get()),TEXT("successor suit material")))return;
   }
  }
  UE_LOG(LogTemp,Display,TEXT("PortraitSurface pilot=%d pieces=%d triangles=%d coats=%d other=%d layers=%d"),I,Objects,Triangles,SurfaceCount,Accent,Layers);
  if(!Check(Plain?SurfaceCount==0:SurfaceCount*2>=Layers,TEXT("missing or unexpected surface coverage")))return;
  Seen++;
  Snap(Crew::Name(I));
 }
 constexpr float End=Rate*Crew::Count;
 Press(EKeys::Gamepad_RightShoulder,End+.02f);
 const float U=T-End;
 const float X=(U>.45f&&U<1.39f)?.99f:(U>3.98f&&U<4.70f)?.79f:0.f;
 PC->InputKey(FInputKeyEventArgs(nullptr,Pad,EKeys::Gamepad_RightX,X,T-Previous,1,FPlatformTime::Cycles64()));
 if(Due(End+.31f)){
  if(!Check(Deck.Selected==0&&(Classic||Rig.Active==0||(Afterimage::Keel(0)&&Deck.CastRig.Last==0)),TEXT("wrap from final operator")))return;
  Snap(TEXT("Arrival"));
 }
 if(Due(End+1.32f)){
  if(!Check(Deck.Yaw>73.f,TEXT("manual orbit")))return;
  Snap(TEXT("Orbit"));
  F.Tune[6]=0;
 }
 if(Due(End+1.78f)){
  for(auto& C:Rig.Part)if(C.IsValid()&&!Check(C->GetRelativeTransform().Equals(FTransform::Identity,.0001),TEXT("reduced motion")))return;
  Snap(TEXT("Static"));
  F.Tune[6]=1;
  F.P->PlateStock.Init(6,UndertowPlate::Count);F.P->Level=30;F.P->Plate=0;F.P->Lining=0;
 }
 Press(EKeys::Gamepad_FaceButton_Bottom,End+2.06f);
 Press(EKeys::Gamepad_DPad_Left,End+2.41f);
 Press(EKeys::Gamepad_LeftThumbstick,End+2.65f);
 Press(EKeys::Gamepad_RightThumbstick,End+2.95f);
 if(Due(End+3.37f)&&!Check(Deck.Fitting&&!Deck.Dressed&&Hidden(),TEXT("loose plate")))return;
 Press(EKeys::Gamepad_FaceButton_Top,End+3.48f);
 if(Due(End+3.92f)){
  if(!Check(Deck.Fitting&&Deck.Dressed&&Deck.Cuirass.IsValid()&&Deck.Cuirass->IsVisible()&&
      Deck.Cuirass->GetRelativeTransform().Equals(FTransform(FVector(5.5,0,-26))*Rig.Body,.001)&&
      (Classic||Rig.Active==0||(Afterimage::Keel(0)&&Deck.CastRig.Last==0)),TEXT("fitted plate socket")))return;
  Snap(TEXT("Fitted"));
 }
 if(Due(End+4.69f)){
  if(!Check(Deck.FittingYaw>16,TEXT("fitting orbit")))return;
  Snap(TEXT("FittedSide"));
 }
 Press(EKeys::Gamepad_FaceButton_Right,End+4.86f);
 if(Due(End+5.20f)){
  if(!Check(!Deck.Visible&&Hidden()&&!F.DisplayGun->IsVisible()&&Seen==Crew::Count&&
     F.P->Hero==0&&F.P->Plate==0,TEXT("inspection cleanup")))return;
  UE_LOG(LogTemp,Display,TEXT("Portraits complete PASS operators=%d classic=%d views=%d"),Seen,int(Classic),Views);
  FPlatformMisc::RequestExit(false);
 }
 if(U>7.f)Check(false,TEXT("timeout"));
}
#endif
