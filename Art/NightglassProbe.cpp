// Generate the Blender key data from the same equations as the runtime.
#include "../Source/Flux/NightglassMotion.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
using namespace NightglassMotion;
int main()
{
    double Radius=1e9,Lowest=1e9,Highest=0.,MinBearing=100.,MinEl=100.,MaxEl=0.;
    int CountFrames=0;
    for(int C=0;C<4;++C)for(int D=0;D<44;++D)for(int M=0;M<3;++M)
    {
        for(int K=0;K<361;++K)
        {
            const double T=K*.5;
            const auto F=Pose(C,D,M,true,T);
            const auto& B=F.Part[Hull];const auto& Q=F.Part[Mechanism];
            const double X=(Q.X-B.X)*std::cos(B.Yaw*Rad)+(Q.Y-B.Y)*std::sin(B.Yaw*Rad);
            const double Y=(Q.Y-B.Y)*std::cos(B.Yaw*Rad)-(Q.X-B.X)*std::sin(B.Yaw*Rad);
            if(C==0&&(std::abs(X-1750.)>.001||std::abs(Y+1800.)>.001))return 2;
            if(C==1&&(std::abs(X-325.)>.001||std::abs(Y)>1010.001))return 3;
            if(C>1&&std::hypot(X,Y)>.001)return 4;
            if(!std::isfinite(B.X+B.Y+B.Z+Q.X+Q.Y+Q.Z+Q.Yaw+Q.Roll))return 5;
            for(int I:{Hull,Packet})
            {
                const auto& J=F.Part[I];
                Radius=std::min(Radius,std::hypot(J.X,J.Y));
                Lowest=std::min(Lowest,J.Z);
                Highest=std::max(Highest,J.Z);
            }
            MinBearing=std::min(MinBearing,std::abs(std::atan2(B.Y,B.X)/Rad));
            const double El=std::atan2(B.Z-166.,std::hypot(B.X,B.Y))/Rad;
            MinEl=std::min(MinEl,El);MaxEl=std::max(MaxEl,El);
            if(K%60==0||(D==0&&M==0))
            {
                std::printf("%d %d %d %d",C,D,M,K);
                for(const auto& J:F.Part)std::printf(" %.6f %.6f %.6f %.6f %.6f",J.X,J.Y,J.Z,J.Yaw,J.Roll);
                std::printf("\n");
            }
            ++CountFrames;
        }
    }
    std::fprintf(stderr,"Sweep %d altitude %.2f...%.2f bearing >=%.1f deg elevation %.2f...%.2f deg radius %.1f\n",CountFrames,Lowest,Highest,MinBearing,MinEl,MaxEl,Radius);
    return MinEl<15.||MaxEl>20.||MinBearing<23.?6:0;
}

