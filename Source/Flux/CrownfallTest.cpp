#if WITH_DEV_AUTOMATION_TESTS
#include "Crownfall.h"
#include "CrownfallPose.h"
#include "Progress.h"
#include "IsleRules.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxCrownfallStudy,"Flux.Expedition.Crownfall",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|
 EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)

bool FFluxCrownfallStudy::RunTest(const FString&)
{
 using namespace Crownfall;
 int Routes=0,Payments=0,Bands=0,Joints=0;
 for(int Seed=70;Seed<111;++Seed)for(int Lane=1;Lane<=2;++Lane){
  int Seen=0,Last=0;
  for(int H=5;H<29;++H){
   const int Z=Deal(Seed,H,Lane),Alt=Deal(Seed,H,3-Lane);
   if(!TestTrue(TEXT("Forecast protects two choices and never repeats a court"),
        Valid(Z)&&Valid(Alt)&&Kind(Z)!=Kind(Alt)&&!(Last&((1<<Z)|(1<<Alt)))&&!(Seen&(1<<Z))))return false;
   ++Routes;Seen|=1<<Z;Last=(1<<Z)|(1<<Alt);
   if((H-5)%6==5){
    if(!TestEqual(TEXT("Six consecutive Keep offers cover all courts"),Seen,63))return false;
    Seen=0;
   }
  }
 }
 for(int Z=0;Z<Zones;++Z)for(int Pick=0;Pick<Stations;++Pick){
  auto* P=NewObject<UFluxSave>();
  P->JourneyId=1;P->Level=60;P->Wave=17;P->TrekPaid=4;
  const int Lane=1+(Z+Pick)%2;
  P->CampaignSeed=301;
  while(P->CampaignSeed<1600&&Offer(*P,Lane)!=Z)++P->CampaignSeed;
  P->Attire.Repair(0);
  const int Id=Ring(Z,Pick);
  const int Gear=P->Equipped;
  const int Target=Lane==Driftbound::Temper?Gear:Driftbound::Scout(*P);
  if(!TestTrue(TEXT("Real Expedition lane has a court and a legal target"),
      P->CampaignSeed<1600&&P->Attire.Ready()&&
      !Preview(*P,Lane).IsEmpty()&&Driftbound::Book(*P,Lane,Target)))return false;
  if(!TestEqual(TEXT("No implicit upgrades for old signatures"),SignedCourt(*P),-1))return false;
  Sign(*P,true);
  if(!TestEqual(TEXT("Scored variant opts out"),SignedCourt(*P),-1))return false;
  P->Isles.Hall=5;P->Isles.Track=BrassIsles::Coat;P->Isles.Target=3;
  Sign(*P,false);
  P->Astral.Stars=Rise(0,Z,12);
  for(int I=0;I<3;++I){
   P->Wave=17+I;
   Driftbound::Repair(*P);Crownfall::Repair(*P);
   const int Hunt=BrassIsles::Here(*P);
   if(!TestTrue(TEXT("Brass Isles retains its two middle hunts"),
       Here(*P)<0&&SignedCourt(*P)==Z&&BrassIsles::Valid(Hunt)==(I>0)&&Driftbound::Record(*P,true)))return false;
  }
  P->Wave=20;
  TArray<uint8> Data;
  if(!UGameplayStatics::SaveGameToMemory(P,Data))return false;
  auto* Q=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(!TestTrue(TEXT("Mid-hunt save retains choice and lane"),Q&&Q->TrekSeals==7&&Q->TrekGun==Target&&
     Q->TrekLane==Lane&&Q->Isles.Target==3&&Here(*Q)==Z&&Rank(Q->Astral.Stars,Z)==4))return false;
  FScore Record;
  if(!TestTrue(TEXT("Station locks once per warning with two outcomes"),
    Record.Touch((Pick+1)%Stations)&&!Record.Touch(Pick)&&Record.Begin()&&!Record.Touch(Pick)&&
    Record.Resolve(true,false)&&Record.Touch(Pick)&&Record.Begin()&&Record.Resolve(true,true)&&
    !Record.Open()&&!Record.Begin()&&Record.Stars()==3&&Record.Cuts==1))return false;
  if(!TestTrue(TEXT("Boss defeat alone cannot grant gear"),Settle(*Q,Z,Record,true,true).IsEmpty()))return false;
  int32 Gain=0,Metal=0;bool Fresh=false;
  const int Result=Q->TrekPay(Gain,Metal,Fresh);
  if(!TestTrue(TEXT("Existing selected gun, XP and contract result retained"),
    Result==Target&&Q->Owned.Contains(Target)&&Q->Equipped==Gear&&Gain==Driftbound::XP(Lane,3)&&
    Metal==Driftbound::Alloy(3)&&Q->TrekPaid==5))return false;
  if(!TestTrue(TEXT("Refuse partial clear, inactive session or wrong court"),
       Settle(*Q,Z,Record,false,true).IsEmpty()&&Settle(*Q,Z,Record,true,false).IsEmpty()&&
       Settle(*Q,(Z+1)%Zones,Record,true,true).IsEmpty()))return false;
  auto& A=Q->Attire;
  A.Stock[Id]=4;A.Earned[Id]=1800;A.Dye[Id]=3;A.Skills[Id]=1;
  const auto Worn=A.Worn;
  const int Alloy=Q->Alloy,XP=Q->GunXP[Result];
  const auto Pay=Reward(Q->Level,Q->Astral.Stars,Z,Record);
  const auto Line=Settle(*Q,Z,Record,true,true);
  if(!TestTrue(TEXT("Guaranteed ring preserves builds, existing loot and enchantments"),
    !Line.IsEmpty()&&Pay.Id==Id&&Q->Alloy==Alloy+Pay.Alloy&&Rank(Q->Astral.Stars,Z)==5&&Q->Astral.Paid==5&&
    A.Worn==Worn&&A.Tier(Id)==5&&A.Experience(Id)==1800+Pay.XP&&A.Skills[Id]==1&&A.Dye[Id]==3&&Q->GunXP[Result]==XP))return false;
  if(!TestTrue(TEXT("Repeat and reload do not pay twice"),Settle(*Q,Z,Record,true,true).IsEmpty()&&Q->Alloy==Alloy+Pay.Alloy))return false;
  Data.Reset();
  if(!UGameplayStatics::SaveGameToMemory(Q,Data))return false;
  auto* End=Cast<UFluxSave>(UGameplayStatics::LoadGameFromMemory(Data));
  if(!TestTrue(TEXT("Real save archive stores the ring and settled crown"),End&&End->Astral.Paid==5&&
     End->Attire.Earned[Id]==A.Experience(Id)&&End->Astral.Stars==Q->Astral.Stars&&SignedCourt(*End)==-1&&
     Settle(*End,Z,Record,true,true).IsEmpty()))return false;
  ++Payments;Bands|=1<<(Id-FluxAttire::FirstRing);
 }
 for(int K=0;K<Colossi;++K)for(int I=0;I<=180;++I)for(bool Quiet:{false,true}){
  const auto Frame=Art::Pose({K,I/30.,(I%90)/90.,I%90<20?.4:0.,I>90?1.:0.,.14,Quiet});
  for(const auto& J:Frame.Part){
   if(!FMath::IsFinite(J.X+J.Y+J.Z+J.P+J.A+J.R))return TestTrue(TEXT("All joint transforms finite"),false);
   ++Joints;
  }
  if(!TestTrue(TEXT("Lockable heart remains level with the dial"),
    Frame.Part[1].X==119.&&Frame.Part[1].Y==0.&&Frame.Part[1].Z==Frame.Part[3].Z))return false;
 }
 UE_LOG(LogTemp,Display,TEXT("Crownfall native routes=%d payouts=%d bands=%d joints=%d"),Routes,Payments,Bands,Joints);
 return TestTrue(TEXT("All contracts, rings and rigs"),Routes==1968&&Payments==18&&Bands==65535&&Joints==21720);
}
#endif
