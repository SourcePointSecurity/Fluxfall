#include "TandemGears.h"
#include <cstdio>
#include <cassert>
#include <array>
using namespace TandemMark;
struct Buffer : std::array<int,3> { bool IsValidIndex(int I)const{return I>=0&&I<3;} };
struct Save
{
    int JourneyId,PeakCrest;
    Buffer PeakWins;
    struct Record{Buffer Won,Best;} Tandem;
};
int main()
{
    int Audits=0;
    for(int J=0;J<3;++J)for(int Crest=-2;Crest<=5;++Crest)for(int Z=0;Z<3;++Z)
    for(int Wins=-1;Wins<6;++Wins)for(int Raid=-1;Raid<=6;++Raid)for(int Best=-1;Best<=14;++Best)
    {
        Save P{};
        P.JourneyId=J;P.PeakCrest=Crest;P.PeakWins[Z]=Wins;
        P.Tandem.Won[Z]=Raid;P.Tandem.Best[Z]=Best;
        const int Want=J==1&&Crest==Z+1&&Wins>=2&&Raid>0&&Raid<Wins?Z+(Best==12&&Wins>=4?3:0):-1;
        assert(Key(P)==Want);++Audits;
    }
    int Poses=0;
    for(int I=0;I<6;++I)for(int J=0;J<180*120;++J)
    {
        const double T=J/120.;
        auto M=Sample(I,T,std::fmod(T,1.),J%240<48?.4-(J%240)/120.:0.);
        assert(M.Lift>=.45 && M.Lift<=.705 && std::isfinite(M.Yaw)&&M.Glow>=9&&M.Glow<=22);
        auto B=Sample(I,T+180.,std::fmod(T,1.),J%240<48?.4-(J%240)/120.:0.);
        assert(std::abs(std::remainder(M.Yaw-B.Yaw,360.))<.00001);
        ++Poses;
    }
    assert(Safe(40,10,-5)&&!Safe(38,0,6)&&!Safe(14,21,21));
    for(int F=0;F<120;++F)for(int K=0;K<6;++K)
    {
        const double T=F/30.;
        const auto M=Sample(K,T,T>=1&&T<2?T-1.:0.,F>=84&&F<96?(96-F)/30.:0.);
        std::printf("%d %d %.8f %.8f %d\n",K,F+1,M.Yaw,M.Lift,M.Glow);
    }
    std::fprintf(stderr,"PASS %d equipment states, %d animation samples\n",Audits,Poses);
}
