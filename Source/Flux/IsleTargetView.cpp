#include "IsleTargets.h"
#include "IsleRun.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "AuroraBook.h"

namespace FluxArmory
{
 int32 Group(int32);
 const TCHAR* FilterName(int32);
}

namespace BrassIsles
{
 void FTargetList::Draw(AFluxHUD& HUD,const AField& F,UCanvas& C)const
 {
  if(!Open||!F.P||!F.IsleRun.Open)return;
  const auto& P=*F.P;
  const auto& M=F.Pointer;
  const float S=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f),X=(C.SizeX-1280*S)*.5f,Y=(C.SizeY-720*S)*.5f;
  const FLinearColor Ink(.003f,.008f,.016f),Base(.009f,.021f,.039f),Tile(.019f,.049f,.083f),
    Mint(.16f,.95f,.79f),Ghost(.50f,.68f,.78f),Gold(1,.663f,.235f),Pale(.93f,.98f,1),
    Line(.045f,.118f,.16f),Ice(.30f,.72f,1),Hot(.037f,.149f,.182f);
  auto Block=[&](float A,float B,float W,float H,FLinearColor Color){
   HUD.DrawRect(Color,X+A*S,Y+B*S,W*S,H*S);
  };
  auto Word=[&](const FString& Text,float A,float B,float W,float Size,FLinearColor Color,bool Center=false){
   if(Text.IsEmpty())return;
   const float Fit=FMath::Min(Size,W/FMath::Max(1.f,.6f*Text.Len()));
   FluxText(&C,Text,X+(A+(Center?.5f*W:0.f))*S,Y+(B+.57f*(Size-Fit))*S,S*Fit,Color,Center);
  };
  auto Key=[&](float A,float B,float W,float H,const FString& Caption,FLinearColor FG,FLinearColor BG,bool Usable=true){
   const bool Hover=M.Over(A,B,W,H)&&Usable;
   Block(A,B,W,H,Hover?Pale:BG);
   Word(Caption,A+5,B+(H-22)*.5f,W-10,18,Hover?Ink:FG,true);
  };
  const int Pin=P.Isles.Pin;
  const bool HasPin=Pin>=0&&Pin<P.GunCount();
  HUD.DrawRect(Ink,0,0,C.SizeX,C.SizeY);
  Block(0,0,1280,101,Base);Block(0,0,1280,4,Gold);
  Word(FString::Printf(TEXT("BRASS ISLES     /     %s    LV %d"),*P.CallingName().ToUpper(),P.Level),53,17,387,15,Gold);
  Word(Picking?TEXT("Choose a family"):TEXT("Find a firearm"),53,43,379,33,Pale);
  if(Picking){
   Word(TEXT("Only families with matching results are listed."),513,50,658,18,Ghost);
   Word(TEXT("Choose All families to clear the family filter."),53,119,889,19,Ice);
   Word(TEXT("LB / RB    Pages"),987,119,230,18,Mint,true);
   for(int J=0;J<Grid;++J){
    const int I=Cell/Grid*Grid+J;
    if(!Families.IsValidIndex(I))break;
    const float A=53+(J%Columns)*296,B=173+(J/Columns)*61;
    const bool Focused=I==Cell,Chosen=Family==Families[I];
    Block(A,B,287,53,Focused?Mint:M.Over(A,B,287,53)?Line:Tile);
    if(Chosen)Block(A,B,4,53,Gold);
    Word(I?FluxArmory::FilterName(Families[I]):TEXT("All families"),A+15,B+15,205,18,Focused?Ink:Chosen?Gold:Pale);
    Word(FString::FromInt(Counts[I]),A+223,B+15,52,17,Focused?Ink:Ghost,true);
   }
  }else{
   FString Cue=HasPin?FString(TEXT("R3 / P    "))+P.Gun(Pin).Name:TEXT("R3 / P    Jump to equipped");
   Key(458,38,337,54,Cue,HasPin?Gold:Ice,Tile,!Typing);
   Block(813,38,414,54,Typing?Hot:M.Over(813,38,414,54)?Line:Tile);
   Word(Typing?Query+TEXT("_"):Query.IsEmpty()?TEXT("/    Search name or family"):Query,832,54,308,18,Typing?Mint:Pale);
   Key(1159,38,68,54,TEXT("Clear"),Ice,Line);
   static const TCHAR* const Captions[]={TEXT("All ready"),TEXT("Missing"),TEXT("Class fit"),TEXT("Owned"),TEXT("Favorites"),TEXT("Isles"),TEXT("Locked")};
   static_assert(UE_ARRAY_COUNT(Captions)==Count);
   for(int I=0;I<Count;++I){
    const bool Selected=I==Lens;
    Key(53+169*I,112,162,46,FString::Printf(TEXT("%s  %d"),Captions[I],Totals[I]),Selected?Ink:Ghost,Selected?Mint:Tile,!Typing);
   }
   if(!Results.Num()){
    Block(53,180,1174,366,Base);
    Word(TEXT("No matches"),147,269,930,31,Pale,true);
    Word(Query.Len()?TEXT("Clear the search, or try a shorter name."):Family?
     TEXT("Change the filter or choose All families."):Lens==Stars?TEXT("Mark a gun as a favorite in the Armory or on a clear report."):
     TEXT("Choose another filter with LB / RB, or Q / E."),89,336,1100,21,Ice,true);
   }
   for(int J=0;J<Rows;++J){
    const int N=Start()+J;
    if(!Results.IsValidIndex(N))break;
    const int Item=Results[N];
    const auto& Gear=P.Gun(Item);
    const float B=180+53*J;
    const bool Focused=Index==N,Have=P.Owned.Contains(Item);
    const bool Kept=Have&&P.Rolls.IsValidIndex(Item)&&P.Rolls[Item].Favorite;
    Block(53,B,580,49,Focused?Hot:M.Over(53,B,580,49)?Line:Tile);
    Block(53,B,5,49,Focused?Mint:Have?P.LootColor(Item):Line);
    Word(Gear.Name,71,B+4,305,19,Focused?Mint:Pale);
    Word(FluxArmory::FilterName(FluxArmory::Group(Gear.Model)),71,B+27,287,14,Ghost);
    if(Kept||Item==Pin)Word(Item==Pin?TEXT("PIN"):TEXT("FAV"),358,B+14,53,16,Gold,true);
    Word(FString::Printf(TEXT("LV %d"),Gear.Unlock),411,B+14,97,16,Ghost,true);
    const bool Special=AuroraBook::Zone(Item)>=0&&Lens==Locked;
    const FString Code=Have?FString::Printf(TEXT("MK %d"),P.GunLevel(Item)):Lens==Locked?(Special?TEXT("DUNGEON"):TEXT("LOCKED")):FString(TEXT("NEW"));
    Word(Code,508,B+14,115,17,Have?P.LootColor(Item):Lens==Locked?Gold:Ice,true);
   }
   const int Id=Current();
   if(Id>=0&&Id<P.GunCount()){
    const auto& Gear=P.Gun(Id);
    const bool Have=P.Owned.Contains(Id);
    const bool MatchClass=FluxMastery::Gun(P.Calling(),Gear.Model);
    const bool Available=Ready(P,Gun,Id);
    const int Zone=AuroraBook::Zone(Id);
    Block(660,180,566,429,Base);
    Word(Gear.Name,676,190,344,23,Pale);
    Word(MatchClass?TEXT("CLASS FIT"):TEXT("FAMILY PREVIEW"),1023,195,184,16,MatchClass?Mint:Ghost,true);
    // Reuse the one muted family player. An intentional dwell avoids
    // seeking a multi-megabyte reel on every repeat during a long scroll.
    if(Still<.17f||!F.Reel.Draw(HUD,C,F,FReel::Gun(Gear.Model),X+703*S,Y+228*S,480*S)){
     Block(703,228,480,270,Tile);
     Word(FluxArmory::FilterName(FluxArmory::Group(Gear.Model)),711,339,464,24,Ice,true);
    }
    const auto Stats=FString::Printf(TEXT("Base   %.0f x%d     /     %d RPM     /     %d rounds     /     %.2f s reload"),
      Gear.Power,Gear.Pellets,FMath::RoundToInt(60.f/FMath::Max(.001f,Gear.Interval)),Gear.Mag,Gear.Reload);
    Word(Stats,676,508,531,16,Ghost,true);
    const int Next=Rank(FMath::Min(P.Isles.Captures,MAX_int32-1)+1);
    FString Info;
    if(!Available&&Zone>=0)Info=FString::Printf(TEXT("Clear dungeon %d for the first copy."),Zone+1);
    else if(!Available)Info=FString::Printf(TEXT("Reach operator level %d to hunt this gun."),Gear.Unlock);
    else if(Have){
     const int Gap=FMath::Max(0,P.GunNextXP(Id)-P.GunXP[Id]);
     Info=FString::Printf(TEXT("%s    /    MK %d    /    %s"),P.RarityName(Id),P.GunLevel(Id),Gap?
      *FString::Printf(TEXT("%d XP to next MK"),Gap):TEXT("Max training"));
    }else Info=FString::Printf(TEXT("First copy   /   %s"),P.SignatureName(Id));
    Word(Info,675,540,536,18,Available?Ice:Gold,true);
    Word(Available?FString::Printf(TEXT("First hunt    Up to %d weapon XP    /    %d base Alloy"),Talent(Gun,Next),Metal(Next,0)):
         FString(TEXT("Pin now. Return when eligible.")),676,573,536,17,Available?Mint:Ghost,true);
   }
  }
  const int Which=Picking?Cell:Index,N=Picking?Families.Num():Results.Num(),Length=Picking?Grid:Rows;
  Key(53,559,122,50,TEXT("<   Prev"),Ice,Tile,!Typing&&N>Length);
  Key(510,559,122,50,TEXT("Next   >"),Ice,Tile,!Typing&&N>Length);
  Word(FString::Printf(TEXT("%d / %d     /     Page %d / %d"),N?Which+1:0,N,N?Which/Length+1:0,FMath::DivideAndRoundUp(N,Length)),189,574,309,17,Pale,true);
  const bool ValidTarget=!Picking&&Ready(P,Gun,Current());
  if(Picking||Typing){
   Key(53,630,365,58,Typing?TEXT("Enter    Finish search"):TEXT("A / Enter    Apply family"),Ink,Mint);
   Word(Typing?TEXT("Letters and numbers    /    Backspace to edit"):TEXT("D-pad or arrows to move    /    Gold bar marks current filter"),435,646,566,17,Ice,true);
   Key(1014,630,213,58,TEXT("B / Esc   Cancel"),Pale,Tile);
  }else{
   Key(53,630,365,58,ValidTarget?TEXT("A / Enter    Set as target"):TEXT("Target unavailable"),ValidTarget?Ink:Ghost,ValidTarget?Mint:Tile,ValidTarget);
   Key(432,630,278,58,HasPin&&Current()==Pin?TEXT("X    Unpin"):TEXT("X    Pin for later"),Current()>=0?Gold:Ghost,Tile,Current()>=0);
   const FString Category=Family?FluxArmory::FilterName(Family):TEXT("All families");
   Key(724,630,276,58,TEXT("Y    ")+Category,Ice,Tile);
   Key(1014,630,213,58,TEXT("B / Esc   Back"),Pale,Tile);
   Word(TEXT("LB / RB or Q / E  filters      /      Up / Down  select      /      Left / Right  page      /      Preview shows a family example"),53,695,1174,15,Ghost,true);
  }
 }
}
