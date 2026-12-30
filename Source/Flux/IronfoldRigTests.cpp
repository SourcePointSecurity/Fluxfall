#include "IronfoldRig.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "IronfoldDrive.h"
#include "IronfoldParts.h"
#include "CombatParts.h"
#include "RailArt.h"
#include "Misc/AutomationTest.h"
#include "ProceduralMeshComponent.h"

// Exercise the production art loader with unregistered components. No map,
// player, application input or profile is required by this test.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxIronfoldCoverage,"Flux.Field.IronfoldRig",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxIronfoldCoverage::RunTest(const FString&)
{
 TSet<FString> Seen;
 int32 Frames=0;
 if(!TestFalse(TEXT("Reject unlisted chassis"),Ironfold::Supported(TEXT("ironfold_roller_nave7")))||
    !TestFalse(TEXT("Reject path"),Ironfold::Supported(TEXT("ironfold_../crawler")))||
    !TestTrue(TEXT("Reject illegal paint"),Ironfold::Model(4,0,4,false).IsEmpty()))return false;
 for(int K=4;K<=5;++K){
  for(int Paint=0;Paint<4;++Paint)for(int Far=0;Far<2;++Far)for(int J=0;J<Ironfold::Slots;++J){
   const auto Name=Ironfold::Model(K,J,Paint,Far!=0);
   if(Seen.Contains(Name))continue;
   Seen.Add(Name);
   TArray<uint8> Buffer;
   if(!TestTrue(TEXT("Whitelisted part"),Ironfold::Supported(Name))||
      !TestTrue(TEXT("Authored part readable"),CombatParts::Read(Name,Buffer)&&Buffer.Num()>64))return false;
   auto* Mesh=NewObject<UProceduralMeshComponent>();
   auto* Signal=RailArt::Load(Mesh,Name,FLinearColor(.6f,.9f,1.2f),0,true);
   const bool Valid=Mesh->GetNumSections()>0&&Mesh->GetCollisionEnabled()==ECollisionEnabled::NoCollision&&
    (!(J==1||(J==2&&K==4))||Signal);
   Mesh->DestroyComponent();
   if(!TestTrue(FString::Printf(TEXT("Rendered part %s"),*Name),Valid))return false;
  }
  for(int J=0;J<=100;++J)for(int Cycle=0;Cycle<8;++Cycle){
   FluxLife::FFrame Frame;
   Frame.Age=J*.02f;Frame.Fold=J*.01f;Frame.Phase=Cycle*.785398f;
   Frame.Wind=J*.007f;Frame.Shot=Cycle==4?1.f:0.f;
   Frame.Speed=198;Frame.Lean=Cycle%2?-.7f:.72f;
   Ironfold::Drive::FAdjust Pose;
   Pose.Travel=147.;Pose.Ground[0]=7;Pose.Ground[1]=-4;
   const auto Model=K==4?Ironfold::Drive::Crawler(Frame,Pose):Ironfold::Drive::Roller(Frame,Pose);
   if(Model.Shot.Z<35||Model.Shot.X<25){AddError(TEXT("Muzzle behind body"));return false;}
   for(const auto& Joint:Model.Joint){
    if(!FMath::IsFinite(Joint.P.Length())||!(Joint.Extension>.1&&Joint.Extension<2.)){
     AddError(TEXT("Bad motion sample"));return false;
    }
    const auto Proof=Joint.Map(20,4,5);
    const auto Spin=FRotator(Joint.Pitch,Joint.Yaw,Joint.Roll);
    const auto Live=Spin.RotateVector(FVector(20*Joint.Extension,4,5))+FVector(Joint.P.X,Joint.P.Y,Joint.P.Z);
    if(!Live.Equals(FVector(Proof.X,Proof.Y,Proof.Z),.001)){
     AddError(TEXT("Pivot differs from the Blender sample"));return false;
    }
   }
   ++Frames;
  }
 }
 return TestEqual(TEXT("Distinct model names"),Seen.Num(),76)&&TestEqual(TEXT("Motion samples"),Frames,1616);
}
#endif
