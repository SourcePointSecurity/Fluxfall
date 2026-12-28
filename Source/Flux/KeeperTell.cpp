#include "Keeper.h"
#include "KeeperClock.h"
#include "Field.h"

namespace BellKeeper
{
const TCHAR* Hint(const FHostile& B)
{
    const auto& A=*B.CrownFight;
    const auto& C=A.Beat;
    if(A.Foyer)return TEXT("Return to the lantern deck");
    if(C.Play==EPlay::Entry||C.Play==EPlay::Shift)return TEXT("Shoot both lit bells to stop the tide");
    if(C.Play==EPlay::Open)return C.CutOpen?TEXT("Silenced!  /  Hit the core  +46%"):TEXT("Hit the open core  +46%");
    if(C.Play==EPlay::Roam)return TEXT("Watch the hanging bells");
    if(C.Broken==3)return TEXT("Silenced!  /  Core opening");
    if(C.Stage==0)return C.Broken?TEXT("Move behind the broken bell's lane"):TEXT("Step into the gap or shoot the bells");
    if(C.Stage==1)return TEXT("Jump the ring or shoot both bells");
    return TEXT("Move diagonally out of the cross");
}
void Telegraph(const FHostile& B,TFunctionRef<void(FVector,FVector,int,double)> Line)
{
    const auto& A=*B.CrownFight;
    const auto& C=A.Beat;
    const FVector D=A.Direction,U=FVector::UpVector,R=U^D;
    const FVector P=A.Center+U*9.;
    auto Arc=[&](FVector O,FVector X,FVector Y,int Count,int Tint,double Width,double Start=0.,double Length=6.283185307){
        FVector Last=O+X*FMath::Cos(Start)+Y*FMath::Sin(Start);
        for(int N=1;N<=Count;++N){
            const double Angle=Start+Length*N/Count;
            const FVector Here=O+X*FMath::Cos(Angle)+Y*FMath::Sin(Angle);
            Line(Last,Here,Tint,Width);Last=Here;
        }
    };
    if(C.Play==EPlay::Open){
        const FRotator Facing(0,B.Turn,0);
        Arc(SummitVisual::Target(B,0)+Facing.Vector()*32.,Facing.RotateVector(FVector(0,46,0)),U*46.,12,1,3.);
        return;
    }
    const bool Casting=C.Play==EPlay::Cast;
    if(C.Play!=EPlay::Tell&&!Casting)return;
    const int Live=Casting?C.Live():C.Lit();
    if(!Live)return;
    const double T=C.U();
    const int Tint=Casting?2:3;
    const double Width=Casting?10.:3.+3.*T;
    for(int K=1;K<=2;++K)if(!Casting&&(Live&K))
        Arc(SummitVisual::Target(B,K)+D*30.,R*44.,U*44.,8,3,3.+T*2.);
    Arc(P,D*Shore,R*Shore,20,1,2.);
    if(C.Stage==0){
        const double Front=Casting?Sweep(T):Inside;
        const double Edge=FMath::Sqrt(FMath::Max(0.,Shore*Shore-Front*Front));
        for(int N=0;N<2;++N)if(Live&(1<<N)){
            const double S=N?1.:-1.,Y=Gap(C.Turn)+S*Channel;
            const double End=FMath::Sqrt(Shore*Shore-Y*Y);
            if(Front<End)Line(P+R*Y+D*Front,P+R*Y+D*End,1,5.);
            if(S*Y>=Edge)continue;
            const FVector L=P+D*Front+R*FMath::Max(-Edge,FMath::Min(Edge,Y)),H=P+D*Front+R*(S*Edge);
            Line(L,H,Tint,Width);
            if(Casting){
                Line(L+U*94.,H+U*94.,Tint,Width*.6);
                for(int J=0;J<=5;++J){
                    const FVector Q=L+(H-L)*(J/5.);
                    Line(Q,Q+U*94.,Tint,5.);
                }
            }else for(int J=1;J<=3;++J){
                const double X=Inside+J*158.;
                const double Outer=FMath::Sqrt(Shore*Shore-X*X);
                Line(P+D*X+R*Y,P+D*X+R*(S*Outer),Tint,Width*.6);
            }
        }
    }else if(C.Stage==1){
        for(int K=1;K<=2;++K)if(Live&K){
            const double Ring=Casting?Crest(T):Inside;
            const double Start=K==1?3.141592654:0.;
            Arc(P+U*19.,D*Ring,R*Ring,14,Tint,Width,Start,3.141592654);
            if(!Casting)Arc(P,D*511.,R*511.,10,Tint,2.,Start,3.141592654);
        }
    }else{
        for(int K=1;K<=2;++K)if(Live&K){
            const FVector Axis=K==1?D:R,Across=K==1?R:D;
            for(int N=-1;N<=1;++N){
                const double Extent=FMath::Sqrt(Shore*Shore-N*N*Cross*Cross);
                const FVector O=P+Across*(N*Cross);
                Line(O-Axis*Extent,O+Axis*Extent,Tint,Width);
            }
            for(int N=-4;N<=4;++N){
                const FVector O=P+Axis*(N*189.);
                Line(O-Across*Cross,O+Across*Cross,Tint,Width*.65);
                if(Casting&&T>.37&&T<.68)Line(O,O+U*153.,Tint,14.);
            }
        }
    }
}
}
