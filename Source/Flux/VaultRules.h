#pragma once
// Session-only information. Owned IDs and Rolls remain authoritative.
namespace VaultTrail
{
 enum class ESource:int { Normal,Elite,Foe,Warden,Cache,Sector,Chapter,Relay,Hunt,Hold,Case,Dungeon,Drill,Keep,Summit,Rank,Lighthouse,Estuary,Theatre,Passage,Redoubt,Confluence,MoonCourt,Suncrest,Furnaceback,Rayvolt,Masks,Sliprace };
 struct FEntry
 {
  int Id=-1,Sector=0;
  ESource Source=ESource::Normal;
  bool Fresh=false,Ordered=false;
  int Grade=0,NewGrade=0,A=0,B=0,NextA=0,NextB=0,Primary=0,Secondary=0;
  int XP=0,Alloy=0,Sparks=0;
 };
 constexpr int Limit=24,Cells=54,Recent=53;
 struct FHistory
 {
  int Count=0,Head=0;
  FEntry Items[Limit]{};
  void Push(FEntry Value)
  {
   if(Value.Id<0)return;
   Head=(Head+Limit-1)%Limit;
   Items[Head]=Value;
   if(Count<Limit)++Count;
  }
  const FEntry* At(int Index)const
  {
   return Index>=0&&Index<Count?&Items[(Head+Index)%Limit]:nullptr;
  }
 };
 constexpr int Wrap(int Value,int Size){return Size>0?((Value%Size)+Size)%Size:0;}
 // Preserve all 48 original positions, including Recent. The new row is last.
 constexpr int Position(int I){
  return I==Recent?46:I>=47?I+1:I>=39?(I-39)*6+5:I/5*6+I%5;
 }
 constexpr int Move(int I,int X,int Y){
  const int Pos=Position(I);
  const int Col=Wrap(Pos%6+X,6),Row=Wrap(Pos/6+Y,9);
  if(Row==8)return 47+Col;
  return Col==5?39+Row:Col==4&&Row==7?Recent:5*Row+Col;
 }
 struct FGesture
 {
  int Sign=0,Original=0,Cursor=0;
  float Elapsed=0;
  void Start(int DX,int Prior,int Row){Sign=DX;Original=Prior;Cursor=Row;Elapsed=0;}
  bool Step(bool Left,bool Right,float Dt)
  {
   if(!Sign||Left==Right||Left!=(Sign<0)){Sign=0;return false;}
   if(Dt>0)Elapsed+=Dt>.06f?.06f:Dt;
   if(Elapsed<.44f)return false;
   Sign=0;return true;
  }
 };
}
