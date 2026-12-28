#include "CustodianDrawing.h"
#include "CustodianMotion.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
using namespace SummitAct;
using SummitDuel::FClock;
using SummitDuel::EPlay;
#define EXPECT(Q) do { if(!(Q)){std::fprintf(stderr,"failed line %d %s\n",__LINE__,#Q);std::exit(1);} }while(false)

static int States=0,Peak=0;
static float Short=1,Long=1;
static void verify(const FState& I,const FPose& O){
    EXPECT(O.Bodies==SummitDuel::BodyCount(I.Kind-33));
    for(const auto& J:O.J){
        EXPECT(std::isfinite(J.P.X+J.P.Y+J.P.Z+J.Pitch+J.Yaw+J.Roll+J.X+J.Y+J.Z));
        EXPECT(J.X>.02f&&J.Y>.02f&&J.Z>.02f);
        EXPECT(J.P.Z>=0&&J.P.Z<670&&Length(J.P)>1);
        Short=std::min(J.X,Short);Long=std::max(J.X,Long);
    }
    for(int Slot=0;Slot<3;++Slot){
        EXPECT(Length(O.Target[Slot]-O.J[1+Slot].P)<.01f);
        EXPECT(O.Target[Slot].Z>69&&O.Target[Slot].Z<500);
        if(Slot){
            EXPECT(Length(O.Target[Slot]-O.J[5+Slot].P)<.01f);
            EXPECT((Slot==1?-1.f:1.f)*O.Target[Slot].Y>91);
        }
    }
    const auto tip=[&](int N,int L){return O.J[N].P+O.J[N].Forward()*(O.J[N].X*L);};
    for(int J=0;J<2;++J){
        const int N=12+10*J;
        EXPECT(Length(tip(N,I.Kind==33?130:I.Kind==34?97:74)-O.J[N+1].P)<.001f);
        EXPECT(Length(tip(N+7,I.Kind==33?82:70)-O.J[N+8].P)<.001f);
        EXPECT(Length(tip(N+8,I.Kind==33?58:75)-O.J[N+9].P)<.001f);
        if(I.Kind==33){
            EXPECT(Length(tip(N+1,125)-O.J[2+J].P)<.001f);
            EXPECT(Length(tip(N+5,220)-tip(N+6,288))<.001f);
            EXPECT(Length(tip(N+2,167)-tip(N+6,288))<.001f);
        }else if(I.Kind==34){
            EXPECT(Length(tip(N+4,110)-O.J[N+5].P)<.001f);
            EXPECT(Length(tip(N+1,100)-O.J[N+2].P)<.001f);
            EXPECT(Length(tip(N+5,145)-O.J[J+2].P)<.001f);
        }else EXPECT(Length(tip(N+1,78)-O.J[N+2].P)<.001f);
    }
    ++States;
}
static void vec(V p){std::printf(" %.7g %.7g %.7g",p.X,p.Y,p.Z);}
static void pose(FPose& O,const FClock& C,float Sec,float Dt,int Frame=-1,bool Hurt=false){
    FState I;I.Kind=33+C.Zone;I.Phase=C.Stage;I.Age=Sec;I.Lit=C.Lit();I.Open=C.Open();I.Tell=C.Tell();I.Broken=C.Broken;
    I.Stride=C.Play==EPlay::Roam?1.f:.27f;I.Step=Sec*7.f;I.Aim=14*std::cos(Sec*1.2f);
    I.Charge=C.Lit()?C.U():0.f;
    I.Strike=C.Play==EPlay::Cast?std::max(0.f,.42f-Custodian::CutAge(C)):0;
    I.Flash=Hurt?.14f:C.Play==EPlay::Open&&C.U()<.09f?.13f:0;
    CustodianRig::Move(I,O,Dt,C);verify(I,O);
    if(Frame<0)return;
    std::printf("%d %d %d %d %d %d %.7g %.7g %.7g",C.Zone,Frame,I.Phase,I.Tell,I.Lit,I.Broken,I.Charge,I.Open,I.Strike);
    for(int N=0;N<32;++N){
        const auto& J=O.J[N];vec(J.P);vec({J.Pitch,J.Yaw,J.Roll});vec({J.X,J.Y,J.Z});
        vec(Channel(N)<0?V{}:CustodianRig::Lamp(I,O,N).Color);
    }
    std::puts("");
}
static void samples(){
    for(int Kind=0;Kind<3;Kind++){
        FPose O;
        for(int I=0;I<360;++I){
            FClock S;S.Start(Kind,2);S.Stage=I/120;
            const int F=I%120;
            S.Move=S.Stage==0?1:4;
            if(F<20){S.Set(S.Stage?EPlay::Shift:EPlay::Roam,20.f);S.Left=20.f-F;}
            else if(F<72){S.Set(EPlay::Tell,52.f);S.Left=72.f-F;if(I>=294)S.Broken=1;}
            else if(I>=312){S.Broken=3;S.Set(EPlay::Open,1.6f);S.Left=(360-I)/30.f;}
            else{S.Set(EPlay::Cast,Custodian::CastTime(S));S.Left=S.Length-(F-72)/47.f*S.Length;}
            pose(O,S,I/30.f,1.f/30,I);
        }
    }
}
static int Questions=0;
static void simulation(){
    for(int Zone=0;Zone<3;++Zone)for(int Level:{0,2})for(int Rate:{20,30,60,144}){
        FClock C;C.Start(Zone,Level);FPose O;
        for(int I=0;I<Rate*59;++I){
            const float Time=float(I)/Rate;
            if(I==19*Rate)EXPECT(C.Change(66,100));
            if(I==39*Rate)EXPECT(C.Change(29,100));
            const float Dt=1.f/Rate;
            const auto Event=Custodian::Tick(C,Dt,true);
            if(Event==SummitDuel::Raise)EXPECT(C.Length>1.23f);
            pose(O,C,Time,Dt);
            int Count=0;
            Custodian::Paint(C,4060.f,[&](Custodian::V P,float H,Custodian::V Q,float Z,int Color,float Size){
                EXPECT(std::isfinite(P.X+P.Y+H+Q.X+Q.Y+Z+Size)&&Size>0&&Color>=0&&Color<5);++Count;
            });
            Count+=C.Lit()==3?8:C.Lit()?4:0;
            Peak=std::max(Peak,Count);EXPECT(Count<=96);
        }
        EXPECT(C.Stage==2&&C.Strikes>=8);
    }
    for(int Z=0;Z<3;++Z)for(int L:{0,2})for(int S=0;S<3;++S)for(int M=1;M<=4;++M){
        FClock C;C.Start(Z,L);C.Stage=S;C.Move=M;C.Set(EPlay::Tell,Custodian::Warning(C));
        const int Mask=C.Lit();EXPECT(Mask==SummitDuel::Mask(M));
        auto Stopped=C;
        for(int P=1;P<=2;++P)if(Mask&P){
            EXPECT(Stopped.Cut(P));EXPECT(!Stopped.Cut(P));
            EXPECT(!(Custodian::Pattern(Stopped,1200).Contact({0,0},0,0,4)&P));
        }
        EXPECT(Stopped.CutOpen&&Stopped.Open()>2&&Stopped.Stops==1);
        for(int P=0;P<=2;++P){
            if(P&&Mask!=3)continue;
            auto Partial=C;if(P)EXPECT(Partial.Cut(P));
            Partial.Set(EPlay::Cast,Custodian::CastTime(Partial));
            for(float R:{0.f,330.f,1200.f,4220.f,6800.f}){
                const auto G=Custodian::Pattern(Partial,R);EXPECT(G.Num>0&&G.Num<=4);
                for(int J=0;J<G.Num;++J){
                    const auto& Strike=G.Lines[J];
                    EXPECT((Strike.Port&Partial.Live())&&!(P&Strike.Port));
                    for(int K=0;K<=21;++K){
                        const float T=float(K)/21,Age=Strike.Start+T*Strike.Time;
                        EXPECT(Strike.Contains(Strike.Point(T,.5f,.17f),0,Age-.03f,Age+.01f));
                        EXPECT(!Strike.Contains(Strike.Point(T,.5f,.17f),310,Age-.03f,Age+.01f));
                        ++Questions;
                    }
                }
                const auto Idle=G.Contact({0,0},0,0,Partial.Length);
                if(!P)EXPECT(Idle);
                // A stationary aimed walk at 345 cm/s can reach a safe position
                // after lock without a dash, active technique or specific gear.
                Custodian::V Escape{};
                if(Z==0)Escape=M==4?Custodian::V{0,412}:Custodian::V{0,516};
                if(Z==1)Escape={-386,0};
                if(Z==2)Escape={0,310};
                const float Gap=C.Length*(1-Custodian::Lock);
                if(!Custodian::Return(C))EXPECT(!G.Contact(Escape,0,0,Partial.Length));
                if(M==4&&Z==0&&L)EXPECT(!G.Contact(Escape,116,0,Partial.Length));
                if(M==4&&Z==2&&L)EXPECT(!G.Contact({227,496},0,0,Partial.Length));
                EXPECT(Gap>.9f);
                for(int Q=0;Q<3;++Q){
                    FClock Hold=Partial;
                    FPose O;for(int J=0;J<39;++J){
                        Hold.Left=Hold.Length*(1-J/39.f);pose(O,Hold,2.7f*Q+J*.061f,0);
                    }
                }
            }
        }
    }
}
static void stress(){
    for(int Zone=0;Zone<3;++Zone){
        int F=0;
        for(int M=1;M<=4;++M)for(int K=0;K<3;++K)for(int Frame=0;Frame<21;++Frame){
            FClock S;S.Start(Zone,2);S.Stage=2;S.Move=M;
            if(K!=0&&M<3)continue;
            const bool Hurt=Frame%2==0;
            S.Broken=K;
            FPose O;
            const float T=.63473f*Frame+K*2.3f;
            for(int I=0;I<19;++I){
                if(I<3)S.Set(EPlay::Tell,Custodian::Warning(S));
                else if(I<16)S.Set(EPlay::Cast,Custodian::CastTime(S));
                else if(I<18)S.Set(EPlay::Open,2);
                else S.Set(EPlay::Shift,1);
                S.Left=S.Length*(I<3?1-I*.5f:I<16?1-(I-3)/12.f:.5f);
                pose(O,S,T+.157f*I,0,F++,Hurt);
            }
        }
    }
}
static void warnings(){
    for(int Zone=0;Zone<3;++Zone)for(int View=0;View<5;++View){
        FClock C;C.Start(Zone,2);C.Stage=2;
        C.Move=View==0?1:View==1?3:4;
        if(View==3)C.Broken=1;
        if(View==2||View==4){
            C.Set(EPlay::Cast,Custodian::CastTime(C));
            C.Left-=View==4?Custodian::Tail(C)+.12f:Zone==1?.63f:.21f;
        }else{
            C.Set(EPlay::Tell,Custodian::Warning(C));
            C.Left*=.19f;
        }
        Custodian::Paint(C,1210,[&](Custodian::V P,float H,Custodian::V Q,float Z,int Color,float Size){
            std::printf("%d %d %.4f %.4f %.4f %.4f %.4f %.4f %d %.4f\n",Zone,View,P.X,P.Y,H,Q.X,Q.Y,Z,Color,Size);
        });
    }
}
int main(int Argc,char**){
    if(Argc>2){warnings();return 0;}
    if(Argc>1){stress();return 0;}
    simulation();samples();
    std::fprintf(stderr,"Verified %d poses, %d swept contacts, peak %d strips, scale %.3f..%.3f\n",States,Questions,Peak,Short,Long);
}
