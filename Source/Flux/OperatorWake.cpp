#include "OperatorWake.h"
#include "OperatorWakeRules.h"
#include "Field.h"
#include "Hero.h"
#include "OutputRules.h"
#include "Camera/CameraComponent.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace SignalCrew::Wake
{
struct FStreak
{
    FVector A,B;
    float Gauge,Life,Born;
};
struct FArc
{
    FVector Center,Axis;
    double Span,Phase;
    int32 Variant;
    float Born;
    bool Target;
};

struct FCoat
{
    TWeakObjectPtr<UMaterialInstanceDynamic> Dye;
    TArray<FVector> Vertices;
    TArray<FVector2D> UV;
    void Allocate()
    {
        Vertices.SetNumZeroed(Capacity*4);
        UV.SetNumZeroed(Capacity*4);
    }
    void Quad(int32 Base,FVector A,FVector B,FVector R0,FVector R1,double Outer,double Inner)
    {
        Vertices[Base]=A+R0*Inner;
        Vertices[Base+1]=A+R0*Outer;
        Vertices[Base+2]=B+R1*Outer;
        Vertices[Base+3]=B+R1*Inner;
    }
};
}

struct FOperatorWakeBatch
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    int32 Pilot=INDEX_NONE,Count=0,Previous=0;
    double Budget=0.,Lens=1.;
    bool Full=false;
    FVector Pivot=FVector::ZeroVector,Eye=FVector::ZeroVector;
    FVector Front=FVector::ForwardVector,Side=FVector::RightVector,Up=FVector::UpVector;
    TArray<SignalCrew::Wake::FStreak> Links;
    TArray<SignalCrew::Wake::FArc> Shapes;
    SignalCrew::Wake::FCoat Ink[3];

    bool Setup(AField& F,int32 Hero)
    {
        using namespace SignalCrew::Wake;
        UMaterialInterface* Core=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"));
        UMaterialInterface* Soft=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Corona.M_Corona"));
        if(!Core||!Soft)return false;
        auto* Surface=NewObject<UProceduralMeshComponent>(&F,NAME_None,RF_Transient);
        Surface->SetAbsolute(true,true,true);
        Surface->SetCanEverAffectNavigation(false);
        Surface->SetGenerateOverlapEvents(false);
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->SetCastShadow(false);
        Surface->SetVisibility(false);
        Surface->SetReceivesDecals(false);
        Surface->ComponentTags.Add(FName(TEXT("FluxOperatorWake")));
        Pivot=F.GetActorLocation();
        Surface->SetWorldLocation(Pivot);
        TArray<int32> Facets;
        Facets.Reserve(Capacity*12);
        for(int32 I=0;I<Capacity*4;I+=4)
        {
            // Signal is single-sided. Reverse both faces as the viewpoint
            // crosses a strip. Corona is already double-sided.
            Facets.Append({I,I+1,I+2,I,I+2,I+3});
        }
        const int32 FaceCount=Facets.Num();
        for(int32 I=0;I<FaceCount;I+=3)Facets.Append({Facets[I+2],Facets[I+1],Facets[I]});
        TArray<int32> FrontOnly;
        FrontOnly.Append(Facets.GetData(),FaceCount);
        for(int32 K=0;K<3;++K)
        {
            auto* Paint=UMaterialInstanceDynamic::Create(K==2?Soft:Core,Surface);
            if(!Paint){Surface->DestroyComponent();return false;}
            auto& Layer=Ink[K];
            Layer.Allocate();
            Layer.Dye=Paint;
            if(K==2)Paint->SetScalarParameterValue(TEXT("Kind"),3.f);
            Surface->CreateMeshSection(K,Layer.Vertices,K==2?FrontOnly:Facets,{},Layer.UV,{},{},false);
            Surface->SetMaterial(K,Paint);
        }
        Surface->RegisterComponent();
        Mesh=Surface;
        Pilot=Hero;
        Links.Reserve(Capacity);
        Shapes.Reserve(MaxArcs);
        return true;
    }

    void StartFrame(AField& F)
    {
        Count=0;
        Budget=0.;
        Eye=F.Eye->GetComponentLocation();
        const auto View=F.GetControlRotation().Quaternion();
        Front=View.GetForwardVector();
        Side=View.GetRightVector();
        Up=View.GetUpVector();
        Lens=FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(double(F.Eye->FieldOfView)*.5,6.,70.)));
        const int32 Flash=F.OutputCab.Applied.Flash;
        Full=F.Tune[6]>.5f&&!F.OutputCab.Applied.Compact&&Flash>25;
        // A small, contrasting keyline survives strong daylight. Keep
        // the colored edge independent of the optional additive fringe.
        auto Color=Crew::Color(Pilot);
        Color.R*=Color.R;Color.G*=Color.G;Color.B*=Color.B;
        const FLinearColor Dyes[]={
            Color*((Full?2.45f:1.43f)*FluxOutput::Signal(Flash)),
            FLinearColor(.008f,.026f,.033f,1.f),
            Color*(.66f*FluxOutput::Corona(Flash,false,false))};
        for(int32 K=0;K<3;++K)
        {
            if(auto* Mat=Ink[K].Dye.Get())Mat->SetVectorParameterValue(TEXT("Color"),Dyes[K]);
        }
    }

    // Stitch one camera-facing strip into a fixed vertex buffer. Narrow
    // ends get their own projected thickness. UV across the length remains
    // close to the bright center of Corona instead of fading to black.
    void Strip(FVector A,FVector B,FVector Across,double S0,double S1,double Intensity)
    {
        using namespace SignalCrew::Wake;
        if(Count>=Capacity||Intensity<=.06||(B-A).SizeSquared()<.64)return;
        const auto V0=A-Eye,V1=B-Eye;
        const double Z0=V0|Front,Z1=V1|Front;
        if(Z0<141.999||Z1<141.999)return;
        const double Extent=((V0/Z0-V1/Z1)/Lens).Size();
        // Body-space links seen straight down their own axis should not
        // form bright dots over the reticle.
        if(Extent<.003)return;
        const double Area=Extent*(S0+S1)*1.51;
        if(Budget+Area>Coverage(Full))return;
        Budget+=Area;
        const int32 Base=Count*4;
        const auto R0=Across*(S0*Lens*Z0),R1=Across*(S1*Lens*Z1);
        const auto C0=A-Pivot,C1=B-Pivot;
        Ink[0].Quad(Base,C0,C1,R0,R1,1.,-1.);
        Ink[1].Quad(Base,C0,C1,R0,R1,-1.,Full?-1.85:-1.43);
        if(Full)
        {
            const auto Bias=Front*.25;
            Ink[2].Quad(Base,C0-Bias,C1-Bias,R0,R1,4.1,-4.1);
            const double Fade=.22*(1.-Intensity);
            Ink[2].UV[Base]=FVector2D(.48-Fade,.03);
            Ink[2].UV[Base+1]=FVector2D(.48-Fade,.97);
            Ink[2].UV[Base+2]=FVector2D(.52+Fade,.97);
            Ink[2].UV[Base+3]=FVector2D(.52+Fade,.03);
        }
        ++Count;
    }

    void Write(FVector A,FVector B,double Gauge,double Taper=1.,double Fade=1.)
    {
        using namespace SignalCrew::Wake;
        if(Count>=Capacity||Gauge<=0.||Fade<.05||A.ContainsNaN()||B.ContainsNaN())return;
        const auto Mask=SignalCrew::Stroke((A-Eye)|Front,(B-Eye)|Front,Gauge,Full);
        if(!Mask.Visible())return;
        const auto From=FMath::Lerp(A,B,Mask.First),To=FMath::Lerp(A,B,Mask.Last);
        const auto Across=((To-From)^(From-Eye)).GetSafeNormal();
        if(Across.IsNearlyZero())return;
        const auto P=From-Eye,Q=To-Eye;
        const double Z0=P|Front,Z1=Q|Front;
        const double X0=(P|Side)/(Z0*Lens),Y0=(P|Up)/(Z0*Lens);
        const double X1=(Q|Side)/(Z1*Lens),Y1=(Q|Up)/(Z1*Lens);
        if((X0<-1.04&&X1<-1.04)||(X0>1.04&&X1>1.04)||
           (Y0<-1.04&&Y1<-1.04)||(Y0>1.04&&Y1>1.04))return;
        const double Thickness=Half(Gauge,Full)*Fade;
        const auto Aperture=Sight(X0,Y0,X1,Y1);
        auto Piece=[&](double U,double V)
        {
            if(V-U<.0001)return;
            Strip(FMath::Lerp(From,To,Along(U,Z0,Z1)),FMath::Lerp(From,To,Along(V,Z0,Z1)),
                  Across,Thickness*FMath::Lerp(1.,Taper,U),Thickness*FMath::Lerp(1.,Taper,V),Fade);
        };
        if(Aperture.Split())
        {
            Piece(0.,Aperture.Left);
            Piece(Aperture.Right,1.);
        }
        else Piece(0.,1.);
    }

    void Upload()
    {
        auto* Surface=Mesh.Get();
        if(!Surface)return;
        if(!Count)
        {
            Surface->SetVisibility(false);
            return;
        }
        for(int32 K=0;K<3;++K)
        {
            auto& Layer=Ink[K];
            // Always retire the old fringe on the first compact frame.
            const int32 First=K==2&&!Full?0:Count*4;
            for(int32 V=First;V<Previous*4;++V)Layer.Vertices[V]=FVector::ZeroVector;
            if(K==2)Surface->SetMeshSectionVisible(K,Full);
            if(!Full&&K==2)continue;
            Surface->UpdateMeshSection(K,Layer.Vertices,{},Layer.UV,{},{});
        }
        Previous=Count;
        Surface->SetVisibility(true);
    }

    // A compact motif at a sampled emitter. The long spans still come
    // from the collision-clipped work plan. These accents stay local.
    void Shape(const SignalCrew::Wake::FArc& Arc,double Age)
    {
        const FVector C=Arc.Center;
        const auto Axis=Arc.Axis;
        const FVector Z=FVector::UpVector;
        const auto Lateral=(Z^Axis).GetSafeNormal();
        const auto R=Lateral.IsNearlyZero()?Side:Lateral;
        const double T=Arc.Phase,S=Arc.Span;
        const double Fade=1.-FMath::SmoothStep(.56,1.,Age);
        const double Rise=FMath::SmoothStep(0.,.68,Age);
        auto Line=[&](FVector A,FVector B,double Gauge=3.1,double Taper=1.){
            Write(A,B,Gauge,Taper,Fade);
        };
        auto Curve=[&](FVector Origin,FVector U,FVector V,double From,double Through,int Steps,double Gauge)
        {
            auto Point=[&](double Angle){
                const double Rad=FMath::DegreesToRadians(Angle);
                return Origin+U*FMath::Cos(Rad)+V*FMath::Sin(Rad);
            };
            FVector PreviousPoint=Point(From);
            for(int N=1;N<=Steps;++N)
            {
                const auto NextPoint=Point(From+Through*N/Steps);
                Line(PreviousPoint,NextPoint,Gauge,N==Steps?.38:1.);
                PreviousPoint=NextPoint;
            }
        };
        if(Arc.Target)
        {
            // A hit opens a pair of brackets around the actual contact.
            // In reduced mode the same two stationary ticks remain.
            const double Size=S*(Full?.72+.46*Rise:1.);
            for(double Sign:{-1.,1.})
            {
                const auto Edge=C+R*(Sign*Size);
                Line(Edge-R*(Sign*Size*.22)+Z*(Size*.36),Edge,3.2);
                if(Full)
                {
                    Line(Edge,Edge-R*(Sign*Size*.22)-Z*(Size*.36),3.2);
                    if(Arc.Variant)
                        Line(Edge+R*(Sign*Size*.18),Edge+R*(Sign*Size*(.31+.37*Rise)),2.6,.14);
                }
            }
            return;
        }
        if(!Full)return;
        switch(Pilot)
        {
        case Crew::Aris:
        {
            // Split feather tips, rising in the same fan as the volley.
            const double Sign=Arc.Variant<0?-1.:1.;
            const auto Wing=R*Sign;
            const auto Point=C+Axis*(S*Rise);
            Line(Point-Z*S*.52-Wing*S*.53,Point,3.8,.52);
            Line(Point,Point+Z*S*.66-Wing*S*.31,2.4,.14);
            break;
        }
        case Crew::Beck:
        {
            const double Turn=420.*T+Rise*94.;
            for(double A:{Turn,Turn+180.})Curve(C,R*S,Z*S*.8,A,105.,7,3.8);
            break;
        }
        case Crew::Ceto:
        {
            // Flow up from a live well and break into two outward jets.
            for(double Sign:{-1.,1.})
            {
                FVector Last=C;
                for(int J=1;J<=6;++J)
                {
                    const double Q=J*(.54+Rise*.46)/6.;
                    const auto Tip=C+R*(Sign*Q*S*.62)+Z*((3.45*Q-2.62*Q*Q)*S);
                    Line(Last,Tip,3.1,J==6?.21:1.);
                    Last=Tip;
                }
            }
            break;
        }
        case Crew::Dian:
        {
            const double Span=S*(.61+Rise*.39);
            for(double Sign:{-1.,1.})
                for(double Height:{-1.,1.})
                    Line(C+(R*Sign+Z*(Height*.66))*Span*.3,
                         C+(R*Sign+Z*(Height*.66))*Span,4.,.19);
            break;
        }
        case Crew::Enzo:
        {
            const auto Roof=C+Z*(112.+Rise*55.);
            const double Span=S*(1.-.23*Rise);
            for(double Sign:{-1.,1.})
            {
                const auto Corner=Roof+R*Sign*Span;
                Line(Corner-R*Sign*Span*.57,Corner);
                Line(Corner,Corner-Z*Span*.64,3.,.56);
            }
            break;
        }
        case Crew::Faye:
        {
            const double Sign=Arc.Variant<0?-1.:1.;
            const auto Nose=C+Axis*(S*.57);
            for(double H:{-1.,1.})
                Line(C-Axis*S*.35+Z*(H*S*.31)+R*(Sign*S*.52),Nose,3.5,.31);
            break;
        }
        case Crew::Goro:
        {
            // The screen is open in the middle. Only its ribs light up.
            const auto Peak=C+Z*(S*.66);
            for(double Sign:{-1.,1.})
            {
                const auto Wing=R*(S*Sign);
                Line(Peak+Wing*.29,Peak+Wing*.76,3.9);
                Line(Peak+Wing*.76,C+Wing,4.2);
                Line(C+Wing,C+Wing*.88-Z*S*.48,3.9,.26);
                if(Arc.Variant)
                    Line(C+Wing*.78,C+Wing*.58+Z*S*.22,3.2,.23);
            }
            break;
        }
        case Crew::Hali:
        {
            const double Scale=S*(.35+.65*Rise);
            for(double Head:{22.,202.})
                Curve(C-Z*(47.+Rise*20.),R*Scale,Axis*Scale,Head,136.,8,3.7);
            for(double Sign:{-1.,1.})
                Line(C+R*(Sign*Scale*.43),C+R*(Sign*Scale*.67)+Z*Scale*.39,2.8,.14);
            break;
        }
        case Crew::Ivar:
        {
            const auto Tip=C+Z*(S*.32*(1.-Rise));
            for(double Sign:{-1.,1.})
                Line(Tip+Z*S*.84+R*(Sign*.36*S),Tip,4.2,.61);
            Line(Tip+Z*S*1.32,Tip+Z*S*.31,2.5,.35);
            break;
        }
        case Crew::Lumi:
        {
            const auto Moon=C+Z*(S*.32);
            const double Tilt=Arc.Variant<0?64.:187.;
            Curve(Moon,R*S,Z*S,Tilt+Rise*29.,168.,10,3.5);
            Curve(Moon,R*S*.73,Z*S*.73,Tilt+Rise*29.+16.,109.,7,2.1);
            break;
        }
        case Crew::Pax:
        {
            const double Edge=S*(.41+.15*Rise);
            for(double Sign:{-1.,1.})
            {
                const auto SidePoint=C+R*(Edge*Sign);
                Line(SidePoint+Z*91.,SidePoint+Z*91.-R*Sign*Edge*.54,3.8);
                Line(SidePoint+Z*91.,SidePoint+Z*28.,3.3);
                Line(SidePoint+Z*13.,SidePoint-Z*32.,3.3,.63);
            }
            break;
        }
        case Crew::Yara:
        {
            // Trace the two opposing contacts back along their actual
            // 513-degree spiral. Each tail lifts before meeting its tip.
            for(double Sign:{-1.,1.})
            {
                const double Head=FMath::Min(1.,T+Rise*.07);
                FVector Last=FVector::ZeroVector;
                for(int J=0;J<=12;++J)
                {
                    const double FadeBack=J/12.;
                    const double Q=FMath::Clamp(Head-FadeBack*.27,0.,1.);
                    const auto Direction=Axis.RotateAngleAxis(Q*513.,Z);
                    const auto End=C+Direction*(Sign*S*SignalCrew::Spiral(Q))+
                        Z*(FadeBack*(Sign>0.?144.:88.));
                    if(J)Line(Last,End,4.58-2.52*FadeBack,J==12?.2:1.);
                    Last=End;
                }
            }
            break;
        }
        default:break;
        }
    }
};

void FOperatorWake::Begin(AField& Field,int32 Pilot)
{
    End();
    if(Pilot<Crew::Aris||Pilot>Crew::Yara||!Field.GetWorld()||!Field.Eye)return;
    Batch=MakeShared<FOperatorWakeBatch>();
    if(!Batch->Setup(Field,Pilot))End();
}

void FOperatorWake::End()
{
    if(Batch.IsValid())
    {
        if(auto* Surface=Batch->Mesh.Get())Surface->DestroyComponent();
        Batch.Reset();
    }
}

bool FOperatorWake::Ready()const{return Batch.IsValid()&&Batch->Mesh.IsValid();}

bool FOperatorWake::Visible()const
{
    return Ready()&&Batch->Mesh->IsVisible()&&Batch->Count>0&&!Batch->Mesh->IsCollisionEnabled();
}

void FOperatorWake::Trace(FVector A,FVector B,float Width,float Life,float Born)
{
    using namespace SignalCrew::Wake;
    if(!Ready()||Width<=0.f||Life<=0.f||A.ContainsNaN()||B.ContainsNaN())return;
    auto& L=Batch->Links;
    if(L.Num()>=Capacity)L.RemoveAt(0,1,EAllowShrinking::No);
    L.Add({A,B,Width,FMath::Clamp(Life*1.46f,.16f,.33f),Born});
}

void FOperatorWake::Cue(FVector Center,FVector Axis,double Span,double Phase,int Variant,float Born)
{
    using namespace SignalCrew::Wake;
    if(!Ready()||Center.ContainsNaN()||Axis.ContainsNaN()||!FMath::IsFinite(Span)||Span<=0.)return;
    auto& A=Batch->Shapes;
    if(A.Num()>=MaxArcs)A.RemoveAt(0,1,EAllowShrinking::No);
    A.Add({Center,Axis.GetSafeNormal(),Span,Phase,Variant,Born,false});
    ++Signatures;
}

void FOperatorWake::Contact(FVector Point,FVector Aim,bool Final,float Born)
{
    using namespace SignalCrew::Wake;
    if(!Ready()||Point.ContainsNaN()||Aim.ContainsNaN())return;
    auto& A=Batch->Shapes;
    if(A.Num()>=MaxArcs)A.RemoveAt(0,1,EAllowShrinking::No);
    A.Add({Point,Aim.GetSafeNormal(),Final?83.:76.,0.,int32(Final),Born,true});
    ++Contacts;
}

void FOperatorWake::Draw(AField& Field,float Elapsed)
{
    if(!Ready()||!Field.Eye||Field.Menu)return;
    auto& B=*Batch;
    B.StartFrame(Field);
    ++Frames;
    // Keep the newest contacts ahead of background accents when the
    // brightest release in a crowded encounter reaches the screen budget.
    for(int32 N=B.Shapes.Num()-1;N>=0;--N)
    {
        const auto& CuePoint=B.Shapes[N];
        const double Life=B.Full?(CuePoint.Target?.24:.32):.14;
        const double Age=(Elapsed-CuePoint.Born)/Life;
        if(Age>=1.)B.Shapes.RemoveAt(N,1,EAllowShrinking::No);
        else B.Shape(CuePoint,FMath::Max(0.,Age));
    }
    for(int32 N=B.Links.Num()-1;N>=0;--N)
    {
        const auto& L=B.Links[N];
        const double Age=(Elapsed-L.Born)/(B.Full?L.Life:.128f);
        if(Age>=1.)
        {
            B.Links.RemoveAt(N,1,EAllowShrinking::No);
            continue;
        }
        const double Head=B.Full?.52+.48*FMath::SmoothStep(0.,.24,Age):1.;
        const double Tail=B.Full?.71*FMath::SmoothStep(.58,1.,Age):0.;
        B.Write(FMath::Lerp(L.A,L.B,Tail),FMath::Lerp(L.A,L.B,Head),L.Gauge,
                B.Full?.58:1.,B.Full?1.-FMath::SmoothStep(.65,1.,Age):1.);
    }
    B.Upload();
    if(Visible())++VisibleFrames;
    Peak=FMath::Max(Peak,B.Count);
    PeakArea=FMath::Max(PeakArea,float(B.Budget));
}
