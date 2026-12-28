#pragma once

// A ticket fixes the order of enemy pushes, lane signals, and the runner.
// Re-entering a damaged defense never changes the pressure roll.
namespace RedoubtWave
{
 constexpr unsigned Shuffle(unsigned V){
  V^=V>>16;V*=0x7feb352du;V^=V>>15;V*=0x846ca68bu;return V^(V>>16);
 }
 enum ERole:int {Pressure,Charge,Breaker,Carrier,Commander};
 struct FUnit{
  int Job=Pressure,Gate=0,Actor=0,Anchor=0;
  bool Running()const{return Job==Carrier;}
  bool Breach()const{return Job==Breaker||Job==Charge||Running();}
 };
 struct FLine{
  unsigned Key=0;
  int Wave=0,Area=0,Total=0,Doors=0,Lanes=0,Bonus=-1,First=0,Side=0,Guard=-1;
  bool Warden()const{return Wave>0&&Wave%6==0;}
  // Hardware can engage up to three targets at once. Keep ranged fire on
  // the player within the normal pressure budget, even in the final cycle.
  int Live()const{return 5+(Wave>=3)+(Wave>=9)+(Wave>=15);}
  float Delay(int Index)const{
   if(Index<0)return 2.4f;
   return (Index+1)%4==0?2.06f:1.24f-.026f*Wave;
  }
  int Lane(int Index)const{
   if(Index==Guard&&Warden())return Area==0?0:Area==1?3:2;
   const int Order=Index%Doors;
   return (First+(Order==1?Side:Order==2?2:Order==3?4-Side:0))%4;
  }
  void Plan(int Seed,int Ticket,int Place,int Round){
   Wave=Round;Area=Place;
   Key=Shuffle(unsigned(Seed)^unsigned(Ticket)*29323u^unsigned(Place+1)*90053u^unsigned(Wave)*1973u);
   First=int(Key>>5)%4;Side=(Key&2u)?1:3;
   Doors=1+(Wave>1)+(Wave>5)+(Wave>12);
   Total=6+(Wave+1)/2+int(Shuffle(Key+7)%3u)+int(Warden());
   Guard=Warden()?Total/2:-1;
   // A single runner can come through a side gate. Its arrival is
   // predictable from the preview, its lane varies between contracts.
   Bonus=Wave%3==2||Wave%6==0?2+int(Shuffle(Key+53)%3u):-1;
   if(Bonus>=0&&Bonus==Guard)Bonus=1;
   Lanes=0;
   for(int I=0;I<Total;++I)Lanes|=1<<Lane(I);
  }
  FUnit Pick(int I)const{
   const unsigned Draw=Shuffle(Key+unsigned(I+1)*8353u);
   const int K=Lane(I);
   if(I==Guard){
    constexpr int Roster[][3]={{5,23,26},{6,13,25},{12,11,24}};
    return {Commander,K,Roster[Area][Wave/6-1],0};
   }
   if(I==Bonus)return {Carrier,K,9,2};
   // A pair of disruptors with a ranged escort in each initial push.
   if(I%4==0||I%4==2){
    const bool Heavy=(Wave>=3&&(I%4==2||Wave>=12)&&(Draw&3u)!=0);
    return {Heavy?Breaker:Charge,K,Heavy?2:1,int((Draw>>8)&1u)};
   }
   constexpr int Watch[3][7]={{0,4,7,17,3,19,27},{8,0,9,10,4,16,28},{7,3,17,18,15,20,29}};
   const int Choice=I==1&&Wave==1?0:int((Draw>>7)%unsigned(Wave<3?4:Wave<5?6:7));
   return {Pressure,K,Watch[Area][Choice],Wave>3&&I%4==3&&((Draw>>10)&1u)?2:int((Draw>>12)&1u)};
  }
 };
 constexpr int Punch(int Job,int Wave){return (Job==Breaker?13:Job==Carrier?8:7)+Wave/5;}
 constexpr float Channel(int Job){return Job==Breaker?2.45f:Job==Carrier?1.8f:2.12f;}
 constexpr float Speed(int Job,int Wave){return (Job==Breaker?236.f:Job==Carrier?452.f:323.f)+Wave*4.f;}
 constexpr float Range(int Job){return Job==Breaker?1050.f:Job==Carrier?420.f:515.f;}
 constexpr float FirePeriod(int Tier){return Tier==1?.67f:Tier==2?.51f:.39f;}
 constexpr int ClampCore(int HP,int Hit){return HP>Hit?HP-Hit:0;}
 constexpr int Severity(int Job){return Job==Carrier?3:Job==Charge?2:Job==Breaker?1:0;}
 struct FDrive{
  int Role=Pressure,Door=-1;
  float Active=0,Locked=0,Recovery=0,Light=0,Idle=0;
  bool Decoy=false,Past=false;
  bool Heading()const{return Role==Charge||Role==Breaker||Role==Carrier;}
  void Interrupt(float Gap){Active=Locked=0;Recovery=Gap;Decoy=false;}
  // Expose the core attack to control spells and burst damage. Starting
  // the windup again needs its own windup after a successful interrupt.
  bool Broken(float HP,float Total,float Stun)const{
   return Active>0&&(Stun>0||Locked-HP>=Total*(Role==Breaker?.22f:.17f));
  }
 };
}
