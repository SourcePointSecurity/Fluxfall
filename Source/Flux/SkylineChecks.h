#pragma once
#include "SkylineMotion.h"
#include <initializer_list>

namespace MoonsailSky
{
    // Shared by the editor automation test and the offline rig exporter.
    inline int CheckMotion(int& Checks)
    {
        const auto Expect=[&](bool B){++Checks;return B;};
        const auto Close=[](float A,float B){return std::abs(A-B)<.0003f;};
        const auto Dist=[](float A,float B){return std::abs(std::remainder(A-B,360.f));};
        for(int Profile=0;Profile<8;++Profile)
        {
            FOptions O;
            O.Quiet=(Profile&1)!=0;O.Motion=(Profile&2)==0;O.Flash=(Profile&4)==0?100:0;
            for(int Rate:{20,30,60,120,144,240})
            {
                const float D=1.f/float(Rate);
                FClock C;
                int Cues=0;
                const FSite Fixed=C.Pose(WestHand);
                for(int Step=-1;Step<=3;++Step)
                {
                    const float Goal=Step==3?0.f:Step<1?1.f:1.f+float(Step);
                    for(int T=0;T<2*Rate;++T)
                    {
                        const float Prev=C.Level;
                        const int Cue=C.Advance(D,Step,T%Rate<Rate/2?1.4f:-.1f,O);
                        if(!Expect(Cue==(T==0?Audio(Step):0)))return __LINE__;
                        if(Cue)++Cues;
                        if(!Expect(C.Level>=0&&C.Level<=3&&C.Drive>=0&&C.Drive<=1&&
                            (Step==3?C.Level<=Prev:C.Level>=Prev)))return __LINE__;
                        if(!Expect(C.SkyMix(O)>=0&&C.SkyMix(O)<.9f))return __LINE__;
                        if(!Expect(Close(C.Pose(WestHand).Roll,-C.Pose(EastHand).Roll)))return __LINE__;
                        if(!O.Motion||O.Quiet)
                            if(!Expect(C.Pose(WestHand).Roll==Fixed.Roll&&C.Pose(Spindrift).Yaw==0))return __LINE__;
                        for(int I=0;I<Count;++I)
                        {
                            const EPart P=EPart(I);
                            if(!Expect(std::isfinite(C.Pose(P).Yaw)&&C.Power(P,O)>=0.f&&C.Power(P,O)<1.66f))return __LINE__;
                            if(O.Flash==0||O.Quiet)
                            {
                                auto Copy=C;Copy.Drive=1.f-C.Drive;
                                if(!Expect(C.Power(P,O)==Copy.Power(P,O)))return __LINE__;
                            }
                        }
                    }
                    if(!Expect(Close(C.Level,Goal)))return __LINE__;
                }
                if(!Expect(Cues==4&&C.SkyMix(O)==0))return __LINE__;
                if(!Expect(C.Advance(.1f,0,.4f,O)==0&&C.Level==0))return __LINE__;
            }
        }
        for(int Weather=0;Weather<=3;++Weather)for(int Flags=0;Flags<4;++Flags)
        {
            FOptions O;O.Quiet=(Flags&1)!=0;O.ClearSky=(Flags&2)!=0;O.Weather=Weather;
            int Parts=0;
            for(int I=0;I<Count;++I)if(Wants(EPart(I),O))++Parts;
            const int Base=2+int(!O.ClearSky)+(O.Quiet?0:3);
            const int WeatherPieces=O.ClearSky||O.Quiet||Weather==3||Weather==0?0:Weather+1;
            if(!Expect(Parts==Base+WeatherPieces&&!Wants(Count,O)))return __LINE__;
        }
        for(int Rate:{20,30,60,120,144,240})
        {
            const float Dt=1.f/float(Rate);
            FOptions Full,Dim,NoFlash,Still,Quiet,Scope,Clear;
            Dim.Flash=50;NoFlash.Flash=0;Still.Motion=false;Quiet.Quiet=true;Scope.Aim=1;Clear.Weather=0;
            FClock Sky;
            Sky.Advance(2.f,-1,0,Full);
            bool Down=false;
            float Peak=0,Past=0;
            for(int J=0;J<Rate*4;++J)
            {
                // Even two breaks 0.3 s apart have exactly one smooth peak.
                Sky.Advance(Dt,J*10<Rate*3?1:2,0,Full);
                const float V=Sky.Power(Prominence,Full);
                if(!Expect(V>=0.f&&V<=1.f&&std::abs(Past-V)<3.f*Dt))return __LINE__;
                if(!Expect(Close(Sky.Power(Prominence,Dim),.25f*V)&&Sky.Power(Prominence,Scope)<=.061f*V))return __LINE__;
                if(!Expect(!Sky.Power(Prominence,NoFlash)&&!Sky.Power(Prominence,Still)&&!Sky.Power(Prominence,Quiet)&&
                           !Sky.Power(Prominence,Clear)))return __LINE__;
                if(V<Past)Down=true;
                if(Down&&V>Past)return __LINE__;
                if(V>Peak)Peak=V;
                Past=V;
            }
            if(!Expect(Down&&Peak>.99f&&Past==0))return __LINE__;
        }
        FOptions O;
        FClock C;
        if(!Expect(C.Advance(-1,1,.01f,O)==0&&C.Advance(1.f,6,1.f,O)==0&&C.Stage==-2))return __LINE__;
        if(!Expect(C.Advance(.2f,-1,.5f,O)==792&&C.Advance(0,2,0,O)==794))return __LINE__;
        if(!Expect(C.Advance(.1f,1,.1f,O)==0&&C.Stage==2))return __LINE__;
        const float R=C.Pose(EastHand).Roll;
        O.Motion=false;
        C.Advance(10,2,1,O);
        if(!Expect(C.Pose(EastHand).Roll==R&&C.Level==3))return __LINE__;
        O.Motion=true;
        C.Advance(.016f,2,1,O);
        if(!Expect(Dist(C.Pose(EastHand).Roll,R)<4))return __LINE__;
        // Several complete revolutions catch discontinuities from sharing a
        // wrapped rotation counter between layers moving at different speeds.
        for(int I=0;I<180000;++I)
        {
            const auto A=C.Pose(Charts),B=C.Pose(Spindrift),H=C.Pose(EastHand);
            C.Advance(.05f,2,.35f,O);
            if(!Expect(Dist(C.Pose(Charts).Yaw,A.Yaw)<.3f&&Dist(C.Pose(Spindrift).Yaw,B.Yaw)<.7f&&
                Dist(C.Pose(EastHand).Roll,H.Roll)<6.3f))return __LINE__;
        }
        return 0;
    }
}
