#include "RoostChecks.h"
#include <cstdio>

int main()
{
    using namespace SkyPetMotion;
    int C=0;
    if(!CheckRig(C))
    {
        std::fprintf(stderr,"FAIL rig checks at %d\n",C);
        return 1;
    }
    std::fprintf(stderr,"PASS %d skeleton, muzzle, motion, light and LOD checks\n",C);
    std::printf("species,frame,joint,key,parent,channel,x,y,z,pitch,yaw,roll,sx,sy,sz,eyes,signal,bank,slope\n");
    for(int Id=Nori;Id<=Cirrus;++Id)for(int F=1;F<=241;++F)
    {
        const auto P=Sample(Id,float(F));
        const auto Q=Solve(Id,P,P.Slope,P.Bank);
        for(int I=0;I<Count(Id);++I)
        {
            const auto& Part=Bone(Id,I);
            const auto& A=Q.J[I];
            std::printf("%d,%d,%d,%s,%d,%d,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f\n",
                Id,F,I,Part.Name,Part.Parent,Part.Lamp,A.At.X,A.At.Y,A.At.Z,A.Pitch,A.Yaw,A.Roll,A.SX,A.SY,A.SZ,
                Q.Eyes,Q.Signal,P.Bank,P.Slope);
        }
    }
    return 0;
}
