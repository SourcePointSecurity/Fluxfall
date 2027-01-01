#include "WingMap.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <limits>
int main(){
    using namespace WingMap;
    FMarkers Bad;
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    assert(!Bad.Add({NaN,0},0)&&!Bad.Add({0,NaN},1)&&!Bad.Add({1.e10,0},2));
    assert(!Bad.Add({1.,2.},-1)&&!Bad.Add({1.,2.},3));
    Bad.Protect({0,NaN});Bad.Watch({NaN,1});assert(!Bad.Active&&!Bad.Alert);
    int total=0,marked=0,clipped=0,crowds=0;
    double worst=0.;
    uint32_t R=71;
    auto Random=[&](double Width){R=1664525u*R+1013904223u;return (double(R)/4294967296.-.5)*2.*Width;};
    for(int N=0;N<480000;++N){
        FMarkers S;
        const FSpot Base=N%7==0?FSpot{}:N%7==1?FSpot{66.,54.}:FSpot{Random(140),Random(140)};
        if(N%4)S.Protect(N%3==1?Base:FSpot{Random(66),Random(54)});
        for(int K=0;K<N%16;K++)S.Watch(K%2==0?FSpot{Random(60.),Random(54.)}:Base);
        assert(S.Alert<=Warnings);
        for(int J=0;J<3;++J){
            const auto At=J==0||N%7<3?Base:N%7==3?FSpot{Base.X+Random(6),Base.Y+Random(6)}:FSpot{Random(132.),Random(108.)};
            const int Role=(N+J)%3;
            auto T=S;
            assert(S.Add(At,Role));
            assert(T.Add(At,Role));
            const auto Mark=S.Squad[J];
            FSpot P=Mark.Label;
            assert(T.Squad[J].Label.Dist2(P)==0.&&S.Filled==J+1);
            assert(P.Valid()&&Mark.Site.Valid());
            assert(std::abs(P.X)<=CapX&&std::abs(P.Y)<=CapY&&P.Dist2({})>=18.*18.);
            assert(std::abs(Mark.Site.X)<=CapX&&std::abs(Mark.Site.Y)<=CapY);
            assert((std::abs(At.X)>CapX||std::abs(At.Y)>CapY)==Mark.Edge);
            if(Mark.Edge){
                ++clipped;
                assert(std::abs(Mark.Site.X*At.Y-Mark.Site.Y*At.X)<1.e-8);
                assert(std::abs(std::abs(Mark.Site.X)-CapX)<1.e-8||std::abs(std::abs(Mark.Site.Y)-CapY)<1.e-8);
            }else assert(Mark.Site.Dist2(At)==0.);
            if(S.Active)assert(P.Dist2(S.Mission)>=17.*17.);
            for(int I=0;I<J;++I)assert(P.Dist2(S.Squad[I].Label)>=16.*16.);
            double length=std::sqrt(P.Dist2(Mark.Site));
            if(length>worst)worst=length;
            ++total;marked+=length>0.;crowds+=S.Crowd(P)>0.;
        }
        assert(!S.Add({0.,0.},1));
    }
    assert(total==1440000&&clipped>10000&&worst<=50.);
    std::printf("WingMap PASS badges=%d clipped=%d moved=%d hazardClose=%d longest=%.2f\n",total,clipped,marked,crowds,worst);
}