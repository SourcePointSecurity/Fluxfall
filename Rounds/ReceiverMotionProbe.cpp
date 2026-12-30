// Portable rendering guard. Build with C++17 and /I Source\Flux.
#include "ReceiverMotion.h"
#include "RivetCycle.h"
#include "Gunplay.h"
#include <cassert>
#include <set>
#include <array>
#include <algorithm>
#include <cstdio>

static constexpr unsigned Rates[]={20,24,30,45,60,72,90,120,144,165,240};
static int Grips=0,Poses=0,Flights=0;
static float MaxMove=0.f,MaxRoll=0.f,MaxTwist=0.f;
static void Check(const ReceiverMotion::FPose& V){
    for(float X:{V.X,V.Y,V.Z,V.Pitch,V.Yaw,V.Roll,V.FireElbow,V.SupportElbow,V.Settle,V.Finger})assert(std::isfinite(X));
    const float Cm=std::sqrt(V.X*V.X+V.Y*V.Y+V.Z*V.Z);
    assert(Cm<6.5f&&std::abs(V.Pitch)<7.f&&std::abs(V.Yaw)<5.f&&std::abs(V.Roll)<23.f);
    assert(V.Finger>=0&&V.Finger<=.32f&&V.FireElbow>=0&&V.SupportElbow>=0);
    MaxMove=std::max(MaxMove,Cm);
    MaxRoll=std::max(MaxRoll,std::abs(V.Roll));
    ++Poses;
}
static bool Equal(const Gunplay::FFeed& A,const Gunplay::FFeed& B){
    return A.X==B.X&&A.Y==B.Y&&A.Z==B.Z&&A.Pitch==B.Pitch&&A.Yaw==B.Yaw&&A.Roll==B.Roll&&
        A.SocketX==B.SocketX&&A.SocketZ==B.SocketZ;
}
int main(){
    namespace R=ReceiverMotion;
    static_assert(R::Count==61&&R::Count==Rivet::Families);
    std::set<std::array<int,8>> signatures;
    std::set<int> types;
    int wheels=0,feeds=0;
    for(int Id=0;Id<R::Count;++Id){
        const auto& P=R::Profile(Id);
        types.insert(int(P.Stroke));
        assert(P.Return>=100&&P.Return<=450&&P.Throw>=80&&P.Throw<=130);
        const bool Hold=Rivet::Ports[Id].Feed==Rivet::EFeed::Hold;
        wheels+=Hold;
        Rivet::FCycle Cycle;
        for(int j=0;j<25;++j)Cycle.Press(Id,.085f);
        assert(Cycle.Held==(Hold?6:0));
        for(uint32_t I=0;I<1024;++I){
            const auto A=Rivet::Launch(Id,I,false),B=Rivet::Launch(Id,I+1,true);
            assert(A.Side>100&&A.Side<300&&A.Up>0&&A.Up<260&&A.Pitch>240&&A.Pitch<1250);
            if(Rivet::Ports[Id].Feed==Rivet::EFeed::Belt)assert(A.Side>B.Side&&B.Up<0);
            ++Flights;
        }
        {
            R::FArm Arm;
            auto A=Arm.Sample(Id,.01f,0,0,0,true,1,.7f,false,1);
            auto B=Arm.Sample(Id,.05f,.05f,0,0,false,1,.7f,false,1);
            assert(A.Active()&&A.FireElbow>0);
            signatures.insert({int(A.X*100),int(A.Pitch*100),int(A.Roll*100),int(A.Y*100),
                int(B.X*100),int(B.Pitch*100),int(B.Roll*100),int(B.Y*100)});
            if(Id==0)assert(!A.X&&!A.Pitch);
            auto C=Arm;
            Arm.Advance(.09f);
            for(int j=0;j<9;++j)C.Advance(.01f);
            assert(std::abs(Arm.Bend-C.Bend)<1.e-5f&&std::abs(Arm.Speed-C.Speed)<1.e-4f);
        }
        for(unsigned Rate:Rates){
            const float Dt=1.f/Rate;
            for(float Trigger:{.011f,.046f,.103f,.241f,.68f}){
                R::FArm Arm;
                float Age=9.f,Wait=0.f;
                uint32_t Shot=0;
                for(unsigned i=0;i<Rate*4;++i){
                    const float Seconds=i*Dt,Aim=std::min(1.f,std::max(0.f,1.45f*std::sin(Seconds*3.75f)));
                    const float Reload=R::Clamp((Seconds-1.85f)*.9f);
                    const bool Press=Seconds<1.8f&&Wait<=0;
                    if(Press){Age=0;++Shot;Wait+=Trigger;}
                    auto V=Arm.Sample(Id,Dt,Age,Aim,Reload,Press,1.35f,.83f,Id==35&&(Shot&1u),Shot);
                    Check(V);
                    if(Aim>=.84f||Seconds>=3.1f)assert(!V.Active());
                    MaxTwist=std::max(MaxTwist,std::abs(Arm.Bend));
                    Age+=Dt;Wait-=Dt;
                }
            }
            R::FArm Cold,HoldArm;
            for(unsigned i=0;i<=Rate;++i){
                const float U=i*Dt;
                auto A=Cold.Sample(Id,Dt,U,0,0,i==0,1,1,false,1);
                auto B=HoldArm.Sample(Id,Dt,U,1,U,i==0,1,1,false,1);
                Check(A);Check(B);
                if(i==Rate)assert(!A.Active());
                if(!i)assert(A.Active());
                assert(!B.Active());
            }
        }
        for(float Grip:{0.f,1.f})for(bool Back:{true,false}){
            auto Reach=R::Reach(Id,Grip,Back);
            assert(!Reach.Forward&&!Reach.Outside&&!Reach.Lower&&!Reach.Roll&&!Reach.Yaw);
        }
        if(Gunplay::Detachable(Id)){
            ++feeds;
            for(int Step=0;Step<=1000;++Step){
                const double D=Step*.001;
                auto A=Gunplay::Feed(Id,D,true),B=Gunplay::Feed(Id,D,false),C=Gunplay::Feed(Id,D,true,false);
                assert(std::isfinite(A.Yaw)&&std::isfinite(B.X));
                if(Step==0||Step==1000)assert(Equal(A,B)&&Equal(A,C));
                if(D<=((Id==1||Id==52||Id==54||Id==58)?.13:.25))assert(Equal(A,C));
                if(D>=.4&&D<=.9)assert(!Equal(A,B));
                ++Grips;
            }
        }
    }
    assert(signatures.size()==61&&types.size()==13&&wheels==3&&feeds==26);
    std::printf("Receiver motion PASS. Families %zu, actions %zu, poses %d, feed samples %d, wheels %d, flights %d, maximum additive motion %.3f cm / %.3f deg, spring %.3f\n",
        signatures.size(),types.size(),Poses,Grips,wheels,Flights,MaxMove,MaxRoll,MaxTwist);
}

