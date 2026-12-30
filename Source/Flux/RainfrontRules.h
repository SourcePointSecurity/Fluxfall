#pragma once
#include "CausewayRules.h"
#include <cstdint>

// The old 192 draws are a subsequence. Never use a renumbered draw to
// seed construction. The same input must work on a repair, retry or load.
namespace Rainfront
{
constexpr int First=Causeway::Count,Belts=10,Rows=16,Extra=158,Count=First+Extra;
static_assert(First==192&&Count==350);
constexpr bool Valid(int Id){return Id>=0&&Id<Extra;}
constexpr bool Present(int District){return District>=First&&District<Count;}
constexpr int Region(int Id){return Valid(Id)?Id%Belts:-1;}
constexpr int Course(int Id){return Valid(Id)?Id/Belts:-1;}
constexpr int Slots(int Kind){return Kind>=0&&Kind<8?Rows:Kind<10&&Kind>=8?Rows-1:0;}
constexpr int Positive(int X,int N){return (X%N+N)%N;}
constexpr bool Current(bool Pinned,int Wave,int Stamp){return Wave>0&&(!Pinned||Stamp==Wave);}

// 35 groups of ten per circuit. Even groups make five new visits, odd
// groups make four. There are always two familiar assignments up front.
constexpr int LaneBags[2][5]={
 {0b1010010100,0b0101001010,0b1010100010,0b0100101010,0b1001010010},
 {0b1101010100,0b1010101100,0b1010110010,0b1011010100,0b0110101010}};
constexpr int Pop(int B){int N=0;for(;B;B&=B-1)++N;return N;}
constexpr bool BagsOK(){
 for(int K=0;K<2;++K)for(int A:LaneBags[K])
    if(Pop(A)!=4+K||(A&1)!=0||A>1023)return false;
 return (LaneBags[1][0]&7)==4;
}
static_assert(BagsOK());
// Each latitude is visited once per sweep. The last partial sweep
// visits the eight regions that carry a sixteenth district. Vary both
// starting point and direction, then step through a coprime local order.
inline int Draw(uint32_t Key,int Rank)
{
 const bool Short=Rank>=150;
 const int N=Short?8:10;
 const int Step=Short?int((Key>>12)&3u)*2+1:((Key&16u)?3:1);
 const int Zone=(int((Key>>5)%uint32_t(N))+(Rank%10)*((Key&8u)?Step:N-Step))%N;
 const uint32_t S=Whitecap::Mix(Key+0xe089fab1u*uint32_t(Zone+1));
 constexpr int By15[]={1,2,4,7,8,11,13,14};
 const int Width=Slots(Zone);
 const int Turn=Width==16?2*int((S>>9)&7u)+1:By15[(S>>9)&7u];
 return First+Zone+10*((int(S%uint32_t(Width))+(Rank/10)*Turn)%Width);
}
inline int Card(uint32_t Seed,int Wave)
{
 if(Wave<=0)return Causeway::Card(Seed,1);
 const uint32_t Campaign=Seed-uint32_t(Wave)*7919u;
 const int Deck=(Wave-1)/Count,At=(Wave-1)%Count,Group=At/10,Lane=At%10;
 const uint32_t Key=Whitecap::Mix(Campaign+0x82d95e7bu*uint32_t(Deck+1));
 const uint32_t Cut=Whitecap::Mix(Key+0xa88f0193u*uint32_t(Group+1));
 const int Mask=LaneBags[1-Group%2][Group==0&&Deck==0?0:Cut%5u];
 const int Rank=9*(Group/2)+5*(Group%2)+Pop(Mask&((1<<Lane)-1));
 if(Mask&(1<<Lane))return Draw(Key,Rank);
 const int Old=Deck*First+At-Rank+1;
 return Causeway::Card(Campaign+7919u*uint32_t(Old),Old);
}
inline int Guild(int District){return 1+((District-First)/10+(District-First)%10*3)%4;}

// Channel markers outline the entire area affected. Off-floor hits and
// platforms are deliberately excluded. Geometry and effects share coordinates.
constexpr int Pools=4;
constexpr double Radius=512.,Rim=585.;
enum EFlow:int {Water,Ember,Cold,Gale};
constexpr EFlow Medium(int Zone){
 return Zone==1||Zone==3?Ember:Zone==4||Zone==7?Cold:Zone==5||Zone==6||Zone==9?Gale:Water;
}
constexpr bool Inside(double Dist2,double Height){
 return Dist2>=0&&Dist2<=Radius*Radius&&Height>=-20.&&Height<=158.;
}
struct FBeat
{
 int Step=-1;double Rise=0,Time=0;bool Crest=false;
};
inline FBeat Tide(int Id,int Pool,double Seconds)
{
 if(!Valid(Id)||Pool<0||Pool>=Pools||!(Seconds>=0&&Seconds<9.e7))return {};
 const int Variant=(Id+Pool)%4;
 const double Period=8.5+.5*Variant;
 const double Clock=Seconds+Pool*1.85+.29*(Id%7);
 const int Step=int(Clock/Period);
 const double T=Clock-Step*Period;
 const double Rise=T<.25?T/.25:T<1.8?1.:T<2.2?(2.2-T)/.4:T>Period-1.55?(T-Period+1.55)/1.55:0.;
 return {Step,Rise,T,T<1.8};
}
}
