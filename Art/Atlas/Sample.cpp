#include "AtlasMotion.h"
#include <cstdio>

int main()
{
    using namespace AtlasMotion;
    std::puts("c,d,m,frame,t,j,x,y,z,yaw,roll,pitch,r,g,b,energy,extent");
    for(int C=Hearthrift;C<=Rainwright;++C)
    {
        const int D=C==1?12:C==2?0:21;
        const int M=C==1?1:C==2?2:0;
        for(int Frame=0;Frame<=1296;++Frame)
        {
            const double T=double(Frame)/12.;
            const FFrame F=Pose(C,D,M,true,T);
            for(int J=-1;J<Pieces(C);++J)
            {
                const auto& B=J<0?F.Base:F.Part[J];
                std::printf("%d,%d,%d,%d,%.5f,%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%.4f\n",
                    C,D,M,Frame+1,T,J,B.P.X,B.P.Y,B.P.Z,B.Yaw,B.Roll,B.Pitch,
                    F.Glow.X,F.Glow.Y,F.Glow.Z,F.Power,F.Extent);
            }
        }
    }
    return 0;
}
