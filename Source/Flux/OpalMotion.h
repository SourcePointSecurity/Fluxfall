#pragma once
#include "SummitAct.h"

// Local space in cm. Role 0 is the queen, 1 and 2 are her two dancers.
// The same solver supplies Blender keys, projectile sockets and weak points.
namespace OpalAct
{
using namespace SummitAct;
constexpr int Count(int Role){return !Role?32:(Role==1||Role==2)?12:0;}
constexpr float Side(int J){return J?1.f:-1.f;}
inline float Sway(float T){return .73f*Wave(T)+.27f*Wave(1.83f*T+.32f);}
inline void Conduct(const FState& I,FPose& O,float Dt,float Fold=0)
{
    auto& D=O.Drive;
    D.Advance(I,Dt);
    const float T=I.Age, Beat=T*2.34f, Act=float(I.Phase);
    const float Spread=D.Major, Stagger=D.Guard, Hurt=D.Hit;
    const float Open=I.Open>0?.86f+.14f*Stagger*Ease(I.Open*6):0;
    const float Snap=D.Smash[0]+D.Smash[1];
    const float Wavelet=6*Sway(T*1.83f)-11*Hurt;
    const float Spine=6*Sway(T*1.44f);
    const V Heart={-13*Spread-9*Hurt+7*Snap,Spine,266+Wavelet+21*Spread-41*Stagger-23*Fold};
    O.J[0]={Heart,-2*Hurt,0,Spine*.43f};
    Emit(O,0,Heart+V{111,0,0},I.Aim*.31f,0,8*Wave(T),45);
    O.Body[0]={Heart+V{-1,0,-114},77};
    O.Body[1]={Heart+V{-2,0,18},101};
    O.Bodies=2;
    const V Head=Heart+V{1+13*Stagger+6*Sway(T*1.37f),4*Wave(T*2),115+6*Sway(T*1.31f)};
    const float Facial=I.Aim*.61f-11*Stagger+10*Spread-7*Snap-14*Fold;
    O.J[21]={Head,Facial,6*Wave(T*.93f),-Spine};
    O.J[8]={Head+V{-56,0,59},0,0,8*Wave(T)+D.Turn*10+30*Spread-35*Fold};
    O.J[31]={Heart+V{-70,0,25},9,0,Spine};
    for(int J=0;J<2;++J)
    {
        const float S=Side(J),Load=D.Lock[J],Fall=D.Sag[J],Punch=D.Smash[J];
        const float Grace=Wave(Beat+S*.8f);
        const float Arc=Wave(Beat*.61f+S);
        const V Base=Heart+V{0,68*S,28};
        const V Elbow=Heart+V{9-18*Load,S*(133+17*Load+6*Grace),-33+12*Grace+58*Load-14*Fall};
        const V Tip=Heart+V{139+46*Punch-8*Load,S*(182+21*Load+13*Arc-23*Punch-13*Fall-43*Fold),
                          -11+11*Grace+53*Load-35*Fall-12*Punch+53*Fold};
        Emit(O,J+1,Tip,I.Aim*.5f-9*Fall,-S*8,S*(24*Grace+55*Load),39);
        O.J[4+J]={O.Target[0]+V{15-46*Open,S*(41+30*Open),0},0,S*17*Open,-S*9*Open};
        O.J[6+J]={Tip,0,-S*6,S*(19*D.Turn+83*Load-34*Punch)};
        O.J[9+3*J]=Span(Base,Elbow,100);
        O.J[10+3*J]=Span(Elbow,Tip,100);
        O.J[11+3*J]={Tip+V{-21,0,10},31*Punch-8*Load,0,S*(19+9*Grace+8*Load-33*Punch+117*Fall-58*Fold)};
        // Staggered movement through the hinge chain is visible even in profile.
        const float Bloom=Act*5+13*Spread-19*Stagger-4*Snap;
        for(int K=0;K<3;++K)
        {
            const float F=float(K);
            const V Root=Heart+V{-67-19*F,S*(46-9*F),67-34*F};
            const float Angle=51-32*F+Bloom*(1-.74f*F)+5*Wave(Beat-F*.73f+S*.29f)-(34-29*F)*Fold;
            O.J[15+J*3+K]={Root,2*Grace+S*3,-S*(3+4*Arc+3*F+5*Spread+(37-8*F)*Fold),-S*Angle};
        }
        O.J[22+J]={Head+V{1,S*31,74},Facial+6*Sway(T+S),0,S*(10*Arc+8*Load)};
    }
    // A seahorse tail curls into a spiral. Transport the frame from the
    // centre rather than a world axis so the ridge cannot flip at vertical.
    V Tip=Heart+V{0,0,-58};
    for(int K=0;K<6;++K)
    {
        const float F=float(K),Angle=(-4+F*49+Wave(Beat-F*.83f)*(4+F*.9f)+2*Act+7*Spread)*Rad;
        const float Thick=1-.083f*F;
        const V Next=Tip+V{-8-1.6f*F,Wave(Angle)*(79-7*F),-std::cos(Angle)*(73-7*F)*(1-.31f*Ease((253-Heart.Z)/36))};
        auto& J=O.J[24+K];J=Span(Tip,Next,100);
        J.Y=J.Z=Thick;
        J.Roll=std::atan2(-Wave(J.Yaw*Rad),-Wave(J.Pitch*Rad)*std::cos(J.Yaw*Rad))/Rad;
        Tip=Next;
    }
    O.J[30]={Tip,-26+12*Wave(T*2),-88+15*Wave(T*2.13f),82,.72f,.72f,.72f};
}
inline void Dance(const FState& I,FPose& O,float Dt)
{
    auto& D=O.Drive;D.Advance(I,Dt);
    const float T=I.Age,Walk=I.Stride,Step=I.Step;
    const float Lift=Ease(I.Charge),Strike=Ease(I.Strike/.42f),Hit=D.Hit;
    const float Bob=Wave(T*3.3f);
    if(I.Kind==1)
    {
        const V P={7*Strike-5*Hit,3*Walk*Wave(Step),98+2*Bob+4*Walk*Wave(Step*2)-8*Lift+8*Strike};
        O.J[0]={P,-4*Hit-7*Strike,0,4*Wave(Step)*Walk};
        Emit(O,0,P+V{17,0,54+4*Lift},-9*Lift+I.Aim*.5f,0,-3*Bob,12);
        for(int J=0;J<2;++J)
        {
            const float S=Side(J);
            O.J[10+J]={P+V{3,S*30,5},14+48*Lift+4*Bob-31*Strike,S*(24+10*Lift-28*Strike),S*23*Lift};
            for(int K=0;K<2;++K)
            {
                const float X=Side(K),U=Step+((K+J)%2)*Half;
                const float Flex=Walk*Bound(Wave(U));
                const V Pad={X*24+18*Walk*std::cos(U),S*(25+6*Lift),5.9f+16*Flex+4*Strike};
                const V Knee=P+V{X*(36+5*Walk*Wave(U)),S*(40+2*Bob),-18+9*Flex};
                const int N=2+4*J+2*K;
                O.J[N]=Span(P+V{X*11,S*12,-11},Knee,100);
                O.J[N+1]=Span(Knee,Pad,100);
            }
        }
    }
    else
    {
        const V P={-9*Strike-4*Hit,3*Wave(Step)*Walk,123+5*Bob+5*Lift-6*Strike};
        O.J[0]={P,3*Bob-6*Walk,0,4*Wave(Step)*Walk};
        Emit(O,0,P+V{40,0,26},I.Aim*.61f,0,23*Lift,16);
        for(int J=0;J<2;++J)
        {
            const float S=Side(J);
            O.J[10+J]={P+V{-3,S*25,9},14*Walk,S*(14*Wave(T*6)+9*Strike),S*(19*Wave(T*6)-26*Lift+39*Strike)};
            for(int K=0;K<2;++K)
            {
                const float X=Side(K),U=T*3+S+K;
                const V Start=P+V{X*8,S*11,-26};
                const V Knot=Start+V{X*(14+4*Wave(U))-17*Walk,S*(14+4*Wave(U)+14*Lift),-35+3*Bob+5*Lift};
                const int N=2+4*J+2*K;
                O.J[N]=Span(Start,Knot,100);
                O.J[N+1]=Span(Knot,Knot+V{X*9-17*Walk,S*(6+9*Wave(U-.7f)+8*Strike),-36+4*Wave(U)},100);
            }
        }
    }
}
}
