#pragma once
#include <cmath>

// Local units of the 154 by 130 map. The actual world coordinate is never
// changed. Only displace the badge, then join it to its pin with a short
// leader. Keep labels clear of the player and each other at spawn and when
// three operators converge for a rescue.
namespace WingMap
{
constexpr int Roles=3,Warnings=12;
constexpr double PanelX=77.,PanelY=65.,CapX=PanelX-11.,CapY=PanelY-11.;
struct FSpot
{
    double X=0.,Y=0.;
    double Dist2(FSpot B)const{
        double DX=X-B.X,DY=Y-B.Y;
        return DX*DX+DY*DY;
    }
    bool Valid()const{return X>=-1.e7&&X<=1.e7&&Y>=-1.e7&&Y<=1.e7;}
};
struct FPin
{
    FSpot Site,Label;
    bool Edge=false;
};
struct FMarkers
{
    FSpot Mission{};
    bool Active=false;
    FSpot Danger[Warnings]{};
    int Alert=0;
    FPin Squad[Roles]{};
    int Filled=0;
    void Protect(FSpot Mark){
        if(Mark.Valid()){Mission=Mark;Active=true;}
    }
    void Watch(FSpot Mark){
        if(Alert<Warnings&&Mark.Valid())Danger[Alert++]=Mark;
    }
    bool Clear(FSpot P)const{
        if(std::abs(P.X)>CapX||std::abs(P.Y)>CapY||P.Dist2({})<18.*18.||
            (Active&&P.Dist2(Mission)<17.*17.))return false;
        for(int I=0;I<Filled;++I)if(P.Dist2(Squad[I].Label)<16.*16.)return false;
        return true;
    }
    static double Bound(double A,double Range){
        return A<-Range?-Range:A>Range?Range:A;
    }
    double Crowd(FSpot P)const{
        double Cost=0.;
        for(int I=0;I<Alert;++I){
            const double R=P.Dist2(Danger[I]);
            if(R<13.*13.)Cost+=(13.*13.-R)*2.;
        }
        return Cost;
    }
    bool Add(FSpot At,int Role){
        if(Filled>=Roles||Role<0||Role>=Roles||!At.Valid())return false;
        const double Hor=std::abs(At.X)/CapX,Ver=std::abs(At.Y)/CapY;
        const double Span=Hor>Ver?Hor:Ver;
        const bool Off=Span>1.;
        const FSpot Point=Off?FSpot{Bound(At.X/Span,CapX),Bound(At.Y/Span,CapY)}:At;
        if(Clear(Point)&&!Crowd(Point)){
            Squad[Filled++]={Point,Point,Off};
            return true;
        }
        FSpot Best{};
        double Score=1.e8;
        auto Try=[&](FSpot Candidate){
            if(!Clear(Candidate))return;
            const double Travel=Candidate.Dist2(Point);
            if(Travel>Score)return;
            const double Cost=Travel+Crowd(Candidate);
            if(Cost<Score){Score=Cost;Best=Candidate;}
        };
        Try(Point);
        // Test a fixed fan around the real contact. No allocation, angle
        // conversion, square roots or movement of world or route state.
        constexpr double A=.923879532511287,B=.38268343236509,C=.707106781186548;
        constexpr FSpot Fan[]={{1,0},{A,B},{C,C},{B,A},{0,1},{-B,A},{-C,C},{-A,B},
                               {-1,0},{-A,-B},{-C,-C},{-B,-A},{0,-1},{B,-A},{C,-C},{A,-B}};
        // Resolve exact ties by role in a stationary huddle.
        const int Start=Role==0?8:Role==1?4:0;
        for(int Step=1;Step<=8;++Step){
            const double R=Step*6.1;
            if(R*R>Score+.01)break;
            for(int J=0;J<16;++J){
                const auto D=Fan[(J+Start)&15];
                Try({Point.X+R*D.X,Point.Y+R*D.Y});
            }
        }
        // Defensive boundary for a crowded corner. Four distinct slots
        // per row cannot be blocked by the three possible prior badges.
        if(Score>=1.e8){
            for(int J=-1;J<=1;++J)for(int K=-2;K<=2;++K)Try({K*30.,J*48.});
        }
        if(Score>=1.e8)return false;
        Squad[Filled++]={Point,Best,Off};
        return true;
    }
};
}