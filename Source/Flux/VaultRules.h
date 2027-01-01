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
  // Optional foe-only training receipt, never part of a saved gun roll.
  int Teacher=0,Subject=-1,Training=0,Steps=0,After=0,RollNo=0;
 };
 constexpr int Limit=24,Cells=174,Recent=Cells-1,Pages=4;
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
 // Keep every original opening shortcut, including Recent. The house
 // pages hold three groups of 12 and four groups of 18 cells respectively.
 constexpr int Grid[]={
  0,1,2,3,4,39,5,6,7,8,9,40,10,11,12,13,14,41,
  15,16,17,18,19,42,20,21,22,23,24,43,53,54,55,56,57,58,
  59,60,61,62,63,64,25,26,27,28,29,44,30,31,32,33,34,45,
  35,36,37,38,173,46,47,48,49,50,51,52,65,72,73,74,75,76,77,78,79,80,81,82,66,83,84,85,86,87,88,89,90,91,92,93,67,94,95,96,97,98,99,100,101,102,103,104,68,105,106,107,108,109,110,111,112,113,114,115,116,117,118,119,120,121,69,122,123,124,125,126,127,128,129,130,131,132,133,134,135,136,137,138,70,139,140,141,142,143,144,145,146,147,148,149,150,151,152,153,154,155,71,156,157,158,159,160,161,162,163,164,165,166,167,168,169,170,171,172
 };
 constexpr int Position(int I){
  for(int Index=0;Index<Cells;++Index)if(Grid[Index]==I)return Index;
  return -1;
 }
 constexpr int Page(int I){
  return I<65||I==Recent?0:I<68?1:I<70?2:I<72?3:I<105?1:I<139?2:3;
 }
 constexpr int Start(int Index){return Index==1?66:Index==2?102:Index==3?138:0;}
 constexpr int Rows(int Index){return Index?6:11;}
 constexpr int Local(int I){return Position(I)-Start(Page(I));}
 constexpr int Turn(int I,int Dir){return Grid[Start(Wrap(Page(I)+Dir,Pages))];}
 constexpr int Move(int I,int X,int Y){
  const int Pos=Local(I),Index=Page(I);
  return Grid[Start(Index)+Wrap(Pos/6+Y,Rows(Index))*6+Wrap(Pos%6+X,6)];
 }
 constexpr bool ValidGrid(){
  for(int Pos=0;Pos<Cells;++Pos){
   const int Key=Grid[Pos];
   if(Key<0||Key>=Cells||Position(Key)!=Pos||Local(Key)<0||Local(Key)>=6*Rows(Page(Key)))return false;
  }
  return true;
 }
 static_assert(sizeof(Grid)/sizeof(*Grid)==Cells&&ValidGrid());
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
