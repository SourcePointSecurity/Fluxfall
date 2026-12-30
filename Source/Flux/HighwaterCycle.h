#pragma once
#include "HighwaterBook.h"
#include "AfterstormCycle.h"

// Attack state is per equipped gun. No clock, random or target state is serialized.
// The mechanical rig sees a normalized charge so the stock indicators and drum
// reflect what is primed even if the HUD is hidden.
namespace Highwater
{
constexpr float FreezeTime(int Id){return Tune(Id)==0?.68f:.42f;}
constexpr float DrawTime(int Id){return Tune(Id)==1?.40f:.60f;}
constexpr int ForkCost(int Id){return Tune(Id)==1?3:4;}
constexpr int SalvoCost(int Id){return Tune(Id)==1?4:5;}
constexpr float ReachCm(int Id){return ModelFor(Id)==Gannet?(Tune(Id)==0?865.f:650.f):Tune(Id)==2?540.f:365.f;}
constexpr float Secondary(int Id){return ModelFor(Id)==Gannet?(Tune(Id)==2?.94f:.70f):.36f;}
constexpr float RemoteScale(int Id,int Depth)
{
 return Depth==0?1.f:Depth==1?(Tune(Id)==2?.91f:.74f):Tune(Id)==2?.79f:.54f;
}
constexpr float Range(int M){return M==Gannet?8250.f:M==Killick?10000.f:M==Snowline?16750.f:5800.f;}

struct FCycle
{
 using FVolley=AfterstormFrame::FVolley;
 int Units=0;
 float Window=0,Focus=0;
 bool Primed=false;

 void Reset(){*this=FCycle{};}
 bool Step(int Id,float Dt,float Aim)
 {
  const bool Was=Primed;
  if(!Gun(Id)){Reset();return false;}
  const int ModelId=ModelFor(Id);
  Dt=AfterstormFrame::Unit(Dt*10.f)*.1f;
  if(ModelId==Snowline)
  {
   Focus=AfterstormFrame::Unit(Focus+Dt*(Aim>=.86f?1.f/DrawTime(Id):-3.4f));
   Primed=Focus>=.9999f;
  }
  else
  {
   Window=Window>Dt?Window-Dt:0.f;
   if(Window<=0)Reset();
   if(ModelId==Gannet)Focus=AfterstormFrame::Unit(float(Units)/ForkCost(Id));
   if(ModelId==Killick)Focus=Window/(Tune(Id)==1?4.f:2.f);
   if(ModelId==Thresher)Focus=Window/(Tune(Id)==3?5.f:2.4f);
  }
  return Primed&&!Was;
 }
 FVolley Plan(int Id,float Aim)const
 {
  FVolley V;
  const int M=ModelFor(Id);
  Aim=AfterstormFrame::Unit(Aim);
  V.Cone=1.f-.79f*Aim;
  if(M==Gannet)
  {
   V.Boost=Primed;
   V.Impulse=.273f;
   V.Damage=Primed?1.23f:1.f;
  }
  if(M==Killick)
  {
   V.Cone=1.f-.91f*Aim;
   V.Impulse=.665f;
   V.Delay=1.f-.065f*Aim;
  }
  if(M==Snowline)
  {
   V.Boost=Primed;
   V.Cone=Primed?0.f:1.f-.82f*Aim;
   V.Passes=Primed?3:1;
   V.Impulse=Primed?.84f:.58f;
   V.Damage=Primed?(Tune(Id)==3?1.67f:1.46f):1.f;
  }
  if(M==Thresher)
  {
   V.Boost=Primed;
   V.Impulse=Primed?.91f:.68f;
   V.Rays=9;
   V.Damage=Primed?(Tune(Id)==2?1.45f:1.30f):1.f;
   V.Cone=(Primed?.25f:1.f)*(1.f-.37f*Aim);
   V.Angle=Primed?90.f:0.f;
  }
  return V;
 }
 // Gannet consumes only an actual discharge. Killick paints a live target.
 // Snowline expends the charge on firing. Salvos cannot prime another salvo.
 bool EndShot(int Id,int Contacts,bool Critical,float Aim,bool Detonated)
 {
  const bool Was=Primed;
  switch(ModelFor(Id))
  {
  case Gannet:
   if(Contacts>0)
   {
    if(Primed){Reset();break;}
    Units+=Critical?(Tune(Id)==3&&Aim>=.85f?3:2):1;
    Primed=Units>=ForkCost(Id);Window=2.8f;
   }
   break;
  case Killick:
   if(Detonated){Reset();break;}
   if(Contacts>0){Window=Tune(Id)==1?4.f:2.f;Primed=true;}
   break;
  case Snowline:Reset();break;
  case Thresher:
   Reset();
   if(!Was&&Contacts>=SalvoCost(Id)){Window=Tune(Id)==3?5.f:2.4f;Primed=true;}
   break;
  default:Reset();return false;
  }
  return Primed&&!Was;
 }
};
}
