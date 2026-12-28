#include "RayvoltChecks.h"
#include <cstdio>

int main(int argc,char**)
{
    using namespace RayvoltMotion;
    const bool Wires=argc>1;
    if(!Wires)
    {
        int Tests=0;
        const int Line=Check(Tests);
        std::fprintf(stderr,"%s %d motion, socket, targeting and lightning checks, RayvoltChecks.h line %d\n",Line?"FAIL":"PASS",Tests,Line);
        if(Line)return 1;
        std::printf("frame,joint,key,parent,lamp,aux,x,y,z,pitch,yaw,roll,lr,lg,lb,ar,ag,ab,arcs\n");
    }
    FDrive Drive;
    for(int Frame=1;Frame<=LastFrame;++Frame)
    {
        const FInput Input=Sample(float(Frame),Frame==1?0:1.f/30.f);
        Drive.Step(Input);
        const FPose P=Solve(Drive,Input);
        if(Wires)
        {
            FWire Wire;
            Wire.Form(P,Drive.Age);
            for(const auto& Q:Wire.Points)std::printf("%.5f %.5f %.5f\n",Q.X,Q.Y,Q.Z);
            continue;
        }
        for(int J=0;J<Count;++J)
        {
            const auto& A=P.J[J];
            const auto& B=Parts[J];
            const auto C=B.Lamp>=0?P.Glow[B.Lamp]:V{};
            const auto D=B.Aux>=0?P.Glow[B.Aux]:V{};
            std::printf("%d,%d,%s,%d,%d,%d,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
                Frame,J,B.Name,B.Parent,B.Lamp,B.Aux,A.At.X,A.At.Y,A.At.Z,A.Pitch,A.Yaw,A.Roll,C.X,C.Y,C.Z,D.X,D.Y,D.Z,P.Arcs);
        }
    }
    return 0;
}
