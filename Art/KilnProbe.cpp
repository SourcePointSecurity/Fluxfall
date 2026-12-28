// Standalone native pose sweep. No UE, no save route.
#include "FurnacebackDrive.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <vector>
using namespace FurnacebackDrive;

static Motion Show(float T)
{
    Motion M;
    auto& A=M.State;
    A.Kind=1;
    M.Time=T;
    A.Arrival=Sat(1-T/.9f);
    M.Forward=158.f*Ease(.68f,1.04f,T)*(1-Ease(2.06f,2.39f,T));
    M.Cycle=Loop(1.63f*Positive(T-.84f));
    auto Attack=[&](int K,int Side,float Start,float D)
    {
        const float E=T-Start;
        if(E<0||E>D+.43f)return;
        A.Pattern=K;A.Side=Side;
        if(E<D)A.Tell=E/D;
        else A.Strike=Sat(1-(E-D)/.42f);
    };
    Attack(1,1,2.25f,1.45f);
    Attack(2,2,4.2f,1.8f);
    A.Enraged=T>=6.52f;
    Attack(3,1,6.6f,1.6f);
    if(T>8.2f&&T<9.06f)
    {
        A.Pattern=3;
        A.Rush=Sat((T-8.2f)/.86f);
        M.Forward=2400*Spread(A.Rush);
    }
    if(T>9.3f)
    {
        A.Pattern=2;A.Side=1;
        if(T<10.2f)A.Tell=(T-9.3f)/1.8f;
        else {M.Interrupted=.49f;A.Broken=Sat(1-(T-10.2f)/1.8f);A.Hit=Sat(1-(T-10.2f)/.16f);}
    }
    return M;
}

static Motion Stress(int N)
{
    Motion M{};
    auto& A=M.State;
    A.Kind=1;A.Pattern=1+(N/2)%3;A.Side=1+N%2;
    A.Enraged=(N%17)<9;
    const float T=N*.071321f;
    M.Time=T;
    M.Cycle=Loop(.416742f*T);
    M.Turn=254*Sin(T*1.1f);
    M.Right=118*Sin(T*3.2f);
    M.Forward=194*Cos(T*.97f);
    M.MotionScale=N%12==0?.28f:1;
    const float R=Loop(T*.525f);
    switch((N/19)%6)
    {
        case 0:A.Arrival=R; break;
        case 1:A.Broken=R;M.Interrupted=Loop(T*13.13f);break;
        case 2:case 3:A.Tell=R; break;
        case 4:A.Strike=R;break;
        case 5:A.Pattern=3;A.Rush=R;M.Forward=3000*Spread(R);break;
    }
    A.Hit=Positive(Sin(11.27f*T));
    return M;
}
static void Dump(int N,const Motion& M,const Frame& F)
{
    const auto& A=M.State;
    std::printf("1 %d %d %d %d %.7g %.7g %.7g %.7g %.7g %.7g %.7g",N,A.Pattern,A.Side,
        A.Enraged?1:0,A.Tell,A.Strike,A.Broken,A.Hit,A.Arrival,A.Rush,M.Forward);
    auto Vector=[](V P){std::printf(" %.7g %.7g %.7g",P.X,P.Y,P.Z);};
    for(auto V0:F.Power)std::printf(" %.7g",V0);
    for(auto V0:F.Centers)Vector(V0);
    for(auto V0:F.Tip)Vector(V0);
    for(auto V0:F.Flue)Vector(V0);
    for(const auto& J:F.J)
    {
        Vector(J.At);
        std::printf(" %.7g %.7g %.7g %.7g %.7g %.7g",J.Pitch,J.Yaw,J.Roll,J.SX,J.SY,J.SZ);
    }
    std::putchar('\n');
}
#define CHECK(test) do{if(!(test)){std::fprintf(stderr,"Failure line %d sample %d\n",__LINE__,N);std::exit(1);}}while(false)

static void Bounds(std::ifstream& File,bool Use)
{
    std::vector<V> Hull[Count];
    if(Use)for(auto& Points:Hull)
    {
        int Size;
        if(!(File>>Size)||Size<4||Size>9300)std::exit(2);
        Points.resize(Size);
        for(auto& P:Points)if(!(File>>P.X>>P.Y>>P.Z))std::exit(3);
    }
    struct Range
    {
        float Minimum=1.e8f,Maximum=-1.e8f;
        int MinJ=-1,MaxJ=-1,MinN=-1,MaxN=-1;
        void Add(float X,int J,int N)
        {
            if(X<Minimum){Minimum=X;MinJ=J;MinN=N;}
            if(X>Maximum){Maximum=X;MaxJ=J;MaxN=N;}
        }
        void Print(const char* Tag) const
        {
            std::fprintf(stderr,"%s %.4f (J%d N%d)..%.4f (J%d N%d)\n",Tag,Minimum,MinJ,MinN,Maximum,MaxJ,MaxN);
        }
    } Z,R,S,T;
    constexpr int Tests=36500;
    int Ground=0;
    for(int N=-601;N<Tests;++N)
    {
        const Motion M=N<0?Show((601+N)*.02f):Stress(N);
        Frame F{};Solve(F,M);
        Motion Quiet=M;Quiet.MotionScale=.28f;
        Frame Fixed{};Solve(Fixed,Quiet);
        for(int I=0;I<6;++I)CHECK((Fixed.Centers[I]-F.Centers[I]).Len()<.00001f);
        for(int I=0;I<3;++I)CHECK((Fixed.Tip[I]-F.Tip[I]).Len()<.00001f);
        if(N<0)Dump(N+601,M,F);
        for(float Power:F.Power)CHECK(Power>=0&&Power<6);
        T.Add(F.Tip[0].Z,16,N);
        for(int J=0;J<Count;++J)
        {
            const auto& Q=F.J[J];
            CHECK(std::isfinite(Q.Place(6,7,8).Len())&&Q.SX>0&&Q.SY>0&&Q.SZ>0);
            S.Add(Q.SX,J,N);
            if(J>=12&&J<=16)
            {
                const auto Connect=J==16?F.Tip[0]:F.J[J+1].At;
                CHECK((Q.Place(J<15?20.f:18.f)-Connect).Len()<.001f);
            }
            else if(J>=17&&J<29)
            {
                if((J-17)%3<2)CHECK((Q.Place(SegmentLen)-F.J[J+1].At).Len()<.001f);
                else if(F.Planted[(J-17)/3])
                {
                    CHECK(std::abs(Q.At.Z-FootHeight)<.001f&&std::abs(Q.Pitch)<.001f);
                    ++Ground;
                }
            }
            if(!Use)continue;
            const V I=Q.Place(1)-Q.At,U=Q.Place(0,1)-Q.At,W=Q.Place(0,0,1)-Q.At;
            for(const auto P:Hull[J])
            {
                const V K=Q.At+I*P.X+U*P.Y+W*P.Z;
                Z.Add(K.Z,J,N);R.Add(std::sqrt(K.X*K.X+K.Y*K.Y),J,N);
            }
        }
    }
    std::fprintf(stderr,"%d poses, %d contact samples\n",Tests+601,Ground);
    S.Print("Span");T.Print("Trunk Z");
    if(!Use)return;
    R.Print("Radius");Z.Print("Height");
    if(Z.Minimum<-.003f||Z.Maximum>280||R.Maximum>195||T.Minimum<10)std::exit(8);
}
static void Visibility()
{
    int Probes=0,Failed=0,Sensor=0,Blocked=0;
    float Worst=1000;
    for(int N=0;N<36500;++N)
    {
        Motion M=Stress(N);
        Frame P;Solve(P,M);
        for(int I:{0,1,2})
        {
            const bool Live=I==0?M.State.Broken>0:(M.State.Tell>0&&M.State.Side==I);
            for(int Side:{-1,1})
            for(int Degrees:{0,18,27,35})
            for(int D:{460,710,3200})
            for(int H:{117,166,278})
            {
                const float A=Side*Degrees*Rad;
                const V E{D*Cos(A),D*Sin(A),float(H)};
                const V Aim=P.Centers[I]-E;
                const V R=Aim.Unit();
                const float Target=Aim.Len()-Radius(I);
                ++Probes;
                if(Live)++Sensor;
                for(int K=0;K<6;++K)
                {
                    if(K==I)continue;
                    const V Delta=P.Centers[K]-E;
                    const float Along=Delta.Dot(R);
                    if(Along<0||Along>Target+Radius(K))continue;
                    const float SideSq=(Delta-R*Along).Dot(Delta-R*Along);
                    if(Live)Worst=std::min(Worst,std::sqrt(SideSq)-Radius(K));
                    const float Disc=Radius(K)*Radius(K)-SideSq;
                    if(Disc>0&&Along-std::sqrt(Disc)<Target)
                    {
                        if(Failed<3)std::fprintf(stderr,"Target %d intersected with %d, %d deg %d %d N%d live%d\n",I,K,Side*Degrees,D,H,N,int(Live));
                        ++Failed;
                        if(Live)++Blocked;
                        break;
                    }
                }
            }
        }
    }
    std::fprintf(stderr,"center rays: %d total (%d active), %d nearer hit, %d active nearer. Min active lateral clearance %.2f cm\n",
        Probes,Sensor,Failed,Blocked,Worst);
    if(Blocked||Failed)std::exit(9);
}

static void Contact()
{
    int Checks=0;
    float Drift=0;
    for(int Mode=0;Mode<3;++Mode)
    for(int Hz:{30,48,60,90,120,165,240})
    for(float Speed:{90.f,120.f,180.f,194.f,220.f,245.f})
    {
        Motion M;Frame Prev;
        if(Mode==0)M.Forward=Speed;
        if(Mode==1)M.Forward=-Speed;
        if(Mode==2)M.Turn=Speed;
        for(int N=0;N<Hz*6;++N)
        {
            M.Time=N/float(Hz);
            M.Cycle=Loop(M.Time*Speed/Stride);
            Frame F{};Solve(F,M);
            if(N)for(int I=0;I<4;++I)
            {
                if(!Prev.Planted[I]||!F.Planted[I])continue;
                const V A=Prev.J[19+I*3].At;
                V B=F.J[19+I*3].At;
                const float L=Speed/Hz;
                if(Mode==2)
                {
                    const float Y=L/TurnArc;
                    B=V{Cos(Y)*B.X-Sin(Y)*B.Y,Sin(Y)*B.X+Cos(Y)*B.Y,B.Z};
                }
                else B.X+=Mode==0?L:-L;
                Drift=std::max(Drift,(A-B).Len());++Checks;
            }
            Prev=F;
        }
    }
    std::fprintf(stderr,"%d consecutive foot pairs, worst stance error %.5f cm\n",Checks,Drift);
    if(Checks<20000||Drift>.004f)std::exit(7);
}
int main(int argc,char** argv)
{
    std::ifstream File;
    if(argc>1)File.open(argv[1]);
    Bounds(File,argc>1);
    Contact();
    Visibility();
}
