#include "Spindrift.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main(){
    using namespace Breakshore;
    using namespace Spindrift;
    unsigned waves=0,arrows=0;
    double maxLag=0.,peak=0.;
    for(int I=0;I<Spindrift::Count;++I){
        const auto A=Paint(EStyle(I));
        for(float C:{A.Guide,A.Taper,A.Round,A.Fade})assert(C>=0.f&&C<=1.f);
        assert(A.Width>=1.f&&A.Width<=3.f);
    }
    for(int Tick=0;Tick<1280;++Tick){
        const double U=Tick/1280.;
        assert(EndFade(U)>=0.&&EndFade(U)<=1.&&std::abs(EndFade(1.-U)-EndFade(U))<1e-10);
        for(int Seat=0;Seat<48;++Seat)for(double Motion:{.35,1.})for(bool Follow:{false,true}){
            FNode Last{};
            for(int J=0;J<=Breaks;++J){
                const auto V=Roll(Seat,U,Motion,J,Follow);
                assert(InShallows(V.X,V.Y,V.Z,Bank(Strand,V.X,Seat)));
                assert(V.Z>=5.&&V.Z<=19.&&(!J||V.Y-Last.Y>15.));
                assert(CatchTide(Strand,U,V.X,350.,0.));
                if(!Follow){
                    const double Y=V.Y;
                    const double Offset=std::abs(V.X-Breaker(U)-26.*std::sin(Y*.016+Seat));
                    if(Offset>maxLag)maxLag=Offset;
                    if(V.Z>peak)peak=V.Z;
                }
                Last=V;++waves;
            }
        }
        for(int Row=0;Row<4;++Row)for(int S:{-1,1}){
            FNode Last{};
            for(int J=0;J<=Turns;++J){
                const auto V=Dart(U,Row,S,J);
                assert(J==0||(V.X>Last.X&&std::abs(V.Y)<std::abs(Last.Y)));
                assert(V.Y*S>=0.);
                if(J==Turns)assert(!V.Y);
                assert(InShallows(V.X,V.Y,V.Z,330.)&&CatchTide(Delta,U,V.X,330.,300.));
                Last=V;++arrows;
            }
        }
    }
    assert(!EndFade(0.)&&!EndFade(1.)&&maxLag<30.&&peak>18.);
    std::printf("Spindrift PASS styles=%d crest=%u arrow=%u max_lag_cm=%.2f peak_cm=%.2f\n",int(Spindrift::Count),waves,arrows,maxLag,peak);
}
