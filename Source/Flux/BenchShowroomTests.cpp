#include "BenchShowroom.h"
#include "StudioProjection.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"
#include "Finish.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxShowroomTest,"Flux.Gunsmith.ReceiverAndSkins",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxShowroomTest::RunTest(const FString&)
{
 namespace L=BenchLayout;
 // Project all eight corners, including real off-centre attachment-heavy
 // bounds and an unusually broad crossbow, at both dock sizes. Zoom can
 // crop a framed detail, but the near plane and lamp wall never should.
 const FVector Extents[]={FVector(65,5,17),FVector(22,3,8),FVector(46,40,12),FVector(89,19,32)};
 const FIntPoint Screens[]={FIntPoint(1280,720),FIntPoint(3440,1440),FIntPoint(1024,768),FIntPoint(1920,1080)};
 int Inspected=0;
 for(const auto& Screen:Screens){
  const double Unit=FMath::Min(Screen.X/1280.,Screen.Y/720.);
  const double Focal=Screen.Y*(16./9.)/(2.*FMath::Tan(FMath::DegreesToRadians(40.))*Unit);
  const double Step=StudioProjection::At(Screen.X,Screen.Y,80.,16./9.,AspectRatio_MaintainYFOV,false);
  for(const auto& Size:Extents){
   const auto Box=FBox::BuildAABB(FVector(37,-9,3),Size);
   for(int A=0;A<360;A+=23)for(int B=0;B<360;B+=37)for(bool Skins:{false,true})for(float Zoom:{0.f,1.f}){
    const auto Pose=L::Frame(Box,FRotator(0,A,B),Step,Skins,Zoom);
    const auto& Area=Skins?L::Full:L::Front;
    for(int I=0;I<8;++I){
     const auto Local=Box.GetCenter()+Size*FVector(I&1?1:-1,I&2?1:-1,I&4?1:-1);
     const auto Pt=Pose.TransformPosition(Local);
     const double X=640.+Focal*Pt.Y/Pt.X,Y=360.-Focal*Pt.Z/Pt.X;
     if(Pt.ContainsNaN()||Pt.X<10.99||Pt.X>40.||(!Zoom&&!Area.Has(float(X),float(Y))))
      return TestTrue(*FString::Printf(TEXT("Projected %dx%d corner %d yaw/roll %d/%d"),Screen.X,Screen.Y,I,A,B),false);
     ++Inspected;
    }
   }
  }
 }
 TestEqual(TEXT("Projected corners"),Inspected,81920);
 auto* P=NewObject<UFluxSave>();
 for(int Mode=0;Mode<3;++Mode){
  P->JourneyId=Mode;
  P->SkyMap=P->StyleBits=P->Contracts=0;
  P->PassageWins.Init(0,3);P->PassageGold.Init(0,3);
  const int Count=Enamel::Styles(P);
  TestEqual(TEXT("Mode-specific finish list"),Count,Mode==1?20:16);
  for(int I=0;I<Count;++I){
   const auto Row=L::Skin(I,Count);
   TestTrue(TEXT("Swatch reachable"),Row.X+Row.W<L::Front.X&&Row.Y+Row.H<578&&Row.Has(148,Row.Y+5));
   TestEqual(TEXT("Three starter finishes"),Enamel::Owned(P,I),I<3);
  }
  P->Contracts=20;
  P->SkyMap=SkyRuns::Mask;
  P->PassageGold.Init(1,3);P->PassageWins.Init(1,3);
  if(Mode==1){
   P->PassageWins[1]=0;
   TestTrue(TEXT("Incomplete passage blocks its paint and final collection paint"),
     Enamel::Owned(P,16)&&!Enamel::Owned(P,17)&&Enamel::Owned(P,18)&&!Enamel::Owned(P,19));
   P->PassageWins[1]=1;
  }
  P->Skins.SetNumZeroed(P->GunCount());
  for(int G=0;G<P->GunCount();++G)P->Skins[G]=G%Count;
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(P,Data))return TestTrue(TEXT("Serialize per-weapon paint"),false);
  const auto* Copy=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(!Copy)return TestTrue(TEXT("Read per-weapon paint"),false);
  for(int G=0;G<P->GunCount();++G)if(Enamel::Index(Copy,G)!=G%Count)
    return TestTrue(*FString::Printf(TEXT("Skin persisted for weapon %d mode %d"),G,Mode),false);
  P->Skins[0]=Count;
  TestEqual(TEXT("Invalid skin falls back to factory"),Enamel::Index(P,0),0);
 }
 return true;
}
#endif
