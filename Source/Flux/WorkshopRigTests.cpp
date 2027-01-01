#include "WorkshopRig.h"
#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HighwaterBook.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxWorkshopRigCoverage,"Flux.Arsenal.WorkshopRig",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxWorkshopRigCoverage::RunTest(const FString&)
{
 using Rig=FWorkshopRig;
 const auto Files=FPaths::ProjectContentDir()/TEXT("Models");
 TSet<FString> Assets;
 int32 Fits=0,Slanted=0,Sleeved=0,LegacyFits=0;
 for(int Part=0;Part<Rig::Count;++Part){
  if(!TestTrue(TEXT("Factory requires no model"),!*Rig::Asset(Part,0)&&!*Rig::Asset(Part,9)))return false;
  for(int Item=1;Item<=Rig::Variants;++Item){
   const FString Key=Rig::Asset(Part,Item);
   const auto Size=IFileManager::Get().FileSize(*(Files/(Key+TEXT(".tri"))));
   if(!TestTrue(TEXT("Attachment present"),!Key.IsEmpty()&&Size>12000&&Size<400000))return false;
   Assets.Add(Key);
   for(int Model=0;Model<Highwater::ModelCount;++Model){
    const auto Pose=Rig::FittedSocket(Model,Part,Item);
    if(Part==Rig::Magazine&&Item==2&&FMath::Abs(Pose.Rotator().Pitch)>1.)++Slanted;
    if(Part==Rig::Grip&&Item==3&&!Pose.Equals(Rig::Socket(Model,Part)))++Sleeved;
    const auto P=Pose.GetLocation(),S=Pose.GetScale3D();
    bool Good=!Pose.ContainsNaN()&&S.GetMin()>.1&&S.GetMax()<5.;
    if(Part==Rig::Muzzle||Part==Rig::Barrel)Good&=P.X>20&&P.Y==0&&P.Z+S.Z*(Part==Rig::Muzzle?3.16:2.97)<9.5;
    if(Part==Rig::Grip)Good&=P.X>9;
    if(Part==Rig::Magazine)Good&=P.Z<0;
    if(Part==Rig::Stock)Good&=P.X<0;
    if(Part==Rig::Laser)Good&=P.Y<0&&P.X>10&&P.Z<5;
    if(!Good){AddError(FString::Printf(TEXT("Bad attachment seat model=%d slot=%d item=%d"),Model,Part,Item));return false;}
    ++Fits;
    LegacyFits+=int(Model<Arsenal::TideModel);
   }
  }
 }
 TestEqual(TEXT("Custom accessory meshes"),Assets.Num(),48);
 TestEqual(TEXT("Existing attachment compatibility"),LegacyFits,6432);
 TestEqual(TEXT("Model and part combinations"),Fits,Arsenal::ModelCount*Rig::Count*Rig::Variants);
 TestEqual(TEXT("Canted magazine heels"),Slanted,8);
 TestEqual(TEXT("Vertical grip over integral support"),Sleeved,13);
 TestTrue(TEXT("Grip adapter"),IFileManager::Get().FileSize(*(Files/TEXT("fit_grip_sleeve.tri")))>12000);
 TestTrue(TEXT("Invalid seats have no asset"),!*Rig::Asset(-1,1)&&!*Rig::Asset(Rig::Count,1));
 for(const TCHAR* Name:{TEXT("fit_ray.tri"),TEXT("fit_dot.tri")})
  TestTrue(TEXT("Laser projection geometry"),IFileManager::Get().FileSize(*(Files/Name))>500);
 TSet<FString> Pendants;
 for(int32 Item=1;Item<=FCharmRig::Count;++Item){
  for(int32 Part=0;Part<FCharmRig::Parts;++Part){
   const auto Key=FCharmRig::Asset(Item,Part);
   const auto Size=IFileManager::Get().FileSize(*(Files/(Key+TEXT(".tri"))));
   if(!TestTrue(TEXT("Complete articulated charm"),!Key.IsEmpty()&&Size>2400&&Size<100000))return false;
   Pendants.Add(Key);
  }
 }
 TestEqual(TEXT("Shared pin and 24 moving charm pieces"),Pendants.Num(),25);
 TestTrue(TEXT("Disabled and out of range charms have no mesh"),
  FCharmRig::Asset(0,0).IsEmpty()&&FCharmRig::Asset(9,1).IsEmpty()&&
  FCharmRig::Asset(1,-1).IsEmpty()&&FCharmRig::Asset(1,4).IsEmpty());
 TestTrue(TEXT("Charm selection art"),IFileManager::Get().FileSize(
   *(FPaths::ProjectContentDir()/TEXT("Portraits/Trinkets.png")))>4096);
 return !HasAnyErrors();
}
#endif
