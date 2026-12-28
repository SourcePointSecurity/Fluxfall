#pragma once
#include "AtlasMotion.h"

// Pivot-local metres keep the mineral beds on the ridge and the panel
// joints rigid on a turning carrier. These data are baked only at assembly.
namespace AtlasRelief
{
    using AtlasMotion::V;
    inline double Sat(double A){return A<0.?0.:A>1.?1.:A;}
    inline double Ease(double A){const double T=Sat(A);return T*T*(3.-2.*T);}
    inline double Dot(V A,V B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
    struct FCrease
    {
        V Mid,Half,Bow;
        double Inverse=0.;
        void Seat(V Centre,V Side,V Bend)
        {
            Mid=Centre;Half=Side;Bow=Bend;
            Inverse=1./Dot(Half,Half);
        }
        double Warmth(V Q)const
        {
            const V D=Q-Mid;
            if(std::abs(D.Z)>24.||std::abs(D.X)>47.||std::abs(D.Y)>47.)return 0.;
            const double U=2.*Sat(.5+.5*Dot(D,Half)*Inverse)-1.;
            const V Gap=D-Half*U-Bow*(1.-U*U);
            return Sat(1.-Dot(Gap,Gap)/(21.5*21.5));
        }
    };
    struct FHeadwaters
    {
        FCrease Banks[3];
        double Weight(V P)const
        {
            double H=0.;
            for(const auto& Bank:Banks)
            {
                const double W=Bank.Warmth(P);
                if(W>H)H=W;
            }
            return H;
        }
    };
    struct FField
    {
        double U,VCoord,Kind,Pitch,Fill,Lip;
    };
    inline FField Project(int Zone,int Part,bool Flow,V P,V N,const FHeadwaters& Sources)
    {
        if(Zone==AtlasMotion::Hearthrift)
        {
            // Use one projection on the moving channel and its banks.
            return {P.Y+.267*P.X,P.Z+.134*P.X,0.,N.Z,Flow?1.:0.,Sources.Weight(P)};
        }
        if(Zone==AtlasMotion::Frostharp&&Part==0)
        {
            // Frost covers the back wall, retreating up the front uprights.
            const double Ice=1.-Ease((P.Z-84.)/33.)*Ease((P.X+2.)/14.);
            return {P.Y+.352*P.X,P.Z+.159*P.X,1.,N.Z,Ice,0.};
        }
        const bool Deck=std::abs(N.Z)>.74;
        const bool End=!Deck&&std::abs(N.X)>std::abs(N.Y);
        const double Bias=Zone==AtlasMotion::Frostharp?.32:Part==0?1.:.63;
        return {End?P.Y:P.X,Deck?P.Y:P.Z,2.,N.Z,Bias,0.};
    }
    inline int Deposit(double U,double VCoord,double Seed)
    {
        // Start in the heated shelf, then admit the travelling crust
        // unevenly across each bank over the first three rows.
        const double Roll=.5+.5*std::sin(Seed*1.61+U*8.24);
        const double Ramp=Ease(VCoord/(.096+.063*Roll));
        return int(.5+Ramp*(207.+14.*Roll));
    }
}
