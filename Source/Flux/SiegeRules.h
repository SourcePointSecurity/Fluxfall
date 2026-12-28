#pragma once

// All counters are per sector. The first wave uses the district's opener.
// Reinforcements arrive in four-person groups with a gap to reload.
namespace FluxSiege
{
constexpr int Depth(int Sector){return Sector<=1?0:Sector>=26?25:Sector-1;}
constexpr int Waves(int Sector){return 9+Depth(Sector)/10;}
constexpr int Squad(int Sector,int Round){return 23+Depth(Sector)/6+(Round%3);}
constexpr int Front(int Sector){return 3*(24+Depth(Sector)/6);}
constexpr float Delay(int Issued)
{
 return Issued%4==0?3.5f:Issued%4==3?1.35f:.8f;
}
constexpr float Strike(int Sector){return float(50+Depth(Sector))/5.f;}
constexpr float Health(float Base,bool Boss){return Base*(Boss?10.f:1.25f);}
constexpr bool Due(bool Pending,int Left,int Alive){return Pending&&Left<=0&&Alive<=2;}
constexpr bool Clearable(bool Pending,int Left,int Alive,bool Courier){return !Pending&&Left==0&&Alive==0&&!Courier;}
constexpr int Arrival(bool Warden,int Sector){return Warden?6+(Sector>10?10:Sector):1;}
constexpr bool Brace(float Before,float Max,float After)
{
 return Max>0&&5.f*Before>=4.f*Max&&After<=0;
}
struct FSchedule
{
 bool Enabled=false,FromBoss=false;
 int Round=0,Total=0,Count=0;
 constexpr void Begin(int Sector){Round=1;Total=Waves(Sector);}
 constexpr bool More()const{return Round<Total;}
 constexpr bool Advance(int Sector,int Left,int Alive)
 {
  if(!More()||Left>0||Alive>2)return false;
  Count=Squad(Sector,++Round);
  return true;
 }
};
static_assert(Waves(1)==9&&Waves(26)==11&&Strike(1)==10&&Strike(26)==15);
static_assert(Brace(80,100,-500)&&!Brace(79,100,-500)&&!Brace(80,100,1));
}
