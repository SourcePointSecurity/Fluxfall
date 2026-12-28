#pragma once
#include "CoreMinimal.h"
#include "TitheRules.h"

namespace SkyTithe
{
struct FLane
{
    FVector A{},B{},C{};
    double Level=326.;
    FVector Point(double U)const
    {
        const FVector S=U<1.?A:B,E=U<1.?B:C;
        const double T=Unit(U<1.?U:U-1.);
        // Keep the hull on the certified straight segments. Match velocity
        // at the turning point with zero tangent at either end.
        const double P=Ease(T);
        return {S.X+(E.X-S.X)*P,S.Y+(E.Y-S.Y)*P,0.};
    }
    template<class Ground,class Vacant,class Air>
    bool Plan(int Seed,Ground Flat,Vacant Clear,Air Fits)
    {
        const double Bias=(unsigned(Seed)&1u)?1.:-1.;
        for(double Y:{480.,330.,191.,82.,0.})
        for(int Bend:{-1,1})for(int Hand:{1,-1})
        for(int I:{0,1,2,3,4,5,6,7}){
            if(!Y&&(Bend>0||Hand<0))continue;
            const double Side=Hand*Bias;
            A=FVector(474.+(I%4)*134.,Side*Y*.49,0.);
            B=FVector(1120.+(I%6)*98.,Side*Y*Bend,0.);
            C=FVector(2335.-(I/2)*145.,Side*Y*.85,0.);
            if(!Clear(A)||!Clear(B)||!Clear(C))continue;
            bool Open=true;
            for(int J=0;J<=48&&Open;++J){
                const FVector P=Point(J/24.);
                for(int X=-1;X<=1&&Open;++X)for(int W=-1;W<=1;++W)
                    if(!Flat(P+FVector(54.*X,54.*W,0.))){Open=false;break;}
            }
            if(!Open)continue;
            for(double Alt:{337.,273.}){
                Level=Alt;
                if(Fits(A,B,Alt)&&Fits(B,C,Alt))return true;
            }
        }
        return false;
    }
};
}
