#pragma once
#include "AtlasMotion.h"
#include <initializer_list>

namespace AtlasMotion
{
    inline double Square(V Q){return Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z;}
    inline bool Similar(V A,V B,double Tolerance=.000001)
    {
        return Square(A-B)<=Tolerance*Tolerance;
    }

    // Portable deterministic solver checks, also used by editor automation.
    inline int CheckAtlas(int& Count)
    {
        if(Eligible(0,2,0)||Eligible(4,20,1)||Eligible(1,-1,1)||Eligible(2,1,-1)||
            Eligible(3,0,3)||Pieces(0)||Pieces(4))return __LINE__;
        for(int Hz:{30,48,60,75,90,120,144,240})
        {
            FClock Clock;
            int Steps=0;
            for(int K=1;K<=Hz*6;++K)
            {
                if(Clock.Step(double(K)/Hz,false))++Steps;
                ++Count;
            }
            if(Steps<144||Steps>145||std::abs(Clock.Time-6.)>.0001)return __LINE__;
            for(int K=1;K<=Hz*3;++K)
                if(Clock.Step(6.+double(K)/Hz,true))return __LINE__;
            if(Clock.Step(12.,false)||Clock.Step(11.9,false)||std::abs(Clock.Time-6.)>.0001)return __LINE__;
            for(int K=1;K<=Hz;++K)Clock.Step(12.+double(K)/Hz,false);
            if(std::abs(Clock.Time-7.)>.0001)return __LINE__;
        }
        for(int C=1;C<=3;++C)for(int D=0;D<162;++D)for(int M=0;M<=2;++M)
        for(int Shift=0;Shift<2;++Shift)
        {
            const bool Split=Shift!=0;
            const double Az=Bearing(C,D,M,Split);
            if(!Eligible(C,D,M)||std::abs(Az)<85.||std::abs(Az)>104.)return __LINE__;
            FFrame First=Pose(C,D,M,Split,0.),Prior=First;
            for(int K=0;K<=108;++K)
            {
                const auto F=Pose(C,D,M,Split,double(K));
                if(!(F.Power>=0.&&F.Power<=1.)||Square(F.Glow)>5.||F.Glow.X<=0.||F.Glow.Y<=0.)return __LINE__;
                if(!std::isfinite(F.Base.Yaw+F.Base.Roll+F.Base.Pitch))return __LINE__;
                ++Count;
                for(int I=0;I<Pieces(C);++I)
                {
                    const V Here=F.At(I);
                    const double Range=std::hypot(Here.X,Here.Y);
                    const double Yaw=std::atan2(Here.Y,Here.X)/Rad;
                    const double Motion=Square(Here-Prior.At(I));
                    if(!std::isfinite(Range+Here.Z)||Range<216.||Range>650.||std::abs(Yaw)<62.||Motion>100.)return __LINE__;
                    ++Count;
                }
                if(C==Rainwright)
                {
                    if(F.Base.P.Z<144.||F.Base.P.Z>166.||F.Base.Roll>=0.||F.Base.Roll< -6.||
                       std::abs(F.Base.Pitch)>15.||F.Part[1].Roll<0.||F.Part[2].Roll>0.)return __LINE__;
                    const V Velocity=Pose(C,D,M,Split,K+.001).Base.P-Pose(C,D,M,Split,K-.001).Base.P;
                    const V Nose=F.Base.At({1.,0.,0.})-F.Base.P;
                    if(!Similar(Nose,Velocity*(1./std::sqrt(Square(Velocity)))))return __LINE__;
                    if(K==108&&(!Similar(F.Base.P,First.Base.P)||!Similar(F.At(1),First.At(1))))return __LINE__;
                }
                if(C==Frostharp)
                {
                    const V Cabin=F.Part[4].P;
                    const double U=(Cabin.Y+98.)/199.;
                    if(U<.069||U>.931||!Similar(Cabin,Cable(U))||Cabin.Z<125.)return __LINE__;
                    if(K&&(F.Part[1].Yaw<=Prior.Part[1].Yaw||F.Part[2].Yaw>=Prior.Part[2].Yaw||
                           F.Part[3].Yaw<=Prior.Part[3].Yaw))return __LINE__;
                }
                Prior=F;
            }
        }
        return 0;
    }
}
