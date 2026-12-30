#pragma once
#include "SaltVowPose.h"
#include "SaltVowInk.h"

namespace SaltVow
{
// The same proof runs in the portable model build and native automation.
// Report the first failed invariant by source line, keeping Release useful.
struct FStudy
{
    int Rooms=0,Checks=0,Calls=0,Contours=0,Poses=0,Passes=0,Failed=0;
    explicit constexpr operator bool()const{return !Failed;}
};
inline FStudy Study()
{
    FStudy R;
#define FLUX_VOW_VERIFY(c) do { ++R.Checks; if(!(c)){ R.Failed=__LINE__;return R; } } while(0)
    for(int Mode=-2;Mode<5;++Mode)for(int Room=-2;Room<=1200;++Room)
    {
        const int Id=Guest(205581u,Mode,Room);
        const bool Present=(Mode==0&&Room>=3)||(Mode==1&&Room>=5&&Room%4!=0);
        FLUX_VOW_VERIFY(Present==Kind(Id));
        if(Present)++R.Rooms;
    }
    for(int Mode=0;Mode<2;++Mode)for(int Seed=1;Seed<=257;++Seed)
    {
        unsigned Bits=0;
        for(int Room=Mode?5:3;Room<190;++Room)
        {
            if(Mode&&Room%4==0)continue;
            const auto Family=Guest(Seed,Mode,Room);
            FLUX_VOW_VERIFY(Kind(Family));
            const auto Bit=1u<<Index(Family);
            FLUX_VOW_VERIFY(!(Bits&Bit));
            Bits|=Bit;
            if(Bits==15u)Bits=0;
        }
        const FPass Start{Mode,7,Seed,2,19};
        FVisit Walk;
        FLUX_VOW_VERIFY(Walk.Appointment(Start,5)&&!Walk.Appointment(Start,7));
        FLUX_VOW_VERIFY(!Walk.Close(Start,true,true));
        FLUX_VOW_VERIFY(!Walk.Defeat(Walk.Id+1,1)&&!Walk.Defeat(Walk.Id,-1));
        FLUX_VOW_VERIFY(Walk.Defeat(Walk.Id,Seed%2)&&!Walk.Defeat(Walk.Id,1));
        FLUX_VOW_VERIFY(!Walk.Close(Start,false,true));
        for(int Fault=0;Fault<(Mode?5:3);++Fault)
        {
            auto Bad=Start;
            if(Fault==0)++Bad.Seed;
            if(Fault==1)++Bad.Mode;
            if(Fault==2)++Bad.Room;
            if(Fault==3)--Bad.Lane;
            if(Fault==4)--Bad.Gun;
            FLUX_VOW_VERIFY(!Walk.Close(Bad,true,true));
        }
        auto Trial=Walk;
        FLUX_VOW_VERIFY(!Trial.Close(Start,true,false)&&Trial.Settled&&!Trial.Close(Start,true,true));
        FLUX_VOW_VERIFY(!Walk.Settled&&Walk.Close(Start,true,true)&&!Walk.Close(Start,true,true));
        FLUX_VOW_VERIFY(Walk.Blade==5&&Walk.Metal()==7+5*(Seed%2)&&Walk.XP()==3+5*(Seed%2));
        ++R.Passes;
    }
    for(int Total=-1;Total<75;++Total)for(int Made=-1;Made<=Total+1;++Made)
    {
        const bool Permitted=Total>=20&&Total<=64&&Made>=4&&Total-Made>3;
        FLUX_VOW_VERIFY(Seat(3,Made,Total)==Permitted);
        FLUX_VOW_VERIFY(!Seat(2,Made,Total)&&!Seat(4,Made,Total));
    }
    for(int Id=Lancer;Id<=Mason;++Id)
    {
        FLUX_VOW_VERIFY(Health(Id,1.f,0.f)==Style(Id).Base);
        FLUX_VOW_VERIFY(Health(Id,1.f,5000.f)==Style(Id).Base*1.65f);
        FLUX_VOW_VERIFY(Health(Id,-1.f,1.f)==0.f);
        FLUX_VOW_VERIFY(Style(Id).Wind>1.3f&&Style(Id).Damage<=16.f);
        for(int Late=0;Late<2;++Late)for(int Beat=0;Beat<2;++Beat)for(int Tight=0;Tight<2;++Tight)
        {
            const float Limit=Style(Id).Wind;
            FContest A;
            A.Begin(Id,Beat,!!Late,!!Tight,Limit);
            const auto& P=A.Pattern;
            FLUX_VOW_VERIFY(A.Live&&P.Used>0&&P.Used<=3&&P.Danger({}));
            FLUX_VOW_VERIFY(A.Touch({},96.,0.,true));
            FLUX_VOW_VERIFY(!A.Touch({},146.,0.,true)&&!A.Touch({},96.,40.,true)&&!A.Touch({},96.,0.,false));
            FLUX_VOW_VERIFY(!P.Danger({630.,0.})&&!P.Danger({0.,-620.}));
            int Paths=0;
            for(int I=0;I<16;++I)if(Space(P,Polar(I*Pi/8.,238.)))++Paths;
            FLUX_VOW_VERIFY(Paths>=4);
            int Lines=0;
            bool Valid=true;
            Sketch(P,[&](FPoint X,FPoint Y,double Width,bool Outline)
            {
                ++Lines;
                if((Y-X).Size2()<1.||Width<2.||Width>8.)Valid=false;
                // Interior signal strokes indicate hazardous ground only.
                for(int A=0;!Outline&&A<=8;++A)
                    if(!P.Danger(X+(Y-X)*(A/8.)))Valid=false;
            });
            FLUX_VOW_VERIFY(Valid&&Lines>=32&&Lines<=144);
            if(Id==Cantor&&!Tight)FLUX_VOW_VERIFY(!P.Danger(P.Mark[0].Center));
            for(int I=0;I<P.Used;++I)
            {
                const auto& M=P.Mark[I];
                for(int J=0;J<=120;++J)for(int Hole=0;Hole<=int(M.Hole>0.);++Hole)
                {
                    const auto Point=M.Outline(J/120.,!!Hole);
                    const auto Outer=Point-M.Center;
                    // Each painted edge itself must be safe. Four centimeters
                    // inward and outward must land on the right side of the ink.
                    const auto Radial=Outer-M.Axis*Clip(M.Axis.Dot(Outer),-M.Half,M.Half);
                    const auto Normal=Radial*((Hole?-1.:1.)/(Hole?M.Hole:M.Radius));
                    FLUX_VOW_VERIFY(std::abs(Normal.Size2()-1.)<1.e-7);
                    FLUX_VOW_VERIFY(M.Covers(Point-Normal*4.)&&!M.Covers(Point+Normal*4.)&&!M.Covers(Point,5.));
                    ++R.Contours;
                }
            }
            auto Hold=A,Short=A,Clear=A,Shield=A,Break=A,Touch=A,Stab=A;
            FLUX_VOW_VERIFY(!Hold.Release(true)&&!Hold.Live);
            Short.Advance(.3f);Short.Advance(-1.f);
            FLUX_VOW_VERIFY(Short.Elapsed==0.f);
            for(int J=0;J<120;++J){Clear.Advance(1.f/60);Shield.Advance(1.f/60);}
            FLUX_VOW_VERIFY(Clear.Release(true)&&!Clear.Release(true));
            FLUX_VOW_VERIFY(!Shield.Release(false)&&!Shield.Release(true));
            FLUX_VOW_VERIFY(!Break.Strike(.0f,true,false,false)&&!Break.Strike(1.f,true,false,false));
            FLUX_VOW_VERIFY(Break.Strike(.01f,true,false,false)&&!Break.Strike(.01f,true,false,false));
            FLUX_VOW_VERIFY(!Touch.Strike(.09f,false,false,false)&&Touch.Strike(.08f,false,true,false));
            FLUX_VOW_VERIFY(Stab.Strike(.1f,false,false,true));
            FLUX_VOW_VERIFY(!A.Strike(.07f,false,false,false)&&A.Cancel()&&!A.Cancel()&&!A.Release(true));
            ++R.Calls;
        }
        for(int Frame=0;Frame<=120;++Frame)
        {
            const auto Form=Rehearsal(Id,Frame);
            const auto P=Pose(Form);
            for(const auto& J:P.Bone)
                FLUX_VOW_VERIFY(std::abs(J.X)<145.&&std::abs(J.Y)<115.&&J.Z>=10.99&&J.Z<205.&&
                    std::abs(J.Yaw)<145.&&std::abs(J.Pitch)<189.&&std::abs(J.Roll)<150.);
            for(int I=0;I<2;++I)
            {
                const auto& Grip=P.Bone[20+I];
                const auto& Tool=P.Bone[5+I];
                FLUX_VOW_VERIFY(Tool.X==Grip.X&&Tool.Y==Grip.Y&&Tool.Z==Grip.Z);
                const auto& Toe=P.Bone[14+I];
                FLUX_VOW_VERIFY(Toe.Z<26.);
            }
            FLUX_VOW_VERIFY(std::abs(P.Bone[14].Z-11.)<.1||std::abs(P.Bone[15].Z-11.)<.1);
            ++R.Poses;
        }
    }
#undef FLUX_VOW_VERIFY
    return R;
}
}
