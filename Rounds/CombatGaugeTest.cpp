#include "CombatGauges.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <limits>

int main()
{
    using namespace CombatGauges;
    constexpr float MaxSeconds=.84f;
    int VitalsCases=0,Weapons=0,Frames=0;
    constexpr float Epsilon=0.000004f;
    for(float Cap:{1.f,65.f,100.f,130.5f,3985.f,999999.f})
    for(int Value=0;Value<=100;++Value)
    for(int Hit=0;Hit<=100;Hit+=5)
    for(bool Reduced:{false,true}){
        const float Prior=Cap*Hit/100.f;
        const float Current=Cap*Value/100.f;
        const auto Base=Vitals(Current,Cap,Current,Prior,Prior,0.f,Reduced);
        assert(Base.Health>=0.f&&Base.Health<=1.f&&Base.Barrier==Base.Health);
        assert(Base.Critical==(Value>0&&Value<32));
        assert(Base.Damage==Base.Absorbed);
        if(Current>=Prior||!Value)assert(Base.Damage==0.f);
        else assert(Base.Damage>0.f);
        for(int Hz:{12,23,30,59,60,90,120,144,240}){
            auto Prev=Base;
            for(int I=1;I<=Hz;++I){
                const float Age=float(I)/float(Hz);
                const auto V=Vitals(Current,Cap,Current,Prior,Prior,Age,Reduced);
                assert(V.Health==Base.Health&&V.Barrier==Base.Barrier);
                assert(V.Damage>=0.f&&V.Damage<=Prev.Damage+Epsilon);
                assert(V.Health+V.Damage<=1.f+Epsilon&&V.Barrier+V.Absorbed<=1.f+Epsilon);
                assert(V.Opacity>=0.f&&V.Opacity<=Prev.Opacity+Epsilon);
                if(Age>=MaxSeconds)assert(!V.Opacity&&!V.Damage&&!V.Absorbed);
                if(Reduced&&Age<MaxSeconds)assert(Base.Damage==V.Damage);
                Prev=V;
                ++Frames;
            }
        }
        ++VitalsCases;
    }
    static_assert(Vitals(50,100,0,65,20,-1.f).Damage==0.f);
    static_assert(Vitals(100,100,0,100,25,.1f).Absorbed==.25f);
    static_assert(Vitals(100,100,0,100,25,.1f).Damage==0.f);
    static_assert(Vitals(90,100,20,60,15,.1f).Damage==0.f);
    static_assert(Vitals(90,100,20,60,15,.1f).Absorbed==0.f);
    constexpr float NaN=std::numeric_limits<float>::quiet_NaN();
    static_assert(Fraction(NaN,0.f)==0.f&&Fraction(3.f,NaN)==0.f);
    for(int Size=1;Size<=2048;Size++)
    for(int Rounds=-1;Rounds<=Size+1;++Rounds){
        const auto M=Weapon(Rounds,Size,0,2.3f);
        assert(M.Fill>=0.f&&M.Fill<=1.f&&M.Notch>=0.f&&M.Notch<=.2f);
        assert(!M.Tenths);
        assert((M.State==EReserve::Low)==(Rounds>0&&Rounds*5<=Size));
        assert((M.State==EReserve::Loaded)==(Rounds*5>Size));
        assert((M.State==EReserve::Empty)==(Rounds<=0));
        ++Weapons;
    }
    for(int Ms=1;Ms<7500;++Ms){
        const float Left=Ms*.001f;
        const auto M=Weapon(12,30,Left,4.f);
        assert(M.State==EReserve::Cycling&&M.Notch==0.f&&M.Fill>=0.f&&M.Fill<=1.f);
        assert(M.Tenths>=1&&M.Tenths*.1f>=Left-.0001f&&M.Tenths*.1f<=Left+.1001f);
    }
    static_assert(Weapon(0,1,0.f,0.f).State==EReserve::Empty);
    static_assert(Weapon(1,1,0.f,0.f).State==EReserve::Loaded);
    static_assert(Weapon(4,0,0.f,0.f).Fill==0.f);
    static_assert(Weapon(4,20,1.2f,0.f).Fill==0.f);
    static_assert(Weapon(4,20,10000.f,1.f).Tenths==999);
    std::printf("CombatGauges PASS vitals=%d frames=%d magazines=%d reloads=7499\n",VitalsCases,Frames,Weapons);
}
