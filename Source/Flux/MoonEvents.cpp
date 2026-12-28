#include "MoonEvents.h"
#include "Field.h"
#include "FluxRibbons.h"
#include "AudioFX.h"
#include "Camera/CameraComponent.h"

namespace Moonwell::Glow
{
constexpr int32 Body[]={1,0,4};
constexpr int32 Edge[]={4,4,1};
constexpr double Life[]={.66,.47,.215,.34,.30,.365,.48,.57,.57};
constexpr float Hold[]={.145f,.134f,.079f,.12f,.09f,.115f,.14f,.29f,.16f};
constexpr int32 Calls[]={287,290,291,294,295,296,297,298,299};
int32 Sound(int32 Event,int32 Form,bool Alternate)
{
    if(!Event)return Calls[0]+Form;
    if(Event!=2)return Calls[Event];
    if(!Alternate)return Calls[Event]+Form;
    return 300+Form;
}
FLinearColor Tint(int32 Form)
{
    if(Form==0)return {.18f,2.f,3.7f};
    if(Form==1)return {3.4f,1.54f,.33f};
    return {.26f,3.4f,1.33f};
}
void Ink(FFluxPen& Out,const FFluxPulse& P,double T)
{
    const int32 E=P.Event,K=P.Family,H=Body[K],G=Edge[K];
    const FVector Up=FVector::UpVector;
    const double Fade=1.-T*T, Ease=1.-(1.-T)*(1.-T)*(1.-T);
    const FVector Axis=(P.A-P.B).GetSafeNormal(1.e-8,FVector::ForwardVector);
    const FVector Side=(Up^Axis).GetSafeNormal(1.e-8,FVector::RightVector);
    const FVector Lift=Axis^Side;
    if(E==0||E==1)
    {
        // Different silhouettes rise out of the same three rotating
        // sections of the floor seal. Dissolution folds them back down.
        const double Birth=E==0?Ease:1.-T*T;
        const double Glow=E==0?Fade:1.-T;
        const FVector Floor=P.B+Up*4.;
        for(int J=0;J<3;++J)
        {
            const double A=J*UE_DOUBLE_TWO_PI/3.+(K==2?-1.:1.)*Birth*.64;
            const double R=27.+70.*Birth;
            const FVector D=Out.Radial(A),V=Up^D;
            Out.Arc(H,Floor,D*R,V*R,.08,1.45,8,2.55*Glow);
            Out.Arc(G,Floor+Up*2.,D*(R*.72),V*(R*.72),.86,.89,4,1.45*Glow);
            const FVector C=Floor+D*(R*.79)+Up*(16.+Birth*(91.+J*8.));
            for(int S:{-1,1})
            {
                const FVector Wing=V*(12.*S);
                if(K==0)
                {
                    Out.Line(G,C,C+Wing+Up*20.,2.5*Glow,.12);
                    Out.Line(H,C+Wing+Up*12.,C+Wing*1.28-Up*19.,1.75*Glow,.14);
                }
                else if(K==1)
                {
                    Out.Line(H,C+Wing*1.4+Up*14.,C+Wing*1.36-Up*6.,2.3*Glow,1.);
                    Out.Line(G,C+Wing*1.36-Up*6.,C-Up*19.,2.4*Glow,.48);
                    Out.Line(H,C+Up*11.,C+Wing*1.4+Up*14.,2.*Glow);
                }
                else
                {
                    const FVector Stem=C+Wing+Up*12.;
                    Out.Line(H,C-Up*11.,Stem,2.4*Glow,.55);
                    Out.Line(G,Stem,Stem+Wing*.38+Up*17.,1.66*Glow,.12);
                    Out.Line(H,Stem-Up*5.,Stem+Wing*1.09+Up*6.,1.83*Glow,.12);
                }
            }
            for(int M=0;M<3;++M)
            {
                const double Vary=.14+M*.3;
                FVector Spark=Floor+Out.Radial(A+.46+M*.29)*(R*.83)+Up*(18.+Vary*Birth*99.);
                Out.Line(G,Spark,Spark+Up*(15.+M*4.)+V*7.,2.12*Glow,.05);
            }
        }
        return;
    }
    if(E==7)
    {
        // A close, short mark at the target. No through-wall beam.
        for(int S:{-1,1})
        {
            const FVector Tip=P.A+Up*(101.+17.*Ease);
            const FVector Back=Tip+Side*(S*25.)+Up*24.;
            Out.Line(G,Back,Tip,3.6*Fade,.5);
            Out.Line(H,Back,Back+Up*14.,2.*Fade,.125);
        }
        return;
    }
    if(E==8)
    {
        // Travel stops short of the camera and converges on the wrist.
        const FVector End=P.A-Axis*80.-Up*36.;
        if((End-P.B).SizeSquared()<225.)return;
        for(int J=0;J<3;++J)
        {
            const double A=J*UE_DOUBLE_TWO_PI/3.;
            auto Track=[&](double Q)
            {
                const double S=FMath::Clamp(Q,0.,1.);
                const double Theta=A+6.4*S;
                const double R=18.*FMath::Sin(S*UE_DOUBLE_PI);
                return P.B+(End-P.B)*S+(Side*FMath::Sin(Theta)+Lift*FMath::Cos(Theta))*R+Up*(R*1.8);
            };
            for(int J2=0;J2<4;++J2)
            {
                double Tip=.17+T*.83-J2*.037;
                Out.Line(J==0?H:G,Track(Tip),Track(Tip-.037),2.7*Fade*(1.-J2*.18),.74);
            }
        }
        return;
    }
    if(E==5)
    {
        for(int J=0;J<10;++J)
        {
            const FVector D=Out.Radial(J*UE_DOUBLE_TWO_PI/10.);
            const FVector Base=P.B+Up*5.+D*(29.+74.*Ease);
            Out.Line(J%2?G:H,Base,Base+D*13.+Up*(26.+T*69.),2.8*Fade,.14);
        }
        return;
    }
    if(E==3||E==4)
    {
        // Interception briefly draws a faceted shield normal to contact.
        // On a primed counter its panels point inward toward the target.
        const double R=E==3?19.+47.*Ease:62.-39.*Ease;
        const FVector Mid=P.A-Axis*(9.*T);
        for(int J=0;J<6;++J)
        {
            const double A=UE_DOUBLE_PI/3.*J+T*.55;
            const FVector D=Side*FMath::Cos(A)+Lift*FMath::Sin(A);
            const FVector X=Side*FMath::Cos(A+1.01)+Lift*FMath::Sin(A+1.01);
            Out.Line(H,Mid+D*R,Mid+X*R,3.*Fade,1.);
            Out.Line(G,Mid+D*R,Mid+D*(.64*R)+Axis*(12.*Fade),2.*Fade,.25);
            if(E==4)Out.Line(H,Mid+D*R,Mid+D*R-Axis*48.,2.2*Fade,.03);
        }
        return;
    }
    if(E==6)
    {
        for(int J=0;J<8;++J)
        {
            const double A=UE_DOUBLE_TWO_PI*J/8.+.27;
            const FVector D=Side*FMath::Cos(A)+Lift*FMath::Sin(A);
            const FVector Fork=P.A+D*(22.+51.*Ease)+Axis*(26.*Ease-7.);
            Out.Line(H,P.A+D*14.,Fork,3.*Fade,.33);
            Out.Line(G,Fork-D*17.,Fork+D*18.-Axis*27.,2.25*Fade,.06);
        }
        Out.Arc(G,P.A,Side*(38.+74.*Ease),Lift*(38.+74.*Ease),T,UE_DOUBLE_TWO_PI,24,2.2*Fade);
        return;
    }
    // Short arcs stay at the point of impact. The ordinary claw, jaw
    // and antler traces are distinct even against a wall or a group.
    for(int J=-1;J<=1;++J)
    {
        const double Sign=K==0?1.:(J==0?-1.:1.);
        const FVector C=P.A+Side*(J*11.)-Axis*(11.*Fade);
        if(K==1)
        {
            for(int S:{-1,1})
                Out.Line(H,C+Lift*(S*(27.-18.*Ease))-Axis*16.,C+Axis*9.+Lift*(S*4.),2.65*Fade,.16);
        }
        else if(K==2)
        {
            Out.Line(H,C,C+Axis*(34.*Ease+7.)+Lift*(J*17.),2.64*Fade,.18);
            Out.Line(G,C,C-Axis*26.+Lift*15.,1.44*Fade,.16);
        }
        else
        {
            Out.Arc(J==0?G:H,C,Lift*33.+Side*21.,Axis*28.,.18+T*.78,Sign*1.85,5,2.23*Fade);
        }
    }
}
}
void Moonwell::FX(AField& F,int32 Event,int32 Form,FVector At,FVector From)
{
    if(Event<0||Event>=9||Form<0||Form>=3||At.ContainsNaN()||From.ContainsNaN())return;
    auto& Lines=F.Ribbons;
    Lines.Queue(Glow::Ink,Event,Form,At,From,Glow::Life[Event]);
    const bool Distant=FVector::DistSquared(F.Eye->GetComponentLocation(),At)>104.*104.;
    if(Distant&&Event!=7&&Event!=8)
    {
        const float Span=Event==2?37.f:Event==6?145.f:Event==3?94.f:78.f;
        F.Flare(At,Glow::Tint(Form)*.68f,Span,Event==2?.123f:.238f,Event==6?1:2,Event==1?.38f:1.56f);
    }
    if(Lines.Quiet[Event]<=0.f)
    {
        const bool Alt=Event==2&&FMath::Fmod(F.Age,.65f)>.38f;
        const int32 Cue=Glow::Sound(Event,Form,Alt);
        Lines.Quiet[Event]=Glow::Hold[Event];
        if(Event==8||Event==7)FluxSound(F.GetWorld(),Cue);
        else FluxWorldSound(F.GetWorld(),Cue,At,Event==2?.34f:Event==1?.23f:.51f,2700.f);
    }
}

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonwellRibbonTest,"Flux.Moonwell.Ribbons",EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FMoonwellRibbonTest::RunTest(const FString&)
{
    FFluxRibbons R;
    const FVector Eye(27.,-7.,120.);
    int32 Hits=0,Visible=0,Shapes=0,MaxLines=0;
    bool Bounds=true,Valid=true,Sounds=true;
    for(int32 K=0;K<3;++K)for(int32 E=0;E<9;++E)
    {
        for(bool Alt:{false,true})
        {
            const int32 Call=Moonwell::Glow::Sound(E,K,Alt);
            Sounds&=Call>=287&&Call<=302;
            if(Call>=287&&Call<=302)Hits|=(1<<(Call-287));
        }
        bool Any=false;
        for(int32 Q=0;Q<5;++Q)for(int32 J=0;J<48;++J)
        {
            R.Pen.Reset(Eye);
            const FVector A=Q==2?Eye:Q==4?FVector(901.,415.,225.):FVector(701.,317.,126.);
            const FVector B=Q==0?A-FVector(0,0,65.):Q==1?A-FVector(175.,126.,-48.):Q==2?Eye:Q==3?Eye+FVector(0,0,28.):A;
            const FFluxPulse P{Moonwell::Glow::Ink,A,B,0.,1.,0.,E,K,0};
            P.Shape(R.Pen,P,J/48.);
            MaxLines=FMath::Max(MaxLines,R.Pen.Count);
            if(R.Pen.Count){Any=true;++Visible;}
            for(auto& Set:R.Pen.Ink)
            {
                Bounds&=Set.V.Num()%6==0&&Set.I.Num()==Set.V.Num()*4;
                for(int32 I:Set.I)Bounds&=I>=0&&I<Set.V.Num();
                for(const FVector& Point:Set.V)Valid&=!Point.ContainsNaN()&&Point.SizeSquared()<1600.*1600.;
            }
        }
        Shapes+=int32(Any);
    }
    TestTrue(TEXT("All 16 mapped calls"),Sounds&&Hits==65535);
    TestTrue(TEXT("Finite, indexed, bounded per-event geometry"),Bounds&&Valid&&MaxLines<=96);
    TestEqual(TEXT("All form and event pairs have visible motion"),Shapes,27);
    TestTrue(TEXT("Visible over time"),Visible>2500);
    for(int32 Q=0;Q<300;++Q)
    {
        R.Queue(Moonwell::Glow::Ink,0,2,FVector(100.),Eye,.2);
        R.Queue(Moonwell::Glow::Ink,3,1,FVector(80.),Eye,1.,Q/300.,57);
    }
    TestEqual(TEXT("Concurrent event budget"),R.Pulses.Num(),FFluxRibbons::MaxPulses);
    TestTrue(TEXT("Threat remains current"),R.Pulses.ContainsByPredicate([](const FFluxPulse& P){return P.Handle==57&&P.Phase>.995;}));
    R.Remove(57);
    TestEqual(TEXT("A single held event"),R.Pulses.Num(),FFluxRibbons::MaxPulses-1);
    R.Pen.Reset(Eye);
    for(auto& P:R.Pulses)P.Shape(R.Pen,P,.12);
    TestEqual(TEXT("Clamped combined stroke budget"),R.Pen.Count,FFluxPen::Limit);
    R.Reset();
    TestTrue(TEXT("Clean reset"),R.Pen.Count==0&&R.Pulses.IsEmpty());
    return true;
}
#endif
