#pragma once
#include "ArsenalFeel.h"

namespace ArsenalFeel
{
struct FAudit
{
    int Guns=0,Blades=0,Inputs=0;
    const char* Why="controller envelopes";
    static bool Bounded(FPair P)
    {
        return P.High>0&&P.High<=1&&P.Low>0&&P.Low<=1&&
               P.Edge>0&&P.Edge<=.12f&&P.Body>0&&P.Body<=.18f&&
               !Scale(P,0.f).Any()&&!Scale(P,-.5f).Any()&&
               Scale(P,.5f).High==P.High*.5f&&Scale(P,2.f).Low==P.Low;
    }
    bool Gun(float Cadence,int Pellets)
    {
        if(Cadence<=0||Pellets<1){Why="invalid receiver";return false;}
        constexpr float Rates[]={.44f,.68f,1.f,1.22f,1.45f};
        constexpr float Strengths[]={.12f,.3f,.59f,.8f};
        for(float Rate:Rates)for(float Power:Strengths)for(int Heavy=0;Heavy<2;++Heavy)
        {
            const float Gap=Cadence*Rate;
            const auto First=Shot(Gap,Pellets,Power,Heavy?.11f:.045f,Heavy!=0,false);
            const auto Last=Shot(Gap,Pellets,Power,Heavy?.11f:.045f,Heavy!=0,true);
            ++Guns;
            if(!Bounded(First)||!Bounded(Last)||Last.High<=First.High||First.Low!=Last.Low)
            {Why="missing final chamber cue";return false;}
            if(Gap>=.035f&&(Last.Body>=Gap||Last.Edge>=Gap))
            {Why="no gap between shots";return false;}
        }
        return true;
    }
    bool Verify()
    {
        for(int Id=0;Id<EdgeLaw::Count;++Id)
        for(int Flags=0;Flags<16;++Flags)
        {
            const bool Heavy=(Flags&1)!=0,Art=(Flags&2)!=0,Counter=(Flags&4)!=0,Crit=(Flags&8)!=0;
            const auto Hit=Blade(Id,EContact::Hit,Heavy,Art,Counter,Crit);
            const auto Wall=Blade(Id,EContact::Cover,Heavy,Art,Counter,Crit);
            const auto Miss=Blade(Id,EContact::Miss,Heavy,Art,Counter,Crit);
            const auto Machine=Blade(Id,EContact::Machine,Heavy,Art,Counter,Crit);
            const auto Guard=Blade(Id,EContact::Parry,Heavy,Art,Counter,Crit);
            ++Blades;
            if(Miss.Any()||!Bounded(Hit)||!Bounded(Wall)||!Bounded(Guard)||!Bounded(Machine)||
                Hit.Low<=Wall.Low||Hit.High<=Machine.High||Guard.High<=Machine.High)
            {Why="contact strength or miss";return false;}
            if(Heavy&&Hit.Low<=Blade(Id,EContact::Hit,false,Art,Counter,Crit).Low)
            {Why="heavy impact weight";return false;}
        }
        if(Blade(EdgeLaw::Hammer*EdgeLaw::Variants,EContact::Hit,false,false,false,false).Low<=
           Blade(EdgeLaw::Foil*EdgeLaw::Variants,EContact::Hit,false,false,false,false).Low)
        {Why="heavy vs light family";return false;}
        for(int Mask=0;Mask<256;++Mask)
        {
            const bool Ready=(Mask&1)!=0,PadHit=(Mask&2)!=0,Mouse=(Mask&4)!=0;
            const bool Stick=(Mask&8)!=0,Keys=(Mask&16)!=0,Device=(Mask&32)!=0;
            const bool Mute=(Mask&64)!=0,Test=(Mask&128)!=0;
            FRoute Route;
            Route.Read(true,true,false,false,false,false);
            Route.Read(Ready,!PadHit,PadHit,Mouse,Stick,Keys);
            const bool Send=Ready&&!Mouse&&(PadHit||(Stick&&!Keys))&&Device&&!Mute&&!Test;
            if(Route.Send(Device,Mute,Test)!=Send){Why="input arbitration";return false;}
            Route.Read(false,false,true,false,false,false);
            for(int Held=0;Held<30;++Held)
            {
                Route.Read(true,false,true,false,true,false);
                if(Route.Send(true,false,false)){Why="held reconnect fired";return false;}
                ++Inputs;
            }
            Route.Read(true,true,false,false,false,false);
            if(Route.Send(true,false,false)){Why="neutral reconnect fired";return false;}
            Route.Read(true,false,true,false,false,false);
            if(!Route.Send(true,false,false)){Why="first new strike dropped";return false;}
            Route.Read(true,false,true,true,true,false);
            if(Route.Send(true,false,false)){Why="keyboard did not take over";return false;}
            Inputs+=4;
        }
        return true;
    }
};
}
