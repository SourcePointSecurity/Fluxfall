#pragma once
#include "MechRules.h"
#include <cmath>
#include <initializer_list>

// One metric skeleton for the authored Blender takes, hit geometry and
// live animation. +X forward, +Y right, +Z up. Local ground is z = -85.
namespace Mech
{
inline constexpr double Degree=.017453292519943295,Turn=360.*Degree;
struct FPoint
{
    double X=0,Y=0,Z=0;
    constexpr FPoint operator+(const FPoint& P)const{return {X+P.X,Y+P.Y,Z+P.Z};}
    constexpr FPoint operator-(const FPoint& P)const{return {X-P.X,Y-P.Y,Z-P.Z};}
    constexpr FPoint operator*(double S)const{return {X*S,Y*S,Z*S};}
};
struct FJoint
{
    int Parent=-1;
    FPoint At;
    double Pitch=0,Yaw=0,Roll=0;
    FPoint Transform(FPoint V)const
    {
        const double C=std::cos(Pitch*Degree),S=std::sin(Pitch*Degree);
        const double A=std::cos(Yaw*Degree),B=std::sin(Yaw*Degree);
        const double M=std::cos(Roll*Degree),N=std::sin(Roll*Degree);
        const double Z=V.Z*M-V.Y*N,Y=V.Y*M+V.Z*N;
        const double X=V.X*C-Z*S;
        return At+FPoint{X*A-Y*B,X*B+Y*A,V.X*S+Z*C};
    }
};
struct FBall
{
    int Joint;
    FPoint At;
    float Radius;
};
struct FTrack
{
    double Age=0,Step=0,Pace=0,Lean=0,Sight=0,Wind=0,Shot=0,Hurt=0,Stun=0,Charge=0,Open=0;
    double Tight=0;
    bool Super=false,Quiet=false;
};
struct FPose
{
    FJoint Link[Parts]{};
    FBall Body[Contacts]{};
    FPoint Outlet;
    int Count=0,Spheres=0,Barrel=0,Other=0;
    void Joint(int Parent,FPoint At,double Pitch=0,double Yaw=0,double Roll=0)
    {
        Link[Count++]={Parent,At,Pitch,Yaw,Roll};
    }
    void Ball(int Part,FPoint At,float Radius){Body[Spheres++]={Part,At,Radius};}
    FPoint Map(int Part,FPoint P)const
    {
        for(int I=Part;I>=0;I=Link[I].Parent)P=Link[I].Transform(P);
        return P;
    }
};
// Feet travel at ground speed for the stance half, then lift and recover.
// Solve both bones in the hip-to-foot plane. The ankle cancels the final
// pitch, keeping each armored foot flat under a rocking chassis.
inline void Leg(FPose& P,FPoint Hip,FPoint Foot,double Upper,double Lower,bool Pad,bool Forward)
{
    const FPoint Span=Foot-Hip;
    const double Yaw=Forward?0.:std::atan2(Span.Y,Span.X);
    const double Radius=Forward?Span.X:std::hypot(Span.X,Span.Y);
    const double D=std::hypot(Radius,Span.Z);
    const double Base=std::atan2(Span.Z,Radius);
    const auto Safe=[](double X){return X<-1.?-1.:X>1.?1.:X;};
    const double A=std::acos(Safe((D*D+Upper*Upper-Lower*Lower)/(2.*D*Upper)));
    const double B=std::acos(Safe((D*D+Lower*Lower-Upper*Upper)/(2.*D*Lower)));
    const int First=P.Count;
    P.Joint(-1,Hip,(Base+A)/Degree,Yaw/Degree);
    P.Joint(First,{Upper,0,0},-(A+B)/Degree);
    if(Pad){
        // Inverse parent pitch then residual yaw. Simple Euler subtraction
        // turns a quadruped's boots sideways under a splayed hip.
        const double Toe=(Foot.Y<0?-1.:1.)*(Forward?7.:16.)*Degree;
        const double Tilt=Base-B,Residual=Toe-Yaw;
        const double C=std::cos(Tilt),S=std::sin(Tilt),M=std::cos(Residual),N=std::sin(Residual);
        P.Joint(First+1,{Lower,0,0},std::asin(Safe(-S*M))/Degree,
            std::atan2(N,C*M)/Degree,std::atan2(-S*N,C)/Degree);
    }
}
inline FPoint Stride(double Cycle,double Length,double Lift,double Pace)
{
    const double U=Cycle/Turn-std::floor(Cycle/Turn);
    const double T=U<.5?U*2.:U*2.-1.;
    const double X=U<.5?.5-T:T*T*(3.-2.*T)-.5;
    return {Length*.5*X*Pace,0,U<.5?0.:Lift*Pace*4.*T*(1.-T)};
}
inline FPose Sample(int K,const FTrack& T)
{
    FPose P;
    if(!Valid(K))return P;
    const double Speed=T.Pace,Step=T.Step,Age=T.Age;
    const double Wind=T.Wind,Shot=T.Shot,Down=T.Stun,Break=T.Open,Hurt=T.Hurt;
    const double Aim=T.Sight,Lean=T.Lean,Load=T.Super?1.:0.;
    const double Quiet=T.Quiet?.23:1.;
    const double Breath=Quiet*std::sin(Age*2.71),Drift=Quiet*std::cos(Age*1.81);
    const double Bob=Speed*std::cos(Step*2.);
    if(K==Rasp){
        const double Z=-39.+2.*Breath+1.75*Bob-5.*Wind+7.*T.Charge-3.*Down;
        P.Joint(-1,{-5,0,Z},2.*Bob-7.*Wind+5.*Shot+5.*Hurt,2.*Drift,4.*Lean);
        P.Joint(0,{31,0,6},Aim*.21+9.*Wind-12.*Shot-8.*Down,4.*Drift,0);
        for(double S:{-1.,1.})P.Joint(1,{7,S*18.,-4},2.+6.*Wind-7.*Shot,
            S*(2.+30.*Wind+Load*Wind*12.-10.*Shot+4.*Breath),S*(7.+22.*T.Charge));
        P.Joint(0,{-39,0,13},-4.-24.*Wind+12.*Shot,9.*Drift);
        P.Joint(4,{-21,0,13},6.+14.*Wind-12.*Shot,10.*Breath);
        for(int Row=0;Row<3;++Row)for(int Side=0;Side<2;++Side){
            const double S=Side?1.:-1.,L=1.-Row;
            const double Phase=Step+((Side+Row)%2)*Turn*.5;
            FPoint Foot={L*54.-4.,S*(L==0?77.:68.),-82.};
            Foot=Foot+Stride(Phase,Spec(K).Step,14.,Speed);
            Leg(P,{-5.+24.*L,S*21.,Z-2.},Foot,40.,58.,false,false);
        }
        P.Barrel=2;P.Other=3;P.Outlet={39,0,-4};
        P.Ball(0,{-30,0,1},29);P.Ball(0,{1,0,0},31);
        P.Ball(1,{7,0,-6},20);P.Ball(1,{27,0,4},14);
        P.Ball(2,{20,-4,-3},12);P.Ball(3,{20,4,-3},12);
        P.Ball(5,{-8,0,4},15);
        for(int I=6;I<18;I+=2)P.Ball(I,{31,0,0},13);
    }else if(K==Grave){
        const double Z=35.+2.6*Breath+3.*Bob-10.*Wind-9.*Shot-14.*Down;
        P.Joint(-1,{-4,0,Z},3.*Breath-6.*Shot+3.*Hurt,1.8*Drift,2.*Lean);
        P.Joint(0,{47,0,14},Aim*.49-13.*Down+7.*Wind,3.*Drift);
        for(double S:{-1.,1.})P.Joint(0,{-21,48.*S,32},47.+23.*Wind+9.*Load*Wind-12.*Shot+4.*Breath,S*(11.-6.*Wind),S*5.);
        for(int I=2;I<=3;++I)P.Joint(I,{34.-15.*Shot+7.*Wind,0,0},0,0,18.*Wind);
        P.Joint(0,{-56,0,25},-12.+7.*Breath-15.*Shot,7.*Lean,13.*Drift);
        P.Joint(0,{8,0,-28},0,Age*47.,0);
        for(int Row=0;Row<2;++Row)for(int Side=0;Side<2;++Side){
            const double S=Side?1.:-1.,L=Row?-1.:1.;
            const double Phase=Step+((Side+Row)%2)*Turn*.5;
            FPoint Foot={64.*L-4.,S*83.,-76.};
            Foot=Foot+Stride(Phase,Spec(K).Step,18.,Speed);
            Leg(P,{34.*L-4.,S*38.,Z-10.},Foot,61.,91.,true,false);
        }
        for(double S:{-1.,1.})P.Joint(0,{5,51.*S,3},-4.+10.*Shot,S*3.,S*(9.+19.*Wind+26.*Break));
        P.Barrel=4;P.Other=5;P.Outlet={56,0,0};
        P.Ball(0,{-31,0,1},52);P.Ball(0,{7,0,4},47);
        P.Ball(1,{0,0,-12},29);P.Ball(1,{24,0,3},21);
        for(int I=2;I<4;++I){P.Ball(I,{17,0,0},28);P.Ball(I+2,{29,0,0},25);}
        for(int I=8;I<20;I+=3){P.Ball(I,{46,0,0},24);P.Ball(I+1,{42,0,0},18);P.Ball(I+2,{0,0,1},18);}
        P.Ball(6,{-9,0,10},26);
    }else if(K==Wing){
        const double WingBeat=Quiet*std::sin(Age*6.6+Step*.38);
        P.Joint(-1,{0,0,2.*Breath},Aim*.32-11.*Wind+14.*Shot-16.*Down+4.*Hurt,
            5.*Drift,-21.*Lean+3.*WingBeat);
        P.Joint(0,{42,0,2},Aim*.51+10.*Wind-9.*Shot,2.*Drift);
        for(double S:{-1.,1.})P.Joint(0,{6,19.*S,5},3.,S*(6.+22.*Wind-13.*Shot+19.*T.Tight),
            S*(6.+18.*WingBeat-34.*Wind+29.*Shot+13.*Down));
        for(int I=0;I<2;++I){
            const double S=I?1.:-1.;
            P.Joint(2+I,{-16,56.*S,4},0,S*(11.+32.*Wind-22.*Shot-12.*Load*Wind+35.*T.Tight),S*(-19.*WingBeat+26.*Wind+19.*Down));
        }
        for(int Row=0;Row<3;++Row)for(int I=0;I<2;++I){
            const double S=I?1.:-1.;
            P.Joint(4+I,{-6.-Row*5.,S*(12.+Row*19.),-1.},3.+2.*Row,
                S*(8.-Row*6.+19.*Shot-18.*Wind),S*(4.+Row*3.+5.*WingBeat));
        }
        for(int I=0;I<2;++I)P.Joint(2+I,{-4,35.*(I?1.:-1.),-11},Aim*.31+8.*Wind,0,0);
        for(double S:{-1.,1.})P.Joint(0,{-44,9.*S,5},4.+6.*Drift+16.*Wind,S*(3.+17.*Shot),S*17.);
        P.Barrel=12;P.Other=13;P.Outlet={36,0,0};
        P.Ball(0,{-34,0,0},23);P.Ball(0,{0,0,0},28);
        P.Ball(1,{3,0,-5},19);P.Ball(1,{22,0,3},16);
        for(int I=0;I<2;++I){
            const double S=I?1.:-1.;
            P.Ball(2+I,{-8,29.*S,2},22);
            P.Ball(4+I,{-10,18.*S,0},20);P.Ball(4+I,{-18,53.*S,0},18);
            P.Ball(12+I,{13,0,0},15);P.Ball(14+I,{-31,S*7.,0},13);
            for(int J=0;J<3;++J)P.Ball(6+2*J+I,{-30,S*3.,0},12);
        }
    }else if(K==Sun){
        P.Joint(-1,{0,0,3.5*Breath},-8.*Shot+4.*Hurt,5.*Drift,9.*Lean+6.*Down);
        P.Joint(0,{26.+8.*Wind-5.*Shot,0,5},Aim*.81-18.*Down,3.*Drift,-7.*Lean);
        for(int Row=0;Row<2;++Row)for(double S:{-1.,1.})
            P.Joint(0,{Row?-12.:0.,0,0},0,0,S*(4.*Breath+(Row?-1.:1.)*(18.*Wind-11.*Shot+12.*Down)));
        for(int J=0;J<4;++J){
            const double A=Turn*(.125+J*.25)+.21*Drift+.65*Wind-.47*Shot;
            const double D=47.+8.*Wind+5.*Breath;
            P.Joint(0,{12.+7.*Wind,D*std::sin(A),D*std::cos(A)},Aim*.4,0,A/Degree);
        }
        for(int Row=0;Row<3;++Row)for(int I=0;I<2;++I){
            const double S=I?1.:-1.;
            const double Swing=Quiet*std::sin(Age*3.-Row*.73+S);
            P.Joint(Row?8+2*Row+I:0,{Row?0.:-8.,Row?0.:S*17.,Row?-23.:-18.},
                10.+8.*Swing+15.*Wind-6.*Shot,0,S*(6.+12.*Swing+5.*Down));
        }
        for(double S:{-1.,1.})P.Joint(0,{-23,0,0},0,0,(S>0?0:180)+Age*Quiet*22.+Wind*75.);
        P.Barrel=6;P.Other=7;P.Outlet={20,0,0};
        P.Ball(0,{-18,0,0},31);P.Ball(0,{6,0,0},34);
        P.Ball(1,{-2,0,-15},19);P.Ball(1,{21,0,0},20);
        for(int I=0;I<4;++I){
            const double Side=I%2?1.:-1.,Up=I<2?1.:-1.;
            for(double A:{26.,50.,74.})P.Ball(2+I,{0,Side*74.*std::sin(A*Degree),Up*74.*std::cos(A*Degree)},16);
            P.Ball(6+I,{5,0,0},13);
        }
        P.Ball(12,{0,0,-11},10);P.Ball(13,{0,0,-11},10);
    }else{
        const double Hips=13.+2.*Bob-6.*Wind-9.*Down+Breath;
        const double Twist=4.*std::sin(Step)*Speed+32.*Wind-42.*Shot;
        P.Joint(-1,{-7.+8.*Shot,0,Hips+55.},-5.*Speed+6.*Wind-13.*Shot-14.*Down+5.*Hurt,
            Twist,3.*Lean+4.*Breath);
        P.Joint(0,{6,0,44},Aim*.60+5.*Wind-7.*Down,-Twist*.79,-3.*Breath);
        P.Joint(-1,{-7,0,Hips},0,-5.*Speed*std::sin(Step),0);
        P.Joint(0,{-26,0,21},-2.*Breath-8.*Speed+14.*Wind,0,0);
        const double Walk=14.*Speed*std::sin(Step);
        P.Joint(0,{0,-41,24},-61.+Walk+25.*Wind-16.*Shot-12.*Down,-15.-12.*Wind,-14.);
        P.Joint(0,{0,41,24},-59.-Walk+(91.+16.*Load-62.*T.Tight)*Wind-5.*Shot-15.*Down,19.+17.*Wind-23.*Shot,7.+18.*Wind);
        P.Joint(4,{47,0,0},67.-Walk*.5+12.*Wind,5.,5.);
        P.Joint(5,{47,0,0},47.+Walk*.5-23.*Wind+36.*Shot,-14.-17.*Wind,3.);
        P.Joint(7,{43,0,0},61.-(19.+22.*T.Tight)*Wind-68.*Shot,7.+18.*Wind-10.*Shot,8.+54.*Shot);
        P.Joint(6,{34,0,0},-4.+11.*Wind,-11.-22.*Break,17.);
        for(double S:{-1.,1.})P.Joint(0,{-3,S*42.,28},2.*Breath+9.*Wind,S*6.,S*(-9.-21.*Wind-16.*Break));
        for(int I=0;I<2;++I){
            const double S=I?1.:-1.;
            const double Phase=Step+I*Turn*.5;
            FPoint Foot={-4.+S*8.,S*23.,-76.};
            Foot=Foot+Stride(Phase,Spec(K).Step,21.,Speed);
            Leg(P,{-7,S*23.,Hips},Foot,52.,55.,true,true);
        }
        for(int I=-1;I<=1;++I)P.Joint(3,{-4,17.*I,-7},15.+11.*Speed+4.*Drift+14.*Shot,
            4.*I*Drift,I*(6.+8.*Wind)+7.*Breath);
        P.Joint(1,{-9,0,22},-8.+6.*Breath+12.*Wind,8.*Drift);
        P.Barrel=8;P.Other=9;P.Outlet={118,0,2};
        P.Ball(2,{0,0,0},32);P.Ball(0,{3,0,1},39);
        P.Ball(1,{-3,0,0},22);P.Ball(1,{24,0,3},16);
        for(int I=0;I<2;++I){
            P.Ball(4+I,{28,0,0},17);P.Ball(6+I,{28,0,0},18);
            P.Ball(10+I,{0,0,0},25);P.Ball(12+3*I,{25,0,0},21);
            P.Ball(13+3*I,{24,0,0},17);P.Ball(14+3*I,{6,0,0},13);
        }
        P.Ball(9,{0,0,0},29);
        for(double X:{14.,42.,70.,98.})P.Ball(8,{X,0,0},14);
    }
    return P;
}
}
