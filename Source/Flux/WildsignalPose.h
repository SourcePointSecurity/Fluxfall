#pragma once
#include <cmath>

// Centimetre rig local to the hostile actor. Forward X, right Y, up Z.
// Bind and solve use the same hierarchy as Art/Wildsignal.py. This file is
// independent of UE to permit exhaustive motion sweeps and Blender animation
// exports without duplicating the attack, wing or leg mechanics.
namespace WildsignalPose
{
constexpr int Capacity=14;
constexpr float Rad=0.01745329251994329577f, Deg=57.295779513082320877f;
constexpr float Femur=26.f, Tibia=38.f, StepLength=97.f;
struct FPoint { float X=0,Y=0,Z=0; };
struct FJoint {
    int Parent=-1;
    FPoint At;
    float Pitch=0,Yaw=0,Roll=0;
    FPoint Map(FPoint P) const
    {
        const float SP=std::sin(Rad*Pitch),CP=std::cos(Rad*Pitch);
        const float SR=std::sin(Rad*Roll),CR=std::cos(Rad*Roll);
        const float SY=std::sin(Rad*Yaw),CY=std::cos(Rad*Yaw);
        const float Y=P.Y*CR+P.Z*SR,Z=P.Z*CR-P.Y*SR,X=P.X*CP-Z*SP;
        return {At.X+X*CY-Y*SY,At.Y+X*SY+Y*CY,At.Z+P.X*SP+Z*CP};
    }
};
struct FSample {
    FJoint Link[Capacity];
    int Size=0,Socket=0;
    FPoint Tip;
    FPoint Map(int I,FPoint P) const
    {
        for(int K=0;K<Size&&I>=0;++K){
            P=Link[I].Map(P);
            I=Link[I].Parent;
        }
        return P;
    }
};
constexpr int Count(int Kind){return Kind==1?11:Kind==2?14:Kind==3?13:0;}
constexpr float Clamp(float V,float Lo,float Hi){return V<Lo?Lo:V>Hi?Hi:V;}
constexpr float Unit(float V){return Clamp(V,0.f,1.f);}
inline float Arc(float T){return T>0&&T<1?std::sin(T*3.14159265359f):0.f;}

// A separate tripod solution for each foot keeps its tip planted as the
// thorax pitches and translates during the attack. +X is the link axis.
// Leg motion is in actor space, so inherited rotations cannot lift the feet.
inline void Leg(FSample& R,int N,FPoint Hip,FPoint Foot)
{
    const float X=Foot.X-Hip.X,Y=Foot.Y-Hip.Y,Z=Foot.Z-Hip.Z;
    const float H=std::sqrt(X*X+Y*Y),D=std::sqrt(H*H+Z*Z);
    const float Ax=std::atan2(Z,H);
    const float Reach=Clamp(D,Tibia-Femur+.001f,Tibia+Femur-.001f);
    const float Bend=std::acos(Clamp((Femur*Femur+Reach*Reach-Tibia*Tibia)/(2*Femur*Reach),-1.f,1.f));
    const float Yaw=Deg*std::atan2(Y,X);
    R.Link[N]={-1,Hip,Deg*(Ax+Bend),Yaw,0.f};
    const auto Knee=R.Link[N].Map({Femur,0,0});
    R.Link[N+1]={-1,Knee,Deg*std::atan2(Z-Femur*std::sin(Ax+Bend),H-Femur*std::cos(Ax+Bend)),Yaw,0.f};
}

template<class T>
FSample Sample(int Kind,const T& P)
{
    FSample R;
    R.Size=Count(Kind);
    if(!R.Size)return R;
    auto& L=R.Link;
    const float Tm=P.Still?0.f:P.Age,Walk=P.Still?0.f:P.Phase;
    const float Shot=Unit(P.Shot),Hit=Unit(P.Hit),Wind=Unit(P.Wind),Load=Unit(P.Launch);
    const float Jump=Arc(P.Air),Heel=Unit(P.Land),Stun=Unit(P.Stun),Shield=Unit(P.Guard);
    const float Bank=Clamp(P.Lean,-1,1),Sight=Clamp(P.Pitch,-44,38);
    const float Pace=P.Still?0.f:Unit(P.Speed/390.f)*(1-.76f*Stun);
    const float Bob=std::sin(Tm*3.1f),Twitch=std::sin(Tm*7.2f);
    if(Kind==2){
        const float Push=Unit(Load+.84f*Heel);
        const float Rise=8.f*Jump-9.f*Push;
        const float Dip=Shield*4.f+Stun*2.5f;
        L[0]={-1,{-4*Load+3*Jump-4*Hit,-1.9f*Bank,-49+Rise+.85f*Bob+1.8f*Pace*std::sin(2*Walk)-Dip},
              -5*Push+9*Jump+5*Hit-3*Stun,1.6f*Pace*std::sin(Walk),Bank*5+3*Hit};
        const float Bite=Unit(Wind+Jump);
        L[1]={0,{29+5*Bite-4*Shot,0,1},Sight*.43f+9*Bite-8*Shot-6*Shield-8*Stun,3*Twitch*(1-Wind),0};
        R.Socket=1;R.Tip={47,0,-2};
        const float Travel=P.Still?0.f:Unit(P.Speed/126.f);
        const float March=Travel*(1-Jump)*(1-Push)*(1-.68f*Stun);
        for(int J=0;J<6;++J){
            const float Side=J<3?-1.f:1.f;
            const int Row=J%3-1;
            const float Cycle=Walk/6.28318530718f+(J%2?.5f:0.f);
            const float Tripod=Cycle-std::floor(Cycle);
            constexpr float Swing=.55f,Extent=(1.f-Swing)*StepLength*.5f;
            const float Lift=Arc((Tripod-.025f)/.5f);
            const FPoint Hip=L[0].Map({27.f*Row,Side*(Row?16.f:19.f),-3});
            // During stance, negate the actual distance traversed by the
            // actor per cycle. The faster return swing lifts a tripod over
            // the other three toes. Floor Z -85 leaves 4 mm of tip clearance.
            const float Reach=Row*(46.f+4*Push-6*Jump);
            const float Stride=March*(Tripod<Swing?-Extent*std::cos(3.14159265359f*Tripod/Swing):
                                       Extent-(Tripod-Swing)*StepLength);
            const FPoint Foot={Reach+Stride-12*Jump,Side*((Row?42.f:51.f)+3*Push-7*Jump),
                               -84.6f+11*March*Lift*Lift+24*Jump};
            Leg(R,2+2*J,Hip,Foot);
        }
        return R;
    }

    const bool Heavy=Kind==3;
    const float Fold=Unit(P.Fold+.81f*Stun+.35f*Shield+.25f*Load);
    const float Recoil=Shot+Hit*.58f;
    const float Wave=Tm*(Heavy?5.45f:20.f);
    const float Flap=P.Still?0:(1-.69f*Fold-.38f*Pace)*(1-.3f*Stun);
    const float Bend=5.3f*Load-8*Jump-8*Stun+3.7f*Hit+4.5f*Shot;
    const float BodyAngle=Sight*.26f-7*Pace+Bend+1.8f*Bob;
    L[0]={-1,{-4*Recoil-3*Load,0,(Heavy?2.6f:1.8f)*Bob-5*Load-3*Stun},
          BodyAngle,(1-Wind)*1.7f*Twitch,15*Bank+Hit*9};
    L[1]={0,{Heavy?29.f:17.f,0,1},Sight*.49f-BodyAngle*.6f-5*Hit-7*Stun,(1-Wind)*2*Bob,-8*Bank};
    L[2]={0,{(Heavy?24.f:18.f)-Shot*(Heavy?6.f:4.f),0,Heavy?-19.f:-11.f},
          Sight-BodyAngle+4*Shot,0,-13*Bank};
    R.Socket=2;R.Tip={Heavy?57.f:46.f,0,0};
    L[3]={0,{Heavy?-27.f:-15.f,0,1},9*Pace+5*Bob+8*Wind-10*Shot,Bank*12+3*Twitch,0};
    L[4]={3,{Heavy?-48.f:-26.f,0,0},9*std::sin(Tm*4.7f-.42f)-14*Wind+13*Hit,Bank*15+6*Bob,0};
    for(int I=0;I<2;++I){
        const float Side=I?1.f:-1.f;
        const int N=5+2*I;
        const float Up=(Heavy?14.f:24.f)*Flap*std::sin(Wave)+(Heavy?8.f:4.f)+8*Wind+18*Fold;
        const float Feather=(Heavy?12.f:21.f)*Flap*std::sin(Wave-.75f)-9*Pace-15*Fold;
        L[N]={0,{6,Side*(Heavy?19.f:13.f),Heavy?11.f:7.f},2+6*Wind+5*Flap*std::cos(Wave),
              Side*(Pace*9+Fold*24-3*Wind),-Side*Up+Bank*5};
        L[N+1]={N,{Heavy?-16.f:-4.f,Side*(Heavy?62.f:42.f),4},
              2*Flap*std::cos(Wave),Side*(Fold*36+6*Shield),-Side*Feather};
        L[9+I]={0,{Heavy?-21.f:-10.f,Side*(Heavy?19.f:11.f),-2},
              -5*Wind,Side*(Pace*11+Fold*15),-Side*((Heavy?11.f:18.f)*Flap*std::sin(Wave-1.15f)-6-16*Fold)};
        if(Heavy)
            L[11+I]={0,{-2-6*Shot,Side*29,-14},
                     Sight*.58f-BodyAngle+6*Shot,Side*(2+5*(1-Wind)),Side*(14*Wind-17*Shield+2*Bob)};
    }
    return R;
}
}

