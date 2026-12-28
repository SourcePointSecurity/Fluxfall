#pragma once

// The public IDs of the six original cores are part of save data.
// Source is the combat type ID, independent of shuffled campaign order.
namespace FluxRelic
{
 enum : int { Empty=0,Aegis,Storm,Phase,Echo,Phoenix,Blood,Furnace,Wing,Hammer,Glass,Corona,Shell,Wheel,Chime,Amber,
              Count=15,Slots=Count+1,LastLegacy=6,Cap=6 };
 constexpr int Sources[Slots]={-1,24,26,22,11,12,21,5,6,13,14,23,25,30,31,32};
 constexpr int Goal[Cap+1]={0,1,2,4,7,12,20};
 constexpr int Copies=Goal[Cap];
 constexpr bool Valid(int Id){return Id>0&&Id<=Count;}
 constexpr int Source(int Id){return Valid(Id)?Sources[Id]:-1;}
 constexpr int Core(int Type){
  for(int Id=1;Id<=Count;++Id)if(Source(Id)==Type)return Id;
  return 0;
 }
 constexpr bool ValidRoster(){
  for(int Id=1;Id<=Count;++Id)if(Core(Source(Id))!=Id)return false;
  return true;
 }
 static_assert(ValidRoster());
 constexpr int Clean(int V){return V<0?0:V>Copies?Copies:V;}
 constexpr int Floor(int Id,int Wardens){return Id>0&&Id<=LastLegacy&&Wardens>=Id?1:0;}
 constexpr int Rank(int V){
  int R=0;
  while(R<Cap&&V>=Goal[R+1])++R;
  return R;
 }
 constexpr int Advance(int Id,int Direction){
  const int I=Valid(Id)?Id:1;
  return 1+(I-1+(Direction<0?-1:Direction>0?1:0)+Count)%Count;
 }
 constexpr int Page(int Id,int Step=1){return 1+((Valid(Id)?Id:1)-1+(Step<0?-5:5)+Count)%Count;}
 constexpr int Bonus(int R){return R<=1?0:R>Cap?Cap-1:R-1;}
 // Migrating pre-collection accounts have already fought the earlier roster.
 // Award one previously existing style per additional warden after the first
 // six. Never award Carillon retroactively or repeat on subsequent loads.
 constexpr int Catchup(int Wardens){return Wardens<7?0:Wardens>13?7:Wardens-6;}
 struct FClaim
 {
  int Primary=0,OldRank=0,RankNow=0,SourceCount=0;
  int BonusId=0,BonusRank=0,Redirect=0,SecondRedirect=0,Overflow=0;
  bool Directed=false,NewBonus=false;
  bool Accepted()const{return Valid(Primary);}
 };
 struct FBook
 {
  int Stock[Slots]={};
  int Wardens=0,Focus=0,PhaseIndex=0,Last=0;
  int Value(int Id)const{return Valid(Id)?Clean(Clean(Stock[Id])+Floor(Id,Wardens)):0;}
  int Pick(int Start)const{
   int Best=0;
   for(int K=0;K<Count;++K){
    const int Next=1+(Start-1+K)%Count;
    if(Value(Next)>=Copies)continue;
    if(!Best||Value(Next)<Value(Best))Best=Next;
   }
   return Best;
  }
  FClaim Pay(int Type,int Wave,bool Warden,bool Practice,int EarlierElite)
  {
   const int Id=Core(Type);
   if(!Id||Practice||Wave<=0||Wave<=Last||Wave<=EarlierElite)return {};
   FClaim G;G.Primary=Id;G.OldRank=Rank(Value(Id));Last=Wave;
   const int RedirectFrom=Advance(Id,1);
   for(int N=0;N<(Warden?2:1);++N){
    if(Value(Id)<Copies){++Stock[Id];++G.SourceCount;}
    else if(const int Destination=Pick(RedirectFrom)){
     ++Stock[Destination];
     if(G.Redirect)G.SecondRedirect=Destination;
     else G.Redirect=Destination;
    }else ++G.Overflow;
   }
   G.RankNow=Rank(Value(Id));
   PhaseIndex=PhaseIndex>=3?0:PhaseIndex+1;
   if(PhaseIndex==0){
    G.Directed=Valid(Focus)&&Value(Focus)<Copies;
    G.BonusId=G.Directed?Focus:Pick(RedirectFrom);
    if(G.BonusId){
     G.NewBonus=Value(G.BonusId)==0;
     ++Stock[G.BonusId];G.BonusRank=Rank(Value(G.BonusId));
    }else ++G.Overflow;
   }
   if(Value(Focus)>=Copies)Focus=0;
   return G;
  }
 };
 // A display value is also the authoritative gameplay value. R1 matches
 // the original six effects. Tuning never modifies the permanent base stats.
 struct FLaw
 {
  int Id=0,Grade=0;
  float Amount=0,Span=0,Recovery=0;
  int Extra=0;
 };
 constexpr FLaw Rule(int Id,int R)
 {
  if(!Valid(Id)||R<=0)return {};
  const int B=Bonus(R);
  switch(Id){
   case Aegis:return {Id,B+1,.02f*B,0,0,40};
   case Storm:return {Id,B+1,.55f+.04f*B,0,0,4};
   case Phase:return {Id,B+1,.46f+.05f*B,1.7f,0};
   case Echo:return {Id,B+1,.80f+.06f*B,1,0};
   case Phoenix:return {Id,B+1,.50f+.03f*B,1.2f,0};
   case Blood:return {Id,B+1,.05f+.002f*B,.6f+.06f*B,0};
   case Furnace:return {Id,B+1,1+.15f*B,1.65f,1.6f,4};
   case Wing:return {Id,B+1,1.2f+.10f*B,0,2.5f,8+2*B};
   case Hammer:return {Id,B+1,.24f+.03f*B,2.5f,5,50};
   case Glass:return {Id,B+1,1.25f+.25f*B,4,3,3};
   case Corona:return {Id,B+1,.15f+.025f*B,4,6,6};
   case Shell:return {Id,B+1,6.f+.5f*B,.75f+.1f*B,8};
   case Wheel:return {Id,B+1,3.5f+.3f*B,3,7,3};
   case Chime:return {Id,B+1,.30f+.04f*B,3,6,4+B};
   case Amber:return {Id,B+1,9.f+B,.5f+.06f*B,8};
   default:return {};
  }
 }
 constexpr float Beat=1.5f;
 // One armament, one shared lock. Menu transitions clear pending actives,
 // while the cooldown keeps its original combat timestamp.
 struct FClock
 {
  int Seal=1,Stack=0,School=-1,OwnerGun=-1,Remaining=0;
  float Ready=0,Until=0,Last=-100,NextBeat=0,Boost=0;
  bool Primed=false;
  void Switch(){
   Seal=Seal==2147483647?1:Seal+1;Stack=Remaining=0;School=OwnerGun=-1;
   Until=NextBeat=Boost=0;Last=-100;Primed=false;
  }
  float Scale(int Id,int Gun,float T)const{
   if(T>=Until||Boost<=0)return 1;
   return (Id==Hammer&&Gun==OwnerGun)||Id==Corona?1+Boost:1;
  }
  bool Reload(FLaw Law,float T,int Id,int Refilled,int Mag)
  {
   if(Law.Id!=Hammer||Id<0||T<Ready||Mag<=0||Refilled<=0||Refilled>Mag||Refilled<Mag/2+Mag%2)return false;
   Until=T+Law.Span;Ready=T+Law.Recovery;OwnerGun=Id;Boost=Law.Amount;return true;
  }
  bool Cast(FLaw Law,float T,int Id)
  {
   if(Id<0||Id>=4)return false;
   if(Law.Id==Corona){
    const bool Pay=T>=Ready&&School>=0&&School!=Id&&T-Last<=Law.Extra;
    Last=T;School=Id;
    if(!Pay)return false;
    Until=T+Law.Span;Ready=T+Law.Recovery;Boost=Law.Amount;School=-1;return true;
   }
   if(Law.Id!=Chime||T<Ready||(Primed&&T<=Until))return false;
   Last=T;Until=T+Law.Span;School=Id;Primed=true;return true;
  }
  bool Strike(FLaw Law,float T,float Sent,int CastSeal,bool Critical,bool& Used)
  {
   if(Used||CastSeal!=Seal||T<Ready||Sent>T)return false;
   if(Law.Id==Chime){
    if(!Primed||Sent<Last||T<Last+Beat||T>Until)return false;
    Primed=false;Used=true;Ready=T+Law.Recovery;return true;
   }
   if(Law.Id!=Furnace&&(Law.Id!=Glass||!Critical))return false;
   Used=true;
   if(T-Last>Law.Span)Stack=0;
   Last=T;
   if(++Stack<Law.Extra)return false;
   Stack=0;Ready=T+Law.Recovery;return true;
  }
  bool Orbit(FLaw Law,float T){
   if(Law.Id!=Wheel||T<Ready)return false;
   Until=T+Law.Span;Ready=T+Law.Recovery;Remaining=Law.Extra;NextBeat=T+.5f;
   return true;
  }
  bool Pulse(float T){
   if(Remaining<=0||T<NextBeat||T>Until)return false;
   NextBeat+=1;--Remaining;return true;
  }
 };
}
