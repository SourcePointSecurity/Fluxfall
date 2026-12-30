#pragma once
#include <initializer_list>

// All coordinates are in cm. The detector consumes successive capsule
// centres, so a fast dodge can pass both narrow stripes between frames.
// No global state, scene objects, input bindings, inventory or profile data.
namespace CoastRun
{
inline constexpr int Routes=4;
inline constexpr double Stripe=520.,HalfWidth=350.,Window=2.6,Reset=25.;
inline constexpr float Boost=2.4f;

struct FSite
{
    double X=0.,Y=0.;
    bool Vertical=false;
    constexpr double Along(double X0,double Y0)const{return Vertical?Y0-Y:X0-X;}
    constexpr double Across(double X0,double Y0)const{return Vertical?X-X0:Y0-Y;}
    constexpr double WorldX(double U,double V)const{return Vertical?X-V:X+U;}
    constexpr double WorldY(double U,double V)const{return Vertical?Y+U:Y+V;}
    constexpr double Distance2(double X0,double Y0)const{return (X-X0)*(X-X0)+(Y-Y0)*(Y-Y0);}
};

// Begin near the east launch apron, then maximize the smallest distance to
// an existing course. Prefer the other crossing axis when a ford on it is
// at least 60 m away. Encounter order breaks ties in either mirror.
struct FSelection
{
    FSite Sites[Routes]{};
    int Built=0;
    constexpr bool Choose(const FSite* Pool,int Count)
    {
        Built=0;
        if(!Pool||Count<Routes||Count>81)return false;
        for(int I=0;I<Routes;++I)
        {
            int Best=-1;
            double BestValue=-1.e10;
            for(int J=0;J<Count;++J)
            {
                const FSite& P=Pool[J];
                if(!(P.X>=-8000.&&P.X<=8000.&&P.Y>=-8000.&&P.Y<=8000.))continue;
                double Value=I==0?-P.Distance2(1900.,0.):1.e10;
                int Opposite=0;
                for(int K=0;K<I;++K)
                {
                    const double D=P.Distance2(Sites[K].X,Sites[K].Y);
                    if(D<Value)Value=D;
                    if(Sites[K].Vertical!=P.Vertical)++Opposite;
                }
                if(I&&Value<3600.*3600.)continue;
                if(Opposite*2>I&&Value>=6000.*6000.)Value+=1.e9;
                if(Value>BestValue){Best=J;BestValue=Value;}
            }
            if(Best<0){Built=0;return false;}
            Sites[Built++]=Pool[Best];
        }
        return true;
    }
};

struct FRunner
{
    int Direction=0;
    double Deadline=0.,Next=0.;
    constexpr bool Ready(double Now)const{return Now>=Next;}
    constexpr void Cancel(){Direction=0;Deadline=0.;}
    constexpr bool Slide(double Last,double End,double A,double B)
    {
        // A and B are the distances along the local axis before and after
        // movement. Interpolate both line times, including at frame edges.
        if(Direction==0)
        {
            const int Sign=A< -Stripe&&B>=-Stripe?1:A>Stripe&&B<=Stripe?-1:0;
            if(!Sign)return false;
            const double Enter=Last+(End-Last)*(-Sign*Stripe-A)/(B-A);
            if(Enter<Next)return false;
            Direction=Sign;
            Deadline=Enter+Window;
        }
        const double AX=A*Direction,BX=B*Direction;
        if(AX<Stripe&&BX>=Stripe)
        {
            const double Leave=Last+(End-Last)*(Stripe-AX)/(BX-AX);
            const bool Timely=Leave<=Deadline+1.e-8;
            Cancel();
            if(Timely){Next=Leave+Reset;return true;}
            return false;
        }
        if(BX< -Stripe||End>Deadline)Cancel();
        return false;
    }
};

struct FCourse
{
    FSelection Route;
    FRunner Runner[Routes]{};
    double Clock=0.,LastX=0.,LastY=0.,Finish=-1.e4;
    int LastRoute=-1,ExitSign=0;
    bool OnGround=false;

    constexpr void Interrupt()
    {
        OnGround=false;
        for(auto& State:Runner)State.Cancel();
    }
    constexpr int Update(double X,double Y,double Z,double Dt)
    {
        if(!(Dt>0.&&Dt<=.25)){Interrupt();return -1;}
        Clock+=Dt;
        if(!(X>=-14000.&&X<=14000.&&Y>=-14000.&&Y<=14000.&&Z>=-25.&&Z<=155.))
        {Interrupt();return -1;}
        const double DX=X-LastX,DY=Y-LastY;
        const double Cap=Dt*3400.+18.;
        if(!OnGround||DX*DX+DY*DY>Cap*Cap||DX*DX+DY*DY>480.*480.)
        {
            Interrupt();
            LastX=X;LastY=Y;OnGround=true;
            return -1;
        }
        int Success=-1;
        for(int I=0;I<Route.Built;++I)
        {
            const auto& Site=Route.Sites[I];
            auto& State=Runner[I];
            const double AcrossA=Site.Across(LastX,LastY),AcrossB=Site.Across(X,Y);
            if(AcrossA< -HalfWidth||AcrossA>HalfWidth||AcrossB< -HalfWidth||AcrossB>HalfWidth)
            {State.Cancel();continue;}
            const double A=Site.Along(LastX,LastY),B=Site.Along(X,Y);
            if(State.Slide(Clock-Dt,Clock,A,B))
            {
                LastRoute=Success=I;
                ExitSign=B>A?1:-1;
                Finish=State.Next-Reset;
            }
        }
        LastX=X;LastY=Y;
        return Success;
    }
    constexpr float Carry(float Remaining)const{return Remaining>Boost?Remaining:Boost;}
    // HUD axes are east (world +Y) to the right and north (+X) up.
    // Keep the lane centre clear for the player, objectives and hostiles.
    template<class Paint>
    void Plot(float CenterX,float CenterY,float Scale,const Paint& Bar)const
    {
        for(int I=0;I<Route.Built;++I)
        {
            const auto& P=Route.Sites[I];
            const bool Lit=Runner[I].Ready(Clock);
            const float Radius=float(HalfWidth)*Scale;
            for(int Sign:{-1,1})
            {
                const float U=CenterX+float(P.WorldY(Sign*Stripe,0.))*Scale;
                const float V=CenterY-float(P.WorldX(Sign*Stripe,0.))*Scale;
                const float Across=Lit?Radius:Radius*.35f;
                for(int K=Lit?0:-1;K<=1;K+=2)
                {
                    const float Nudge=K*Radius*.65f;
                    if(P.Vertical)Bar(U,V+Nudge,1.65f,Across,Lit);
                    else Bar(U+Nudge,V,Across,1.65f,Lit);
                }
            }
        }
    }
};

// Camera conditions only affect presentation. The static, double notched
// stripes and the spent / ready indicators stay useful on every preset.
struct FLimits
{
    bool Animate=false,Particles=false,Lamp=false;
    constexpr int Key()const{return (Animate?1:0)|(Particles?2:0)|(Lamp?4:0);}
};
constexpr FLimits Limits(bool Rich,bool View,bool Motion,bool Flash,bool Focus)
{
    const bool Show=View&&Motion&&!Focus;
    return {Show,Show&&Rich&&Flash,Show&&Rich&&Flash};
}
}
