#include "PatrolFX.h"
#include "FluxRibbons.h"
#include "Field.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"

namespace PatrolFX::Ink
{
constexpr int32 Hue[]={0,3,0,4,2};
constexpr int32 Guide=504, Accent=505;
constexpr double Duration[]={.56,.12,.12,.245,.12,.23,.475,.25};
void Draw(FFluxPen& Pen,const FFluxPulse& P,double Age)
{
    const int32 K=P.Family,E=P.Event,H=Hue[K];
    const FVector A=P.A,B=P.B;
    const FVector Up=FVector::UpVector;
    const FVector Dir=(B-A).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector Right=(Up^Dir).GetSafeNormal(1.e-8,FVector::RightVector);
    const FVector Normal=Dir^Right;
    const double T=FMath::Clamp(FMath::Abs(P.Phase),0.,1.);
    const double Fade=1.-Age*Age, Sweep=Age*(2.-Age);
    auto Circle=[&](FVector Mid,double R,int N,double W,int Ink)
    {
        Pen.Arc(Ink,Mid,FVector::ForwardVector*R,FVector::RightVector*R,0.,UE_DOUBLE_TWO_PI,N,W);
    };
    auto X=[&](double Q){return A+(B-A)*Q;};
    auto Cross=[&](FVector Mid,FVector Horizontal,FVector Vertical,double W,int I)
    {
        Pen.Line(I,Mid-Horizontal,Mid+Horizontal,W,1.);
        Pen.Line(I,Mid-Vertical,Mid+Vertical,W,1.);
    };
    if(E==0)
    {
        for(int J=0;J<4;++J)
        {
            const double Q=J*UE_DOUBLE_PI*.5+Age*.55;
            const FVector D=Pen.Radial(Q),Wing=Up^D,Mid=A+D*(43.+38.*Sweep)+Up*(7.+Age*138.);
            Pen.Arc(H,A+Up*6.,D*89.,Wing*89.,0.,1.29,7,3.*Fade);
            Pen.Line(H,Mid-Wing*11.,Mid+Up*22.,2.6*Fade,.36);
            Pen.Line(H,Mid+Wing*11.,Mid+Up*22.,2.6*Fade,.36);
        }
        return;
    }
    if(E>=5)
    {
        // Crisp outward shards on an interruption, quiet settling on
        // expiry. No full-screen flash when the player takes a hit.
        const double Span=(E==6?89.:E==7?34.:46.)*Sweep;
        for(int J=0;J<9;++J)
        {
            const FVector D=Pen.Radial(UE_DOUBLE_TWO_PI*J/9.);
            const FVector Point=A+D*Span+Up*((J%3-1)*Span*.81+(E==5?0.:28.*Age-47.*Age*Age));
            Pen.Line(E==6&&J%2?1:H,Point,Point-D*(18.*Fade)+Up*(12.-J*2.),(E==6?4.1:2.2)*Fade,.1);
        }
        return;
    }
    if(P.Phase<0.)
    {
        // In a narrow passage the caster uses a twin shot. The two
        // pointers stop at the muzzle end, before the player's torso.
        for(int S:{-1,1})
        {
            FVector C=A+Right*(S*(31.-19.*T));
            const double Stretch=26.+41.*T;
            Pen.Line(H,C,C+Dir*Stretch,3.,.33);
            Pen.Line(H,C+Dir*Stretch,C+Dir*(Stretch-17.)+Right*(S*12.),2.5,.3);
        }
        Pen.Arc(H,A,Right*46.,Normal*46.,T*3.,T*UE_DOUBLE_TWO_PI,16,2.2);
        return;
    }
    if(E==3)
    {
        if(K==3)
        {
            Pen.Line(H,A,B,4.3*Fade,.73);
            for(int S:{-1,1})
            {
                const FVector C=B+Up*(24.+66.*Sweep)+Right*(32.*S);
                Cross(C,Right*11.,Up*13.,3.9*Fade,H);
            }
        }
        else if(K==4)Circle(B,39.+35.*Sweep,22,3.2*Fade,H);
        else if(K==1)Pen.Line(H,A,B,4.*Fade,1.);
        else Circle(A,66.+104.*Sweep,21,3.3*Fade,H);
        return;
    }
    const bool Active=E==4;
    if(K==1)
    {
        // Pegs remain at the exact collision endpoints. The wire
        // changes from stitching to a continuous span when armed.
        for(FVector End:{A,B})
        {
            Pen.Line(H,End-Up*29.,End+Up*37.,3.5,.9);
            for(int S:{-1,1})Pen.Line(H,End+Up*36.,End+Up*22.+Dir*(S*12.),3.2,.4);
            Circle(End-Up*24.,17.,8,1.9,H);
        }
        if(Active)Pen.Line(H,A,B,3.8,1.);
        for(int J=0;J<13;++J)
        {
            const double Q=(J+.5)/13.;
            if(!Active)
            {
                const double Half=.018+.019*T;
                Pen.Line(H,X(Q-Half),X(Q+Half),1.6+2.*T,1.);
            }
            if(J%2==0)
            {
                const FVector C=X(Q),Tip=C+Up*(Active?9.:5.+14.*T);
                Pen.Line(Active?2:H,C-Dir*8.,Tip,1.86,.37);
                Pen.Line(Active?2:H,C+Dir*8.,Tip,1.86,.37);
            }
        }
        return;
    }
    if(K==3)
    {
        for(int J=0;J<14;++J)
        {
            const double Q=J/14.;
            Pen.Line(H,X(Q),X(Q+.027+.038*T),1.5+T,1.);
        }
        Pen.Arc(H,B,Right*58.,Normal*58.,-.5*UE_DOUBLE_PI,UE_DOUBLE_TWO_PI*T,23,2.5);
        for(double Q:{.23,.49,.76})Cross(X(Q),Right*11.,Normal*11.,2.4,H);
        return;
    }
    if(K==2&&Active)
    {
        // The damaging front is bounded by A and B. No light projects
        // farther along the sides of the wave than the collision test.
        Pen.Line(H,A,B,5.4,1.);
        for(int J=0;J<13;++J)
        {
            const double Q=J/13.;
            const FVector Peak=X(Q+.5/13.)+Up*(14.+9.*FMath::Cos(T*16.+J*.86));
            Pen.Line(J%3?H:2,X(Q),Peak,3.85,.6);
            Pen.Line(H,X(Q+1./13.),Peak,3.1,.49);
        }
        return;
    }
    if(K==4&&Active)
    {
        Circle(B,74.,21,3.5,H);
        for(int S:{-1,1})
        {
            const FVector C=A+Right*(S*29.);
            Pen.Line(H,C,C-Dir*98.+Right*(28.*S),3.3,.07);
            Pen.Line(H,C-Dir*31.,C-Dir*129.+Up*12.,1.7,.12);
        }
        return;
    }
    // Two broken rails define the full charge width. Ramped chevrons
    // read as forward travel even with a muted or monochrome display.
    const double Half=P.Width>0.?P.Width:(K==2?210.:74.);
    for(int S:{-1,1})
    {
        const FVector Offset=Right*(S*Half);
        for(int J=0;J<14;++J)
        {
            const double Q=J/14.;
            Pen.Line(H,X(Q)+Offset,X(Q+.031+.038*T)+Offset,1.48+T,1.);
        }
        for(int J=1;J<=6;++J)
        {
            const FVector Tip=X(J/7.);
            Pen.Line(H,Tip-Dir*35.+Right*(S*39.),Tip,J<=6*T?3.2:1.65,.76);
        }
    }
    if(K==4)
    {
        Circle(B,74.,24,2.7,H);
        Pen.Arc(H,B+Up*3.,FVector::ForwardVector*62.,FVector::RightVector*62.,0.,T*UE_DOUBLE_TWO_PI,18,3.4);
    }
}
}
void PatrolFX::Cue(AField& F,int32 Kind,int32 Event,FVector A,FVector B,float Alpha,float HalfWidth,int32 Rank)
{
    if(Kind<1||Kind>4||Event<0||Event>7||A.ContainsNaN()||B.ContainsNaN()||!FMath::IsFinite(Alpha))return;
    auto& Lines=F.Ribbons;
    const bool Field=Event==1||Event==2||Event==4;
    if(Event==0||Event>=3)Lines.Remove(Ink::Guide);
    if(Event==0||Event==5||Event==6||Event==7)Lines.Remove(Ink::Accent);
    Lines.Queue(Ink::Draw,Event,Kind,A,B,Ink::Duration[Event],Alpha,
        Field?Ink::Guide:Event==3?Ink::Accent:0,FMath::Clamp(double(HalfWidth),0.,300.));
    if(Event==2||Event==4)return;
    const int32 Stage=Event==1?0:Event==3?1:Event==6?2:INDEX_NONE;
    const int32 CueIndex=Rank>=1&&Rank<=3&&Stage>=0?533+3*(Rank-1)+Stage:Event==0?311:Event==1?302+Kind:Event==3?306+Kind:
        Event==6?312:Event==7?313:314;
    const float Volume=Event==1?.83f:Event==6?.75f:Event==5?.28f:.58f;
    const FVector Source=Kind==1&&Event==1?(A+B)*.5:A;
    FluxWorldSound(F.GetWorld(),CueIndex,Source,Volume,Event==1?5100.f:3800.f);
    if(Event==6&&FVector::DistSquared(F.Eye->GetComponentLocation(),A)>145.*145.)
        F.Flare(A,FLinearColor(.34f,2.1f,3.2f),131.f,.215f,1,1.33f);
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPatrolInkTest,"Flux.Vanguard.Telegraphs",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FPatrolInkTest::RunTest(const FString&)
{
    bool Valid=true,Accurate=true;
    int32 Samples=0,Shown=0,Peak=0;
    FFluxPen Pen;
    for(int32 K=1;K<=4;++K)for(int32 E=0;E<8;++E)
    for(int32 Q=0;Q<6;++Q)for(int32 J=0;J<=60;++J)
    {
        const double Width=K==4?74.:Q==0?89.:Q==1?140.:210.;
        const FVector A(41.,-28.,117.),B=Q==5?A:A+FVector(860.,0.,0.);
        Pen.Reset(Q==4?A:FVector(0.,0.,405.));
        const double T=J/60.;
        const bool Bolt=Q==3&&E>=1&&E<=3;
        const FFluxPulse P{PatrolFX::Ink::Draw,A,B,0.,1.,Bolt?-T-.0001:T,E,K,0,Width};
        P.Shape(Pen,P,T*.89);
        ++Samples;
        if(Pen.Count)++Shown;
        Peak=FMath::Max(Peak,Pen.Count);
        double Wide=0.;
        for(auto& Set:Pen.Ink)
        {
            for(int32 I:Set.I)Valid&=I>=0&&I<Set.V.Num();
            for(const FVector& V:Set.V)
            {
                Valid&=!V.ContainsNaN()&&(V-A).SizeSquared()<1200.*1200.;
                Wide=FMath::Max(Wide,FMath::Abs(V.Y-A.Y));
            }
        }
        if((K==2||K==4)&&E==2&&Q<3)Accurate&=Wide>=Width-1.&&Wide<=Width+4.;
    }
    TestEqual(TEXT("Normalized phase samples including lane, fallback and close pass"),Samples,11712);
    TestTrue(TEXT("Warning width follows probe clipping"),Accurate);
    TestTrue(TEXT("Finite indices and visible tells"),Valid&&Shown>10300&&Peak<=120);
    return true;
}
#endif
