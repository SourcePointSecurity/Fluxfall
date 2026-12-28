#pragma once
#include "CoreMinimal.h"

namespace DeadLetter
{
// A stamped ground run from the opening into a side bay, then back to
// the approach. Tracked hull fits inside a 56 cm circle. No path mutation.
struct FTrack
{
    FVector A=FVector::ZeroVector,B=FVector::ZeroVector,C=FVector::ZeroVector;
    FVector Curve(double U)const
    {
        const bool Second=U>=1.;
        const FVector Start=Second?B:A,End=Second?C:B;
        const double T=Second?FMath::Min(1.,U-1.):FMath::Max(0.,U);
        const double Mix=T*T*(3.-2.*T);
        return {Start.X+(End.X-Start.X)*T,Start.Y+(End.Y-Start.Y)*Mix,0.};
    }
    template<class Floor,class Vacant>
    bool Plan(int Seed,Floor Good,Vacant Permit)
    {
        const double Bias=unsigned(Seed)%2?1.:-1.;
        for(int Bend:{-1,1,0})
        for(double Y:{589.,423.,298.,191.,127.,79.,23.})
        for(int S:{1,-1})
        for(int J:{0,1,2})
        {
            const double Hand=S*Bias;
            A=FVector(712.+149.*J,Hand*FMath::Min(Y*.46,198.),0.);
            B=FVector(1350.+170.*J,Hand*Y,0.);
            C=FVector(Bend==0?2040.+72.*J:2260.+94.*J,Hand*Bend*FMath::Min(383.,Y*.81),0.);
            bool Open=true;
            for(int K=0;K<=96&&Open;++K)
            {
                const auto P=Curve(K/48.);
                if(!Permit(P)){Open=false;break;}
                for(int X=-1;X<=1&&Open;++X)for(int I=-1;I<=1;++I)
                    if(!Good(P+FVector(X*67.,I*67.,0))){Open=false;break;}
            }
            if(Open)return true;
        }
        return false;
    }
};
}
