#pragma once
#include "SkyPetMotion.h"

namespace SkyPetMotion
{
    // Pose sheet shared by the Blender studio and the disposable showroom.
    struct FStudy
    {
        float Time=0,Move=0,Settle=0,Yaw=0,Pitch=0,Wind=0,Strike=0,Joy=0,Call=0,Flash=1;
        float Bank=0,Slope=0;
        bool Reduced=false,Low=false;
    };
    inline FStudy Sample(int Id,float Frame)
    {
        FStudy P;
        const float T=Frame-1.f;
        const auto Ramp=[&](float F,float Span){return Ease((T-F)/Span);};
        const auto Window=[&](float F,float Span){return T<F?0.f:Limit(1.f-(T-F)/Span);};
        P.Time=T/30.f;
        P.Move=Ramp(40,16)-Ramp(87,15)+Ramp(160,14)-Ramp(201,12);
        P.Settle=Ramp(19,13)-Ramp(40,16)+Ramp(142,14)-Ramp(160,14)+Ramp(218,16);
        P.Wind=Ramp(101,10)-Ramp(111,4)+Ramp(199,10)-Ramp(209,4);
        P.Strike=Window(111,9.6f)+Window(209,9.6f);
        P.Joy=Window(128,23.4f);
        P.Call=Window(0,22.5f);
        P.Yaw=6.2f*std::sin(P.Time*1.87f)+P.Wind*11.f;
        P.Pitch=3.7f*std::sin(P.Time*2.47f)+P.Wind*4.f;
        P.Bank=(Id==Nori?8.6f:20.f)*P.Move*std::sin(P.Time*3.04f);
        P.Slope=12.f*P.Move*std::sin(P.Time*1.99f);
        return P;
    }

    inline bool CheckRig(int& Checks)
    {
        if(Count(0)||Count(1)||Count(2)||Count(5)||Finish(5)!=0||Finish(6)!=1||Finish(11)!=1||Finish(12)!=2)return false;
        constexpr int Flyers[]={Nori,Cirrus,Fin,Lux};
        for(int Id:Flyers)
        {
            if(Count(Id)>Capacity||Count(Id)<10)return false;
            for(int J=0;J<Count(Id);++J)
            {
                const auto& BoneData=Bone(Id,J);
                if(BoneData.Parent>=J||BoneData.Parent<(J?0:-1)||BoneData.Lamp>=2)return false;
                ++Checks;
            }
            for(int Rate=20;Rate<=240;Rate+=20)
            {
                for(int I=0;I<=8*Rate;++I)
                {
                    auto P=Sample(Id,float(I)*30.f/float(Rate)+1.f);
                    auto A=Solve(Id,P,P.Slope,P.Bank);
                    P.Low=true;
                    auto B=Solve(Id,P,P.Slope,P.Bank);
                    P.Flash=0;
                    auto C=Solve(Id,P,P.Slope,P.Bank);
                    if(A.Eyes<C.Eyes||A.Signal<C.Signal||A.Eyes>1.2f||A.Signal>2.f)return false;
                    if(A.J[3].SZ<.125f||A.J[3].SZ>1.f||A.J[3].SZ!=A.J[4].SZ)return false;
                    const auto PortAt=A.Place(Id,1,Port(Id));
                    if(PortAt.X<=10.f||PortAt.X>34.f||std::abs(PortAt.Z)>25.f)return false;
                    ++Checks;
                    for(int J=0;J<Count(Id);++J)
                    {
                        const auto U=A.Place(Id,J),W=B.Place(Id,J),Z=C.Place(Id,J);
                        if(U.X!=W.X||U.Y!=W.Y||U.Z!=W.Z||U.X!=Z.X||U.Y!=Z.Y||U.Z!=Z.Z)return false;
                        if(!std::isfinite(U.X+U.Y+U.Z)||std::abs(U.X)>58||std::abs(U.Y)>65||std::abs(U.Z)>43)return false;
                        ++Checks;
                    }
                }
            }
            FStudy Still;Still.Reduced=true;
            const auto A=Solve(Id,Still,0,0);
            for(int I=0;I<240;++I)
            {
                Still.Time=float(I)*.117f;
                const auto B=Solve(Id,Still,0,0);
                for(int J=0;J<Count(Id);++J)
                {
                    const auto U=A.Place(Id,J,{7,9,4}),W=B.Place(Id,J,{7,9,4});
                    if(U.X!=W.X||U.Y!=W.Y||U.Z!=W.Z)return false;
                    ++Checks;
                }
            }
        }
        return true;
    }
}
