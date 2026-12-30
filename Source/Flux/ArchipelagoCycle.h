#pragma once
#include "ArchipelagoBook.h"
#include "AfterstormCycle.h"

// One action per equipped receiver. No timer, target or pressure survives a
// reload, a menu fence, a handoff to another weapon or a profile change.
namespace Archipelago
{
using FVolley=AfterstormFrame::FVolley;
using FPattern=AfterstormFrame::FPattern;
constexpr float Range(int M){return M==Fulmar?9000.f:M==Catspaw?9950.f:M==Polestar?17750.f:M==Cutwater?7100.f:M==Helmsman?8450.f:12500.f;}
constexpr float Rest(int Id){return Tune(Id)==1?.55f:.75f;}
constexpr float Window(int Id){return Tune(Id)==1?5.f:3.f;}
constexpr int Heat(int Id){return Tune(Id)==1?5:7;}
constexpr int Steam(int Id){return Tune(Id)==0?5:4;}
constexpr bool Sight(float Aim){return Aim>=.74f;}
constexpr float Vent=.13f;
constexpr int Lamp(int M){return M==Fulmar||M==Polestar||M==Shearwater?5:M==Catspaw?1:0;}

// A fan has an exact center ray and three symmetric pairs. Harpoon tines
// have a broader lateral step with little random drift at the edge.
constexpr FPattern Pattern(int Id,const FVolley& V,int J)
{
    if(V.Rays<=1)return {0,0,V.Cone};
    if(J<=0)return {0,0,.052f*V.Cone};
    const float Side=(J&1)?-1.f:1.f;
    if(ModelFor(Id)==Shearwater)return {Side*.878f*V.Cone,-.063f*V.Cone,.029f*V.Cone};
    const int I=(J-1)/2;
    return {Side*(I==0?.246f:I==1?.597f:.941f)*V.Cone,
        (I==0?.166f:I==1?-.218f:.097f)*V.Cone,.047f*V.Cone};
}

constexpr bool Technique(int Id,const FVolley& V,int J,int Depth,bool Crit,bool Changed)
{
    return ModelFor(Id)==Catspaw?Changed:ModelFor(Id)==Shearwater?
        (V.Rays==1?Depth>0||Crit:J>0):V.Boost;
}

constexpr float Scale(int Id,int J,int Depth,bool Crit,bool Special)
{
    const bool Tine=ModelFor(Id)==Shearwater;
    const float Contact=Depth==0?1.f:Depth==1?(Tine?.89f:.72f):(Tine?.67f:.52f);
    const float Power=!Special?1.f:ModelFor(Id)==Catspaw?(Tune(Id)==2?1.64f:1.45f):
        Tine&&J>0&&Tune(Id)==2?1.25f:1.f;
    return Contact*Power*(Special&&Crit&&Tune(Id)==3?1.24f:1.f);
}
constexpr float Stagger(int Id)
{
    return !Deep(Id)?0.f:ModelFor(Id)==Fulmar?.145f:ModelFor(Id)==Catspaw?(Tune(Id)==0?.44f:.26f):
        ModelFor(Id)==Polestar?.53f:ModelFor(Id)==Cutwater?(Tune(Id)==0?.38f:.235f):
        ModelFor(Id)==Shearwater?.18f:0.f;
}
struct FCycle
{
    // Units means ratchet teeth or boiler pressure. SteamLeft is a separate
    // bank so the Helmsman cannot fuel a second vent with its own hot rounds.
    int Units=0,SteamLeft=0,LastMode=0;
    float Life=0,Rested=0,Focus=0;
    bool Primed=false;

    void Reset(){*this=FCycle{};}
    bool Change(int Id,float Aim)const
    {
        return ModelFor(Id)==Cutwater&&Life>0&&LastMode!=0&&LastMode!=(Sight(Aim)?1:-1);
    }
    void Refresh(int Id,float Aim)
    {
        using AfterstormFrame::Unit;
        switch(ModelFor(Id))
        {
        case Fulmar:Primed=Units==2;Focus=Unit(Units*.5f);break;
        case Catspaw:Primed=Life>0;Focus=Unit(Life/Window(Id));break;
        case Polestar:Focus=Unit(Rested/Rest(Id));Primed=Focus>=.9999f;break;
        case Cutwater:Primed=Change(Id,Aim);Focus=Unit(Life/Window(Id));break;
        case Helmsman:
            Primed=SteamLeft>0;
            Focus=Unit(Primed?float(SteamLeft)/Steam(Id):float(Units)/Heat(Id));
            break;
        case Shearwater:Primed=Sight(Aim);Focus=Unit(Aim);break;
        default:Reset();break;
        }
    }
    bool Step(int Id,float Dt,float Aim,bool Held)
    {
        const bool Was=Primed;
        const int M=ModelFor(Id);
        Dt=AfterstormFrame::Unit(Dt*10.f)*.1f;
        if(Life>0)
        {
            Life=Life>Dt?Life-Dt:0.f;
            if(Life<=0)Reset();
        }
        if(M==Polestar&&!Primed)
            Rested=Held?0.f:Rested+Dt;
        if(M==Helmsman&&!SteamLeft&&Units>=Heat(Id))
        {
            Rested=Held?0.f:Rested+Dt;
            if(Rested>=Vent-.00001f)
            {
                SteamLeft=Steam(Id);Life=4.f;Units=0;Rested=0;
            }
        }
        Refresh(Id,Aim);
        return Primed&&!Was;
    }
    FVolley Plan(int Id,float Aim)const
    {
        const int M=ModelFor(Id),K=Tune(Id);
        FVolley V;
        Aim=AfterstormFrame::Unit(Aim);
        V.Cone=1.f-.812f*Aim;
        switch(M)
        {
        case Fulmar:
            // Three live trigger decisions. A player can interrupt a burst
            // between rounds and never fires after releasing the trigger.
            V.Boost=Units==2;
            V.Delay=V.Boost?(K==1?1.35f:1.67f):.665f;
            V.Impulse=V.Boost?.44f:.219f;
            if(V.Boost)
            {
                V.Damage=K==2?1.56f:1.30f;
                V.Cone*=.56f;
                V.Passes=K==0?3:2;
            }
            break;
        case Catspaw:
            V.Cone=1.f-.93f*Aim;
            V.Impulse=.591f;
            break;
        case Polestar:
            V.Boost=Primed;
            V.Passes=V.Boost?(K==0?3:2):1;
            V.Cone=V.Boost?0.f:1.f-.879f*Aim;
            V.Impulse=V.Boost?.95f:.69f;
            if(V.Boost)V.Damage=K==2?1.73f:1.49f;
            break;
        case Cutwater:
            V.Boost=Change(Id,Aim);
            V.Rays=Sight(Aim)?1:7;
            V.Cone=Sight(Aim)?.052f:1.f-.19f*Aim;
            V.Impulse=Sight(Aim)?.813f:.712f;
            V.Damage=(Sight(Aim)?6.05f:1.f)*(V.Boost?(K==2?1.54f:1.31f):1.f);
            break;
        case Helmsman:
            V.Boost=SteamLeft>0;
            V.Impulse=V.Boost?.341f:.273f;
            V.Cone*=(V.Boost?.45f:1.f-.21f*Focus);
            V.Passes=V.Boost&&Deep(Id)?2:1;
            if(V.Boost){V.Damage=K==2?1.56f:1.36f;V.Delay=.83f;}
            break;
        case Shearwater:
            V.Rays=Sight(Aim)?1:3;
            V.Cone=Sight(Aim)?.046f:K==1?.53f:1.f;
            V.Damage=Sight(Aim)?2.42f:1.f;
            V.Passes=Sight(Aim)?(K==0?3:2):1;
            V.Impulse=Sight(Aim)?.74f:.574f;
            break;
        default:break;
        }
        return V;
    }
    bool EndShot(int Id,bool Hit,float Aim)
    {
        const bool Was=Primed;
        switch(ModelFor(Id))
        {
        case Fulmar:
            Units=(Units+1)%3;Life=Units?.56f:0.f;break;
        case Catspaw:
            if(Hit)Life=Window(Id);
            break;
        case Polestar:Reset();break;
        case Cutwater:
            if(Hit){Life=Window(Id);LastMode=Sight(Aim)?1:-1;}
            break;
        case Helmsman:
            Rested=0;
            if(SteamLeft>0)
            {
                --SteamLeft;
                if(SteamLeft==0)Reset();
            }
            else
            {
                if(Units<Heat(Id))++Units;
                Life=2.25f;
            }
            break;
        case Shearwater:break;
        default:Reset();return false;
        }
        Refresh(Id,Aim);
        return Primed&&!Was;
    }
#if defined(TEXT)
    const TCHAR* Label(int Id,float Aim)const
    {
        switch(ModelFor(Id))
        {
        case Fulmar:return Primed?TEXT("PIERCE NEXT"):TEXT("HOLD TRIPLE");
        case Catspaw:return Primed?TEXT("SWITCH FOE"):TEXT("TAG A FOE");
        case Polestar:return Primed?TEXT("RAIL READY"):TEXT("REST TRIGGER");
        case Cutwater:return Primed?(Sight(Aim)?TEXT("LINK SLUG"):TEXT("LINK FAN")):
            Life>0?(Sight(Aim)?TEXT("HIP TO LINK"):TEXT("AIM TO LINK")):Sight(Aim)?TEXT("SLUG"):TEXT("FAN");
        case Helmsman:return Primed?TEXT("HOT ROUNDS"):Units>=Heat(Id)?TEXT("LIFT TRIGGER"):TEXT("BUILD STEAM");
        case Shearwater:return Sight(Aim)?TEXT("SKEWER LINE"):TEXT("TRIDENT");
        default:return TEXT("");
        }
    }
#endif
};
}
