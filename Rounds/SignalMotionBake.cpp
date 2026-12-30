// Blender source capture. The same transforms feed real procedural meshes.
// A fixed deck is used so the study can be scrubbed in a small workspace.
#include "../Source/Flux/PursuitMotion.h"
#include "../Source/Flux/RivetArmature.h"
#include "../Source/Flux/FieldMotion.h"
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <algorithm>
using namespace SightlineMotion;
using namespace RivetArms;

int main()
{
    std::ofstream File("Saved/Release13/SignalMotion.csv");
    File<<std::fixed<<std::setprecision(5);
    constexpr float Dt=1.f/60;
    unsigned Count=0;
    float Worst=0;
    for(int T=0;T<=19;++T)
    {
        const int Label=RivetGuardMotion::Index(T);
        if(Label<0)continue;
        const bool Leap=LineMotion::Pace(T)>0;
        FBody Body;
        FMount Tool;
        Tool.Armed=true;Tool.Aim={1190,25,-4};
        StudioMotion::FStride G;
        RivetGuardMotion::FDetail Skin;
        Skin.Fitted=true;Skin.House=static_cast<signed char>(Label%4);Skin.Offset=99;
        float Phase=.93f,Walk=0;
        for(int Frame=-16;Frame<=194;++Frame)
        {
            Body.Air=Body.Climb=Body.Land=Body.Dodge=0;
            const bool Run=Frame<28;
            const bool Start=Frame>=28&&Frame<37;
            const bool Hop=Frame>=37&&Frame<79;
            const float U=Clamp((Frame-37)/42.f,0,1);
            if(Leap)
            {
                if(Hop)Body.Air=LineMotion::Height(U,109);
                if(Start||Hop)Body.Climb=LineMotion::Vertical(U,109,.7f);
                if(Frame>=79)Body.Land=Clamp((92.f-Frame)/13.f,0,1);
            }
            else if(Hop)Body.Dodge=std::sin(U*3.14159265f);
            if(Frame>=168)Body.Dodge=-std::sin((Frame-168)/26.f*3.14159265f);
            const float Wind=Frame>=107&&Frame<146?(Frame-106)/40.f:0;
            const float Strike=Frame>=146?.34f-(Frame-146)*Dt:0;
            const bool Swing=Wind>0||Strike>0;
            const float Rush=T==4&&Frame>=146&&Frame<163?.32f-(Frame-146)*Dt:0;
            const float Forward=Run?246.f:Hop&&Leap?355.f:0;
            const float Side=Run?47.f:172.f*Body.Dodge;
            const float Speed=std::sqrt(Forward*Forward+Side*Side);
            G.Step(Forward*Dt,Side*Dt,Dt,!Swing);
            Walk+=(Clamp(Speed/250,0,1)-Walk)*13*Dt;
            Phase+=Speed*.038f*Dt;
            Body.Observe(G,Forward*Dt,Side*Dt,0,Dt,true,!Leap,!Swing,false,Body.Dodge);
            Skin.Travel(Dt,0,Swing);
            FInput I={T,0,Phase,Walk,Body.Dodge,Frame*Dt,Wind,Strike,0,0,2,1};
            FJoint J[12]{};
            const auto* Feet=G.Blend>.001f?&G:nullptr;
            if(T==4||T==0)PursuitMotion::Evaluate(I,Rush,J,Feet,-1);
            else if(BattalionMotion::Supports(T))BattalionMotion::Evaluate(I,Rush,0,J,Feet);
            else Evaluate(I,J,Feet);
            Skin.Apply(I,Swing,J);
            Body.Pose(I,G,false,Swing,J);
            if(Frame==146&&Shooter(T))Tool.FiringEvent();
            Tool.Travel(Dt);
            Tool.Pose(I,Body,false,J);
            if(Frame<0)continue;
            for(int K=Pair(T)?0:1;K<2;++K)
            {
                const auto Hold=K?Tool.Palm:At(Tool.Palm,15,-10,0);
                Worst=std::max(Worst,Size(Difference(Hold,At(J[10+K],0,0,-34*J[10+K].Stretch))));
            }
            for(int K=0;K<13;++K)
            {
                const auto& P=K==12?Tool.Palm:J[K];
                File<<T<<' '<<Frame<<' '<<K<<' '<<P.X<<' '<<P.Y<<' '<<P.Z+Body.Air
                    <<' '<<P.Pitch<<' '<<P.Yaw<<' '<<P.Roll<<' '<<P.Stretch<<'\n';
                ++Count;
            }
        }
    }
    std::printf("Signal casts joints %u max grip deviation %.6f cm\n",Count,Worst);
    return File.good()&&Count==11*195*13&&Worst<.005f?0:1;
}
