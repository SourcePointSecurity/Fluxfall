#include "SectorReport.h"
#include "Field.h"
#include "EdgeFight.h"
#include "WaymarkRules.h"
#include "GameFramework/PlayerController.h"

namespace FluxTally
{
 using Rec=FSectorReport::FRecord;
 using Line=FSectorReport::FLine;
 const FLinearColor Sea(.17f,.92f,.80f),Gold(1,.641f,.196f),Ice(.31f,.74f,1.f),Lilac(.76f,.56f,1.f),Pale(.87f,.95f,1.f);
 static TArray<Rec> Sample(const UFluxSave& P){
  TArray<Rec> Set;
  Set.Reserve(P.GunCount()+FluxAttire::Count+EdgeLaw::Count+EdgeLaw::Families+P.SchoolCount);
  // Item type is part of the key. Guns are append-only, never indexed using
  // their position in the player's current sort order.
  const int Guns=P.GunCount();
  Set.SetNum(Guns);
  for(const int Id:P.Owned)if(Id>=0&&Id<Guns&&P.GunXP.IsValidIndex(Id)&&P.Rolls.IsValidIndex(Id)){
   const auto& R=P.Rolls[Id];
   Set[Id]=Rec{Id,P.Rarity(Id),P.GunXP[Id],P.GunLevel(Id),R.FirstValue,R.SecondValue,1};
  }
  for(int Id=0;Id<FluxAttire::Count;++Id){
   const int XP=P.Attire.Experience(Id),Grade=P.Attire.Tier(Id);
   Set.Add(Rec{Id,Grade,XP,FluxAttire::Level(XP),0,0,int(Grade>=0)});
  }
  for(int Id=0;Id<EdgeLaw::Count;++Id)Set.Add(Rec{Id,EdgeLaw::Grade(Id),0,0,0,0,P.Edges.Copies(Id)});
  for(int Id=0;Id<EdgeLaw::Families;++Id){
   const int XP=P.Edges.Marks(Id);
   Set.Add(Rec{Id,0,XP,EdgeLaw::Points(XP)});
  }
  for(int Id=0;Id<P.SchoolCount;++Id){
   const int XP=P.SpellCareerXP(Id);
   Set.Add(Rec{Id,P.TomeGrade(Id),XP,P.SpellMK(Id),0,0,P.TomeRank(Id)});
  }
  return Set;
 }
 static FString Change(int Old,int Now,const TCHAR* Unit){
  return Now==Old?FString::Printf(TEXT("%s %d"),Unit,Now):
    FString::Printf(TEXT("%s %d  >  %d"),Unit,Old,Now);
 }
 static FString Tome(int Grade){
  return Grade==3?TEXT("Legendary"):Grade==2?TEXT("Epic"):Grade==1?TEXT("Rare"):TEXT("Common");
 }
 static int Delta(int Was,int Now){return FMath::Max(Now-Was,0);}
 static bool Route(const AField& F){
  return F.P&&!F.Practice&&!F.Proof.Active&&!F.Vigil.Active&&!F.Redoubt.Active()&&!F.Passage.Active()&&
    !F.Opera.Active()&&!F.Estuary.Active()&&!F.Lantern.Active()&&!F.Dungeon.Active()&&!F.Summit.Active()&&
    !F.Aviary.Active();
 }
}

void FSectorReport::Begin(const AField& F)
{
 *this=FSectorReport{};
 if(!F.P||!FluxTally::Route(F))return;
 const auto& P=*F.P;
 Room=P.Wave;StartLevel=P.Level;StartKills=P.Kills;StartXP=P.XP;StartAlloy=P.Alloy;
 StartRank=BrassIsles::Rank(P.Isles.Captures);
 Before=FluxTally::Sample(P);
 for(int Id=0;Id<FluxClasses::Count;++Id)Classes.Add(P.Vocation.XP(Id));
}

void FSectorReport::Compare(const UFluxSave& P)
{
 using namespace FluxTally;
 TotalXP=0;New=Upgrades=0;
 Lists[Study].Reset();Lists[Finds].Reset();
 // The level curves are piecewise constant from level 459. Sum only the
 // bounded prefix, even for a very old profile with an extreme level.
 int64 Credit=int64(P.XP)-StartXP;
 for(int L=FMath::Max(1,StartLevel);L<FMath::Min(459,P.Level);++L)Credit+=FluxWaymark::Cost(L);
 Credit+=int64(Delta(FMath::Max(459,StartLevel),P.Level))*FluxWaymark::Cost(459);
 TotalXP=int(FMath::Clamp<int64>(Credit,0,MAX_int32));
 auto Learn=[&](FString Type,FString Name,FString Unit,int XP,int Rank,int Now,FLinearColor Ink,int Gun=-1){
  if(!XP&&Now<=Rank)return;
  const bool Gained=Now>Rank;
  Lists[Study].Add(Line{MoveTemp(Type),MoveTemp(Name),FString::Printf(TEXT("+%d XP"),XP),
   Change(Rank,Now,*Unit),Gained?Gold:Ink,Gun,(Gained?10000000:0)+FMath::Min(9999999,XP)});
 };
 for(int Id=0;Id<Classes.Num();++Id){
  const int XP=P.Vocation.XP(Id),Earned=Delta(Classes[Id],XP);
  if(Earned>0)Learn(TEXT("CLASS"),ANSI_TO_TCHAR(FluxClasses::Roster[Id].Name),TEXT("Rank"),Earned,FluxMastery::Rank(Classes[Id]),FluxMastery::Rank(XP),Sea);
 }
 const auto Current=Sample(P);
 if(Current.Num()!=Before.Num())return;
 PinnedGoal.Reset();
 const int Mark=P.Isles.Pin;
 if(P.JourneyId==1&&Mark>=0&&Mark<P.GunCount()&&Before.IsValidIndex(Mark)){
  const auto& Weapon=P.Gun(Mark);
  const auto& Was=Before[Mark];
  const auto& Here=Current[Mark];
  if(Here.Count&&!Was.Count)
   PinnedGoal=FString::Printf(TEXT("Found %s   /   %s   /   MK %d"),Weapon.Name,P.RarityName(Mark),Here.Rank);
  else if(Here.Count&&Here.Rank>Was.Rank)
   PinnedGoal=FString::Printf(TEXT("%s   /   MK %d to %d"),Weapon.Name,Was.Rank,Here.Rank);
  else if(!Here.Count&&StartLevel<Weapon.Unlock&&P.CanFind(Mark))
   PinnedGoal=FString::Printf(TEXT("%s is ready to hunt on your next contract."),Weapon.Name);
 }
 const int Plates=P.GunCount(),Blades=Plates+FluxAttire::Count,Forms=Blades+EdgeLaw::Count,Magic=Forms+EdgeLaw::Families;
 for(int I=0;I<Before.Num();++I){
  const Rec& Old=Before[I];const Rec& Now=Current[I];
  const int Id=Now.Id,Gain=Delta(Old.XP,Now.XP);
  const bool Gun=I<Plates,Armor=!Gun&&I<Blades,Edge=I>=Blades&&I<Forms,Spell=I>=Magic;
  const bool Extra=Now.Count>Old.Count;
  const bool Improved=Now.Count>0&&(Now.Grade>Old.Grade||Now.A>Old.A||Now.B>Old.B);
  if(!Extra&&!Improved&&!Gain&&Now.Rank<=Old.Rank)continue;
  if(Gun&&!Now.Count)continue;
  if(I>=Forms&&I<Magic){
   Learn(TEXT("MELEE"),EdgeText::Family(Id),TEXT("Points"),Gain,Old.Rank,Now.Rank,Gold);
   continue;
  }
  const FString Name=BrassIsles::ItemName(P,Gun?BrassIsles::Gun:Armor?BrassIsles::Coat:Edge?BrassIsles::Steel:BrassIsles::Book,Id);
  const FString Kind=Gun?TEXT("GUN"):Armor?TEXT("ARMOR"):Edge?TEXT("MELEE"):TEXT("SPELL");
  const FLinearColor Ink=Gun?P.LootColor(Id):Armor?Ice:Edge?Gold:Lilac;
  if(Gain||Now.Rank>Old.Rank)Learn(Kind,Name,Armor?TEXT("Level"):TEXT("MK"),Gain,FMath::Max(Old.Rank,1),Now.Rank,Ink,Gun?Id:-1);
  if(!Extra&&!Improved)continue;
  const bool First=Old.Count==0&&Now.Count>0;
  if(First)++New;else ++Upgrades;
  FString Grade=Gun?FString(P.RarityName(Id)):Spell?Tome(Now.Grade):Armor?
    FString(ANSI_TO_TCHAR(FluxAttire::Grade[FMath::Clamp(Now.Grade,0,FluxAttire::Tiers-1)])):
    FString::Printf(TEXT("Tier %d"),Now.Grade+1);
  FString Detail;
  if(Gun)Detail=P.AffixText(Id,false)+TEXT("   /   ")+P.AffixText(Id,true);
  else if(Armor)Detail=FString::Printf(TEXT("Level %d   /   %d skill points"),Now.Rank,FluxAttire::Limit(Now.XP));
  else if(Edge)Detail=FString::Printf(TEXT("%d / 11 copies"),Now.Count);
  else Detail=FString::Printf(TEXT("Tome %d   /   MK %d"),Now.Count,Now.Rank);
  Lists[Finds].Add(Line{FString(First?TEXT("NEW "):TEXT("+ "))+(Spell?FString(TEXT("TOME")):Kind),Name,Grade,Detail,Ink,Gun?Id:-1,(First?100:0)+Now.Grade});
 }
 for(const int I:{Finds,Study})Lists[I].StableSort([](const FLine& A,const FLine& B){return A.Order>B.Order;});
}

bool FSectorReport::Visible(const AField& F)const
{
 return Ready&&F.Clear&&F.Wait>0&&!F.Dead&&F.Ready&&!F.Menu&&FluxTally::Route(F);
}

void FSectorReport::Finish(AField& F)
{
 if(Ready||!Room||!F.Clear||F.Dead||F.Wait<=0||!FluxTally::Route(F))return;
 // A resupply never opens this sheet. Swarm keeps its ordinary automatic
 // timer until the player deliberately asks to review a completed district.
 if(FSwarmRun::Active(F)&&(!F.Swarm.Clock.Done||!F.Swarm.Clock.Finale||F.Swarm.District!=Room))return;
 Compare(*F.P);
 Before.Empty();Classes.Empty();
 Collect(F);
 Duration=F.Wait;
 Tab=Summary;Row=0;Ready=true;
}

bool FSectorReport::Input(AField& F,APlayerController& PC,float Dt)
{
 if(!Visible(F))return false;
#if !UE_BUILD_SHIPPING
 if(F.Automation||(F.Test&&!F.TrialMode))return false;
#endif
 Delay+=Dt;
 // A final jump, reload, cast or mouse attack on the killing frame must not
 // dismiss the page, halt the timer or edit a favorite. Require a new edge.
 auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
 if(!Released){
  if(Delay<.16f)return false;
  for(const FKey& K:{EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_FaceButton_Left,
     EKeys::Gamepad_FaceButton_Right,EKeys::Enter,EKeys::Escape,EKeys::V,EKeys::F})
    if(PC.IsInputKeyDown(K))return false;
  Released=true;
  return false;
 }
 const auto& M=F.Pointer;
 if(Tap(EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||M.Hit(964,600,213,49)){
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);
  Reading=false;F.Wait=0;F.Sector();return true;
 }
 int Click=-1;
 for(int J=0;J<Pages;++J)if(M.Hit(421+J*252,164,245,42))Click=J;
 const int Step=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E)||Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-
  int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const bool Toggle=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::V)||M.Hit(100,600,298,49);
 if(!Reading){
  if(!Toggle&&Click<0&&!Step)return false;
  Reading=true;Row=0;
  if(Click>=0)Tab=Click;
  else if(Step)Tab=(Tab+Pages+Step)%Pages;
  else Tab=!Lists[Finds].IsEmpty()?Finds:!Lists[Study].IsEmpty()?Study:Summary;
  F.Quick.Fence(F,PC);
  return true;
 }
 if(Toggle){
  Reading=false;Row=0;Tab=Summary;F.Wait=FMath::Max(1.35f,F.Wait);
  F.Quick.Fence(F,PC);F.PadFeel.Exit(F,PC);return true;
 }
 if(Click>=0||Step){Tab=Click>=0?Click:(Tab+Pages+Step)%Pages;Row=0;return true;}
 const auto& Lines=Lists[Tab];const int Size=Lines.Num();
 if(Size==0)return true;
 const int Scroll=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown)||M.Hit(1104,517,65,42))-
  int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp)||M.Hit(1031,517,65,42));
 if(Scroll){Row=(Row+Size+Scroll)%Size;return true;}
 const int Page=int(Tap(EKeys::Gamepad_RightTrigger,EKeys::PageDown))-int(Tap(EKeys::Gamepad_LeftTrigger,EKeys::PageUp));
 if(Page){Row=FMath::Clamp(Row+Page*Rows,0,Size-1);return true;}
 for(int J=0;J<Rows;++J){
  const int Index=(Row/Rows)*Rows+J;
  if(Index<Size&&M.Hit(421,216+J*49,749,47)){Row=Index;return true;}
 }
 if(Lines.IsValidIndex(Row)&&(Tap(EKeys::Gamepad_FaceButton_Left,EKeys::F)||M.Hit(421,600,263,49))){
  const int Id=Lines[Row].Gun;
  if(Id>=0&&F.P->Rolls.IsValidIndex(Id)&&F.P->Owned.Contains(Id)&&!F.P->ReadOnly()){
   auto& R=F.P->Rolls[Id];R.Favorite=!R.Favorite;F.Store();
  }
 }
 return true;
}
