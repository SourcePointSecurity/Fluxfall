#include "Field.h"
#include "ShotCredit.h"
#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "LootUI.h"
#include "UnrealClient.h"

namespace FluxArmory
{
 TArray<int32> Indices(const UFluxSave* P,int32 Sort,int32 Filter);
 const TCHAR* FilterName(int32 Index);
}
namespace BrassFilterQA
{
 // These are the independent receiver boundaries in save order. Each
 // collection occupies one row and is followed by all its family rows.
 constexpr int Limits[]={67,78,89,100,117,134,151,168};
 constexpr int Houses=int(UE_ARRAY_COUNT(Limits))-1;
 constexpr int Collections=65,FirstFamily=Collections+Houses;
 constexpr int Models=Limits[Houses],Groups=FirstFamily+Models-Limits[0];
 constexpr int Guns=1400,Island=59,Steps=Groups-Island;
 constexpr int Expanded(int Step)
 {
  if(Step<0||Step>=Steps)return -1;
  if(Step<Collections-Island)return Island+Step;
  Step-=Collections-Island;
  for(int I=0;I<Houses;++I){
   const int Count=Limits[I+1]-Limits[I];
   if(!Step)return Collections+I;
   if(Step<=Count)return FirstFamily+Limits[I]-Limits[0]+Step-1;
   Step-=Count+1;
  }
  return -1;
 }
 static_assert(Steps==114&&Expanded(0)==59&&Expanded(6)==65&&Expanded(7)==72&&
  Expanded(78)==70&&Expanded(96)==71&&Expanded(Steps-1)==172);
 // Receiver families share the original six rows. Later collections have
 // one row per family and a separate collection row. Use the saved IDs as
 // the expectation, independent of the live filter and display order.
 static bool Includes(const UFluxSave& P,int Group,int Id)
 {
  switch(Group){
   case 15:return P.ArtPoints(Id)>0;
   case 16:return Id>=152&&Id<184;
   case 17:return Id%11==0;
   case 18:return Id>=184&&Id<224;
   case 24:return Id>=224&&Id<272;
   case 29:return Id>=272&&Id<336;
   case 34:return Id>=336&&Id<400;
   case 39:return Id>=400&&Id<448;
   case 46:return Id==407||Id==423||Id==439;
   case 47:return Id>=448&&Id<480;
   case 52:return false; // The disposable catalogue has no boss brands.
   case 53:return Id>=480&&Id<512;
   case 58:return Id>=184&&Id%4!=0;
   default:break;
  }
  constexpr int Legacy[]={1,2,3,4,5,6,1,2,3,6,4,5,1,6,3,5,4,1,1,3,6,4};
  const int M=P.Gun(Id).Model;
  if(Group>=Collections&&Group<FirstFamily){
   const int House=Group-Collections;
   return M>=Limits[House]&&M<Limits[House+1];
  }
  if(M>=Limits[0])return Group==FirstFamily+(M-Limits[0]);
  const int Lane=M<22?Legacy[M]:M<30?M-15:M<35?M-11:M<39?M-10:
   M<43?M-9:M<47?M-8:M<53?M-7:M<57?M-5:M<61?M-3:M-2;
  return Lane==Group;
 }
 static bool Catalog()
 {
  auto* Box=NewObject<UFluxSave>();
  if(Box->GunCount()!=Guns||LootGroupCount()!=Groups)return false;
  struct FLabel {int Id;const TCHAR* Text;};
  constexpr FLabel Names[]={{70,TEXT("Ropewalk")},{71,TEXT("Icehouse")},{72,TEXT("Tocsin")},
   {139,TEXT("Gantline")},{155,TEXT("Jackstay")},{156,TEXT("Rimewing")},{172,TEXT("Whiteout")}};
  for(const auto& Pair:Names)
   if(FCString::Strcmp(FluxArmory::FilterName(Pair.Id),Pair.Text))return false;
  int Expected=14;
  for(int Step=0;Step<Steps;++Step){
   if(MoveLootFilter(Expected,1)!=Expanded(Step)||MoveLootFilter(Expanded(Step),-1)!=Expected)return false;
   Expected=Expanded(Step);
  }
  if(MoveLootFilter(Expected,1)!=54||MoveLootFilter(54,-1)!=Expected)return false;
  bool Visited[Groups]{},Seen[Models]{};
  int Position=0;
  for(int I=0;I<Groups;++I){
   if(Position<0||Position>=Groups||Visited[Position])return false;
   Visited[Position]=true;
   const int Next=MoveLootFilter(Position,1);
   if(MoveLootFilter(Next,-1)!=Position)return false;
   Position=Next;
  }
  if(Position||MoveLootFilter(0,-1)!=17||MoveLootFilter(17,-1)!=16)return false;
  // Reverse Found order to catch confusion between inventory rows and IDs.
  Box->Owned.Reset();Box->Level=970;
  for(int Id=Guns-1;Id>=0;--Id){
   const int Model=Box->Gun(Id).Model;
   if(Model<0||Model>=Models)return false;
   Seen[Model]=true;
   Box->Owned.Add(Id);
   Box->GunXP[Id]=(Id%23)*500;
   auto& Roll=Box->Rolls[Id];
   Roll.Favorite=Id%11==0;Roll.Serial=1+Id*37%Guns;
   Roll.Quality=1+Id%5;Roll.ItemLevel=Id+1;
   Roll.TemperHits=Id>=184&&Id%4==0?360:0;
  }
  for(bool Found:Seen)if(!Found)return false;
  for(int Sort=0;Sort<5;++Sort){
   const auto Full=FluxArmory::Indices(Box,Sort,0);
   if(Full.Num()!=Guns)return false;
   // A filter can be an exact subsequence of a wrongly sorted shelf. Check
   // the five full orders independently, including Found-order tie breaks.
   bool Used[Guns]{};
   int PriorRow=INDEX_NONE;
   double PriorScore=0;
   for(const int Row:Full){
    if(!Box->Owned.IsValidIndex(Row)||Used[Row])return false;
    const int Id=Box->Owned[Row];
    double Score=0;
    if(Sort==1)Score=Box->Roll(Id).Serial;
    else if(Sort==2)Score=Box->Rarity(Id)*(Guns+1)+Box->Roll(Id).ItemLevel;
    else if(Sort==3)Score=Box->DPSFor(Id);
    else if(Sort==4)Score=Box->GunXP[Id];
    if(!FMath::IsFinite(Score)||(PriorRow!=INDEX_NONE&&
       (Score>PriorScore||(Score==PriorScore&&Row<PriorRow)))){
     UE_LOG(LogTemp,Error,TEXT("BrassKit sort mismatch sort=%d row=%d prior=%d gun=%d"),Sort,Row,PriorRow,Id);
     return false;
    }
    PriorRow=Row;PriorScore=Score;
    Used[Row]=true;
   }
   for(int Group=1;Group<Groups;++Group){
    // Every sorted filter must be an exact subsequence of the full order.
    // Only a truly empty family may fall back to all owned weapons.
    const auto Rows=FluxArmory::Indices(Box,Sort,Group);
    int N=0;
    for(const int Row:Full){
     const int Id=Box->Owned[Row];
     if(!Includes(*Box,Group,Id))continue;
     if(!Rows.IsValidIndex(N)||Rows[N]!=Row){
      const int Actual=Rows.IsValidIndex(N)&&Box->Owned.IsValidIndex(Rows[N])?Box->Owned[Rows[N]]:INDEX_NONE;
      UE_LOG(LogTemp,Error,TEXT("BrassKit inventory mismatch filter=%d (%s) sort=%d offset=%d expected gun=%d actual gun=%d"),
       Group,FluxArmory::FilterName(Group),Sort,N,Id,Actual);
      return false;
     }
     ++N;
    }
    if(N?Rows.Num()!=N:Rows!=Full)return false;
    if((Group==70&&N!=144)||(Group==71&&N!=136))return false;
    if(Group>=139&&N!=(Group<147?9:8))return false;
    if(Group==54||Group==58||Group>=Collections){
     if(N<2||MoveLoot(Box,Rows[0],Sort,Group,-1)!=Rows.Last()||
        MoveLoot(Box,Rows.Last(),Sort,Group,1)!=Rows[0]||
        MoveLoot(Box,Rows[N-2],Sort,Group,9)!=Rows.Last()||
        MoveLoot(Box,Rows[1],Sort,Group,-9)!=Rows[0])return false;
    }
   }
  }
  return true;
 }
}

void FluxBrassKitTrial(AField& F,float Previous)
{
 static TWeakObjectPtr<AField> Owner;
 static bool Finished;
 // Walk all six island families and the seven later collections using
 // actual controller input before visiting the older Brassline route.
 constexpr int Rows=BrassFilterQA::Steps;
 constexpr float Gap=.205f,Delay=Gap*Rows,Limit=16.f+Delay;
 static int Views,BeforeFilter;
 if(Previous<=0||Owner.Get()!=&F){Owner=&F;Finished=false;Views=0;}
 if(Finished)return;
 const float T=F.Clock;
 const bool Gallery=FParse::Param(FCommandLine::Get(),TEXT("FluxShots"));
 auto Stop=[&](bool OK){
  Finished=true;F.TrialFail|=!OK;
  if(F.TrialFail){UE_LOG(LogTemp,Error,TEXT("BrassKit complete FAIL t=%.2f"),T);}
  else{UE_LOG(LogTemp,Display,TEXT("BrassKit complete PASS views=%d"),Views);}
  FPlatformMisc::RequestExit(false);
 };
 auto* PC=Cast<APlayerController>(F.GetController());
 if(!PC||!F.Test||!F.TrialMode||F.Practice||F.Proof.Active||F.Story||!F.P||F.TrialFail||T>Limit||
    !FParse::Param(FCommandLine::Get(),TEXT("FluxBrassKit"))||
    (Gallery&&!FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))){Stop(false);return;}
 auto& P=*F.P;
 const auto Device=FInputDeviceId::CreateFromInternalId(0);
 auto At=[&](float When){return Previous<When&&T>=When;};
 auto Key=[&](float When,FKey K){
  if(At(When)||At(When+.075f))PC->InputKey(FInputKeyEventArgs(nullptr,Device,K,At(When)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
 };
 auto Check=[&](bool OK,const TCHAR* Label){
  if(OK){UE_LOG(LogTemp,Display,TEXT("BrassKit OK %s"),Label);}
  else{
   F.TrialFail=true;
   UE_LOG(LogTemp,Error,TEXT("BrassKit FAILED %s t=%.2f equipped=%d cursor=%d highlighted=%d forge=%d menu=%d request=%d filter=%d"),
     Label,T,P.Equipped,F.Cursor,P.Owned.IsValidIndex(F.Cursor)?P.Owned[F.Cursor]:INDEX_NONE,
     F.ForgeRow,int(F.Menu),P.Requests.Pending,F.LootFilter);
  }
 };
 auto Snap=[&](const TCHAR* Name){
  if(!Gallery)return;
  if(FScreenshotRequest::IsScreenshotRequested()){Check(false,TEXT("Capture queue clear"));return;}
  FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);++Views;
 };
 auto Focus=[&](int Id){return F.Menu&&P.Owned.IsValidIndex(F.Cursor)&&P.Owned[F.Cursor]==Id;};
 const auto A=EKeys::Gamepad_FaceButton_Bottom,B=EKeys::Gamepad_FaceButton_Right;
 const auto Menu=EKeys::Gamepad_Special_Right,Y=EKeys::Gamepad_FaceButton_Top;
 const auto Right=EKeys::Gamepad_DPad_Right,Forge=EKeys::Gamepad_LeftThumbstick;
 if(At(.14f)){
  Check(BrassFilterQA::Catalog(),TEXT("1400 weapons / 168 models / 173 filters / 5 sorts"));
  if(F.TrialFail){Stop(false);return;}
  P.CampaignSeed=F.Seed=757;P.Level=2;P.Wave=2;P.Spec=1;P.Owned={0,1,336};P.Equip(336);
  F.Sector();F.Ready=true;F.Spawn=999;F.Left=20;F.Evade=40;
  F.ToastTime=0;F.BossPending=false;F.Menu=false;
  for(auto& Bot:F.Bots)Bot.Stun=99;
  Check(!P.BrassBank&&!P.BrassPaid&&P.GunCount()==1400,TEXT("New profile"));
 }
 auto Down=[&](bool Skill){
  F.AddBot(0);
  if(F.Bots.IsEmpty()){Check(false,TEXT("Spawn"));return;}
  const int Slot=F.Bots.Num()-1;
  auto& Target=F.Bots[Slot];Target.Stun=0;Target.Variant=0;
  FFluxShotCredit Round;
  Round.Multiplier(F,Target,336,!Skill,1,1500,10,P.Skills(),nullptr,Skill);
  Check(Target.DrillTag.Read(P.Equipped,F.Age)==336,TEXT("Contact stamp"));
  F.Damage(Slot,999999.f,!Skill,336);
 };
 if(At(.55f)){
  Down(true);Down(false);
  Check(P.Drill.Counts[0]==2&&!P.BrassPaid,TEXT("Two confirmed eliminations"));
 }
 Key(.86f,Menu);
 if(At(1.19f)){Check(Focus(336),TEXT("Armory"));Snap(TEXT("BrasslineDrill"));}
 Key(1.54f,B);
 if(At(1.9f)){
  Check(!F.Menu,TEXT("Unpause"));Down(true);
  Check(P.BrassBank==1&&P.BrassPaid==2&&P.BrassStatus==2,TEXT("Latched single bank"));
  F.ToastTime=0;
 }
 if(At(2.41f)){Check(!P.BrassStatus&&F.Toast.Contains(TEXT("BANKED")),TEXT("Deferred notice"));Snap(TEXT("BrasslineBank"));}
 if(At(2.81f)){
  P.Level=970;
  const int Claim=P.BrassNext(336);
  Check(Claim>336&&P.BrassDown(-1,true)==Claim&&!P.BrassBank&&P.Roll(Claim).Primary==5,TEXT("Level gate delivers exactly one rifle"));
  for(int I=336;I<400;++I)P.Owned.AddUnique(I);
  // Seed 757 can already award Fanlight on the first takedown. Keep the
  // real drop and guarantee one populated Aurora family for this menu walk.
  P.Owned.AddUnique(400);
  // Keep one entry in every added family so a spurious empty fallback
  // cannot masquerade as valid navigation through either new collection.
  int Added=0;
  for(int Id=1120;Id<BrassFilterQA::Guns;++Id){
   if(P.Gun(Id-1).Model==P.Gun(Id).Model)continue;
   P.Owned.AddUnique(Id);++Added;
  }
  Check(Added==34,TEXT("Ropewalk and Icehouse each have seventeen selectable families"));
  // Preserve incidental drops, but put the untrained sibling immediately
  // below the equipped gun in Found order for the real Up press below.
  const int Next=P.Owned.IndexOfByKey(336)+1,Sibling=P.Owned.IndexOfByKey(337);
  if(Next<=0||!P.Owned.IsValidIndex(Next)||!P.Owned.IsValidIndex(Sibling)){Stop(false);return;}
  if(Next!=Sibling)P.Owned.Swap(Next,Sibling);
  P.GunXP[336]=10*539*546;P.Rolls[336].TemperHits=359;
  P.Rolls[336].Quality=9;P.Rolls[336].ItemLevel=970;P.Rolls[336].Primary=5;
  P.Rolls[336].FirstValue=25;P.Rolls[336].Secondary=3;P.Rolls[336].SecondValue=23;
  P.Rolls[336].Refract=false;P.Alloy=888;
 }
 Key(3.12f,Menu);Key(3.42f,Forge);Key(3.73f,Y);
 if(At(4.01f)){
  Check(Focus(336)&&F.ForgeRow==0&&P.SignatureTier(336)==16&&!P.Roll(336).Refract,TEXT("No early conversion"));
  P.Rolls[336].TemperHits=360;
 }
 Key(4.32f,Y);Key(4.32f,Right);
 if(At(4.57f))Check(F.ForgeRow==0&&!P.Roll(336).Refract,TEXT("Conflicting chord blocked"));
 Key(4.82f,Y);
 if(At(5.15f)){Check(P.Offense().Refract&&P.Alloy==888&&P.Spec==1,TEXT("Ammo choice"));Snap(TEXT("BrasslineTemper"));}
 Key(5.47f,EKeys::C);
 if(At(5.7f))Check(!P.Offense().Refract&&P.Alloy==888,TEXT("Keyboard restore"));
 Key(5.99f,B);
 if(At(6.26f)){
  Check(Focus(336)&&F.ForgeRow<0&&F.LootSort==0,TEXT("Return to same row"));
  Check(P.TemperRank(336)==KilnGrowth::Ranks&&P.TemperRank(337)==0,
    TEXT("Mastered and untrained siblings in the same family"));
  F.LootFilter=14;
 }
 // A real incidental drop can populate an otherwise empty family. Require
 // its first owned row when entering, and preserve the cursor when empty.
 for(int I=0;I<Rows;++I){
  const float Tap=6.49f+Gap*I;
  if(At(Tap))BeforeFilter=F.Cursor;
  Key(Tap,Right);
  if(!At(Tap+.14f))continue;
  const int Group=BrassFilterQA::Expanded(I);
  const auto Matches=[&](int Id){return BrassFilterQA::Includes(P,Group,Id);};
  const int First=P.Owned.IndexOfByPredicate(Matches);
  const bool Valid=P.Owned.IsValidIndex(BeforeFilter);
  const int Required=First<0||(Valid&&Matches(P.Owned[BeforeFilter]))?BeforeFilter:First;
  const bool NewHouse=Group==70||Group==71||Group>=139;
  Check((!NewHouse||First>=0)&&Valid&&F.Menu&&F.LootFilter==Group&&F.LootSort==0&&F.Cursor==Required&&
    P.Equipped==336&&F.ForgeRow<0&&!F.ArmoryDesk.Active,
    *FString::Printf(TEXT("Extra filter %d preserves ownership and focus"),Group));
  if(F.TrialFail){Stop(false);return;}
  if(I+1==Rows){
   Check(Focus(1392)&&P.Owned.Last()==1392&&P.Owned[0]==0&&P.Owned[1]==1&&P.Owned[2]==336,
     TEXT("Whiteout at end of Found order, starter rows and mastered rifle intact"));
  }
 }
 // Highwater families and Temper training.
 // Empty groups must preserve the highlighted owned row, even when different
 // from the equipped gun. Returning to an empty group permits Up to restore
 // the mastered rifle. Keep both directions of the older Branded shortcut.
 enum class EMove { Next, Previous, Up, Down };
 struct FHop {int32 Group,Id;EMove Action=EMove::Next;};
 static constexpr FHop Expected[]={
  // A zero-movement menu tick clamps to the active family. Keep the real
  // Whiteout highlight until the first empty filter. Wrap to the starter
  // rows and then the mastered rifle through actual Xbox presses.
  {54,1392},{54,0,EMove::Down},{54,1,EMove::Down},{54,336,EMove::Down},
  {55,336},{56,336},{57,336},{53,336},
  {58,337},{53,337,EMove::Previous},{58,337},{48,337},{48,336,EMove::Up},
  {49,336},{50,336},{51,336},{47,336},{52,336},{47,336,EMove::Previous},{52,336},
  // Fanlight is the only Aurora gun here. Empty neighbors keep the
  // highlighted bow even though the equipped rifle remains 336.
  {40,400},{41,400},{42,400},{43,400},{44,400},{45,400},{46,400},{39,400}
 };
 for(int32 I=0;I<int32(UE_ARRAY_COUNT(Expected));++I){
  const auto& Hop=Expected[I];
  const float Tap=Delay+6.49f+Gap*I;
  Key(Tap,Hop.Action==EMove::Previous?EKeys::Gamepad_DPad_Left:Hop.Action==EMove::Up?EKeys::Gamepad_DPad_Up:
      Hop.Action==EMove::Down?EKeys::Gamepad_DPad_Down:Right);
  if(At(Tap+.14f)){
   const bool Aurora=Hop.Group==40||Hop.Group==39;
   const bool Training=Hop.Group==58;
   // As with Fanlight, the first Afterstorm receiver is an eligible early
   // drop. An owned copy survives the empty groups between its family and
   // collection rows. An Up press wraps to itself inside a one-item row.
   const bool Incidental=Hop.Group>=47&&Hop.Group<=52&&P.Owned.Contains(448);
   const bool FirstStorm=Incidental&&(Hop.Group==47||Hop.Group==48);
   const int Focused=Incidental?448:Hop.Id;
   const bool HasMatch=P.Owned.ContainsByPredicate([&](int Id){
    return Training?(Id>=184&&P.Roll(Id).TemperHits<360):BrassFilterQA::Includes(P,Hop.Group,Id);
   });
   const TCHAR* Step=Training?TEXT("Temper training skips mastered gun"):
    Aurora?TEXT("Aurora family or collection selects Fanlight"):
    Incidental?TEXT("Afterstorm honors early drop and wrap"):
    Hop.Action==EMove::Up?TEXT("Up restores 336 in empty group"):
    Hop.Action==EMove::Down?TEXT("Down navigates Found rows in empty group"):
    Hop.Group>=53?TEXT("Highwater filter and empty-group fallback"):
    Hop.Action==EMove::Previous?TEXT("Branded back to Afterstorm"):
    Hop.Group>=47?TEXT("Afterstorm filter and empty-group fallback"):TEXT("Aurora filter and empty-group fallback");
   Check(HasMatch==(Aurora||Training||FirstStorm)&&F.LootFilter==Hop.Group&&F.LootSort==0&&Focus(Focused)&&
    P.Equipped==336&&F.ForgeRow<0&&!F.ArmoryDesk.Active,
    *FString::Printf(TEXT("%s / filter %d / highlight %d"),Step,Hop.Group,Focused));
   if(F.TrialFail){Stop(false);return;}
  }
 }
 constexpr float Later=Delay+Gap*UE_ARRAY_COUNT(Expected);
 static_assert(Later+9.51f<Limit,"Filter walk must finish inside the roster timeout");
 auto Family=[&](int Group,int Id,int Model){
  return F.LootFilter==Group&&F.LootSort==0&&Focus(Id)&&P.Gun(Id).Model==Model&&
   P.Equipped==336&&F.ForgeRow<0&&!F.ArmoryDesk.Active;
 };
 Key(Later+6.52f,Right);
 if(At(Later+6.82f)){Check(Family(35,336,43),TEXT("Bobbin group"));Snap(TEXT("BrasslineBobbin"));}
 Key(Later+7.15f,Right);
 if(At(Later+7.48f)){Check(Family(36,352,44),TEXT("Ratchet group"));Snap(TEXT("BrasslineRatchet"));}
 Key(Later+7.8f,Right);
 if(At(Later+8.12f)){Check(Family(37,368,45),TEXT("Accord group"));Snap(TEXT("BrasslineAccord"));}
 Key(Later+8.44f,Right);
 if(At(Later+8.77f)){Check(Family(38,384,46),TEXT("Shrike group"));Snap(TEXT("BrasslineShrike"));}
 Key(Later+9.1f,A);
 if(At(Later+9.51f)){
  Check(!F.Menu&&P.Equipped==384&&P.Gun().Model==46&&P.Owned.Contains(400)&&
   P.BrassPaid==2&&!P.BrassBank,TEXT("Equip and keep receipt"));
  Stop(!Gallery||Views==7);
 }
}
#endif
