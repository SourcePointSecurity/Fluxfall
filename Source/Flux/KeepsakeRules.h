#pragma once
// Eight receiver charms. A reload earns a surge only from actual trigger
// contacts. Smaller magazines can qualify in one pass. Pellets share a hit.
namespace Keepsakes
{
 enum EToken : int {Empty,Nightwick,Fresnel,Talon,Dice,Redline,StormJar,North,Bell};
 constexpr int Count=8,Goal=12;
 constexpr bool Valid(int Id){return Id>0&&Id<=Count;}
 constexpr int Gate(int Id){
  constexpr int Stage[]={1,1,2,4,7,11,16,22,30};
  return Valid(Id)?Stage[Id]:0;
 }
 constexpr int Base(int Id){return Id>=7?4:Id>=5?3:Id>=3?2:1;}
 constexpr int Threshold(int Size){return Size<=1?1:Size==2?2:3;}
 constexpr float Span(int Grade){return 3.f+.5f*Grade;}
 constexpr int Warmth(int Grade){return 4+Grade;}
 constexpr int Lens(int Grade){return 6+2*Grade;}
 constexpr int Finish(int Grade){return 15+4*Grade;}
 constexpr int Springs(int Grade){return 1+Grade/3;}
 constexpr int Cadence(int Grade){return 9+2*Grade;}
 constexpr int Arc(int Grade){return 4+Grade;}
 constexpr int Precision(int Grade){return 10+2*Grade;}
 constexpr float Toll(int Grade){return .48f+.12f*Grade;}
 // One live meter. The active gun and charm together own both its progress
 // and its firing window, so changing a loadout can't transfer an effect.
 struct FCharge {
  int Gun=-1,Item=0,Hits=0,Grade=0;
  float Until=0,Cool=0;
  bool Used=false;
  int Releases=0;
  constexpr void Bind(int Id,int Charm){
   if(Id==Gun&&Charm==Item)return;
   Hits=Grade=0;Gun=Id;Item=Charm;Until=0;Used=false;
  }
  constexpr bool Live(int Id,int Charm,float Now)const{
   return Valid(Charm)&&Charm==Item&&Id==Gun&&Now<Until&&Grade>0;
  }
  constexpr void Land(int Id,int Charm,int Magazine,float Now){
   if(!Valid(Charm)||Gun!=Id||Charm!=Item||Now<Until||Hits>=Threshold(Magazine))return;
   ++Hits;
  }
  constexpr bool Release(int Id,int Charm,int Tier,int Magazine,int Missing,float Now){
   if(!Valid(Charm)||Gun!=Id||Charm!=Item||Tier<1||Tier>6||Now<Cool||Now<Until||Missing<=0||Hits<Threshold(Magazine))return false;
   Hits=0;Grade=Tier;Used=false;Until=Now+Span(Grade);Cool=Now+2.f;++Releases;
   return true;
  }
 };
 static_assert(Threshold(0)==1&&Threshold(2)==2&&Threshold(120)==3);
 static_assert(Valid(8)&&!Valid(0)&&!Valid(9)&&Gate(Bell)==30);
}

