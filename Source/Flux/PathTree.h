#pragma once
#include "PathCatalog.h"
#include "OperatorCardRules.h"

namespace SlipPaths
{
// A suggestion is a preview. No points, gear, other operator or preset
// changes when browsing. The confirm action writes only unlocked rows.
struct FRoute
{
 int Gate,Style,Finish;
 constexpr int Code(int Side)const{return Gate+3*Style+9*Finish+(Side?Alternate:0);}
};
struct FPair
{
 FRoute Default,Other;
 const TCHAR* Summary;
};
inline constexpr FPair Routes[]={
 {{1,1,1},{2,2,2},TEXT("Fan shots at three foes")},
 {{1,1,2},{2,2,1},TEXT("Heal and stun immediately")},
 {{1,1,1},{2,2,2},TEXT("Blast a group")},
 {{1,1,1},{2,2,2},TEXT("Ignite a cone")},
 {{1,1,1},{2,2,2},TEXT("Break binds and evade")},
 {{1,1,1},{2,2,2},TEXT("Stun both flanks")},
 {{2,1,1},{1,2,2},TEXT("Clear bolts and raise shield")},
 {{1,1,1},{2,2,2},TEXT("Detonate the well")},
 {{2,1,1},{1,2,2},TEXT("Stun foes below")},
 {{1,1,1},{2,2,2},TEXT("Stun around the kite")},
 {{2,2,1},{1,1,2},TEXT("Focus a painted target")},
 {{2,2,2},{1,1,1},TEXT("Echo a shockwave")},
 {{1,1,2},{2,2,1},TEXT("Strike at departure")},
 {{2,1,1},{1,2,2},TEXT("Block bolts and shock foes")},
 {{2,2,1},{1,1,2},TEXT("Execute a wounded foe")},
 {{1,1,1},{2,2,2},TEXT("Stun at lane center")},
 {{2,1,1},{1,2,2},TEXT("Cut across enemy lines")},
 {{2,1,1},{1,2,2},TEXT("Launch another shell")},
 {{1,1,1},{2,2,2},TEXT("Burn the return lane")},
 {{2,2,1},{1,1,2},TEXT("Stun a cone and block bolts")},
 {{2,2,2},{1,1,1},TEXT("Hit a pair and refill mana")},
 {{1,2,2},{2,1,1},TEXT("Blast foes in every direction")},
 {{1,1,1},{2,2,2},TEXT("Cross two rays")},
 {{1,1,1},{2,2,2},TEXT("Detonate a field")},
 {{1,1,1},{2,2,2},TEXT("Detonate a field")},
 {{1,1,1},{2,2,2},TEXT("Arc to neighbors")},
 {{1,1,1},{2,2,2},TEXT("Draw foes together")},
 {{1,1,1},{2,2,2},TEXT("Clear the lane")},
 {{1,1,1},{2,2,2},TEXT("Spread three rays")},
 {{1,1,1},{2,2,2},TEXT("Pick one target")},
 {{1,1,1},{2,2,2},TEXT("Cover a large area")},
 {{1,1,1},{2,2,2},TEXT("Clear the lane")},
 {{1,1,1},{2,2,2},TEXT("Arc to neighbors")},
 {{1,1,1},{2,2,2},TEXT("Cross two rays")},
 {{1,1,1},{2,2,2},TEXT("Spread three rays")},
 {{1,1,1},{2,2,2},TEXT("Arc to neighbors")},
 {{1,1,1},{2,2,2},TEXT("Pick one target")},
 {{1,1,1},{2,2,2},TEXT("Detonate a field")},
 {{1,1,1},{2,2,2},TEXT("Clear the lane")},
 {{1,1,1},{2,2,2},TEXT("Spread three rays")},
 {{1,1,1},{2,2,2},TEXT("Cover a large area")},
 {{1,1,1},{2,2,2},TEXT("Pierce a lane")},
 {{1,1,1},{2,2,2},TEXT("Cross two rays")},
 {{1,1,1},{2,2,2},TEXT("Pierce a lane")},
 {{1,1,1},{2,2,2},TEXT("Draw foes together")},
 {{1,1,1},{2,2,2},TEXT("Spread three rays")},
 {{1,1,1},{2,2,2},TEXT("Pick one target")},
 {{1,1,1},{2,2,2},TEXT("Cover a large area")},
 {{1,1,1},{2,2,2},TEXT("Fan out")},
 {{1,1,1},{2,2,2},TEXT("Clear the lane")},
 {{1,1,1},{2,2,2},TEXT("Arc to neighbors")},
 {{1,1,1},{2,2,2},TEXT("Cross two rays")},
 {{1,1,1},{2,2,2},TEXT("Draw foes together")},
 {{1,1,1},{2,2,2},TEXT("Cover a large area")},
 {{1,1,1},{2,2,2},TEXT("Detonate a field")},
 {{1,1,1},{2,2,2},TEXT("Clear the lane")},
 {{1,1,1},{2,2,2},TEXT("Arc to neighbors")},
 {{1,1,1},{2,2,2},TEXT("Draw foes together")},
 {{1,1,1},{2,2,2},TEXT("Detonate a field")},
 {{1,1,1},{2,2,2},TEXT("Cross two rays")},
};
static_assert(sizeof(Routes)/sizeof(Routes[0])==Heroes);
constexpr int Suggest(int H,int Side,int Level)
{
 if(!ValidHero(H)||(Side!=0&&Side!=1))return 0;
 return Clean((Side?Routes[H].Other:Routes[H].Default).Code(Side),Level);
}
constexpr int NextSide(int H,int Level,int Old)
{
 // Offer the other follow-up first when this operator already has one.
 return Suggest(H,1,Level)&&!Other(Old)?1:0;
}
namespace Tree
{
 using OperatorCards::FZone;
 constexpr FZone PickBox(int N)
 {
  return {149.f+(N%2)*311.f,174.f+Visual(N/2)*102.f,291.f,77.f};
 }
 inline constexpr FZone Back{1034,639,205,49};
 inline constexpr FZone Apply{295,639,245,49};
 inline constexpr FZone Undo{549,639,215,49};
 inline constexpr FZone Advice{773,639,251,49};
 inline constexpr FZone Previous{821,511,55,45};
 inline constexpr FZone Next{1158,511,55,45};
 constexpr int Hit(float X,float Y){
  for(int N=0;N<Nodes;++N)if(PickBox(N).Has(X,Y))return N;
  return -1;
 }
 static_assert(Hit(165,182)==0&&Hit(703,287)==7&&Hit(452,523)==-1);
}
}

