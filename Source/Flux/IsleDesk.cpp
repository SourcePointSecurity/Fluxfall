#include "IsleRun.h"
#include "Field.h"
#include "Type.h"
#include "ImageUtils.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"
#include "EdgeFight.h"
#include "Campaign.h"

namespace BrassIsles
{
 namespace Desk
 {
  UTexture2D* Portrait(int Kind)
  {
   if(Kind<0||Kind>=Guardians)return nullptr;
   static TStrongObjectPtr<UTexture2D> Pictures[Guardians];
   static bool Loaded[Guardians]={};
   if(!Loaded[Kind]){
    Loaded[Kind]=true;
    const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("BrassIsles%d.png"),Kind);
    if(FPaths::FileExists(Path))Pictures[Kind].Reset(FImageUtils::ImportFileAsTexture2D(Path));
   }
   return Pictures[Kind].Get();
  }
  const FLinearColor Ink(.003f,.008f,.016f),Navy(.009f,.021f,.039f),Tile(.019f,.049f,.083f),
    Mint(.16f,.95f,.79f),Ghost(.50f,.68f,.78f),Gold(1,.663f,.235f),Pale(.93f,.98f,1),
    Border(.045f,.118f,.16f),Ice(.30f,.72f,1);
  struct FPaper
  {
   AFluxHUD& H;
   UCanvas& C;
   float U,X,Y;
   FPaper(AFluxHUD& Hud,UCanvas& Canvas):H(Hud),C(Canvas){
    U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);X=(C.SizeX-1280*U)*.5f;Y=(C.SizeY-720*U)*.5f;
   }
   void Box(float A,float B,float W,float Height,FLinearColor Tint)const{
    H.DrawRect(Tint,X+A*U,Y+B*U,W*U,Height*U);
   }
   void Text(const FString& S,float A,float B,float Size,FLinearColor Tint,bool Center=false)const{
    FluxText(&C,S,X+A*U,Y+B*U,Size*U,Tint,Center);
   }
   void Image(UTexture2D* Pic,float A,float B,float W,float Height)const{
    if(Pic)H.DrawTexture(Pic,X+A*U,Y+B*U,W*U,Height*U,0,0,1,1);
   }
  };
 }
 void FRun::DrawOffer(AFluxHUD& Hud,const AField& F,UCanvas& C)const
 {
  if(!Offer(F))return;
  using namespace Desk;
  FPaper Page(Hud,C);
  const bool Hover=F.Pointer.Over(301,8,205,31);
  Page.Box(301,8,205,31,Hover?Mint:Selected?Gold:Tile);
  Page.Box(301,8,3,31,Selected?Mint:Gold);
  Page.Text(Selected?TEXT("RS up / I   Isles ON"):TEXT("RS up / I   Brass Isles"),404,14,16,Hover||Selected?Ink:Gold,true);
 }
 void FRun::Draw(AFluxHUD& Hud,const AField& F,UCanvas& C)const
 {
  if(!F.P||!Open)return;
  if(Finder.Open){Finder.Draw(Hud,F,C);return;}
  if(Reliquary.Open){Reliquary.Draw(Hud,F,C);return;}
  using namespace Desk;
  const FPaper Page(Hud,C);
  const auto& P=*F.P;
  const int Hall=Driftbound::Hall(P.Wave),Ranked=Rank(P.Isles.Captures);
  Hud.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
  Page.Box(0,0,1280,128,Navy);
  Page.Box(0,0,1280,4,Gold);
  Page.Text(TEXT("PVE EXPEDITION     /     OPTIONAL ROUTE"),62,26,16,Gold);
  Page.Text(TEXT("The Brass Isles"),60,47,44,Pale);
  Page.Text(TEXT("Trade districts 2 and 3 for guardian hunts. Keep your warden and contract reward."),63,98,17,Ghost);
  Page.Text(FString::Printf(TEXT("ISLES RANK    %02d"),Ranked+1),921,26,18,Mint);
  Page.Text(FString::Printf(TEXT("%d ports charted   /   %d cleared"),int(FPlatformMath::CountBits64(uint64(P.Isles.Seen&4095))),P.Isles.Captures),921,59,16,Ghost);
  const int Last=Ranked?Milestone(Ranked-1):0,Next=Milestone(Ranked);
  for(int I=0;I<5;++I)Page.Box(922+I*57,88,52,4,I<Ranked?Mint:Border);
  if(Next)Page.Box(922+Ranked*57,88,52.f*(P.Isles.Captures-Last)/(Next-Last),4,Gold);
  Page.Text(Next?FString::Printf(TEXT("%d more for higher payouts"),Next-P.Isles.Captures):TEXT("Maximum chart payout"),922,99,14,Pale);
  for(int I=0;I<2;I++){
   const int MapId=Map(P.CampaignSeed,Hall,I+1),K=King(MapId);
   const float A=60+348.f*I;
   const auto Hue=K==Hart?Mint:K==Crab?FLinearColor(1,.395f,.176f):Ice;
   Page.Box(A,151,332,392,Navy);
   Page.Box(A,151,332,3,Hue);
   Page.Image(Portrait(K),A+2,155,328,287);
   Page.Box(A+10,164,111,27,Ink);
   Page.Text(FString::Printf(TEXT("DISTRICT  %02d"),I+2),A+19,169,14,Hue);
   Page.Text(ANSI_TO_TCHAR(Names[K]),A+16,450,25,Pale);
   Page.Text(ANSI_TO_TCHAR(Area[MapId]),A+16,484,17,Hue);
   Page.Text(ANSI_TO_TCHAR(Counter[K]),A+16,512,16,Ghost);
  }
  Page.Box(60,553,680,51,Tile);
  Page.Text(TEXT("R3 / R    Guardian Hearts"),77,559,18,Gold);
  Page.Text(TEXT("Two crits or 5% damage break a charge once per phase."),77,583,15,Ghost);
  const int Worn=P.Isles.Heart;
  if(GuardianHeart::Allowed(P.Isles.Tokens,Worn)&&Worn)Page.Text(ANSI_TO_TCHAR(GuardianHeart::Ability[Worn-1]),638,560,17,Mint,true);
  else Page.Text(TEXT("Choose a power  >"),588,561,16,Mint);

  Page.Box(759,151,462,453,Navy);
  Page.Box(759,151,462,3,Gold);
  Page.Text(TEXT("Choose your drop"),780,168,26,Pale);
  Page.Text(TEXT("Left / Right"),1097,177,16,Ghost);
  for(int I=0;I<Tracks;++I){
   const float A=781+106.f*I;
   const bool Chosen=PickTrack==I;
   Page.Box(A,214,100,45,Chosen?Gold:F.Pointer.Over(A,214,100,45)?Border:Tile);
   Page.Text(ANSI_TO_TCHAR(Focus[I]),A+50,226,17,Chosen?Ink:Pale,true);
  }
  const int N=PickTrack==Gun?Arsenal.Num():PickTrack==Steel?EdgeLaw::Families:PickTrack==Coat?FluxAttire::Cuts:8;
  const int Idx=PickTrack==Gun?Arsenal.Find(PickTarget):PickTarget;
  Page.Text(FString::Printf(TEXT("LB / Q        %d of %d        RB / E"),Idx+1,N),990,274,16,Ghost,true);
  for(int S=0;S<2;S++){
   const float X=S?1152:778;
   Page.Box(X,301,53,64,F.Pointer.Over(X,301,53,64)?Border:Tile);
   Page.Text(S?TEXT(">"):TEXT("<"),X+26,315,26,Gold,true);
  }
  const FString Item=TargetName(P,PickTrack,PickTarget);
  Page.Text(Item,991,320,FMath::Min(24.f,284.f/(FMath::Max(1,Item.Len())*.59f)),Pale,true);
  Page.Text(PickTrack==Gun?TEXT("Up / Down    Skip 10"):TEXT("Up / Down    Next target"),990,378,16,Ghost,true);
  Page.Box(782,410,416,1,Border);
  const int Prediction=Pick(P,PickTrack,PickTarget,Map(P.CampaignSeed,Hall,1));
  const FString Forecast=ItemName(P,PickTrack,Prediction);
  const int Boost=Rank(FMath::Min(P.Isles.Captures,MAX_int32-1)+1);
  Page.Text(TEXT("AT THE FIRST CLEAR"),783,425,15,Mint);
  const FString What=PickTrack==Gun?(P.Owned.Contains(PickTarget)?TEXT("Improve "):TEXT("Secure "))+Item:
   PickTrack==Book?Item+TEXT(" tome and catalyst"):Forecast;
  Page.Text(What,783,450,FMath::Min(20.f,403.f/(FMath::Max(1,What.Len())*.58f)),Pale);
  Page.Text(FString::Printf(TEXT("Up to %d XP    /    %d Alloy +6 per break"),Talent(PickTrack,Boost),Metal(Boost,0)),783,482,17,Gold);
  if(PickTrack==Gun){
   Page.Box(791,517,190,38,F.Pointer.Over(791,517,190,38)?Border:Tile);
   Page.Text(TEXT("Y / F    Equipped"),886,526,17,Ice,true);
   Page.Box(989,517,200,38,F.Pointer.Over(989,517,200,38)?Border:Tile);
   Page.Text(TEXT("L3 / G    Find a gun"),1089,526,17,Mint,true);
  }else{
   Page.Text(PickTrack==Coat?TEXT("New pieces first. Includes rings."):PickTrack==Steel?
    TEXT("Find missing blades within your level."):TEXT("Legendary on clear 6, 12, 18 and onward."),782,521,16,Ice);
  }
  Page.Text(TEXT("Both islands pay. Regular drops still apply."),782,568,16,Ghost);
  auto Button=[&](float X,float W,FLinearColor Color,const TCHAR* Msg){
   const bool Hover=F.Pointer.Over(X,624,W,58);
   Page.Box(X,624,W,58,Hover?Pale:Color);
   Page.Text(Msg,X+W*.5f,641,19,Hover||X<100?Ink:Pale,true);
  };
  Button(60,461,Mint,TEXT("A / Enter    Add to contract"));
  Button(541,371,Tile,TEXT("X    Use standard route"));
  Button(932,273,Tile,TEXT("B / Esc    Cancel"));
  Page.Text(TEXT("Your choice locks when you sign the contract."),640,691,15,Ghost,true);
 }
}
