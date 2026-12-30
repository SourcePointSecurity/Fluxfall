#pragma once
#include "CoastRunKinetics.h"
#include "WildcoastPaths.h"

// Shared by the standalone math probe and the Unreal automation case.
// No scene, profile, serialized state or Unreal headers are required.
namespace CoastRun::Audit
{
struct FTally
{
    int Maps=0,Candidates=0,Crossings=0,Sweeps=0,Refusals=0,Draws=0,Poses=0;
    int Vertical=0,Horizontal=0,Mixed=0;
    double Nearest2=0.,Spacing2=1.e10;
};

inline int Run(FCourse& Course,int Lane,int Sign,double Rate,double Speed,double Side,
               int Detour=0)
{
    const FSite& P=Course.Route.Sites[Lane];
    const double Step=Speed/Rate;
    int Count=0;
    bool Offset=false;
    for(double U=-732.;U<732.+Step;U+=Step)
    {
        double V=Side,Z=96.;
        if(!Offset&&U>=0.)
        {
            Offset=true;
            if(Detour==1)V=HalfWidth+3.;
            if(Detour==2)Z=257.;
            if(Detour==3)Course.Interrupt();
        }
        const int Result=Course.Update(P.WorldX(U*Sign,V),P.WorldY(U*Sign,V),Z,1./Rate);
        if(Result<0)continue;
        if(Result!=Lane||Course.LastRoute!=Lane||Course.ExitSign!=Sign||
           Course.Runner[Lane].Direction||Course.Runner[Lane].Ready(Course.Clock))return -100;
        ++Count;
    }
    return Count;
}

inline bool Chart(const FCourse& Track,bool Ready)
{
    int Count=0;
    bool Good=true;
    constexpr float Middle=300.f,Scale=.0261f;
    Track.Plot(Middle,Middle,Scale,[&](float X,float Y,float W,float H,bool Charged){
        ++Count;
        const double West=(X-Middle)/Scale,North=(Middle-Y)/Scale;
        int Matched=0;
        for(const auto& Place:Track.Route.Sites)
        {
            const double A=Place.Along(North,West),B=Place.Across(North,West);
            if(std::abs(std::abs(A)-Stripe)>.1||std::abs(B)>HalfWidth)continue;
            ++Matched;
            if(Place.Vertical!=(H>W))Good=false;
        }
        if(Charged!=Ready||Matched!=1||X-W<35.f||X+W>565.f||Y-H<35.f||Y+H>565.f)Good=false;
    });
    return Good&&Count==Routes*(Ready?2:4);
}

inline const char* Exercise(FTally& T)
{
    T={};
    FSite Grid[81]{};
    FSelection Invalid;
    if(Invalid.Choose(nullptr,Routes)||Invalid.Choose(Grid,0)||Invalid.Choose(Grid,81)||
       Invalid.Choose(Grid,82)||Invalid.Built!=0)return "invalid or duplicate sites";
    for(int Map=0;Map<Wildcoast::Count;++Map)
    {
        FSelection Direct;
        for(int Mirror:{1,-1})
        {
            int Total=0;
            const auto& Layout=Wildcoast::Lots[Map];
            for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)if(Layout[Row][Col]=='-')
            {
                const bool AlongX=(Col>0&&Layout[Row][Col-1]=='-')||(Col<8&&Layout[Row][Col+1]=='-');
                Grid[Total++]={(Col-4)*2000.,(Row-4)*2000.*Mirror,!AlongX};
            }
            FCourse Fresh;
            if(!Fresh.Route.Choose(Grid,Total)||Fresh.Route.Built!=Routes)return "insufficient eligible crossing sites";
            ++T.Maps;T.Candidates+=Total;
            if(Mirror==1)Direct=Fresh.Route;
            bool Split=false;
            for(const auto& Choice:Fresh.Route.Sites)
                if(Choice.Vertical!=Fresh.Route.Sites[0].Vertical)Split=true;
            T.Mixed+=int(Split);
            if(!Chart(Fresh,true))return "map position or compass";
            ++T.Draws;
            const auto D0=Fresh.Route.Sites[0].Distance2(0.,0.);
            if(D0>T.Nearest2)T.Nearest2=D0;
            for(int Lane=0;Lane<Routes;++Lane)
            {
                ++T.Crossings;
                const auto& Q=Fresh.Route.Sites[Lane];
                const auto& D=Direct.Sites[Lane];
                if(Q.X!=D.X||Q.Y!=D.Y*Mirror||Q.Vertical!=D.Vertical)return "mirror selection changed";
                const int Col=4+int(Q.X/2000.),Row=4+int(Q.Y/2000.)*Mirror;
                if(Layout[Row][Col]!='-')return "unrecognized tile";
                if(Q.Vertical)++T.Vertical;else ++T.Horizontal;
                for(int J=0;J<Lane;++J)
                {
                    const double Gap=Fresh.Route.Sites[J].Distance2(Q.X,Q.Y);
                    if(Gap<T.Spacing2)T.Spacing2=Gap;
                    if(Gap<3600.*3600.)return "overlapping selections";
                }
                for(int Sign:{-1,1})for(int Hz:{15,24,30,60,90,120,144,240})
                {
                    for(double Speed:{400.,660.,1060.,1250.8,2300.})
                    {
                        FCourse Test=Fresh;
                        if(Run(Test,Lane,Sign,Hz,Speed,Sign*HalfWidth)!=1)return "timely grounded crossing";
                        if(Test.Carry(.4f)!=Boost||Test.Carry(16.f)!=16.f)return "existing Haste was shortened";
                        const double PaidAt=Test.Finish;
                        if(Run(Test,Lane,-Sign,Hz,Speed,0.)!=0||Test.Finish!=PaidAt)return "cooldown reverse farm";
                        if(Test.Runner[Lane].Ready(PaidAt+Reset-.001)||!Test.Runner[Lane].Ready(PaidAt+Reset))
                            return "cooldown boundary";
                        Test.Clock=PaidAt+Reset;
                        if(Run(Test,Lane,-Sign,Hz,Speed,0.)!=1)return "rearmed reverse crossing";
                        T.Sweeps+=2;++T.Refusals;
                    }
                    FCourse Test=Fresh;
                    if(Run(Test,Lane,Sign,Hz,392.,0.)!=0)return "slow pass";
                    for(int Detour:{1,2,3})
                    {
                        Test=Fresh;
                        if(Run(Test,Lane,Sign,Hz,660.,HalfWidth-2.,Detour))return "side exit, jump or interruption";
                    }
                    T.Refusals+=4;
                }
                FCourse Test=Fresh;
                auto Sample=[&](double U,double Dt){
                    return Test.Update(Q.WorldX(U,0.),Q.WorldY(U,0.),96.,Dt);
                };
                if(Sample(-701.,.02)>=0||Sample(-487.,.09)>=0||Test.Runner[Lane].Direction!=1||
                   Sample(607.,.03)>=0||Test.Runner[Lane].Direction)return "warp";
                if(Sample(480.,.07)>=0||Test.Runner[Lane].Direction!=-1||Sample(550.,.04)>=0||
                   Test.Runner[Lane].Direction)return "same-stripe withdrawal";
                if(Sample(392.,.07)>=0||Test.Runner[Lane].Direction!=-1||Sample(391.,1.)>=0||
                   Test.OnGround||Test.Runner[Lane].Direction)return "simulation hitch";
                if(Sample(0.,.11)>=0||Sample(377.,.115)>=0||Sample(588.,.065)>=0)return "born inside course";
                T.Refusals+=4;
            }
            for(int K=0;K<Routes;++K)
                if(Run(Fresh,K,1,60.,1060.,0.)!=1)return "independent charge per route";
            if(!Chart(Fresh,false))return "spent map markers";
            ++T.Draws;
            for(int K=0;K<Routes;++K)if(Fresh.Runner[K].Ready(Fresh.Clock))return "shared cooldown";
            // Starting a different district creates new map-owned state.
            Fresh={};
            if(Fresh.Clock!=0.||Fresh.LastRoute!=-1||Fresh.OnGround||Fresh.Route.Built!=0)return "retired district";
        }
    }
    if(T.Mixed<T.Maps-2||T.Spacing2<6000.*6000.||T.Nearest2>4000.*4000.)return "opening access, axis variety or spacing";
    for(int Bits=0;Bits<32;++Bits)
    {
        const bool Full=Bits&1,View=Bits&2,Move=Bits&4,Flash=Bits&8,Aim=Bits&16;
        const auto Mode=Limits(Full,View,Move,Flash,Aim);
        if(Mode.Animate!=(View&&Move&&!Aim)||Mode.Lamp!=Mode.Particles||
           Mode.Particles!=(Full&&View&&Move&&Flash&&!Aim))return "accessibility";
    }
    for(int Kind=0;Kind<Wildcoast::Regions;++Kind)
    {
        double Minimum=1.e5,Maximum=-1.e5;
        for(int I=0;I<7200;++I)
        {
            const double At=I/60.;
            const auto Frame=Pose(Kind,At,Answer(Wrap(At/11.)*11.));
            if(!(Frame.Z>=-1000.&&Frame.Z<4000.&&Frame.Stretch>.13&&Frame.Stretch<1.9&&
                 std::abs(Frame.X)<12000.&&std::abs(Frame.Y)<9300.&&std::abs(Frame.Flap)<=39.))
                return "out-of-bounds animation";
            if(Kind==Wildcoast::Island&&Frame.X-443.<=10800.)return "ray over playable space";
            if(Kind==Wildcoast::Desert&&Frame.Z-348.<990.)return "kite snags sundial";
            if(Kind==Wildcoast::Hills&&Frame.Z-184.<950.)return "pod hits canopy";
            double Track=Frame.Z;
            if(Kind==Wildcoast::Water||Kind==Wildcoast::Stadium)Track=Frame.Roll;
            if(Kind==Wildcoast::Cinder)Track=Frame.Stretch;
            if(Track<Minimum)Minimum=Track;
            if(Track>Maximum)Maximum=Track;
            ++T.Poses;
        }
        if(Maximum-Minimum<1.)return "static animation";
    }
    for(int J=0;J<Sections;++J)
    {
        const double Time=13.4*(double(J)/Sections+.17);
        if(Cheer(Time,J)<.99||Cheer(Time,J+Sections/2)>.01)return "stadium wave";
    }
    return nullptr;
}
}
