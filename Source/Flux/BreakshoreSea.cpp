#include "Breakshore.h"
#include "BreakshoreBanks.h"
#include "Field.h"
#include "AudioFX.h"
#include "Lagoon.h"
#include "Saltwater.h"
#include "Spindrift.h"
#include "SurfContact.h"
#include "ChannelLife.h"
#include "LagoonKit.h"
#include "FarSound.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace Breakshore
{
namespace Tides
{
static UProceduralMeshComponent* Sheet(AActor* Owner,UMaterialInterface* Paint)
{
    if(!Paint)return nullptr;
    auto* M=NewObject<UProceduralMeshComponent>(Owner);
    M->SetupAttachment(Owner->GetRootComponent());
    M->SetMobility(EComponentMobility::Movable);
    M->SetCanEverAffectNavigation(false);
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetGenerateOverlapEvents(false);
    M->SetCastShadow(false);
    M->SetMaterial(0,Paint);
    return M;
}

// Topology is immutable after creation. A single stream has the same
// vertex layout on every tick, including an extinguished buoy or breaker.
struct FStream
{
    TWeakObjectPtr<UProceduralMeshComponent> Mesh;
    TArray<FVector> V,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FVector2D> UV;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    bool Built=false,Soft=false;

    void Vertex(const FVector& P,FLinearColor Tone)
    {
        V.Add(P);
        Normals.Add(FVector::UpVector);
        Tangents.Emplace(1.,0.,0.);
        UV.Emplace(P.X/561.,P.Y/561.);
        Colors.Add(Tone.ToFColor(false));
    }
    void Cell(int Stride)
    {
        const int C=V.Num()-1;
        Indices.Append({C-Stride-1,C-1,C,C-Stride-1,C,C-Stride});
    }
    void Stroke(const FVector& A,const FVector& B,double Width,Spindrift::EStyle Style)
    {
        const auto Flags=Spindrift::Paint(Style);
        FVector W(B.Y-A.Y,A.X-B.X,0.);
        W=W.GetSafeNormal()*(Width*.5*(Soft?Flags.Width:1.));
        if(Built){
            V.Add(A-W);V.Add(B-W);V.Add(B+W);V.Add(A+W);
            return;
        }
        const int I=V.Num();
        const FLinearColor Ink(Flags.Guide,Flags.Taper,Flags.Round,Flags.Fade);
        for(const auto& P:{A-W,B-W,B+W,A+W})Vertex(P,Ink);
        UV[I]={0.,0.};UV[I+1]={0.,1.};UV[I+2]={1.,1.};UV[I+3]={1.,0.};
        Indices.Append({I,I+1,I+2,I,I+2,I+3});
        // The translucent sheet is two-sided. Never draw a second copy
        // of the same polygon on top or the soft falloff becomes opaque.
        if(!Soft)Indices.Append({I+2,I+1,I,I+3,I+2,I});
    }
    void Commit(bool UpdateNormals)
    {
        auto* M=Mesh.Get();
        if(!M||V.IsEmpty())return;
        if(Built){
            if(UpdateNormals)M->UpdateMeshSection(0,V,Normals,{},Colors,{});
            else M->UpdateMeshSection(0,V,{},{},{},{});
            return;
        }
        M->CreateMeshSection(0,V,Indices,Normals,UV,Colors,Tangents,false);
        M->RegisterComponent();
        Built=M->IsRegistered();
        Indices.Reset();UV.Reset();Tangents.Reset();
        if(!UpdateNormals){Normals.Reset();Colors.Reset();}
    }
};

struct FWaveNode
{
    FVector Rest;
    // Two precomputed directional waves. Time work consists of multiply-adds.
    float S1,C1,S2,C2,Strength;
};
}

struct FSea
{
    Tides::FStream Surface,Foam;
    Coastal::FScenery Shoreline;
    TSharedPtr<Banks::FGarden> Garden;
    TSharedPtr<ChannelLife::FFlock> Wildlife;
    TArray<Tides::FWaveNode> OceanGrid;
    int Water=0,ShoreVerts=0;
    double NextSurface=0.,NextWake=0.;
    int LastChannel=-1;
    struct FRing
    {
        Lagoon::FRipple Ripple;
        FVector Hit=FVector::ZeroVector,Ahead=FVector::ForwardVector,Side=FVector::RightVector;
        int Seat=-1;
    };
    FRing Trail[Lagoon::WakeLimit];
    TArray<Lagoon::FSample> Sand;
    int Quill=0;
    float Motion=1.f;
    double NextSound=0.;
    void Wading(int Seat,const FVector& Position,const FVector& Velocity,double Now)
    {
        auto& R=Trail[Quill];
        Quill=(Quill+1)%Lagoon::WakeLimit;
        R.Ripple={Now,Velocity.Size2D()};
        R.Hit=Position;R.Seat=Seat;
        R.Ahead=Velocity.GetSafeNormal2D();
        R.Side=FVector(-R.Ahead.Y,R.Ahead.X,0.);
    }
    struct FImpact
    {
        Saltwater::FSpray Event;
        FVector Center=FVector::ZeroVector;
    };
    Saltwater::FCadence Budget;
    FImpact Impacts[Saltwater::CrownCount];
    bool Interactive=true;
#if !UE_BUILD_SHIPPING
    int Raised=0;
#endif
#if !UE_BUILD_SHIPPING
    int Primed=0,Waded=0;
#endif
    int Channel(const FSite& Sites,const FVector& Target,double MinZ,double MaxZ)const
    {
        if(!Interactive||Target.ContainsNaN())return -1;
        for(int I=0;I<Sites.Channels.Num();++I){
            const auto& Lane=Sites.Channels[I];
            const auto D=Target-Lane.Origin;
            if(D.Z<MinZ||D.Z>MaxZ)continue;
            const double X=D|Lane.Forward;
            if(FMath::Abs(X)<=Reach&&FMath::Abs(D|Lane.Side)<=Bank(Water,X,I))return I;
        }
        return -1;
    }
    void Contact(const FSite& Sites,int Seat,FVector At,double T,float Power)
    {
        const int Slot=Budget.Accept(T);
        if(Slot<0)return;
        ChannelLife::Scatter(Wildlife,Seat);
        auto& R=Impacts[Slot];
        R.Event={T,Saltwater::Strength(Power),Slot*5.112+T*.815,Seat};
        R.Center={At.X,At.Y,Sites.Channels[Seat].Origin.Z+9.};
    }
    bool Target(const FHostile& B,const AField& F)const
    {
        return B.HP>0&&B.Max>0&&IsValid(B.Actor)&&!B.Cloaked&&!B.Moon.Active&&
            !B.Caravan.Kind&&!B.StitchProtected&&B.WaterLock<=F.Age;
    }
    void Wade(AField& F,const FSite& Sites,double T)
    {
        if(!Interactive||!Budget.Ford(T))return;
        bool Drew=false;
        for(auto& B:F.Bots){
            if(!Target(B,F)||B.Flying()||B.Lift>28.)continue;
            const int Seat=Channel(Sites,B.Pos+FVector(0,0,B.Lift),-12.,31.);
            if(Seat<0)continue;
            // The vulnerability lingers briefly on dry land. Do not reduce
            // an existing spell's duration or bypass a reaction's recovery.
            const bool Fresh=B.SoakedUntil<=F.Age;
            B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+1.38f);
            if(Fresh){
#if !UE_BUILD_SHIPPING
                ++Waded;
#endif
                if(!Drew&&FVector::DistSquared2D(B.Pos,F.GetActorLocation())<1450.*1450.){
                    Wading(Seat,B.Pos,Sites.Channels[Seat].Forward*256.,T);
                    Drew=true;
                }
            }
        }
    }
    // Return the height from the same triangles drawn by the lagoon.
    // Taking the actual sampled plane keeps every contact attached even
    // on a rising breaker. The rows in each cell run port to starboard.
    double WaterHeight(int Seat,double X,double Y)const
    {
        const double Col=Lagoon::Unit((X+Reach)/(2.*Reach))*Lagoon::Columns;
        const int I=FMath::Min(int(Col),Lagoon::Columns-1);
        const double U=Col-I;
        const double Width=FMath::Lerp(Bank(Water,Lagoon::Along(I),Seat),Bank(Water,Lagoon::Along(I+1),Seat),U);
        const double Row=Lagoon::Unit(.5+.5*Y/Width)*Lagoon::Rows;
        const int J=FMath::Min(int(Row),Lagoon::Rows-1);
        constexpr int Stride=Lagoon::Columns+1;
        const double W=Row-J;
        const int Corner=Seat*Lagoon::Nodes+J*Stride+I;
        const double A=Surface.V[Corner].Z,B=Surface.V[Corner+1].Z;
        const double C=Surface.V[Corner+Stride].Z,D=Surface.V[Corner+Stride+1].Z;
        return U>W?A+(B-A)*U+(D-B)*W:A+(C-A)*W+(D-C)*U;
    }
    static constexpr int Spokes=Saltwater::Segments+1,Strips=5*Spokes;
    int Shelf=-1;
    bool Lips[Saltwater::CrownCount]{};
#if !UE_BUILD_SHIPPING
    int Cups=0;
    double CrestTop=0.;
#endif
    void ReserveWater(const FLinearColor& Deep,const FLinearColor& Shallow)
    {
        if(!Interactive)return;
        // Insert the static topology in the existing ocean draw. A repeated
        // end spoke preserves UV continuity. No secondary render section.
        Shelf=Surface.V.Num();
        for(int E=0;E<Saltwater::CrownCount;++E){
            for(int K=0;K<5;++K)for(int J=0;J<Spokes;++J){
                auto Ink=K==2?FLinearColor(.48f,.91f,.92f):K==1||K==3?Shallow:Deep;
                Ink.A=0.f;
                Surface.Vertex(FVector(0.,0.,-120.),Ink);
                Surface.UV.Last()=FVector2D(J*.051+E*.064,K*.13);
                if(!K||!J)continue;
                const int I=Surface.V.Num()-1;
                Surface.Cell(Spokes);
                Surface.Indices.Append({I,I-1,I-Spokes-1,I-Spokes,I,I-Spokes-1});
            }
        }
    }
    void Crowns(const FSite& Sites,double T)
    {
        if(Shelf<0)return;
        for(int E=0;E<Saltwater::CrownCount;++E){
            const auto& Shot=Impacts[E];
            const auto& Arc=Shot.Event;
            const int Index=Shelf+E*Strips;
            const double Age=T-Arc.Born;
            if(Motion<.5f||Age<0.||Age>=.46||!Sites.Channels.IsValidIndex(Arc.Channel)){
                if(Lips[E]){
                    for(int K=0;K<Strips;++K)Surface.V[Index+K]=FVector(0.,0.,-120.);
                    Lips[E]=false;
                }
                continue;
            }
            Lips[E]=true;
            const auto& Lane=Sites.Channels[Arc.Channel];
            for(int J=0;J<Spokes;++J){
                const double A=Arc.Seed+2.*UE_DOUBLE_PI*(J%(Spokes-1))/(Spokes-1);
                const auto Ray=FVector(FMath::Cos(A),FMath::Sin(A),0.);
                const double Facet=(J+Arc.Channel)%2?1.:.78;
                for(int K=0;K<5;++K){
                    const int I=Index+K*Spokes+J;
                    const auto Lip=Arc.Lip(Age,J,K);
                    auto Pos=Shot.Center+Ray*Lip.R;
                    const auto Diff=Pos-Lane.Origin;
                    const double X=Diff|Lane.Forward,Y=Diff|Lane.Side;
                    const double Limit=FMath::Min(Reach-FMath::Abs(X),Bank(Water,X,Arc.Channel)-FMath::Abs(Y));
                    const double Rim=Lagoon::Unit(Limit/24.);
                    Pos.Z=WaterHeight(Arc.Channel,X,Y)+Rim*Lip.H-15.*(1.-Rim);
                    Surface.V[I]=Pos;
                    const double Slope=(K-2.)*(K==1||K==3?1.5:.24)*Facet;
                    Surface.Normals[I]=(FVector::UpVector+Ray*Slope).GetSafeNormal();
                    Surface.Colors[I].A=uint8(255.*Rim*Lip.Froth);
#if !UE_BUILD_SHIPPING
                    if(K==2&&Rim==1.)CrestTop=FMath::Max(CrestTop,Lip.H);
#endif
                }
            }
#if !UE_BUILD_SHIPPING
            ++Cups;
#endif
        }
    }
    void Plumes(const FSite& Sites,double T)
    {
#if !UE_BUILD_SHIPPING
        Raised=0;
#endif
        if(!Interactive)return;
        const FVector Off(0.,0.,-120.);
        for(const auto& R:Impacts){
            const auto& E=R.Event;
            const bool Live=E.Alive(T)&&Sites.Channels.IsValidIndex(E.Channel);
            constexpr int Edges=Saltwater::Segments,N=Saltwater::Drops;
            auto None=[&](Spindrift::EStyle Style){Foam.Stroke(Off,Off,0.,Style);};
            if(!Live){
                for(int J=0;J<Edges;++J)None(Spindrift::Ring);
                for(int J=0;J<N;++J)None(Spindrift::Drop);
                continue;
            }
            const auto& Lane=Sites.Channels[E.Channel];
            const double Age=T-E.Born;
            const double X=(R.Center-Lane.Origin)|Lane.Forward;
            const double Z=Water==Strand?12.*Motion*Lagoon::Bell((X-Breaker(TideAt(Water,T,E.Channel)))/175.):0.;
            FVector Prior=Off;
            bool Connected=false;
            for(int J=0;J<=Edges;++J){
                const auto A=E.Ring(Age,J%Edges);
                const double Angle=E.Seed+2.*UE_DOUBLE_PI*J/Edges;
                const auto P=R.Center+FVector(FMath::Cos(Angle)*A.Radius,FMath::Sin(Angle)*A.Radius,Z+Motion*A.Z);
                const auto D=P-Lane.Origin;
                const double U=D|Lane.Forward;
                const bool Stay=FMath::Abs(U)<=Reach&&FMath::Abs(D|Lane.Side)<Bank(Water,U,E.Channel);
                if(J>0){
                    if(Connected&&Stay)Foam.Stroke(Prior,P,A.Width*(.47+.53*Motion),Spindrift::Ring);
                    else None(Spindrift::Ring);
                }
                Connected=Stay;Prior=P;
            }
            for(int J=0;J<N;++J){
                if(Motion<.5f){None(Spindrift::Drop);continue;}
                const auto A=E.Drop(Age,J),B=E.Drop(Age-.039,J);
                if(A.Width<=0.||B.Width<=0.){None(Spindrift::Drop);continue;}
#if !UE_BUILD_SHIPPING
                ++Raised;
#endif
                const double Angle=E.Seed+J*2.39996;
                const FVector V(FMath::Cos(Angle),FMath::Sin(Angle),0.);
                Foam.Stroke(R.Center+V*A.Radius+FVector(0.,0.,Z+A.Z),
                    R.Center+V*B.Radius+FVector(0.,0.,Z+B.Z),A.Width,Spindrift::Drop);
            }
        }
    }
    void Shallows(const FSite& Sites,double T)
    {
        constexpr int Stride=Lagoon::Columns+1;
        for(int Seat=0;Seat<Sites.Channels.Num();++Seat){
            const auto& L=Sites.Channels[Seat];
            const int Start=Seat*Lagoon::Nodes;
            Lagoon::FLight Light(Water,T,Seat);
            for(int I=Start;I<Start+Lagoon::Nodes;++I){
                const auto At=Light.At(Sand[I],Motion);
                Surface.V[I].Z=At.Height+L.Origin.Z;
                Surface.Colors[I].A=uint8(At.Mask*255.+.5);
            }
            // Central differences follow the actual curved banks, including
            // the corners where the channel meets the sea. The tangential
            // ripple normals in LagoonMaterial.py are layered over this.
            for(int J=0;J<=Lagoon::Rows;++J)for(int I=0;I<=Lagoon::Columns;++I){
                const int Here=Start+I+Stride*J;
                const auto Along=Surface.V[Here+(I!=Lagoon::Columns)]-Surface.V[Here-(I!=0)];
                const auto Across=Surface.V[Here+Stride*(J!=Lagoon::Rows)]-Surface.V[Here-Stride*(J!=0)];
                Surface.Normals[Here]=(Along^Across).GetSafeNormal();
            }
        }
    }
    void Ripples(const FSite& Sites,double T)
    {
        for(const auto& R:Trail){
            const bool Live=R.Ripple.Alive(T)&&Sites.Channels.IsValidIndex(R.Seat);
            const double Age=R.Ripple.Age(T);
            for(int Arc=0;Arc<Lagoon::Arcs;++Arc){
                auto Point=[&](int J,FVector& P){
                    if(!Live)return false;
                    const auto& L=Sites.Channels[R.Seat];
                    const double U=double(J)/Lagoon::Slices;
                    const double Angle=(U*2.-1.)*(2.4+Age*.54);
                    const double WakeRadius=R.Ripple.Radius(T,Arc);
                    const FVector Step=R.Ahead*((.83*FMath::Cos(Angle)-.22)*WakeRadius)+
                        R.Side*(FMath::Sin(Angle)*WakeRadius);
                    P=R.Hit+Step;
                    const FVector Delta=P-L.Origin;
                    const double X=Delta|L.Forward,Y=Delta|L.Side;
                    if(FMath::Abs(X)>Reach||FMath::Abs(Y)>Bank(Water,X,R.Seat)-5.)return false;
                    // Ripples ride the leading breaker instead of clipping it.
                    const double Bulge=Water==Strand?Lagoon::Bell((X-Breaker(TideAt(Water,T,R.Seat)))/175.):0.;
                    P.Z=L.Origin.Z+7.9+.5*Arc+12.*Bulge*Motion;
                    return true;
                };
                FVector A(0,0,-120),B(0,0,-120);
                bool Visible=Point(0,A);
                for(int J=1;J<=Lagoon::Slices;++J){
                    const bool NextVisible=Point(J,B);
                    if(Visible&&NextVisible)Foam.Stroke(A,B,R.Ripple.Width(T,Arc)*Motion,Spindrift::Wake);
                    else Foam.Stroke(FVector(0,0,-120),FVector(0,0,-120),0.,Spindrift::Wake);
                    A=B;Visible=NextVisible;
                }
            }
        }
    }


    void SetSurface(const FSite& Sites)
    {
        Water=Coast(Sites.District);
        const FLinearColor Shallow=Water==Strand?FLinearColor(.025f,.489f,.421f):
            Water==Offshore?FLinearColor(.017f,.186f,.273f):FLinearColor(.071f,.364f,.272f);
        const FLinearColor Deep=Water==Delta?FLinearColor(.047f,.218f,.206f):FLinearColor(.025f,.137f,.256f);
        const FLinearColor White=FLinearColor(.794f,.982f,.946f)*.79f;
        for(int Seat=0;Seat<Sites.Channels.Num();++Seat){
            const auto& L=Sites.Channels[Seat];
            constexpr int Nx=Lagoon::Columns,Ny=Lagoon::Rows;
            for(int J=0;J<=Ny;++J)for(int I=0;I<=Nx;++I){
                const double X=Lagoon::Along(I),V=Lagoon::Across(J);
                const double Y=V*Bank(Water,X,Seat);
                const auto P=Lagoon::Bake(Water,Seat,I,J);
                Sand.Add(P);
                const double Ripple=.47*P.S1+.27*P.C2;
                const float Mix=float((.41-.39*V*V)+Ripple*.15);
                FLinearColor Ink=(Shallow*(1.f-Mix)+Deep*Mix)*float(1.03+Ripple*.21);
                Ink+=White*P.Waterline*.083f;
                Ink.A=P.Waterline;
                Surface.Vertex(L.At(X,Y,2.88+Ripple),Ink);
                if(I&&J)Surface.Cell(Nx+1);
            }
        }
        ShoreVerts=Surface.V.Num();
        // A connected annulus follows the square shore. Sample close to the
        // wading edge, then increase cell spacing toward the skyline. Only the
        // water outside the invisible arena boundary gains full wave height.
        constexpr int Across=52,Bands=29;
        for(int K=0;K<4;++K){
            const FRotator Facing(0,90.*K,0);
            for(int J=0;J<=Bands;++J){
                const double R=J<5?9000.+J*375.:J<=22?10500.+(J-4)*729.:
                    23622.+(J-22)*(J-22)*1244.;
                const float Strength=float(FMath::Clamp((R-10500.)/1800.,0.,1.));
                for(int I=0;I<=Across;++I){
                    const FVector P=Facing.RotateVector({R,R*(1.-2.*I/Across),2.6-69.*Strength});
                    const double W1=.00219*P.X+.00111*P.Y;
                    const double W2=-.00185*P.X+.00367*P.Y;
                    OceanGrid.Add(Tides::FWaveNode{P,float(FMath::Sin(W1)),float(FMath::Cos(W1)),
                        float(FMath::Sin(W2)),float(FMath::Cos(W2)),Strength});
                    const float Blend=float(FMath::Clamp((R-9000.)/8100.,0.,1.));
                    FLinearColor Ink=(Shallow*(1.f-Blend)+Deep*Blend)*float(.96+.1*FMath::Cos(W2));
                    if(!J)Ink+=White*.38f;
                    Ink.A=!J?.66f:.08f;
                    Surface.Vertex(P,Ink);
                    if(I&&J)Surface.Cell(Across+1);
                }
            }
        }
        ReserveWater(Deep,Shallow);
    }
    void Swell(const FSite& Sites,double T)
    {
        if(T<NextSurface&&Surface.Built)return;
        NextSurface=T+1./31.;
        Shallows(Sites,T);
        // Horizontal displacement tightens crests. The two angular frequencies
        // follow the deep-water dispersion relation for the chosen wavelengths.
        const double C1=FMath::Cos(T*1.552),S1=FMath::Sin(T*1.552);
        const double C2=FMath::Cos(T*2.008),S2=FMath::Sin(T*2.008);
        for(int I=0;I<OceanGrid.Num();++I){
            const auto& N=OceanGrid[I];
            const double H=N.Strength*Motion;
            const double A=N.S1*C1-N.C1*S1,B=N.S2*C2-N.C2*S2;
            const double L=N.C1*C1+N.S1*S1,M=N.C2*C2+N.S2*S2;
            const double Z=(1.-H)*(.53*A+.46*B)+H*(61.*A+28.*B);
            const int J=I+ShoreVerts;
            Surface.V[J]=N.Rest+FVector(H*(31.*L-9.*M),H*(16.*L+17.*M),Z);
            Surface.Normals[J]=FVector(-H*(.134*L-.052*M),-H*(.068*L+.103*M),1.).GetSafeNormal();
            Surface.Colors[J].A=uint8(255.*FMath::Max(N.Rest.Z>2.?(.036+.68*FMath::Max(0.,1.-(FMath::Max(FMath::Abs(N.Rest.X),FMath::Abs(N.Rest.Y))-9000.)/416.)):0.,
                Lagoon::Unit((A+.45*B-.63)*1.27)*H));
        }
        Crowns(Sites,T);
        Surface.Commit(true);
    }
    void Signals(const FSite& Sites,double T)
    {
        if(Foam.Built)Foam.V.Reset();
        for(int Seat=0;Seat<Sites.Channels.Num();++Seat){
            const auto& L=Sites.Channels[Seat];
            const double Phase=TideAt(Water,T,Seat);
            const double A=Phase*2.*UE_DOUBLE_PI;
            // Unbroken edges mark traversable water. The short advancing
            // strokes inside indicate its effect independent of hue.
            for(int S:{-1,1})for(int I=0;I<16;++I){
                auto Edge=[&](int J){
                    const double X=-Reach+J*125.;
                    return L.At(X,S*(Bank(Water,X,Seat)-7.+4.*FMath::Sin(A+J)),4.45);
                };
                Foam.Stroke(Edge(I),Edge(I+1),3.9+2.8*FMath::Cos(A-I),Spindrift::Shore);
            }
            if(Water==Strand){
                auto Line=[&](int J,bool Follow){
                    const auto P=Spindrift::Roll(Seat,Phase,Motion,J,Follow);
                    return L.At(P.X,P.Y,P.Z);
                };
                const double Fade=Spindrift::EndFade(Phase);
                auto Tip=Line(0,false);
                for(int I=0;I<Spindrift::Breaks;++I){
                    const auto Next=Line(I+1,false);
                    Foam.Stroke(Tip,Next,Fade*(18.+8.*FMath::Cos(A+I*.49)),Spindrift::Lip);
                    Tip=Next;
                    if(I%3)Foam.Stroke(Line(I,true),Line(I+1,true),Fade*7.7,Spindrift::Backwash);
                }
            }else if(Water==Offshore){
                const bool On=BeaconHigh(Phase);
                // Raise both light rods and open the concentric sweep.
                for(int S:{-1,1}){
                    const auto Foot=L.At(0,S*853.,151.);
                    Foam.Stroke(Foot-FVector(1.,0.,0.),Foot+FVector(1.,0.,On?98.:4.),On?28.:8.,Spindrift::Beacon);
                    const double R=On?246.+276.*Phase/.57:87.;
                    auto Ring=[&](int N){
                        const double Arc=UE_DOUBLE_PI*N/12.;
                        return L.At(R*FMath::Cos(Arc),R*FMath::Sin(Arc),8.42);
                    };
                    for(int N=S<0?0:12;N<(S<0?12:24);++N)
                        Foam.Stroke(Ring(N),Ring(N+1),On?18.:5.,Spindrift::Beacon);
                }
            }else{
                for(int J=0;J<4;++J){
                    const double Index=J*.25+Phase;
                    const double Fade=Spindrift::EndFade(Index-std::floor(Index));
                    for(int S:{-1,1}){
                        auto Point=[&](int I){
                            const auto D=Spindrift::Dart(Phase,J,S,I);
                            return L.At(D.X,D.Y,D.Z);
                        };
                        for(int K=0;K<Spindrift::Turns;++K)
                            Foam.Stroke(Point(K),Point(K+1),Fade*(13.+K*4.),Spindrift::Arrow);
                    }
                }
            }
        }
        Ripples(Sites,T);
        Plumes(Sites,T);
        // Small whitecaps run along the inside of the outer shoal.
        for(int K=0;K<4;++K){
            const FRotator Facing(0,90.*K,0);
            for(int J=0;J<36;++J){
                const double P=T*.96+K*1.7+J*.66;
                const double H=9331.+222.*FMath::Sin(P);
                const double X=-9000.+J*500.;
                Foam.Stroke(Facing.RotateVector({H,X,7.}),Facing.RotateVector(
                    {H+89.*FMath::Cos(P),X+350.+71.*FMath::Sin(P),8.}),11.+6.*FMath::Sin(P+1.),Spindrift::Whitecap);
            }
        }
        Foam.Commit(false);
    }
};

#if !UE_BUILD_SHIPPING
Banks::FGarden* Banks::Growth(FStage& Stage)
{
    return Stage.Ocean?Stage.Ocean->Garden.Get():nullptr;
}
#endif

void FStage::BuildSea(AActor* Owner)
{
    if(!Coast(Sites.District)||Sites.Channels.IsEmpty())return;
    auto* OceanPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Lagoon.M_Lagoon"),nullptr,LOAD_NoWarn);
    if(!OceanPaint)OceanPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Torrent.M_Torrent"),nullptr,LOAD_NoWarn);
    auto* White=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Signal.M_Signal"),nullptr,LOAD_NoWarn);
    if(!White)return;
    if(!OceanPaint){
        auto* Ink=UMaterialInstanceDynamic::Create(White,Owner);
        if(!Ink)return;
        Ink->SetVectorParameterValue(TEXT("Color"),FLinearColor(.043f,.361f,.451f));
        OceanPaint=Ink;
    }
    UMaterialInterface* Cream=nullptr;
    if(!FParse::Param(FCommandLine::Get(),TEXT("ClassicSpindrift")))
        Cream=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Finish/M_Spindrift.M_Spindrift"),nullptr,LOAD_NoWarn);
    const bool Soft=Cream!=nullptr;
    if(!Cream){
        auto* Hard=UMaterialInstanceDynamic::Create(White,Owner);
        if(!Hard)return;
        Hard->SetVectorParameterValue(TEXT("Color"),FLinearColor(.795f,1.295f,1.32f));
        Cream=Hard;
    }
    Ocean=MakeShared<FSea>();
    Ocean->Interactive=!FParse::Param(FCommandLine::Get(),TEXT("ClassicSpray"));
    Ocean->Surface.Mesh=Tides::Sheet(Owner,OceanPaint);
    Ocean->Foam.Soft=Soft;
    Ocean->Foam.Mesh=Tides::Sheet(Owner,Cream);
    Ocean->SetSurface(Sites);
    Ocean->Shoreline.Build(Owner,Sites);
    Ocean->Garden=Banks::Plant(Owner,Sites);
    Ocean->Wildlife=ChannelLife::Build(Owner,Sites);
    AdvanceSea();
}
void FStage::AdvanceSea()
{
    if(!Ocean)return;
    Ocean->Swell(Sites,Time);
    Ocean->Signals(Sites,Time);
    if(Ocean->Garden)Banks::Wind(Ocean->Garden.Get(),Time);
}
// Enemy rounds and world effects produce spray, but only a confirmed
// player-fired contact invokes the gameplay radius in Spray below.
bool FStage::Ripple(FVector Point,FVector Normal,float Power)
{
    if(!Ocean||!Ocean->Interactive||!Saltwater::Floor(Point.Z,Normal.Z)||
       !FMath::IsFinite(Power)||Power<=0.f)return false;
    const int Seat=Ocean->Channel(Sites,Point,-7.,18.);
    if(Seat<0)return false;
    Ocean->Contact(Sites,Seat,Point,Time,Power);
    if(Ocean->Garden)Banks::Splash(Ocean->Garden.Get(),Point,Seat,Time);
    return true;
}
bool Spray(AField& F,FVector Surface,FVector Normal,float Power)
{
    if(!Saltwater::Floor(Surface.Z,Normal.Z)||!F.P||!F.Ready||F.Dead||F.Clear||F.HP<=0||
       F.Practice||F.Proof.Active||F.Menu||F.Chart||F.Automation||F.Wait>0||
       F.ConfirmQuit||F.Trek.Choosing(F)||F.Swarm.Resting(F))return false;
    auto* Shore=Find(F.GetWorld());
    if(!Shore||!Shore->Ripple(Surface,Normal,Power))return false;
    auto& S=*Shore->Ocean;
    if(S.Budget.Hear(Shore->Time)){
        const int Cue=S.Water==Strand?FarSound::PalmWater:S.Water==Offshore?FarSound::PierWater:FarSound::ChannelWater;
        FluxWorldSound(F.GetWorld(),Cue,Surface,.31f,2170.f);
    }
    // A shotgun can send many pellets into one puddle. Share one contact
    // pulse across them and apply neither raw damage nor a new random roll.
    if(!S.Budget.Prime(Shore->Time))return true;
    const FVector From=FVector(Surface.X,Surface.Y,31.);
    for(auto& B:F.Bots){
        if(!S.Target(B,F)||!Saltwater::Reachable(B.Pos.Z+B.Lift,FVector::DistSquared2D(B.Pos,From)))continue;
        const auto Aim=B.At(56.f);
        if(!F.Calling.Visible(F,From,Aim,B.Actor))continue;
        B.SoakedUntil=FMath::Max(B.SoakedUntil,F.Age+float(Saltwater::Pending));
#if !UE_BUILD_SHIPPING
        ++S.Primed;
#endif
    }
    return true;
}
bool FStage::Soaked(FVector Point)const
{
    // Use the same lateral limits as walking wakes. Elevated decks stay dry.
    return Ocean&&Ocean->Surface.Built&&Ocean->Channel(Sites,Point,-9.,12.)>=0;
}
void FStage::EnterSea(AField& F,bool Ground)
{
    if(!Ocean||!Ocean->Foam.Built||!Ocean->Surface.Built)return;
    Ocean->Motion=F.Tune[6]>.5f?1.f:.28f;
    if(Ocean->Garden)Banks::Visit(Ocean->Garden.Get(),F,Ground,Time);
    ChannelLife::Gather(Ocean->Wildlife,Sites,F,Time);
    Ocean->Wade(F,Sites,Time);
    const auto Here=F.GetActorLocation();
    const auto Velocity=F.GetVelocity();
    const double Speed=Velocity.Size2D();
    const int Water=Ocean->Water;
    for(int I=0;I<Sites.Channels.Num();++I){
        const auto& Lane=Sites.Channels[I];
        const auto Offset=Here-Lane.Origin;
        const double X=Offset|Lane.Forward;
        if(FMath::Abs(X)>Reach)continue;
        const double Y=Offset|Lane.Side;
        if(!InShallows(X,Y,0.,Bank(Water,X,I)))continue;
        if(!Ground||Offset.Z< -15.||Offset.Z>145.)return;
        const auto At=FVector(Here.X,Here.Y,8.);
        if(Speed>170.&&Time>=Ocean->NextWake){
            Ocean->NextWake=Time+.145;
            Ocean->Wading(I,At,Velocity,Time);
            const FVector Side=FVector(-Velocity.Y,Velocity.X,0.).GetSafeNormal();
            for(int S:{-1,1}){
                F.Particle(At+Side*(S*19.),Side*(S*99.)-Velocity*.13+FVector(0.,0.,106.),{1.42,1.42,4.6},.25f,true);
                F.Particle(At+Side*(S*13.),Side*(S*70.)-Velocity*.22+FVector(0.,0.,164.),{1.18,1.18,3.2},.32f,true);
            }
            if(Time>=Ocean->NextSound){
                const bool Entry=Ocean->LastChannel!=I;
                const int Cue=Water==Strand?FarSound::PalmWater:Water==Offshore?FarSound::PierWater:FarSound::ChannelWater;
                FluxWorldSound(F.GetWorld(),Entry?Cue:2754,At,Entry?.375f:.172f,1220.f);
                Ocean->NextSound=Time+(Speed>700.?.365:.51);
            }
            Ocean->LastChannel=I;
        }
        if(!Tide.Attempt(Water,I,Time,X,Speed,Velocity|Lane.Forward))return;
        const TCHAR* Message=nullptr;
        if(Water==Strand){
            F.DashCD=0.f;Message=TEXT("BREAKING SURF   /   Dodge ready");
        }else if(Water==Offshore){
            F.Shield=FMath::Max(F.Shield,F.P->MaxHP()*.12f);
            Message=TEXT("HIGH TIDE   /   Shield raised");
        }else{
            F.Turbo=FMath::Max(F.Turbo,2.1f);
            Message=TEXT("WITH THE CURRENT   /   Haste");
        }
        F.Flare(At,{.21f,1.31f,1.61f},124,.41f,1,1.06f,true);
        FluxWorldSound(F.GetWorld(),2754+Water,At,.43f,1640.f);
        FluxWorldSound(F.GetWorld(),FarSound::Crest,At,.25f,1640.f);
        if(F.ToastTime<=0)F.Message(Message,13);
        return;
    }
    Tide.Attempt(Water,-1,Time,0.,0.,0.);
    Ocean->LastChannel=-1;
}

#if !UE_BUILD_SHIPPING
bool ObservePool(const FStage& Stage,int Channel,FVector& Target)
{
    return Stage.Ocean&&ChannelLife::Observe(Stage.Ocean->Wildlife,Channel,Target);
}
bool ReviewPool(const FStage& Stage,int Channel,bool Quiet)
{
    int Triangles=0,Hops=0;
    double Worst=0.;
    const bool Ok=Stage.Ocean&&ChannelLife::Review(Stage.Ocean->Wildlife,Channel,Quiet,Triangles,Hops,Worst);
    UE_LOG(LogTemp,Display,TEXT("Tidepool state district=%d channel=%d quiet=%d valid=%d faces=%d hops=%d longestUs=%.1f"),
        Stage.Sites.District,Channel,int(Quiet),int(Ok),Triangles,Hops,Worst);
    return Ok&&(Quiet?Hops==0:Hops>0);
}
bool SampleSurf(const FStage& Stage,FSurfView& View)
{
    if(!Stage.Ocean)return false;
    const auto& S=*Stage.Ocean;
    View={S.Waded,S.Primed,S.Budget.Visible,S.Budget.Scans,S.Foam.V.Num(),S.Raised};
    View.Crowns=S.Cups;View.Height=S.CrestTop;
    return S.Foam.Built&&S.Surface.Built;
}
bool CheckSea(const FStage& Stage)
{
    if(!Coast(Stage.Sites.District))return !Stage.Ocean&&Stage.Sites.Channels.IsEmpty();
    if(!Stage.Ocean||Stage.Sites.Channels.Num()<5||Stage.Ocean->ShoreVerts<5*153||
       Stage.Ocean->OceanGrid.Num()<5000)return false;
    const auto& Sea=*Stage.Ocean;
    const auto& Sheet=Sea.Surface;
    const bool Soft=!FParse::Param(FCommandLine::Get(),TEXT("ClassicSpindrift"));
    if(Soft!=Sea.Foam.Soft)return false;
    if(!Sea.Shoreline.Validate(Stage.Sites))return false;
    const int Fixed=Sea.ShoreVerts+Sea.OceanGrid.Num();
    if(!Sea.Interactive?(Sea.Shelf!=-1||Sheet.V.Num()!=Fixed):
        (Sea.Shelf!=Fixed||Sheet.V.Num()!=Fixed+FSea::Strips*Saltwater::CrownCount))return false;
    for(int V=Fixed;V<Sheet.V.Num();++V)
        if(!Sheet.Normals[V].IsNormalized()||Sheet.V[V].Z>91.||Sheet.V[V].Z< -121.)return false;
    if(Sea.ShoreVerts!=Sea.Sand.Num()||Sea.ShoreVerts!=Stage.Sites.Channels.Num()*Lagoon::Nodes||
       Sheet.Colors.Num()!=Sheet.V.Num()||Sheet.Normals.Num()!=Sheet.V.Num()||!Sheet.Mesh.IsValid()||
       !Sheet.Mesh->GetMaterial(0)||Sheet.Mesh->GetMaterial(0)->GetName()!=TEXT("M_Lagoon"))return false;
    for(int V=0;V<Sea.ShoreVerts;++V){
        const auto& Normal=Sheet.Normals[V];
        const double Z=Sheet.V[V].Z-Stage.Sites.Channels[V/Lagoon::Nodes].Origin.Z;
        if(!Normal.IsNormalized()||Normal.Z<.76||Z<2.1||Z>19.)return false;
    }
    for(const auto* Stream:{&Stage.Ocean->Surface,&Stage.Ocean->Foam}){
        auto* M=Stream->Mesh.Get();
        if(!Stream->Built||!M||!M->IsRegistered()||M->GetCollisionEnabled()!=ECollisionEnabled::NoCollision||
           !M->IsVisible()||M->GetNumSections()!=1||!M->GetMaterial(0))return false;
        const auto* Data=M->GetProcMeshSection(0);
        if(!Data||Data->ProcVertexBuffer.Num()!=Stream->V.Num()||Data->ProcIndexBuffer.Num()<120)return false;
        if(Stream==&Sea.Foam&&Soft){
            if(M->GetMaterial(0)->GetName()!=TEXT("M_Spindrift")||
               M->GetMaterial(0)->GetBlendMode()!=BLEND_Translucent||
               Data->ProcIndexBuffer.Num()*2!=3*Stream->V.Num())return false;
            int Drops=0;
            for(int I=0;I<Data->ProcVertexBuffer.Num();I+=4){
                const auto& A=Data->ProcVertexBuffer[I];
                const auto& B=Data->ProcVertexBuffer[I+2];
                if(!A.UV0.IsNearlyZero()||!B.UV0.Equals(FVector2D(1.,1.))||A.Color!=B.Color)return false;
                if(A.Color.B>240)++Drops;
            }
            if(Drops!=(Sea.Interactive?Saltwater::CrownCount*Saltwater::Drops:0))return false;
        }
        for(const auto& P:Stream->V)if(P.ContainsNaN())return false;
    }
    return true;
}
bool CheckShoreContact(FStage& Stage,int Seat)
{
    if(!CheckSea(Stage)||!Stage.Ocean)return false;
    const auto& S=*Stage.Ocean;
    const auto& R=S.Trail[(S.Quill+Lagoon::WakeLimit-1)%Lagoon::WakeLimit];
    if(R.Seat!=Seat||!R.Ripple.Alive(Stage.Time)||R.Ripple.Speed<510.||!R.Side.IsNormalized())return false;
    const int I=Seat*Lagoon::Nodes;
    const int N=S.Foam.V.Num();
    const auto Prior=S.Surface.V;
    const auto Color=S.Surface.Colors;
    Stage.Advance(.19f);
    int Moved=0,Mask=0;
    for(int J=I;J<I+Lagoon::Nodes;++J){
        if(FMath::Abs(S.Surface.V[J].Z-Prior[J].Z)>.012)++Moved;
        if(Color[J].A!=S.Surface.Colors[J].A)++Mask;
    }
    if(S.Foam.V.Num()!=N||!CheckSea(Stage)||Moved<200||Mask<4)return false;
    UE_LOG(LogTemp,Display,TEXT("Lagoon kit PASS meshes=%d islands=%d palms=%d feet=%d faces=%d"),
        S.Shoreline.Views,S.Shoreline.Islands,S.Shoreline.Palms,S.Shoreline.Bases,S.Shoreline.Faces);
    UE_LOG(LogTemp,Display,TEXT("Lagoon contact PASS water=%d nodes=%d moved=%d mask=%d wake=%d"),
        S.Water,S.ShoreVerts,Moved,Mask,S.Quill);
    return true;
}
#endif
}
