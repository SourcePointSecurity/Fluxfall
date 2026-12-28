#include "CaravanGuide.h"
#include "CaravanRules.h"
#include "CaravanLaw.h"
#include "CaravanLoot.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

namespace HuntCard
{
 struct FEntry{
  const TCHAR *Name,*Style,*Attack,*Cover,*Eye;
  float X,Y;
  FLinearColor Color;
 };
 const FEntry Entries[]={
  {TEXT("Tollhorn"),TEXT("BREACHER"),TEXT("Both horns slam the ground."),TEXT("Back away from the two circles."),TEXT("GOLD IRIS"),.511f,.277f,{1.f,.65f,.19f}},
  {TEXT("Waxwing"),TEXT("SKIRMISHER"),TEXT("Its wings fire a fan of bolts."),TEXT("Step behind cover as the wings flare."),TEXT("VIOLET LENS"),.493f,.292f,{.66f,.58f,1.f}},
  {TEXT("Caskguard"),TEXT("GUN PLATFORM"),TEXT("Twin mortars mark the floor."),TEXT("Dodge sideways out of both blasts."),TEXT("UPPER LENS"),.527f,.205f,{1.f,.36f,.23f}}
 };
 static_assert(UE_ARRAY_COUNT(Entries)==Caravan::Caskguard);

 static FString Utility(const TCHAR* Prize)
 {
  for(int Die=CaravanLaw::Giltspike;Die<=CaravanLaw::Cinderwell;Die++){
   if(FCString::Stricmp(Prize,FWeaponPatterns::Name(Die)))continue;
   if(Die==CaravanLaw::Giltspike)return TEXT("Hold aim, then pierce a line of enemies.");
   if(Die==CaravanLaw::Murmur)return TEXT("Land hip shots. Aim to loose seeking darts.");
   return TEXT("Land a hit, then reload to pulse nearby foes.");
  }
  return FString::Printf(TEXT("All cores complete. Up to %d Alloy per hunt."),CaravanLaw::BonusAlloy);
 }
}

UTexture2D* FCaravanGuide::Portrait(int32 Kind)
{
 if(!Caravan::Valid(Kind))return nullptr;
 static TStrongObjectPtr<UTexture2D> Art[3];
 static bool Tried[3]={};
 const int32 I=Kind-1;
 if(!Tried[I]){
  Tried[I]=true;
  const FString File=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Caravan%d.png"),Kind);
  if(FPaths::FileExists(File))Art[I].Reset(FImageUtils::ImportFileAsTexture2D(File));
 }
 return Art[I].Get();
}

void FCaravanGuide::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
 if(!F.P||!Caravan::Valid(Pick))return;
 const auto& P=*F.P;
 const auto& Entry=HuntCard::Entries[Pick-1];
 const FLinearColor Ink(.004f,.009f,.018f),Night(.008f,.019f,.035f),Panel(.016f,.037f,.063f),
  Line(.043f,.09f,.14f),Pale(.56f,.72f,.82f),White(.94f,.98f,1),Mint(.18f,.97f,.8f),Key=Entry.Color;
 const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
 const float X0=(Canvas.SizeX-1280*U)*.5f,Y0=(Canvas.SizeY-720*U)*.5f;
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
  HUD.DrawRect(Color,X0+X*U,Y0+Y*U,W*U,H*U);
 };
 auto Rule=[&](float X,float Y,float A,float B,float W,FLinearColor Color){
  HUD.DrawLine(X0+X*U,Y0+Y*U,X0+A*U,Y0+B*U,Color,W*U);
 };
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
  FluxText(&Canvas,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
 };
 const int Here=Present(F);
 const bool Local=District(F),Paid=P.CaravanPaid>=P.Wave,AtMap=Page==EPage::Field;
 const int Lead=Local?Caravan::KindFor(uint32(P.CampaignSeed),P.Wave,0):0;
 const int Other=Local?Caravan::KindFor(uint32(P.CampaignSeed),P.Wave,1):0;
 const bool Now=Here==Pick;
 const bool Passed=AtMap&&((Pick==Lead&&(F.Convoy.Offered&1))||(Pick==Other&&(F.Convoy.Offered&2)));
 const bool Due=Local&&(Now||(!Passed&&(Pick==Lead||Pick==Other)));
 const auto Code=CaravanLaw::Book(P);
 const int Found=CaravanLaw::Discoveries(Code);
 const TCHAR* Prize=Due&&!Paid?CaravanLoot::Preview(F,Pick):nullptr;

 HUD.DrawRect(Ink,0,0,Canvas.SizeX,Canvas.SizeY);
 Box(0,0,1280,720,Night);
 Text(TEXT("PVE EXPEDITION     /     FIELD DOSSIER"),55,25,16,Mint);
 Text(TEXT("Caravan hunts"),53,45,39,White);
 Text(FString::Printf(TEXT("SECTOR  %02d"),P.Wave),1129,31,20,Mint,true);
 Text(Paid?TEXT("Reward claimed"):P.Wave<5?TEXT("Opens in sector 5"):Local?TEXT("One reward per district"):TEXT("Standard districts only"),1129,58,17,Pale,true);

 for(int K=1;K<=3;K++){
  const auto& Data=HuntCard::Entries[K-1];
  const float X=54+(K-1)*394;
  const bool Focus=K==Pick;
  Box(X,100,384,53,Focus?Data.Color:Panel);
  Box(X,100,4,53,Data.Color);
  Text(FString::Printf(TEXT("0%d    %s"),K,Data.Name),X+18,112,24,Focus?Ink:White);
  const bool Seen=AtMap&&((K==Lead&&(F.Convoy.Offered&1))||(K==Other&&(F.Convoy.Offered&2)));
  const TCHAR* Status=K==Here?TEXT("IN SECTOR"):Seen?TEXT("DOWN"):K==Lead?TEXT("FIRST"):K==Other?TEXT("SECOND"):TEXT("INTEL");
  Text(Status,X+315,118,15,Focus?Ink:K==Here?Mint:Pale,true);
 }
 // The locator uses the rendered iris, not the center of an enemy's weapons.
 Box(54,168,475,462,Panel);
 for(int I=0;I<9;I++){
  Rule(77+54*I,184,77+54*I,602,1,Line);
  Rule(72,190+50*I,509,190+50*I,1,Line);
 }
 if(auto* Pic=Portrait(Pick)){
  constexpr float Span=445,OriginX=69,OriginY=181;
  HUD.DrawTexture(Pic,X0+OriginX*U,Y0+OriginY*U,Span*U,Span*U,0,0,1,1);
  const float X=OriginX+Entry.X*Span,Y=OriginY+Entry.Y*Span;
  Rule(200,211,X-21,Y-21,4,Ink);
  Rule(200,211,X-21,Y-21,1.5f,Key);
  for(int I=0;I<4;I++){
   const float DX=I%2==0?1.f:-1.f,DY=I<2?1.f:-1.f;
   const float A=X+DX*21,B=Y+DY*21;
   for(int Pass=0;Pass<2;Pass++){
    const FLinearColor C=Pass?Key:Ink;
    const float Thick=Pass?3.f:6.f;
    Rule(A,B,A-DX*10,B,Thick,C);Rule(A,B,A,B-DY*10,Thick,C);
   }
  }
 }else Text(Entry.Name,291,350,32,Key,true);
 Box(71,190,132,40,Ink);Box(71,190,4,40,Key);
 Text(Entry.Eye,140,202,16,Key,true);
 Box(72,578,439,36,Ink);
 Text(TEXT("Aim for the eye when the attack starts."),291,587,18,White,true);

 Box(544,168,682,194,Panel);
 Box(544,168,4,194,Key);
 Text(Entry.Style,569,186,16,Key);
 Text(FString::Printf(TEXT("%.2f s   WARNING"),Caravan::Prepare(Pick)),1077,186,16,Key,true);
 Text(Entry.Attack,568,211,26,White);
 Text(Entry.Cover,569,245,20,Pale);
 Box(568,280,632,2,Line);
 Text(TEXT("Interrupt with a critical hit, a stun or 30% of its health"),569,291,20,White);
 Text(TEXT("during one warning. Finish it any time after the break."),569,317,20,White);

 Box(544,374,682,126,Panel);
 Box(544,374,4,126,Mint);
 Text(Prize?TEXT("REWARD WITH CURRENT LOADOUT"):TEXT("REWARD RULES"),569,389,16,Mint);
 const TCHAR* Head=Prize?Prize:Paid?TEXT("District reward secured"):P.ReadOnly()?TEXT("Profile protected"):
    P.Wave<5?TEXT("Defeat the first warden"):!Local?TEXT("Hunt on a standard route"):
    Passed?TEXT("This target has fallen"):TEXT("Target outside this district");
 Text(Head,568,412,28,White);
 const FString Detail=Prize?HuntCard::Utility(Prize):
  P.ReadOnly()?TEXT("Progress cannot be written on this profile."):
  Paid?TEXT("Look for fresh targets in the next standard district."):
  P.Wave<5?TEXT("Carriers can join both routes from sector 5."):
  !Local?TEXT("Carriers skip warden fights and side missions."):
  TEXT("Up to two carriers. Only the first successful hunt pays.");
 Text(Detail,569,456,20,Pale);

 Text(FString::Printf(TEXT("HUNT CORES     /     %d OF 3"),Found),546,518,16,Mint);
 Text(TEXT("Armory   >   Forge   >   Patterns"),993,518,16,Pale,true);
 for(int I=0;I<3;I++){
  const int Die=CaravanLaw::Giltspike+I,Rank=CaravanLaw::Level(Code,Die);
  const float X=546+I*229;
  const auto C=HuntCard::Entries[I].Color;
  Text(FWeaponPatterns::Name(Die),X,542,20,Rank?White:Pale);
  for(int J=0;J<3;J++)Box(X+J*66,573,60,6,J<Rank?C:Line);
 }
 Text(Found<3?TEXT("The first three successful hunts each unlock a new core."):
  CaravanLaw::Total(Code)<9?TEXT("Fit a core to favor it for the next rank. Rank cap 3."):
  TEXT("All cores mastered. Further hunts award Alloy."),546,598,18,Mint);
 Box(54,648,1172,2,Line);
 Text(TEXT("Left / Right    or    LB / RB     Browse carriers"),55,668,19,White);
 Text(AtMap?TEXT("B / Esc    Dossier        Menu / Tab    Exit"):TEXT("B / Esc    Back to contracts"),1005,668,19,Mint,true);
}
