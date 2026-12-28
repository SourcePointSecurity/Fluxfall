#pragma once

namespace BossPact
{
// The old district factor lives in Field. This curve is an independent lift
// for the main boss, applied once before challenge tier and never on a retry
// within the same spawn. Existing side dungeons keep their bespoke curves.
constexpr int Clamp(int V,int A,int B){return V<A?A:V>B?B:V;}
constexpr float Extra(int Wave,bool Warden)
{
 const int D=Clamp(Wave,1,24);
 return Warden?1.30f+.0175f*D:D==1?1.18f:D==2?1.34f:
     1.44f+.043f*Clamp(D-3,0,8)+.012f*Clamp(D-11,0,13);
}
constexpr int Windows(int Wave,bool Warden){return Wave<2?0:Warden||Wave>=12?2:1;}
constexpr bool Storm(unsigned Seed,int Wave,int Round)
{
 // Alternate the power across four-sector blocks and reverse on a second tell.
 return ((Seed^(Seed>>9)^unsigned((Wave-1)/4)^unsigned(Wave)^unsigned(Round))&1u)!=0;
}
constexpr float Gate(int Count,int Index){return Count==1?.68f:Index==0?.78f:.36f;}
constexpr float Delay(int Wave,bool Warden)
{
 return 2.15f-.019f*Clamp(Wave-2,0,23)+(Warden?0.f:.20f);
}
constexpr int Lanes(int Wave,bool Warden,int Round)
{
 return Wave<=2?1:Warden&&Wave>=16&&Round==1?5:3;
}
constexpr float Radius(bool Electric){return Electric?138.f:158.f;}
constexpr int Crits(int Wave,bool Warden){return Warden&&Wave>=16?3:2;}
constexpr float Power(int Wave,bool Warden)
{
 // Incoming world/challenge scaling is applied exactly once in TakeHit.
 return (Warden?15.f:11.f)+.125f*Clamp(Wave,1,36);
}
constexpr float Offset(int Lane){return Lane==0?0.f:(Lane%2?1.f:-1.f)*((Lane+1)/2)*343.f;}
struct FPurse
{
 int Alloy,Mastery,Sparks,Grade;
};
constexpr FPurse Pay(int Wave,bool Warden,bool Flawless)
{
 return {(Warden?40:12)+Clamp(Wave/2,0,24)+(Flawless?18:0),
         (Warden?120:45)+(Flawless?75:0),(Warden?1:0)+(Flawless?1:0),
         (Warden?3:2)+(Flawless?1:0)};
}
struct FScore
{
 int Goal=0,Placed=0,Resolved=0,Won=0,Marks=0,Need=0,Cancelled=0;
 bool Live=false,Tagged=false;
 constexpr void Start(int Needed){
  if(Live||Placed>=Goal||Needed<=0)return;
  ++Placed;Marks=0;Need=Needed;Live=true;Tagged=false;
 }
 constexpr bool Hit(){
  if(!Live||Marks>=Need||Tagged)return false;
  ++Marks;return Marks==Need;
 }
 constexpr void End(bool Cut){
  if(!Live)return;
  ++Resolved;
  if(!Tagged)++Won;
  if(Cut&&!Tagged)++Cancelled;
  Live=false;
 }
 constexpr bool Clean()const{return Goal>0&&Goal==Resolved&&Won==Goal;}
};
}
