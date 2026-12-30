// Legacy tactics constants return integral literals from float functions.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4244)
#endif
#include "Tactics.h"
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include "MechMotion.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
using namespace Mech;
double Pulse(int I,int A,int B,int C)
{
    if(I<=A||I>=C)return 0.;
    return LineMotion::Ease(float(I<B?double(I-A)/(B-A):double(C-I)/(C-B)));
}
FTrack Take(int I)
{
    FTrack T;
    T.Age=I/30.;T.Step=Turn*(I/25.);
    T.Pace=Pulse(I,0,19,40)+Pulse(I,93,109,120);
    T.Lean=std::sin(T.Age*3.7)*T.Pace;
    T.Sight=9.*std::sin(T.Age*2.);
    T.Wind=Pulse(I,29,57,63);T.Shot=Pulse(I,57,65,78);
    T.Charge=Pulse(I,59,64,71);
    T.Hurt=Pulse(I,76,79,87);T.Stun=Pulse(I,77,83,97);
    T.Open=Pulse(I,77,81,104);T.Super=true;
    return T;
}
int VisibleIris(const FPose& P,int K,int Tick)
{
    const auto& Eye=P.Body[3];
    const auto Lens=P.Map(Eye.Joint,Eye.At);
    const FPoint Shooter{K==Headsman?313.:664.,32.*std::sin(Tick*.09),64.-Spec(K).Altitude};
    const auto Ray=Lens-Shooter;
    const auto Dot=[](FPoint A,FPoint B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;};
    const double Range=std::sqrt(Dot(Ray,Ray));
    const auto Axis=Ray*(1./Range);
    double Best=Range+1.;
    int Slot=-1;
    for(int I=0;I<P.Spheres;++I){
        const auto& Ball=P.Body[I];
        const auto V=P.Map(Ball.Joint,Ball.At)-Shooter;
        const double T=Dot(V,Axis);
        const double D=Ball.Radius*Ball.Radius-Dot(V,V)+T*T;
        if(D<0)continue;
        const double Entry=T-std::sqrt(D);
        if(Entry>=0&&Entry<Best){Best=Entry;Slot=I;}
    }
    return Slot==3;
}
int Probe()
{
    assert(Cut(106,88,.6f,.48f,378)&&!Cut(106,88,.47f,.48f,378));
    assert(!Cut(410,91,.99f,.48f,378)&&!Cut(171,172,.99f,.48f,378));
    assert(!Valid(0)&&!Valid(6)&&!Air(0)&&!Heavy(0));
    assert(Sound(0,Arrival)<0&&Sound(Headsman,6)<0);
    assert(Required(Grave,2)==2&&Required(Headsman,5)==2&&Required(Wing,2)==1);
    assert(Move(Grave,2).Lanes==4&&Move(Sun,2).Lanes==3&&Move(Wing,2).Lanes==5);
    assert(Reinforce(1)==1.f&&Reinforce(9999)==Reinforce(22));
    assert(Capacity(1,false)==1&&Capacity(8,false)==2&&Capacity(12,true)==3);
    for(int K=1;K<=Last;++K)for(int P=0;P<3;++P){
        const auto A=Move(K,P);
        for(int I=0;I<A.Lanes;++I)for(int J=0;J<I;++J){
            const auto L=Aim(K,P,I),R=Aim(K,P,J);
            const double D=std::hypot(double(L.Along-R.Along),double(L.Across-R.Across));
            assert(D>=100.);
            if(K==Grave||K==Sun)assert(D>A.Width*2.);
        }
    }
    int Total=0;
    for(int J=0;J<3;++J)for(int Level=1;Level<=1200;++Level){
        FSeat A;
        A.Journey=J;A.Stage=Level;A.Round=Level%3;A.Seed=LineMotion::Mix(3381u*unsigned(Level)+unsigned(J));A.Safe=true;
        unsigned Mix=0;
        for(int Seat=0;Seat<65;++Seat){
            A.Ordinal=Seat;
            const int Id=Pick(A);
            assert(Id==Pick(A));
            auto Closed=A;
            Closed.Safe=false;assert(!Pick(Closed));
            Closed=A;Closed.Active=Capacity(Level,J==2);assert(!Pick(Closed));
            Closed=A;Closed.Occupied=~0u;assert(!Pick(Closed));
            if(!Id)continue;
            assert(Valid(Id)&&Seat>=2);
            if(Level>=5)assert(Id!=A.Current);
            Closed=A;Closed.Occupied=1u<<Id;assert(Pick(Closed)!=Id);
            ++A.Spawned;A.Current=Id;Mix|=1u<<Id;++Total;
        }
        assert(Mix);
    }
    return Total;
}
}
int main(int Count,char** Args)
{
    using namespace Mech;
    const bool Emit=Count==2&&std::strcmp(Args[1],"--pose")==0;
    int Frames=0,Links=0,Hits=0,Casts=0;
    const int Appointments=Probe();
    for(int K=1;K<=Last;++K){
        const auto Rest=Sample(K,{});
        assert(Rest.Count==Spec(K).Joints&&Rest.Count<=Parts&&Rest.Spheres>=8&&Rest.Spheres<=Contacts);
        assert(Rest.Body[3].Joint==1);
        for(int I=0;I<6;++I)assert(Sound(K,I)==1680+(K-1)*6+I);
        for(int Clock=0;Clock<3;++Clock){
            const auto A=Move(K,Clock);
            assert(A.Wind>.69f&&A.Rest>1.4f&&A.Power>0&&A.Power<=23.f&&A.Lanes>=1&&A.Lanes<=5);
            for(unsigned Seen=0;Seen<32;++Seen)for(unsigned Later=0;Later<32;++Later){
                FLock C;
                C.Begin(K,Clock,Seen);C.Cull(Later);
                const unsigned Paid=C.Spend(~0u,true);
                assert(Paid==(Seen&Later&((1u<<A.Lanes)-1u)));
                assert(!C.Spend(~0u,true));
                C.Begin(K,Clock,~0u);
                assert(!C.Interrupt(false,false));
                for(int J=1;J<Required(K,Clock);++J)assert(!C.Interrupt(true,false));
                assert(C.Interrupt(true,false)&&!C.Spend(~0u,true));
                C.Begin(K,Clock,1);assert(C.Interrupt(false,true)&&!C.Spend(~0u,true));
                C.Begin(K,Clock,1);assert(!C.Spend(~0u,false));++Casts;
            }
        }
        int Iris=0;
        for(int Tick=0;Tick<2400;++Tick){
            FTrack T=Take(Tick%120);
            if(Tick>=120){
                T.Quiet=bool(Tick&1);T.Super=bool(Tick&2);T.Tight=(Tick&4)?1.:0.;
                T.Sight=37.*std::sin(Tick*.011);T.Lean=std::cos(Tick*.087);
                T.Age=Tick/60.;T.Step=Tick*.17;
            }
            const auto P=Sample(K,T);
            Iris+=VisibleIris(P,K,Tick);
            assert(P.Count==Rest.Count&&P.Spheres==Rest.Spheres);
            for(int I=0;I<P.Count;++I){
                const auto& J=P.Link[I];
                assert(J.Parent>=-1&&J.Parent<I&&J.Parent==Rest.Link[I].Parent);
                const auto X=P.Map(I,{8,0,-5});
                assert(std::abs(X.X)<350&&std::abs(X.Y)<350&&std::abs(X.Z)<390);
                if(Emit&&Tick<120)std::printf("%d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f\n",
                    K,Tick,I,J.Parent,J.At.X,J.At.Y,J.At.Z,J.Pitch,J.Yaw,J.Roll);
                if((K==Grave&&(I==10||I==13||I==16||I==19))||(K==Headsman&&(I==14||I==17))){
                    const auto A=P.Map(I,{0,0,0}),B=P.Map(I,{12,0,0}),C=P.Map(I,{0,12,0});
                    assert(std::abs(A.Z-B.Z)<1.e-5&&std::abs(A.Z-C.Z)<1.e-5);
                    assert(A.Z>=-76.01&&A.Z<-52.);
                }
                ++Links;
            }
            for(int I=0;I<P.Spheres;++I){
                const auto& Ball=P.Body[I];
                assert(Ball.Joint>=0&&Ball.Joint<P.Count&&Ball.Radius>0&&Ball.Radius<=55);
                const auto C=P.Map(Ball.Joint,Ball.At);
                assert(std::abs(C.X)<340&&std::abs(C.Y)<340&&std::abs(C.Z)<390);
                ++Hits;
            }
            ++Frames;
        }
        if(!Emit)std::printf("  Frame %d frontal lens entries %d/2400\n",K,Iris);
        assert(Iris>=1800);
    }
    if(!Emit)std::printf("PASS Mech species=%d frames=%d joints=%d collision=%d attacks=%d placements=%d\n",
        Last,Frames,Links,Hits,Casts,Appointments);
}
