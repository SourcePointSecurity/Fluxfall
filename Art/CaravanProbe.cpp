// Portable host pose study. None of this program is linked into the game.
#include "CaravanDrive.h"
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <array>
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d, K %d frame %d\n",__LINE__,K,J); std::exit(1);}}while(false)
using namespace CaravanDrive;
static Input Act(int K,float T)
{
    Input A;A.Kind=K;A.Age=T;
    A.Walk=Window(.20f,.57f,T)*(1-Window(1.47f,1.84f,T));
    A.Step=T*(K==3?10:16);
    A.Bearing=18*std::sin(T*2);
    const float Alarm=K==1?1.15f:K==2?1.05f:1.35f;
    const float End=1.93f+Alarm;
    A.Tell=T<End?Unit((T-1.93f)/Alarm):T<5.04f?Unit((T-4.07f)/Alarm):0.f;
    A.Strike=T<End?0.f:Unit(1-(T-End)/.34f);
    A.Broken=T<5.04f?0.f:Unit(1-(T-5.04f)/.95f);
    A.Hurt=T<1.f?0.f:T<5.04f?Unit(1-(T-1)/.13f):Unit(1-(T-5.04f)/.13f);
    return A;
}
int main()
{
    for(int K=1;K<=3;++K)
    {
        float Reach=0,Peak=0,Error=0;
        int J=0;
        for(int Seq=0;Seq<2;++Seq)for(J=0;J<(Seq?22000:385);++J)
        {
            const float T=J/60.f;
            auto A=Act(K,T);
            if(Seq)
            {
                A.Walk=(J%11)*.1f;
                A.Bearing=float(J%360);
                A.Tell=J%4==0?(J%107)*.0094f:0;
                A.Strike=J%4==1?(J%73)/72.f:0;
                A.Broken=J%4==2?(J%99)/98.f:0;
                A.Hurt=(J%129)/128.f;
            }
            Frame Q;
            Solve(Q,A);
            const auto Eye=Q.Part[2].At;
            Error=std::max(Error,(Eye-Vec{20,0,164}).Length());
            CHECK(Error<6.f);
            CHECK(Q.Iris>.15f&&Q.Iris<5.f&&Q.Tools>=0&&Q.Tools<6.f);
            if(!Seq)std::printf("%d %d %.6g %.6g %.6g %.6g %.6g",K,J,Q.Iris,Q.Tools,A.Tell,A.Strike,A.Broken);
            for(int L=0;L<Parts(K);++L)
            {
                const auto& P=Q.Part[L];
                CHECK(std::isfinite(P.Pitch+P.Yaw+P.Roll+P.SX+P.At.Length()));
                CHECK(P.SX>.29f&&P.SX<2.05f&&P.At.Z>=0&&P.At.Z<224.f);
                Peak=std::max(Peak,P.At.Z);
                if(!Seq)std::printf(" %.6g %.6g %.6g %.6g %.6g %.6g %.6g",P.At.X,P.At.Y,P.At.Z,P.Pitch,P.Yaw,P.Roll,P.SX);
            }
            for(int S=0;S<2;++S)
            {
                const Vec U=Q.Socket[S];
                CHECK(U.Z>0&&U.Z<240);
                Reach=std::max(Reach,std::fabs(U.Y));
                if(!Seq)std::printf(" %.6g %.6g %.6g",U.X,U.Y,U.Z);
            }
            if(K==1)for(int L=0;L<4;++L)
            {
                const int N=3+L*3;
                for(int I=0;I<2;++I)CHECK((Q.Part[N+I].Reach(49)-Q.Part[N+1+I].At).Length()<.001f);
                CHECK(Q.Part[N+2].At.Z>=14);
            }
            if(K==2)for(int L=0;L<2;++L)CHECK((Q.Part[3+L].Reach(40)-Q.Part[5+L].At).Length()<.001f);
            if(K==3)for(int L=0;L<4;++L)CHECK(Q.Part[4+L].At.Z==23.f);
            if(!Seq)std::printf("\n");
        }
        std::fprintf(stderr,"%d PASS 22,385 pose samples. Eye deviation %.3fcm, socket |Y| %.2f, highest pivot %.2f\n",K,Error,Reach,Peak);
    }
}
