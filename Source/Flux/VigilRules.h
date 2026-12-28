#pragma once
// Only the four cleared rooms contribute score. Farmed kills, gear score,
// extra casts, reloads and retries never multiply an objective.
namespace ZenithRun
{
 constexpr int Rooms=4,Limit=2147483647;
 constexpr int Clamp(int V,int A,int B){return V<A?A:V>B?B:V;}
 constexpr bool Valid(int V){return V>=0&&V<3;}
 constexpr bool Chamber(int V){return V>=0&&V<Rooms;}
 constexpr int Count(int V){return (V&1)+((V>>1)&1)+((V>>2)&1)+((V>>3)&1);}
 constexpr int Hall(int W){return W>0?(W-1)/4+1:0;}
 constexpr int Room(int W){return W>0?(W-1)%4:-1;}
 constexpr int Prior(int W){return W>0?(1<<Room(W))-1:0;}
 constexpr int Type(int Rule){return Rule==0?2:Rule==1?9:Rule==2?19:-1;}
 constexpr int Role(int Seed,int H,int I){
  if(H<=0||!Valid(I))return -1;
  const int D=(unsigned(Seed)^unsigned((H-1)/3))&1u?1:2;
  // Reverse the rotation every chapter without putting the same role on
  // both sides of a junction. Six orders, all three roles in every keep.
  const int K=(int(unsigned(Seed)%3u)+D*((H-1)%3))%3;
  return (K+D*I)%3;
 }
 constexpr bool Counter(int Kind,bool Critical,float Distance,bool Spell){
  if(!(Distance>=0.f))return false;
  if(Spell)return Kind==2&&Distance<=3200.f;
  return (Kind==0&&Distance<=1000.f)||(Kind==1&&Critical);
 }
 constexpr bool Unlocked(int Wins,int H,int Tier){
  return Valid(Tier)&&H>0&&(Tier<2||Wins>0||H>=4);
 }
 constexpr int Tier(int Score){return Score>=940?4:Score>=755?3:Score>=610?2:Score>=485?1:0;}
 constexpr int XP(int Score){return 120+100*Tier(Score);}
 constexpr int Alloy(int Score){return 26+17*Tier(Score);}
 constexpr int Study(int Score){return 60+50*Tier(Score);}
 constexpr int MinGrade(int Level,int Score){
  const int Cap=Level>=900?11:Level>=700?10:Level>=500?9:Level>=300?8:Level>=180?7:Level>=90?6:Level>=60?5:4;
  const int Basis=Cap-2+int(Tier(Score)>=2)+int(Tier(Score)>=3);
  return Clamp(Basis,3,Cap);
 }
 template<class S> constexpr bool Live(const S& V,int W){
  return W>0&&V.Hall==Hall(W)&&V.Hall>V.Paid&&V.Threat>=1&&V.Threat<=2&&Valid(V.Aid)&&
   V.Cleared==Prior(W)&&V.Counters>=0&&(V.Counters&V.Cleared)==V.Counters&&V.Seals>=0&&
   (V.Seals&V.Cleared)==V.Seals&&V.Lost>=0&&(V.Lost&((1<<(Room(W)+1))-1))==V.Lost&&
   Unlocked(V.Wins,V.Hall,V.Threat);
 }
 template<class S> constexpr void Off(S& V){
  V.Hall=V.Threat=V.Aid=V.Cleared=V.Counters=V.Seals=V.Lost=0;
 }
 template<class S> constexpr void Repair(S& V,int W,bool Signed){
  const int History=Hall(W);
  V.Paid=Clamp(V.Paid,0,History);
  V.Wins=Clamp(V.Wins,0,V.Paid);
  V.Crowns=Clamp(V.Crowns,0,V.Wins);
  V.Best=V.Wins?Clamp(V.Best,0,800):0;
  V.Peak=V.Wins?Clamp(V.Peak,0,1000):0;
  if(!Signed||!Live(V,W))Off(V);
 }
 template<class S> constexpr bool Begin(S& V,int W,bool Signed,int Threat,int Aid){
  if(!Signed||V.Hall||W<=0||Room(W)||V.Paid>=Hall(W)||Threat<=0||!Valid(Aid)||
     !Unlocked(V.Wins,Hall(W),Threat))return false;
  Off(V);V.Hall=Hall(W);V.Threat=Threat;V.Aid=Aid;
  return true;
 }
 template<class S> constexpr int Score(const S& V){
  const int RoomsCleared=Count(V.Cleared);
  const int Extra=V.Threat==2?50:0;
  return RoomsCleared*(100+Extra)+Count(V.Counters&V.Cleared)*50+Count(V.Seals&V.Cleared)*25+
   (RoomsCleared-Count(V.Cleared&V.Lost))*25;
 }
 template<class S> constexpr void Fall(S& V,int W){
  if(Live(V,W))V.Lost|=1<<Room(W);
 }
 template<class S> constexpr int Bank(S& V,int W,bool Seal,bool Countered,bool Signed,bool Paid){
  if(!Signed||!Live(V,W)||Paid!=(Room(W)==3))return -1;
  const int Bit=1<<Room(W);
  V.Cleared|=Bit;
  if(Seal)V.Seals|=Bit;
  if(Countered)V.Counters|=Bit;
  const int Points=Score(V);
  if(Paid){
   V.Paid=V.Hall;
   if(V.Wins<Limit)++V.Wins;
   int& Best=V.Threat==1?V.Best:V.Peak;
   if(Points>Best)Best=Points;
   if(Points==1000&&V.Crowns<Limit)++V.Crowns;
   Off(V);
  }
  return Points;
 }

 // Advancing a challenge is optional. The captain can always take damage.
 // Interrupting once disables the pulsing field for the rest of that life.
 struct FPlate
 {
  float Remain=0,Timer=0;
  bool Cracked=false;
  void Start(int Threat){Cracked=false;Remain=0;Timer=Threat==2?4.2f:6.4f;}
  bool Strike(bool Matched){
   if(!Matched||Cracked)return false;
   Cracked=true;Remain=3.6f;Timer=0;return true;
  }
  float Scale(int Threat)const{return Remain>0?1.42f:Cracked?1.f:Threat==2?.65f:.78f;}
  bool Step(float Dt,int Threat,bool Sight){
   if(!(Dt>0.f))return false;
   const float Time=Dt>.1f?.1f:Dt;
   if(Remain>0){Remain-=Time;if(Remain<0)Remain=0;return false;}
   if(Cracked||!Sight)return false;
   Timer-=Time;
   if(Timer>.00001f)return false;
   Timer=Threat==2?6.f:8.5f;
   return true;
  }
 };
}
