#pragma once

namespace SustainRate
{
    constexpr bool Automatic(int Model)
    {
        // Rifle, LMG, SMG, AK, rotary, Vector, pulse, Fang, cannon, prism,
        // vortex and cyclone. Burst, release, beam and bespoke gun routines
        // retain their separate trigger policies.
        return Model==0||Model==3||Model==4||Model==6||Model==10||Model==11||
               Model==12||Model==15||Model==16||Model==17||Model==18||Model==21;
    }
    constexpr bool CanFire(bool Held,bool Playing,bool SameGun,int Ammo,float Swap,float Reload)
    {
        return Held && Playing && SameGun && Ammo>0 && Swap<=0 && Reload<=0;
    }
    // The character tick already deducted its clamped simulation step from Fire.
    // Only use the overdue part of this tick. Presses never borrow idle time.
    constexpr int MaxShots=5; // fastest stacked Cyclone at 20 Hz
    template<class Eligible,class Round>
    int Step(float& Fire,float Dt,bool Sustained,Eligible Allowed,Round Shoot)
    {
        if(Fire>0 || Dt<=0 || !Allowed())return 0;
        const float Window=Dt<.05f?Dt:.05f;
        float Owed=Sustained?(-Fire<Window?-Fire:Window):0.f;
        int Count=0;
        do
        {
            Fire=0.f;
            Shoot(); // normal cost, recoil, spread, contact processing and shot delay
            ++Count;
            const float Delay=Fire;
            if(!(Delay>0)){Fire=0.f;break;}
            Fire=Delay-Owed;
            if(Fire>0)break;
            if(Count>=MaxShots || !Allowed()){Fire=0.f;break;}
            Owed=-Fire;
        }while(true);
        return Count;
    }
}
