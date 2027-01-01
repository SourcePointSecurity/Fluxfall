#include "BladeView.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
namespace TackleView
{
 FTransform Swing(int Id,double Phase,int Combo,bool Heavy);
 FTransform Solve(int Id,double Phase,int Combo,bool Heavy,double Motion,bool Impact);
 FTransform Sleeve(const FTransform& Pose,double Motion);
 const TCHAR* Hand(int Id,bool Cuff);
 FLinearColor Swatch(int Id,int K);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxTacklePose,"Flux.Arsenal.TacklePose",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxTacklePose::RunTest(const FString&)
{
 // Contact locations are in the local space of the sculpted models, in cm.
 constexpr int Points[][2]={
  {61,1},{61,-2},{64,-1},{44,-13},{44,-15},{44,-16},{56,0},{59,0},{58,0},{51,-16},{51,-18},{51,-20},
  {98,0},{94,0},{101,0},{49,-17},{51,-19},{52,-20},{33,0},{35,0},{31,0},{96,0},{94,0},{99,0},
  {57,-4},{61,7},{60,-6},{81,0},{87,0},{86,0},{36,0},{37,0},{38,0},{54,-19},{57,-21},{60,-21}};
 const FString Content=FPaths::ProjectContentDir();
 TSet<FString> Models,Pairs;
 int Checks=0;
 for(int Id=0;Id<144;++Id){
  const FString Name=FFluxBladeView::Asset(Id);
  Models.Add(Name);
  for(const bool Cuff:{false,true}){
   const FString Part=TackleView::Hand(Id,Cuff);
   Pairs.Add(Part);
   if(!TestTrue(TEXT("Melee gloves and sleeves"),IFileManager::Get().FileSize(*(Content/TEXT("Models")/(Part+TEXT(".tri"))))>100000))return false;
  }
  if(!TestTrue(TEXT("Melee model file"),!Name.IsEmpty()&&IFileManager::Get().FileSize(*(Content/TEXT("Models")/(Name+TEXT(".tri"))))>100000))return false;
  for(int K=0;K<10;++K)for(int Other=0;Other<Id%4;++Other)
   if(!TestFalse(TEXT("Distinct finish"),TackleView::Swatch(Id,K).Equals(TackleView::Swatch(Other,K),.001f)))return false;
  const auto& P=Points[Id/4];
  const FVector Strike(P[0],0,P[1]);
  for(int Combo=0;Combo<3;++Combo)for(const bool Heavy:{false,true}){
   const double Hit=FFluxBladeView::Contact(Heavy);
   const auto Reference=TackleView::Swing(Id,Hit,Combo,Heavy);
   for(const double Motion:{0.,.5,1.})for(const bool Impact:{false,true}){
    const auto Contact=TackleView::Solve(Id,Hit,Combo,Heavy,Motion,Impact);
    const FVector Land=Contact.TransformPosition(Strike);
    if(!TestTrue(TEXT("Striking point crosses sightline"),Land.X>52&&FMath::Abs(Land.Y)<.001&&FMath::Abs(Land.Z)<.001))return false;
    if(!TestTrue(TEXT("Impact corrections begin after contact"),Reference.Equals(Contact,.0001)))return false;
    FVector Previous=FVector::ZeroVector;
    for(int N=0;N<=100;++N){
     const auto Pose=TackleView::Solve(Id,N/100.,Combo,Heavy,Motion,Impact);
     const auto Arm=TackleView::Sleeve(Pose,Motion);
     const auto Joint=Pose.TransformPosition(FVector(-.42,6.27,-2.42));
     const FVector Tip=Pose.TransformPosition(Strike);
     if(Pose.ContainsNaN()||Arm.ContainsNaN()||!Arm.GetLocation().Equals(Joint,.0001)||
        !Arm.TransformPosition(FVector(42,0,0)).Equals(FVector(12,24,-39),.0001)||
        !Pose.GetRotation().IsNormalized()||!Arm.GetRotation().IsNormalized()||Tip.X<10.||
        (N&&FVector::Dist(Previous,Tip)>18.)||((N==0||N==100)&&Tip.Z>-.56*Tip.X)){
       AddError(FString::Printf(TEXT("Invalid melee path %d combo=%d heavy=%d frame=%d"),Id,Combo,int(Heavy),N));return false;
     }
     Previous=Tip;
     ++Checks;
    }
   }
  }
 }
 TestEqual(TEXT("Melee silhouettes"),Models.Num(),36);
 TestEqual(TEXT("Matched glove and cuff parts"),Pairs.Num(),8);
 TestTrue(TEXT("Out of range returns no asset"),!*FFluxBladeView::Asset(-1)&&!*FFluxBladeView::Asset(EdgeLaw::Count));
 TestEqual(TEXT("Pose sweep"),Checks,523584);
 return !HasAnyErrors();
}
#endif
