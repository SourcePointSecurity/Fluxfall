#include "DriftHunt.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

int32 UFluxSave::TrailPaid() const
{
 return Wave>0&&TrailWave==Wave?FMath::Clamp(TrailTier,0,3):0;
}

bool UFluxSave::PayTrail(int32 Sector,int32 Grade,int32 SourceGun,bool Practice,int32& RewardId,int32& Amount)
{
 RewardId=INDEX_NONE;Amount=0;
 if(Practice||!TempestCampaign||Wave!=Sector||Wave<1||Wave!=TempestWave||
    TempestPaid>=Wave||Grade<1||Grade>3||Grade!=TrailPaid()+1)return false;
 if(Grade==2)
 {
  const auto Valid=[&](int32 Id){return Id>=0&&Id<GunCount()&&Owned.Contains(Id);};
  RewardId=Valid(SourceGun)?SourceGun:Equipped;
  if(!Valid(RewardId))return false;
 }
 // Grant and stamp on the same profile before the normal end-of-frame save.
 TrailWave=Wave;TrailTier=Grade;
 if(Grade==1)
 {
  const int32 Before=Alloy;
  GrantAlloy(8);Amount=Alloy-Before;
 }
 else if(Grade==2)
 {
  TGuardValue<int32> Credit(Equipped,RewardId);
  const int32 Before=GunXP.IsValidIndex(RewardId)?GunXP[RewardId]:0;
  AwardMastery(60);Amount=GunXP[RewardId]-Before;
 }
 else
 {
  auto D=TempestDraft();Amount=Tempest::Grant(D,1);WriteTempest(D);
  RewardId=RollLoot(true,VaultTrail::ESource::Hunt); // Normal high-tier duplicate, focus and ownership rules.
 }
 return true;
}

void FDriftHunt::Reset(AField& F)
{
 *this=FDriftHunt{};
 Enabled=!F.Practice&&((!F.Test&&!F.Automation)||FParse::Param(FCommandLine::Get(),TEXT("FluxDriftHunt")));
 Wave=F.P->Wave;
 Route=DriftTrail::Route(Wave,F.P->CampaignSeed);
}
void FDriftHunt::Track(AField& F)
{
 if(!Enabled||F.Practice||Wave!=F.P->Wave||F.P->TrailPaid()==3||Target.IsValid())return;
 // Never move a marker that the player is lining up. Select only live regular
 // enemies. New packs favor Wildhunt threats, then variants, then nearer actors.
 double Best=1.e30;
 for(const auto& B:F.Bots)
 {
  if(B.Boss()||B.HP<=0||!IsValid(B.Actor))continue;
  const double Score=FVector::Dist2D(B.Pos,F.GetActorLocation())-(B.Type>=27?6000.:B.Variant?2500.:0.);
  if(Score<Best){Best=Score;Target=B.Actor;}
 }
}
int32 FDriftHunt::Evaluate(AField& F,const FHostile& B,bool Crit) const
{
 if(!Enabled||F.Practice||Wave!=F.P->Wave||!Target.IsValid()||B.Actor!=Target.Get()||B.Boss())return INDEX_NONE;
 return DriftTrail::Routes[Route]&DriftTrail::Tags(float(FVector::Dist2D(B.Pos,F.GetActorLocation())),
    Crit,B.Stun>0,F.GetCharacterMovement()->IsFalling(),F.PowerTime>0||F.LastCast>0||F.Mobility.Launch);
}
void FDriftHunt::Finish(AField& F,int32 Tags,int32 SourceGun,FVector Point)
{
 if(Tags==INDEX_NONE||!Enabled||F.Practice||Wave!=F.P->Wave||!Target.IsValid())return;
 Target.Reset();
 Run.Credit(Tags&DriftTrail::Routes[Route]);
 int32 Id,Amount;
 if(F.P->PayTrail(Wave,Run.Tier(),SourceGun,F.Practice,Id,Amount))
 {
  F.SavePending=true;Until=F.Age+3.6f;
  switch(Run.Tier())
  {
   case 1:Notice=FString::Printf(TEXT("BRONZE   /   +%d ALLOY"),Amount);break;
   case 2:Notice=F.P->Requests.OpenFor(*F.P)?
     FString::Printf(TEXT("SILVER   +%d XP   /   Find a gun"),Amount):
     FString::Printf(TEXT("+%d XP   /   %s"),Amount,F.P->Gun(Id).Name);break;
   case 3:
    Notice=Amount?TEXT("GOLD    /    +1 SPARK"):TEXT("GOLD    /    SPARKS FULL");
    if(Id>=0){F.Flare(Point,F.P->LootColor(Id),87,.58f,2,2.f);Notice+=FString(TEXT("   /   "))+F.P->Gun(Id).Name;}
    break;
  }
 }
 Track(F);
}
bool FDriftHunt::Input(bool Toggle,bool Back,bool Accept)
{
 if(!Enabled)return false;
 if(Back)
 {
  const bool WasOpen=Details;
  Details=false;return WasOpen;
 }
 if(Toggle){Details=!Details;return true;}
 if(!Details)return false;
 if(Accept)Quiet=!Quiet;
 return true;
}

void FDriftHunt::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const
{
 if(!Enabled||F.Practice||F.P->Wave!=Wave)return;
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float C=.5f*Canvas->SizeX/U,M=.5f*Canvas->SizeY/U;
 const FLinearColor Violet(.83f,.47f,1),White(.93f,.97f,1),Muted(.46f,.64f,.75f),
  Dark(.009f,.016f,.032f,.94f),Mint(.22f,1.f,.74f),Amber(1,.62f,.16f),Ink(.005f,.011f,.023f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint){HUD->DrawRect(Tint,X*U,Y*U,W*U,H*U);};
 auto Text=[&](const FString& T,float X,float Y,float Size,FLinearColor Tint,bool Center=false){
  FluxText(Canvas,T,X*U,Y*U,Size*U,Tint,Center);
 };
 auto Pin=[&](float X,float Y,float R,float Width=0){
  for(float Side:{-1.f,1.f}){
   const float Left=X+Side*(Width>0?Width:R);
   Box(Left-1,Y-R,2,2*R,Violet);
   Box(Side<0?Left-1:Left-5,Y-R,6,2,Violet);
   Box(Side<0?Left-1:Left-5,Y+R-2,6,2,Violet);
  }
 };
 const FHostile* Quarry=Target.IsValid()?F.Bots.FindByPredicate([&](const FHostile& B){return B.Actor==Target.Get();}):nullptr;
 const int32 Paid=F.P->TrailPaid(),Mask=DriftTrail::Routes[Route];
 const bool Banner=F.Age<Until;
 const TCHAR* Titles[]={TEXT("First trail"),TEXT("Clear sight"),TEXT("Vault"),TEXT("Perch"),
    TEXT("Breach"),TEXT("Vantage"),TEXT("Ambush"),TEXT("Skyline")};
 const TCHAR* Short[]={TEXT("<8 m"),TEXT("14 m+"),TEXT("Crit"),TEXT("Stun"),TEXT("Air"),TEXT("Power")};
 const TCHAR* Descriptions[]={TEXT("Defeat from under 8 m"),TEXT("Defeat from 14 m or farther"),
   TEXT("Land a critical killing hit"),TEXT("Defeat a stunned target"),TEXT("Defeat while airborne"),
   TEXT("Defeat during or just after using your power")};
 const TCHAR* Rank[]={TEXT("OPEN"),TEXT("BRONZE"),TEXT("SILVER"),TEXT("GOLD")};
 if(F.Chart)
 {
  if(Quarry&&F.Sluice.Selected(F,Quarry->Pos))
  {
   const float K=548.f/(FluxWorldHalf*2.f);
   Pin(C+220+Quarry->Pos.Y*K,M-Quarry->Pos.X*K,10);
  }
  Text(Details?TEXT("RB / K    Return to sector map"):TEXT("RB / K    Optional hunt    [  ]"),C+220,M+279,16,Violet,true);
  if(!Details)return;
  const float L=C-514,Y=M-278;
  Box(C-540,M-303,476,608,Ink);
  Text(FString(TEXT("OPTIONAL HUNT    /    "))+Titles[Route],L,Y,19,Violet);
  Text(FString::Printf(TEXT("%d / 3 marks     +     %d / 2 finishes"),Run.Kills,Run.Finishes()),L,Y+37,24,White);
  Text(TEXT("Hunt enemies in violet brackets. No extra spawns."),L,Y+79,16,Muted);
  Text(TEXT("Use two different methods on separate marked kills."),L,Y+103,16,Muted);
  int Row=0;
  for(int I=0;I<6;I++)if(Mask&(1<<I)){
   const bool Done=Run.Methods&(1<<I);
   const float V=Y+145+Row++*34;
   Box(L,V+4,10,10,Done?Mint:Violet);
   Text(Descriptions[I],L+23,V,17,Done?Mint:White);
  }
  Text(TEXT("Green shows methods used, including overlaps."),L,Y+252,15,Muted);
  const TCHAR* Goals[]={TEXT("1 mark"),TEXT("2 marks + 1 finish"),TEXT("3 marks + 2 methods")};
  const TCHAR* Rewards[]={TEXT("8 alloy"),TEXT("60 weapon XP"),
    Tempest::PreviewGrant(F.P->TempestDraft(),1)||Paid==3?TEXT("Elite roll + 1 Spark"):TEXT("Elite roll / cap")};
  for(int I=0;I<3;I++){
   const float V=Y+285+I*36;
   Box(L,V,434,32,FLinearColor(.024f,.043f,.067f));
   Text(Rank[I+1],L+7,V+7,14,Paid>I?Mint:Amber);
   Text(Goals[I],L+83,V+7,14,White);
   Text(Paid>I?TEXT("CLAIMED"):Rewards[I],L+267,V+7,14,Paid>I?Mint:White);
  }
  Text(TEXT("XP goes to the firing gun, otherwise your held gun."),L,Y+408,15,Muted);
  if(F.P->Requests.OpenFor(*F.P)){
   Text(TEXT("Silver opens a choice before the Gold elite roll."),L,Y+433,16,Paid>=2?Mint:White);
   Text(TEXT("Armory   /   Elite Request   /   Y or F   Find a gun"),L,Y+458,15,Muted);
  }else{
   Text(TEXT("Tier rewards are automatic, once per sector."),L,Y+433,16,White);
   Text(TEXT("Retries reset the trail. Claimed rewards stay yours."),L,Y+458,15,Muted);
  }
  Text(Quiet?TEXT("A / ENTER    Show hunt on HUD"):TEXT("A / ENTER    Hide hunt on HUD"),L,Y+506,17,Violet);
  Text(TEXT("B / ESC    Back to map"),L,Y+538,17,White);
  return;
 }
 if(Quiet||F.Wait>0||F.Dead||(Paid==3&&!Banner))return;
 // Use the side rail below the maximum courier/relay height, never the central reticle.
 const float Y=F.Anomaly?315.f:281.f;
 Box(30,Y,266,53,Dark);Pin(49,Y+17,7);
 const bool Intro=Wave<=2&&Run.Kills==0;
 Text(Intro?FString(TEXT("OPTIONAL   /   HUNT")):
      FString::Printf(TEXT("HUNT   %s    %d/3   %d/2"),Rank[Paid],Run.Kills,Run.Finishes()),66,Y+7,15,Banner?Mint:Violet);
 FString Hint;
 if(Banner)Hint=Notice;
 else if(Intro)Hint=TEXT("Defeat [ ]    Map > RB / K");
 else if(!Quarry)Hint=TEXT("Waiting for the next mark");
 else {
  for(int I=0;I<6;I++)if(Mask&(1<<I)){
   if(Hint.Len())Hint+=TEXT("  /  ");
   Hint+=Short[I];
  }
 }
 Text(Hint,44,Y+29,Hint.Len()>30?12.5f:15.f,Banner?Mint:White);
 if(Quarry){
  const auto Q=HUD->Project(Quarry->At(210));
  if(Q.Z>0&&Q.X/U>46&&Q.X/U<C*2-46&&Q.Y/U>48&&Q.Y/U<2*M-56)Pin(Q.X/U,Q.Y/U+2,7,Quarry->HP<Quarry->Max?35.f:13.f);
 }
}
