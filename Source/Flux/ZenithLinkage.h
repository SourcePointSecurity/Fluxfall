#pragma once
#include <cmath>

// Torso-relative centimeters. Positive roll tips a vertical spar toward +Y.
// Shared between the game and the exported Blender reference animation.
namespace ZenithLinkage
{
struct FJoint
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0;
};
struct FState
{
    float Time=0,Exposure=0,Damage=0;
    int Brightness=0,Signal=0;
    FJoint Blade[2]{};
    void Advance(int Kind,float Dt,float Open,float Cracked)
    {
        const float Step=Dt>0?std::fmin(.1f,Dt):0;
        Time+=Step;
        if(Time>=62.831853f)Time-=62.831853f;
        const float Break=Cracked>0?std::fmin(Cracked,1.f):0;
        const float U=Open>0?std::fmin(Open*6.f,1.f):0;
        const float Window=U*U*(3-2*U);
        Exposure+=(Window-Exposure)*(1-std::exp(-19.f*Step));
        Damage+=(Break-Damage)*(1-std::exp(-12.f*Step));
        const float Swing=std::sin(Time*3.4f);
        const float Glow=std::sin(Time*13.8f);
        Signal=Open>0?1:Break>.5f?2:0;
        const float Power=Signal==1?3.6f+.44f*Glow:Signal==2?.37f:1.84f+.26f*Swing;
        Brightness=int(Power*6.f+.5f);
        for(int I=0;I<2;++I)
        {
            const float Side=I==0?-1.f:1.f;
            const float Breakage=Damage*(1-Exposure);
            const float Fold=Exposure*(1.3f*Glow+1.f);
            const float Spent=(I==0?1.f:.58f)*Breakage;
            if(Kind==0)
            {
                const float Roll=2.f+1.2f*Swing+22.f*Exposure+Fold+37.f*Spent;
                Blade[I]={-41,50*Side,82,0,0,Side*Roll};
            }
            else if(Kind==1)
            {
                const float Roll=1.5f+Swing+18*Exposure+Fold+26*Spent;
                Blade[I]={-41,38*Side,92,0,0,Side*Roll};
            }
            else
            {
                const float Hover=3.2f*std::sin(Time*2.4f+Side*.52f);
                const float Offset=32+2.f*Swing+11*Exposure-2*Spent;
                const float Roll=7+4*Swing+31*Exposure+Fold+49*Spent;
                Blade[I]={-43,Side*Offset,91+Hover+7*Exposure-13*Spent,0,0,Side*Roll};
            }
        }
    }
};
}
