#include "ScopeMap.h"
#include "WingMap.h"
#include "Tactics.h"
#include "Field.h"
#include "Type.h"
#include "ScopeGoals.h"
#include "HudLayout.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "GlobalRenderResources.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"

#if !UE_BUILD_SHIPPING
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UnrealClient.h"
#endif

// The main chart is north-up. The inset can hold north or follow the
// camera. Both reuse district footprints with no extra render camera,
// raycasts, level scans or navigation updates are needed to draw it.
namespace ScopeMap
{
using P=FVector2D;
using Hue=FLinearColor;
constexpr double Wide=77.,Tall=65.,Scale=.025;
static const Hue Ink(.002f,.008f,.016f),Paper(.91f,.99f,1),Mint(.13f,.97f,.84f),
    Clay(1.f,.079f,.072f),Flare(1.f,.30f,.22f),Gold(1.f,.62f,.118f),Lilac(.72f,.5f,1.f),
    Pale(.45f,.69f,.76f),Water(.15f,.56f,.78f);
struct FView
{
    FVector Eye;
    P North,East;
    FView(const FVector& In,double Yaw):Eye(In)
    {
        double S,C;FMath::SinCos(&S,&C,FMath::DegreesToRadians(Yaw));
        North=P(-S,-C);
        East=P(C,-S);
    }
    P At(const FVector& World)const
    {
        const auto D=World-Eye;
        return (North*D.X+East*D.Y)*Scale;
    }
};
static double Edge(P X,double Pad=0.)
{
    return FMath::Max(FMath::Abs(X.X)/(Wide-Pad),FMath::Abs(X.Y)/(Tall-Pad));
}
static P Pin(P X,double Pad,bool& Off)
{
    const double T=Edge(X,Pad);
    Off=T>1.;
    if(Off)return X/T;
    // Keep melee and arrival markers visible beneath the player arrow.
    if(X.SizeSquared()<121.)return X.SizeSquared()<.0001?P(0,-11):X.GetSafeNormal()*11.;
    return X;
}
static bool Cut(P& A,P& B)
{
    const P D=B-A;
    double Lo=0,Hi=1;
    for(int K=0;K<2;++K)
    {
        const double L=K?Tall:Wide;
        const double X=K?A.Y:A.X;
        const double V=K?D.Y:D.X;
        if(FMath::Abs(V)<1.e-9){if(FMath::Abs(X)>L)return false;continue;}
        const double T=(-L-X)/V,U=(L-X)/V;
        Lo=FMath::Max(Lo,FMath::Min(T,U));
        Hi=FMath::Min(Hi,FMath::Max(T,U));
        if(Hi<=Lo)return false;
    }
    B=A+D*Hi;A+=D*Lo;
    return !B.Equals(A,.001);
}

// Intersect a rotated building footprint with the viewport before
// triangulating. A convex quadrilateral against four planes has <=8 corners.
struct FFace
{
    P Vertex[12];
    int N=0;
    void Clip()
    {
        P Next[12];
        for(int Pass=0;Pass<4&&N>=3;++Pass)
        {
            const double Sign=Pass%2?-1.:1.;
            const auto Room=[&](P V){return Pass<2?Wide-Sign*V.X:Tall-Sign*V.Y;};
            int Count=0;
            P A=Vertex[N-1];double DA=Room(A);
            for(int I=0;I<N;++I)
            {
                const P B=Vertex[I];const double DB=Room(B);
                if((DA>=0)!=(DB>=0))Next[Count++]=A+(B-A)*(DA/(DA-DB));
                if(DB>=0)Next[Count++]=B;
                A=B;DA=DB;
            }
            N=Count;
            for(int I=0;I<N;++I)Vertex[I]=Next[I];
        }
    }
};

struct FSheet
{
    TArray<FCanvasUVTri> Faces;
    const P Mid;
    double Unit;
    const bool Bold;
    FSheet(P C,double In,bool Strong=false):Mid(C),Unit(In),Bold(Strong){Faces.Reserve(480);}
    Hue ContactInk()const{return Bold?Flare:Clay;}
    void Tri(P A,P B,P C,Hue Color)
    {
        auto& V=Faces.AddDefaulted_GetRef();
        V.V0_Pos=(A+Mid)*Unit;V.V1_Pos=(B+Mid)*Unit;V.V2_Pos=(C+Mid)*Unit;
        V.V0_UV=V.V1_UV=V.V2_UV=P::ZeroVector;
        V.V0_Color=V.V1_Color=V.V2_Color=Color;
    }
    void Line(P A,P B,double Width,Hue Color)
    {
        const auto T=(B-A).GetSafeNormal();
        const P R(-T.Y*Width*.5,T.X*Width*.5);
        Tri(A-R,A+R,B+R,Color);Tri(B+R,B-R,A-R,Color);
    }
    void Crop(P A,P B,double Width,Hue Color){if(Cut(A,B))Line(A,B,Width,Color);}
    void Disc(P Center,double Radius,Hue Color)
    {
        constexpr double Root=.7071067811865475;
        const P D[4]={P(1.,0.),P(Root,Root),P(0.,1.),P(-Root,Root)};
        P A=Center-D[3]*Radius;
        for(int I=0;I<8;++I)
        {
            const P B=Center+D[I%4]*(I<4?Radius:-Radius);
            Tri(Center,A,B,Color);A=B;
        }
    }
    void Diamond(P X,double Size,Hue Color)
    {
        const auto A=P(Size,0),B=P(0,Size);
        Tri(X-A,X+B,X+A,Color);Tri(X-A,X-B,X+A,Color);
    }
    void Patch(P X,P U,P V,Hue Color)
    {
        if(FMath::Abs(X.X)>Wide+FMath::Abs(U.X)+FMath::Abs(V.X)||
           FMath::Abs(X.Y)>Tall+FMath::Abs(U.Y)+FMath::Abs(V.Y))return;
        FFace Q;
        Q.Vertex[0]=X-U-V;Q.Vertex[1]=X+U-V;
        Q.Vertex[2]=X+U+V;Q.Vertex[3]=X-U+V;
        Q.N=4;Q.Clip();
        for(int I=2;I<Q.N;++I)Tri(Q.Vertex[0],Q.Vertex[I-1],Q.Vertex[I],Color);
    }
    void Arrow(P X,P Heading,double Size,Hue Color)
    {
        const P R(-Heading.Y,Heading.X);
        Tri(X+Heading*Size,X+(R-Heading*.54)*Size*.90,X-(R+Heading*.54)*Size*.90,Color);
    }
    void Rise(P X,double Side)
    {
        const P Peak=X+P(0.,Side*8.);
        if(Bold)for(const int I:{-1,1})Line(Peak+P(I*3.,-Side*3.),Peak,3.4,Ink);
        for(const int I:{-1,1})Line(Peak+P(I*3.,-Side*3.),Peak,Bold?2.1:1.6,Paper);
    }
};

// The contour describes a column on the ground plan. The combat HUD
// separately checks visibility, cover, jumps and the player's exact floor.
// Keep the gaps in volleys of small blasts open, even at the map edge.
static double RadiusForMap(const FZone& Z,bool Pursuit,bool PactLive)
{
    if(Z.Spent||!(Z.Life>0.f)||!(Z.Power>0.f)||Z.Pos.ContainsNaN()||
        (Z.Thunder&&!Pursuit)||(Z.PactId&&!PactLive))return 0.;
    const float Radius=Z.Wave?FluxTactics::QuakeRadius(Z.Life):Z.Radius;
    return Radius>0.f&&FMath::IsFinite(Radius)?double(Radius)*Scale:0.;
}

template<int Count>
struct TCircle
{
    P Points[Count+1];
    TCircle()
    {
        for(int I=0;I<Count;++I)
        {
            double Sin,Cos;
            FMath::SinCos(&Sin,&Cos,double(I)*UE_DOUBLE_TWO_PI/double(Count));
            Points[I]=P(Cos,Sin);
        }
        Points[Count]=Points[0];
    }
};

static bool Contour(FSheet& S,P At,double Radius,bool Wave,bool Closing)
{
    if(Radius<=0.||FMath::Abs(At.X)>Wide+Radius||FMath::Abs(At.Y)>Tall+Radius)return false;
    const int Before=S.Faces.Num();
    const Hue Amber(1.f,.42f,.095f),Hot(1.f,.125f,.025f);
    if(Wave)
    {
        // Only the advancing front deals damage. Never fill the interior.
        static const TCircle<40> Rim;
        for(int J=0;J<40;J+=2)
            S.Crop(At+Rim.Points[J]*Radius,At+Rim.Points[J+1]*Radius,1.65,Amber);
    }
    else
    {
        static const TCircle<28> Rim;
        for(int J=0;J<28;++J)
            S.Crop(At+Rim.Points[J]*Radius,At+Rim.Points[J+1]*Radius,1.65,Closing?Hot:Amber);
        // The cross adds a timing cue without flashing or relying on color.
        if(Closing&&Radius>=4.)
        {
            const double Arm=FMath::Min(2.5,Radius*.39);
            for(const int Side:{-1,1})
            {
                const P Bar(Arm,Arm*Side);
                S.Crop(At-Bar,At+Bar,1.45,Hot);
            }
        }
    }
    return S.Faces.Num()>Before;
}

static int Hazards(FSheet& S,const FView& V,const AField& F)
{
    int Count=0;
    for(const auto& Z:F.Zones)
    {
        const double Radius=RadiusForMap(Z,F.Pursuers.Active(),F.BossPact.Live(Z.PactId));
        if(Radius>0.&&Contour(S,V.At(Z.Pos),Radius,Z.Wave,Z.Life<.34f))++Count;
    }
    return Count;
}

static bool Matches(const ScopeGoals::FGoals& Goals,const FVector& End)
{
    return Goals.Num()>0&&Goals[0].Priority&&FVector::DistSquared2D(Goals[0].Pos,End)<50.*50.;
}

static void Geography(FSheet& S,const FView& V,const AField& F,const ScopeGoals::FGoals& Goals)
{
    // Ten metre grid locked to the world, so translation is visible.
    const P Origin=V.At(FVector(FMath::GridSnap(V.Eye.X,1000.),FMath::GridSnap(V.Eye.Y,1000.),0.));
    const Hue Grid(.028f,.058f,.079f);
    for(int K=-4;K<=4;++K)
    {
        const auto A=Origin+V.North*(K*25.);
        const auto B=Origin+V.East*(K*25.);
        S.Crop(A-V.East*111.,A+V.East*111.,1.15,Grid);
        S.Crop(B-V.North*111.,B+V.North*111.,1.15,Grid);
    }
    static const Hue Shades[]={Hue(.069f,.14f,.185f),Hue(.126f,.239f,.28f),
                               Hue(.015f,.104f,.114f),Hue(.045f,.069f,.092f)};
    const auto& Map=FluxMap(F.GetWorld());
    const bool Layered=F.Nav.Layered();
    const double Floor=Layered?Highline::Floor(F.Nav.Spans,V.Eye):0.;
    for(int Pass=0;Pass<2;++Pass)for(const auto& Body:Map)
    {
        if(Body.Kind<0||Body.Kind>3||(Body.Kind<2)!=bool(Pass))continue;
        if(FMath::Abs(Body.Center.X-V.Eye.X)>Body.Half.X+4200.||
           FMath::Abs(Body.Center.Y-V.Eye.Y)>Body.Half.Y+4200.)continue;
        auto Shade=Shades[Body.Kind];
        if(Layered&&Body.Kind<2)
        {
            const double Bottom=Body.Center.Z-Body.Half.Z;
            // Exclude ceilings above even the highest deck. Keep obstacles
            // on an adjoining storey visible at a reduced contrast.
            if(Bottom>Highline::Rise*3.+180.)continue;
            if(Bottom>Floor+205.||Body.Center.Z+Body.Half.Z<Floor-64.)Shade.A=.23f;
        }
        S.Patch(V.At(Body.Center),V.North*FMath::Max(.89,Body.Half.X*Scale),
                V.East*FMath::Max(.89,Body.Half.Y*Scale),Shade);
    }
    for(const auto& Deck:F.Nav.Spans)
    {
        const Hue Cross(.21f,.46f,.51f,.84f);
        if(!Deck.Layer)
        {
            for(int Side:{-1,1})
            {
                S.Crop(V.At(Deck.At(-Deck.Outer(),Side*Highline::Lane,0)),
                       V.At(Deck.At(Deck.Outer(),Side*Highline::Lane,0)),1.7,Cross);
                const double K=Deck.HalfDeck()*Side;
                S.Crop(V.At(Deck.At(K,-Highline::Lane,0)),V.At(Deck.At(K,Highline::Lane,0)),.9,Cross);
            }
        }
        else if(Deck.Layer==1||Deck.Layer==3)
            S.Patch(V.At(Deck.Center),V.North*12.8,V.East*12.8,Hue(.11f,.26f,.29f,.32f));
        else
        {
            const P D=V.At(Deck.Center+Deck.Axis*1024.)-V.At(Deck.Center);
            S.Patch(V.At(Deck.Center)+D,D,P(-D.Y,D.X)*(Deck.Width/1024.),Hue(.076f,.19f,.22f,.36f));
        }
    }
    for(const auto& R:F.SkySteps.Routes)if(R.Owner.IsValid())
        for(int I=0;I<R.Steps;++I)S.Patch(V.At(R.At(I)),V.North*3.5,V.East*3.5,Hue(.13f,.29f,.31f));

    if(S.Bold)
    {
        // Keep cover legible but separate the foreground from bright
        // silhouettes and decks without adding another scene capture.
        S.Patch(P(0,0),P(Wide,0),P(0,Tall),Hue(.001f,.002f,.004f,.55f));
    }
    const auto& G=F.Guideway;
    if(!G.Classic&&G.Mode!=FBreadcrumbs::EFocus::Off&&G.Goal!=FBreadcrumbs::EGoal::None&&
       G.Goal!=FBreadcrumbs::EGoal::Enemy&&F.SkySteps.Active<0&&Matches(Goals,G.Destination))
    {
        const auto& Legs=G.Path.Legs;
        for(int N=1;N<Legs.Num()&&N<48;++N)
            S.Crop(N==1?P::ZeroVector:V.At(Legs[N-1]),V.At(Legs[N]),1.8,Gold);
    }
    if(F.SkySteps.Routes.IsValidIndex(F.SkySteps.Active))
    {
        const auto& R=F.SkySteps.Routes[F.SkySteps.Active];
        for(int I=F.SkySteps.Next;I<R.Steps&&I>0;++I)
            S.Crop(V.At(R.At(I-1)),V.At(R.At(I)),2.,Gold);
    }
}

struct FReport
{
    int Targets=0,Outside=0,Above=0,Below=0,Leaders=0,Points=0;
    int Distance=-1;
    P Mark=P::ZeroVector;
    ScopeGoals::ERole Role=ScopeGoals::ERole::Mission;
};
static Hue GoalInk(ScopeGoals::ERole Type)
{
    using E=ScopeGoals::ERole;
    return Type==E::Defend?Water:(Type==E::Supply||Type==E::FirstAid)?Mint:Type==E::Exit?Lilac:Gold;
}
static void Objective(FSheet& S,P X,ScopeGoals::ERole Type,bool Priority,bool Off)
{
    using E=ScopeGoals::ERole;
    const auto Color=GoalInk(Type);
    // Important destinations have their own pictograms. No direction
    // is encoded in an exit icon; only the separate rim marker points.
    const bool Cross=Type==E::Supply||Type==E::FirstAid;
    const bool Icon=Cross||Type==E::Defend||Type==E::Exit;
    const double Radius=Priority?(Icon?8.5:7.):5.;
    if(Type==E::Gear)
    {
        S.Patch(X,P(5.5,0),P(0,4.6),Ink);
        S.Patch(X,P(4.1,0),P(0,3.2),Lilac);
        S.Line(X-P(3.,.65),X+P(3.,-.65),1.5,Ink);
        S.Line(X-P(0.,1.2),X+P(0.,1.3),1.7,Paper);
        return;
    }
    if(Type==E::FirstAid&&!Priority)
    {
        // A round cross remains distinct from the pinned objective diamond.
        S.Disc(X,S.Bold?7.8:7.2,Ink);
        S.Disc(X,S.Bold?6.8:6.2,Color);
        S.Disc(X,5.,Ink);
        S.Line(X-P(3.6,0),X+P(3.6,0),2.3,Paper);
        S.Line(X-P(0,3.6),X+P(0,3.6),2.3,Paper);
        if(Off){const auto D=X.GetSafeNormal();S.Arrow(X+D*9.,D,3.,Color);}
        return;
    }
    if(Type==E::Supply&&!Priority)
    {
        S.Disc(X,5.,Ink);
        S.Line(X-P(3.4,0),X+P(3.4,0),2.1,Color);
        S.Line(X-P(0,3.4),X+P(0,3.4),2.1,Color);
        return;
    }
    S.Diamond(X,Radius+1.8,Ink);
    S.Diamond(X,Radius,Color);
    if(Priority)
    {
        S.Diamond(X,Radius-2.2,Ink);
        if(Type==E::Jump)
        {
            S.Line(X+P(-2,1),X-P(0,1.5),1.6,Paper);
            S.Line(X+P(2,1),X-P(0,1.5),1.6,Paper);
        }
        else if(Cross)
        {
            S.Line(X-P(3.5,0),X+P(3.5,0),2.1,Paper);
            S.Line(X-P(0,3.5),X+P(0,3.5),2.1,Paper);
        }
        else if(Type==E::Defend)
        {
            S.Patch(X-P(0,1.1),P(2.8,0),P(0,1.6),Paper);
            S.Tri(X-P(2.8,-.5),X+P(2.8,.5),X+P(0,3.65),Paper);
        }
        else if(Type==E::Exit)
        {
            S.Line(X+P(-2.4,-2.25),X+P(2.4,-2.25),1.7,Paper);
            for(int I:{-1,1})S.Line(X+P(2.4*I,-2.85),X+P(2.4*I,2.7),1.7,Paper);
        }
        else S.Diamond(X,2.,Paper);
        if(Off)
        {
            const auto D=X.GetSafeNormal();
            S.Arrow(X+D*9.,D,3.1,Color);
        }
    }
}
static int HeightBand(const FHostile& B,double Floor)
{
    const double Rise=B.At(0).Z-Floor;
    return Rise>210.?1:Rise<-210.?-1:0;
}

static_assert(Wide==WingMap::PanelX&&Tall==WingMap::PanelY);
static void CallSign(FSheet& S,const WingMap::FPin& Mark,int Role,bool Down,bool Ordered)
{
    const P Badge(Mark.Label.X,Mark.Label.Y);
    const P Locate(Mark.Site.X,Mark.Site.Y);
    const Hue Tone=Role==0?Hue(.19f,1.f,.68f):Role==1?Hue(1.f,.65f,.21f):Hue(.43f,.78f,1.f);
    const double Radius=S.Bold?1.09:1.;
    if((Locate-Badge).SizeSquared()>82.){
        S.Line(Locate,Badge,2.42,Ink);
        S.Line(Locate,Badge,1.23,Tone);
        S.Diamond(Locate,1.9,Tone);
    }
    if(Mark.Edge){
        const auto Out=Locate.GetSafeNormal();
        S.Arrow(Locate+Out*6.32,Out,4.04,Ink);
        S.Arrow(Locate+Out*6.32,Out,2.8,Tone);
    }
    if(Down){
        S.Disc(Badge,7.97,Ink);
        S.Disc(Badge,7.36,Paper);
    }
    S.Disc(Badge,5.69*Radius,Ink);
    auto Where=[&](double X,double Y){return Badge+P(X,Y)*Radius;};
    if(Role==0){
        S.Line(Where(0,-4),Where(0,4),2.47*Radius,Tone);
        S.Line(Where(-4,0),Where(4,0),2.47*Radius,Tone);
    }else if(Role==1){
        const auto TL=Where(-3.7,-3.7),TR=Where(3.7,-3.7),Tip=Where(0,4.54);
        S.Tri(TL,Where(-3.7,1.),Tip,Tone);
        S.Tri(TL,Tip,TR,Tone);
        S.Tri(TR,Tip,Where(3.7,1.),Tone);
    }else{
        S.Tri(Where(0,-4.65),Where(-4.61,3.45),Where(4.61,3.45),Tone);
        S.Tri(Where(0,-1.35),Where(-1.56,1.53),Where(1.56,1.53),Ink);
    }
    if(Ordered&&!Down){
        S.Diamond(Badge-P(0,7.52),3.19,Ink);
        S.Diamond(Badge-P(0,7.52),1.95,Paper);
    }
}

static void Partners(FSheet& S,const FView& V,const AField& F,const FReport& Report)
{
    if(!F.Lifeline.Active())return;
    WingMap::FMarkers Layout;
    bool Outside=false;
    if(Report.Distance>=0){
        const auto Goal=Pin(Report.Mark,12.,Outside);
        Layout.Protect({Goal.X,Goal.Y});
    }
    for(const auto& B:F.Bots){
        if(Layout.Alert>=WingMap::Warnings)break;
        if(!ScopeGoals::Contact(B))continue;
        const auto At=Pin(V.At(B.Pos),6.,Outside);
        Layout.Watch({At.X,At.Y});
    }
#if !UE_BUILD_SHIPPING
    int Roster=0,Assigned=0,Fallen=0;
#endif
    for(int Role=0;Role<WingMap::Roles;++Role){
        FVector Position;
        bool Down=false,Ordered=false;
        if(!F.Lifeline.Track(Role,Position,Down,Ordered)||Position.ContainsNaN())continue;
        const auto At=V.At(Position);
        if(!Layout.Add({At.X,At.Y},Role))continue;
        CallSign(S,Layout.Squad[Layout.Filled-1],Role,Down,Ordered);
#if !UE_BUILD_SHIPPING
        Roster|=1<<Role;
        if(Down)Fallen|=1<<Role;
        if(Ordered)Assigned|=1<<Role;
#endif
    }
#if !UE_BUILD_SHIPPING
    if(F.TrialMode&&F.Test){
        static int Prior=INDEX_NONE;
        const int State=Roster|Assigned<<3|Fallen<<6|int(S.Bold)<<9;
        if(State!=Prior){
            Prior=State;
            UE_LOG(LogTemp,Display,TEXT("WingMap roles=%d orders=%d down=%d bold=%d badges=%d"),
                Roster,Assigned,Fallen,int(S.Bold),Layout.Filled);
        }
    }
#endif
}

static FReport Plot(FSheet& S,const FView& V,const AField& F,const ScopeGoals::FGoals& Goals)
{
    FReport Report;
    const double Floor=V.Eye.Z-F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    for(const auto& Goal:Goals)
    {
        if(Goal.Pos.ContainsNaN())continue;
        const auto Original=V.At(Goal.Pos);
        if(Goal.Priority&&Report.Distance<0)
        {
            Report.Mark=Original;Report.Role=Goal.Role;
            Report.Distance=FMath::RoundToInt32(FVector::Dist2D(Goal.Pos,V.Eye)*.01);
        }
        else if(Goal.Role==ScopeGoals::ERole::FirstAid)
        {
            bool Off=false;
            const P Where=Pin(Original,12.,Off);
            Objective(S,Where,Goal.Role,false,Off);
            ++Report.Points;
        }
        else if(Edge(Original,6.)<1.)
        {
            bool Off=false;
            Objective(S,Pin(Original,6.,Off),Goal.Role,false,false);
            ++Report.Points;
        }
    }
    // Draw live threats above squad leaders, and the objective above both.
    Partners(S,V,F,Report);
    for(int Phase=0;Phase<2;++Phase)for(const auto& B:F.Bots)
    {
        const bool Major=B.Boss()||B.Giant.IsValid()||B.Pursuit.Kind!=0;
        if(Major!=bool(Phase)||!ScopeGoals::Contact(B))continue;
        ++Report.Targets;
        Report.Leaders+=Major;
        const int Elevation=HeightBand(B,Floor);
        Report.Above+=Elevation>0;
        Report.Below+=Elevation<0;
        bool Off=false;
        const auto Position=Pin(V.At(B.Pos),Major?9.:6.,Off);
        if(Off)
        {
            const auto D=Position.GetSafeNormal();
            ++Report.Outside;
            S.Arrow(Position,D,S.Bold?(Major?9.:6.8):(Major?8.:5.5),Ink);
            S.Arrow(Position,D,S.Bold?(Major?7.:5.2):(Major?6.:4.),S.ContactInk());
            if(Major)
            {
                if(S.Bold)S.Arrow(Position,D,4.2,Ink);
                S.Arrow(Position,D,2.9,Paper);
            }
            continue;
        }
        if(Major)
        {
            S.Disc(Position,S.Bold?9.3:8.,Ink);
            S.Disc(Position,S.Bold?7.6:6.6,S.ContactInk());
            S.Disc(Position,S.Bold?5.45:4.7,Ink);
            S.Diamond(Position,S.Bold?4.4:3.7,Paper);
        }
        else
        {
            S.Disc(Position,S.Bold?5.7:4.85,Ink);
            S.Disc(Position,S.Bold?4.25:3.56,S.ContactInk());
            if(B.Marked>0||B.Wind>0)
            {
                if(S.Bold)S.Diamond(Position,3.35,Ink);
                S.Diamond(Position,1.85,Paper);
            }
        }
        if(Elevation&&Edge(Position,9.)<1.)S.Rise(Position,-Elevation);
    }
    if(Report.Distance>=0)
    {
        bool Far=false;
        auto X=Pin(Report.Mark,12.,Far);
        Objective(S,X,Report.Role,true,Far);
        ++Report.Points;
    }
    return Report;
}

// In north-up mode rotate the view cone and player arrow together.
// Extend the cone past every possible corner before clipping. Merely
// rotating the default 130-high panel can draw into text on a diagonal.
struct FCompass
{
    P Right={1,0},Down={0,1};
    bool Fixed=false;
    FCompass(double Heading,bool NorthUp):Fixed(NorthUp)
    {
        if(!Fixed)return;
        double S,C;FMath::SinCos(&S,&C,FMath::DegreesToRadians(Heading));
        Right=P(C,S);Down=P(-S,C);
    }
    P Orient(double X,double Y)const{return Right*X+Down*Y;}
    void Beam(FSheet& S,double Aperture)const
    {
        const P Zero=P::ZeroVector;
        const Hue Border(.26f,.75f,.78f,.38f);
        if(!Fixed)
        {
            S.Tri(Zero,P(-Aperture,-Tall),P(Aperture,-Tall),Hue(.09f,.68f,.83f,.20f));
            S.Faces.Last().V1_Color.A=S.Faces.Last().V2_Color.A=.035f;
            for(int Side:{-1,1})S.Line(P(Side*4.,-6.),P(Side*Aperture,-Tall),1.,Border);
            return;
        }
        FFace Shape;Shape.N=3;
        Shape.Vertex[0]=Zero;Shape.Vertex[1]=Orient(-Aperture,-Tall)*2.;
        Shape.Vertex[2]=Orient(Aperture,-Tall)*2.;
        Shape.Clip();
        // Triangulate from the central vertex for an even, translucent
        // fade even when one edge of the wedge crosses a corner.
        int Centre=0;
        for(int I=0;I<Shape.N;++I)
            if(Shape.Vertex[I].IsNearlyZero(.0001)){Centre=I;break;}
        for(int I=2;I<Shape.N;++I)
        {
            S.Tri(Zero,Shape.Vertex[(Centre+I-1)%Shape.N],Shape.Vertex[(Centre+I)%Shape.N],
                  Hue(.09f,.68f,.83f,.20f));
            S.Faces.Last().V1_Color.A=S.Faces.Last().V2_Color.A=.035f;
        }
        for(int Side:{-1,1})S.Crop(Orient(Side*4.,-6.),Orient(Side*Aperture,-Tall)*2.,1.,Border);
    }
    void Player(FSheet& S)const
    {
        S.Tri(Orient(0,-10),Orient(-8,8),Orient(8,8),Ink);
        S.Tri(Orient(0,-7.6),Orient(-5.9,6),Orient(0,3.6),Mint);
        S.Tri(Orient(0,-7.6),Orient(5.9,6),Orient(0,3.6),Paper);
    }
};

static const TCHAR* Direction(int D)
{
    static const TCHAR* Points[8]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SW"),TEXT("W"),TEXT("NW")};
    return Points[((D+22)/45)%8];
}
void Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)
{
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    if(U<=0||!F.P||!GWhiteTexture||!Canvas.Canvas)return;
    const float X=Canvas.SizeX/U-188.f,Y=28.f;
    auto Rect=[&](float L,float T,float W,float H,Hue Color){HUD.DrawRect(Color,(X+L)*U,(Y+T)*U,W*U,H*U);};
    auto Label=[&](const FString& Text,float L,Hue Color){FluxText(&Canvas,Text,(X+L)*U,(Y+2)*U,14*U,Color);};
    const double Yaw=F.GetControlRotation().Yaw;
    const FCompass Compass(Yaw,F.OutputCab.Applied.NorthUp==1);
    const FView V(F.GetActorLocation(),Compass.Fixed?0.:Yaw);
    const bool Strong=F.OutputCab.Applied.BoldMap==1;
    Rect(0,0,158,156,Hue(.002f,.009f,.019f,Strong?1.f:.935f));
    Rect(0,0,158,22,Ink);
    Rect(0,0,3,22,Mint);
    Rect(0,22,158,1,Hue(.09f,.21f,.245f));
    FSheet S(P(X+79,Y+89),U,Strong);
    ScopeGoals::FGoals Goals;
    ScopeGoals::Gather(F,Goals);
    Geography(S,V,F,Goals);
    const P Zero=P::ZeroVector;
    const double Aperture=57.-32.*FMath::Clamp(double(F.Aim),0.,1.);
    Compass.Beam(S,Aperture);
    Hazards(S,V,F);
    for(int Side:{-1,1})
    {
        for(int End:{-1,1})
        {
            const P Corner(Wide*Side,Tall*End);
            S.Line(Corner,Corner-P(10.*Side,0.),1.6,Pale);
            S.Line(Corner,Corner-P(0.,10.*End),1.6,Pale);
        }
        S.Line(P(Wide*Side,0),P((Wide-4)*Side,0),1.4,Pale);
        S.Line(P(0,Tall*Side),P(0,(Tall-4)*Side),1.4,Pale);
    }
    const P Nick=V.North/Edge(V.North,2.);
    S.Line(Nick+V.East*4.,Nick-V.East*4.,2.,Mint);
    const FReport Report=Plot(S,V,F,Goals);
    Compass.Player(S);
    S.Disc(P(-13,-78),S.Bold?4.25:3.7,S.ContactInk());
    if(Report.Distance>=0)S.Diamond(P(31,-78),4.8,GoalInk(Report.Role));
    else S.Line(P(26,-78),P(51,-78),1.6,Pale);
    // K2_DrawTriangle with the white texture discards vertex alpha.
    // A translucent batch preserves the streets under the aiming cone.
    FCanvasTriangleItem Layer(Zero,Zero,Zero,GWhiteTexture);
    Layer.BlendMode=SE_BLEND_Translucent;
    Layer.TriangleList=MoveTemp(S.Faces);
    Canvas.DrawItem(Layer);
    const int D=FMath::RoundToInt32(FRotator::ClampAxis(Yaw))%360;
    Label(FString::Printf(TEXT("%s %03d"),Direction(D),D),8,Mint);
    Label(FString::FromInt(Report.Targets),74,Paper);
    if(Report.Distance>=0)Label(FString::Printf(TEXT("%dm"),Report.Distance),119,Paper);
    else Label(TEXT("10m"),131,Pale);
}

#if !UE_BUILD_SHIPPING
int Check()
{
    const FVector Here(7143.,-3495.,302.);
    const FView NorthUp(Here,0),EastUp(Here,90);
    // Real triangle renderer, all camera headings, both map weights and
    // all combinations of assignment and rescue. Include a corner huddle.
    for(bool Bold:{false,true})for(int Yaw=0;Yaw<360;Yaw+=15)for(int Flags=0;Flags<16;++Flags){
        FSheet Badges(P::ZeroVector,1.,Bold);
        const FView View(Here,Yaw);
        WingMap::FMarkers Pins;
        Pins.Protect({2.,24.});
        for(int Role=0;Role<WingMap::Roles;++Role){
            const auto Point=View.At(Here+((Flags&8)?FVector(10000.,10000.,0.):FVector(30.*Role,18.,0.)));
            if(!Pins.Add({Point.X,Point.Y},Role))return 40;
            const int Before=Badges.Faces.Num();
            CallSign(Badges,Pins.Squad[Role],Role,(Flags&(1<<Role))!=0,(Flags&(1<<((Role+1)%3)))!=0);
            if(Badges.Faces.Num()<=Before+8)return 41;
        }
        for(const auto& T:Badges.Faces)for(const auto& Q:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
            if(Q.ContainsNaN()||FMath::Abs(Q.X)>Wide||FMath::Abs(Q.Y)>Tall)return 42;
    }
    FZone Blast{};
    Blast.Pos=FVector::ZeroVector;Blast.Life=.75f;Blast.Radius=420;Blast.Power=20;
    if(RadiusForMap(Blast,false,false)!=10.5)return 16;
    Blast.Spent=true;
    if(RadiusForMap(Blast,true,true))return 17;
    Blast.Spent=false;Blast.Thunder=true;
    if(RadiusForMap(Blast,false,true)||RadiusForMap(Blast,true,false)!=10.5)return 18;
    Blast.Thunder=false;Blast.PactId=7;
    if(RadiusForMap(Blast,true,false)||RadiusForMap(Blast,false,true)!=10.5)return 19;
    Blast.Wave=true;Blast.Life=3.1f;
    if(RadiusForMap(Blast,true,true)!=2.5)return 20;
    Blast.Life=1.27f;
    if(!FMath::IsNearlyEqual(RadiusForMap(Blast,true,true),35.75,.001))return 21;
    Blast.Life=0;
    if(RadiusForMap(Blast,true,true))return 22;
    FSheet Rings(P::ZeroVector,1.);
    if(!Contour(Rings,P(0,0),10.5,false,false)||Rings.Faces.Num()!=56)return 23;
    if(!Contour(Rings,P(0,0),10.5,false,true)||Rings.Faces.Num()!=116)return 24;
    if(!Contour(Rings,P(0,0),35.75,true,false)||Rings.Faces.Num()!=156)return 25;
    if(!Contour(Rings,P(Wide+4,0),10.5,false,true)||
        !Contour(Rings,P(0,-Tall-10),35.75,true,false)||
         Contour(Rings,P(-Wide-36,0),35.75,true,false))return 26;
    for(const auto& T:Rings.Faces)for(const P Corner:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
        if(Corner.ContainsNaN()||FMath::Abs(Corner.X)>Wide+.83||FMath::Abs(Corner.Y)>Tall+.83)return 27;
    // Validate each objective glyph, including both fill triangles,
    // inner diamond and the optional off-map arrow.
    using Role=ScopeGoals::ERole;
    for(const auto Kind:{Role::Waypoint,Role::Mission,Role::Defend,Role::Exit,Role::Supply,Role::Jump})
    {
        const int IconFaces=Kind==Role::Defend?3:Kind==Role::Exit?6:Kind==Role::Supply||Kind==Role::Jump?4:2;
        for(bool Outer:{true,false})
        {
            FSheet Mark(P(0,0),1.);
            Objective(Mark,P(Wide-12.,0),Kind,true,Outer);
            if(Mark.Faces.Num()!=6+IconFaces+int(Outer))return 28;
            for(const auto& T:Mark.Faces)for(P Point:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
                if(Point.ContainsNaN()||FMath::Abs(Point.X)>Wide+.2||FMath::Abs(Point.Y)>12.)return 29;
        }
    }
    FHostile Flyer;
    Flyer.Pos=FVector(1600,1130,0);Flyer.Scale=1;Flyer.Lift=160;
    if(HeightBand(Flyer,336.)||HeightBand(Flyer,445.)!=-1||HeightBand(Flyer,-99.)!=1)return 11;
    ScopeGoals::FGoals Waypoints;
    if(Matches(Waypoints,Here))return 8;
    Waypoints.Add(ScopeGoals::FGoal{Here,ScopeGoals::ERole::Jump,false});
    if(Matches(Waypoints,Here))return 9;
    Waypoints[0].Priority=true;
    if(!Matches(Waypoints,Here)||Matches(Waypoints,Here+FVector(220.,0.,0.)))return 10;
    if(!NorthUp.At(Here+FVector(1000,0,0)).Equals(P(0,-25),.001)||
       !EastUp.At(Here+FVector(1000,0,0)).Equals(P(-25,0),.001)||
       !EastUp.At(Here+FVector(0,1000,0)).Equals(P(0,-25),.001))return 1;
    for(int K=0;K<360;++K)
    {
        const FView V(Here,K);
        const FCompass Locked(K,true);
        // A world contact directly ahead is on the screen-space ray
        // that the north-up player arrow must follow at every heading.
        const FVector Front=Here+FRotator(0.,double(K),0.).Vector()*1000.;
        if(!NorthUp.At(Front).Equals(Locked.Orient(0.,-25.),.0001)||
           !V.At(Front).Equals(P(0.,-25.),.0001))return 12;
        for(const double Width:{25.,57.})
        {
            FSheet Mesh(P::ZeroVector,1.);
            Locked.Beam(Mesh,Width);
            if(Mesh.Faces.Num()<5||Mesh.Faces.Num()>9)return 13;
            Locked.Player(Mesh);
            if(!Mesh.Faces.Last().V0_Pos.Equals(Locked.Orient(0.,-7.6),.001))return 14;
            for(const auto& T:Mesh.Faces)for(const P Corner:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
                if(Corner.ContainsNaN()||FMath::Abs(Corner.X)>Wide+.51||FMath::Abs(Corner.Y)>Tall+.51)return 15;
        }
        const P Far=V.At(Here+FVector(7400,-2700,0));
        bool Off=false;
        const P Point=Pin(Far,12,Off);
        for(const bool Primary:{true,false})
        {
            FSheet Aid(P::ZeroVector,1.,true);
            Objective(Aid,Point,Role::FirstAid,Primary,Off);
            if(Aid.Faces.Num()!=(Primary?11:29))return 30;
            for(const auto& T:Aid.Faces)for(const P Corner:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
                if(Corner.ContainsNaN()||FMath::Abs(Corner.X)>Wide+.2||FMath::Abs(Corner.Y)>Tall+.2)return 31;
        }
        if(!Off||!FMath::IsNearlyEqual(Edge(Point,12.),1.,.0001)||
           !Point.GetSafeNormal().Equals(Far.GetSafeNormal(),.00001))return 2;
        for(double Distance:{0.,22.,76.,90.,190.})
        {
            const P C=V.East*Distance;
            const P A=V.North*70.,B=V.East*23.;
            FFace Polygon;Polygon.N=4;
            Polygon.Vertex[0]=C-A-B;Polygon.Vertex[1]=C+A-B;
            Polygon.Vertex[2]=C+A+B;Polygon.Vertex[3]=C-A+B;
            Polygon.Clip();
            if(Polygon.N>8||(Distance==0.&&Polygon.N<3)||(Distance>180&&Polygon.N))return 3;
            for(int I=0;I<Polygon.N;++I)if(Edge(Polygon.Vertex[I])>1.00001)return 4;
        }
        P Left=-Far,Right=Far;
        if(!Cut(Left,Right)||!Left.Equals(-Right,.001)||Edge(Right)>1.0001)return 5;
        Left=Far;Right=Far*1.2;
        if(Cut(Left,Right))return 6;
    }
    for(int Hold:{0,51,99})for(int K=0;K<8;++K)
    {
        const auto Stack=CampaignHud::Scoped((K&1)!=0,Hold,(K&2)!=0,(K&4)!=0);
        if(Stack.Bottom>294||Stack.TomeTop<188||Stack.AwardTop<Stack.TomeTop+((K&2)?52:0)||
           (Hold&&Stack.HoldTop+Hold+4>Stack.TomeTop)||
           (Stack.SideHold?Stack.HoldTop<90||!Stack.Tight:Stack.HoldTop<188))return 7;
    }
    return 0;
}

void Trial(AField& F,float Previous)
{
    struct FRun
    {
        bool Ready=false,Done=false;
        int Views=0,Audits=0,Frames=0;
        float Since=0;
    };
    static FRun S;
    if(S.Done)return;
    auto End=[&](const TCHAR* Reason)
    {
        S.Done=true;
        if(Reason)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("ScopeMap complete FAIL %s frames=%d audits=%d views=%d time=%.3f"),
                Reason,S.Frames,S.Audits,S.Views,F.Clock);
        }
        else UE_LOG(LogTemp,Display,TEXT("ScopeMap complete PASS headings=360 selectors=24 layouts=24 contacts=7 hidden=3 leaders=1 edges=2 climb=1 views=%d"),S.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||!PC||!F.P||F.Story||F.P->GetOuter()!=GetTransientPackage()||
       F.Practice||F.Proof.Active||F.Dead||F.Clock>9||!FApp::CanEverRender()||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))
    {End(TEXT("isolated offscreen trial required"));return;}
    if(F.Clock<.24f)return;
    if(!S.Ready)
    {
        const int A=Check(),B=ScopeGoals::Check();
        if(A||B)
        {
            UE_LOG(LogTemp,Error,TEXT("ScopeMap tests map=%d goal=%d"),A,B);
            End(TEXT("geometry or objective selection"));return;
        }
        F.P->JourneyId=0;F.Seed=F.P->CampaignSeed=757;
        F.Ready=true;F.P->Wave=4;F.Sector();
        F.Ready=true;F.Menu=F.Chart=false;F.Wait=0;F.BossPending=false;F.Left=7;F.Spawn=999;
        for(auto& Bot:F.Bots)if(IsValid(Bot.Actor))Bot.Actor->Destroy();
        F.Bots.Reset();
        F.SetActorLocation(FVector(0,0,F.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2.),
            false,nullptr,ETeleportType::TeleportPhysics);
        F.GetCharacterMovement()->StopMovementImmediately();F.Nav.Update(FVector::ZeroVector);
        if(!ScopeGoals::CheckAid(F)){End(TEXT("med kit range, priority or removal"));return;}
        if(F.SkySteps.Routes.IsEmpty()){End(TEXT("missing course"));return;}
        F.Chart=F.Menu=true;
        const bool PinSet=F.Guideway.CycleClimb(F);
        F.Chart=F.Menu=false;
        if(!PinSet||F.Guideway.Goal!=FBreadcrumbs::EGoal::Ascent){End(TEXT("course selection"));return;}
        for(const int Type:{0,1,2,3,4,1,5,1,1,0})F.AddBot(Type);
        F.ClearHazards();
        F.Zone(FVector(680,1320,0),420,20,1.f);
        F.Zone(FVector(-1760,-700,0),880,20,2.7f);
        F.Zones.Last().Wave=true;
        S.Since=F.Clock;S.Ready=true;
    }
    if(F.Bots.Num()!=10||!F.SkySteps.Routes.IsValidIndex(F.Guideway.Climb))
    {End(TEXT("fixture composition"));return;}
    if(F.Zones.Num()!=2||F.Zones[0].Wave||!F.Zones[1].Wave||F.Zones[1].Spent)
    {End(TEXT("hazard fixture"));return;}
    // The frame advances once after the trial hook, before the HUD draws.
    const float Frame=F.Clock-Previous;
    F.Zones[0].Life=.29f+Frame;F.Zones[1].Life=1.27f+Frame;
    F.Evade=3;F.HP=F.P->MaxHP();F.Spawn=999;F.Left=0;F.Wait=0;
    F.Hurt=F.Kick=F.ToastTime=F.BossReportTime=0;
    const float Age=F.Clock-S.Since;
    const int Stage=Age<.65f?0:Age<1.30f?1:2;
    const double Yaw=Stage==0?0.:Stage==1?90.:28.;
    PC->SetControlRotation(FRotator(-1,Yaw,0));
    const bool Fixed=FParse::Param(FCommandLine::Get(),TEXT("FluxScopeFixed"));
    const bool Bold=FParse::Param(FCommandLine::Get(),TEXT("FluxScopeBold"));
    F.OutputCab.Applied.NorthUp=Fixed?1:0;
    F.OutputCab.Applied.BoldMap=Bold?1:0;
    F.OutputCab.Applied.Compact=Stage==2;
    if(Stage==2)
    {
        F.HP=F.P->MaxHP()*.29f;
        int Kits=0;
        for(auto& Item:F.Supplies)if(Item.Type==3&&ScopeGoals::Available(F,Item))
        {
            Item.Pos=Kits++?FVector(5400,0,0):FVector(0,-4500,0);
            Item.Actor->SetActorLocation(Item.Pos);
        }
        if(!Kits){End(TEXT("med kit for low-health marker"));return;}
        F.TomeTime=1.15f;F.DropGrade=3;F.TomeMessage=TEXT("Moon Gate   /   Legendary");
        F.Rituals.Until=F.Age+1.1f;F.Rituals.Title=TEXT("FOCUS FOUND");F.Rituals.Detail=TEXT("Halo Pearl");
        F.Foundry.Notice=1;F.Foundry.Banner=TEXT("Return to the route");
    }
    const FVector Points[]={{1070,-294,0},{940,608,0},{-1340,-997,0},{1650,1130,200},{3800,3310,0},
        {-4310,2470,0},{1910,-1120,0},{1240,-1400,0},{1130,-1780,0},{840,-1630,0}};
    for(int I=0;I<10;++I)
    {
        auto& B=F.Bots[I];
        if(!IsValid(B.Actor)){End(TEXT("lost spawned contact"));return;}
        B.Stun=4;B.HP=B.Max;B.Cloaked=I==7;B.Attack=99;
        B.Pos=B.Prev=Points[I];B.Actor->SetActorHiddenInGame(I>=8);
        F.Anim(B,.016f,0);
    }
    ++S.Frames;
    auto At=[&](float Time){return Age>=Time&&Previous-S.Since<Time;};
    if(At(.48f)||At(1.13f)||At(1.78f))
    {
        ++S.Audits;
        auto& Last=F.Bots.Last();
        Last.Actor->SetActorHiddenInGame(false);
        const TGuardValue<float> Defeated(Last.HP,0.f);
        const FView V(F.GetActorLocation(),Fixed?0.:F.GetControlRotation().Yaw);
        FSheet Sheet(P(0,0),1.,Bold);
        ScopeGoals::FGoals Goals;
        ScopeGoals::Gather(F,Goals);
        int Help=0;
        for(const auto& G:Goals)if(G.Role==ScopeGoals::ERole::FirstAid&&!G.Priority)++Help;
        if(Help!=int(Stage==2)){End(TEXT("climb marker must keep priority during first aid"));return;}
        if(Help)UE_LOG(LogTemp,Display,TEXT("ScopeMap aid PASS course=1 range=45 hp=29 headings=360"));
        Geography(Sheet,V,F,Goals);
        const FCompass Compass(Yaw,Fixed);
        Compass.Beam(Sheet,57.);
        const int Rings=Hazards(Sheet,V,F);
        if(Rings!=2){End(TEXT("hazard boundaries"));return;}
        const auto Result=Plot(Sheet,V,F,Goals);
        Compass.Player(Sheet);
        if(Fixed)
        {
            const auto Tip=Sheet.Faces.Last().V0_Pos;
            UE_LOG(LogTemp,Display,TEXT("ScopeFixed view=%d tip=%.3f,%.3f pin=%.3f,%.3f"),
                Stage,double(Tip.X),double(Tip.Y),double(Result.Mark.X),double(Result.Mark.Y));
        }
        Last.Actor->SetActorHiddenInGame(true);
        const auto Rail=CampaignHud::Measure(F);
        UE_LOG(LogTemp,Display,TEXT("ScopeMap view=%d yaw=%.0f faces=%d targets=%d edge=%d high=%d bosses=%d role=%d range=%d alerts=%d rings=%d bold=%d"),
             Stage,Yaw,Sheet.Faces.Num(),Result.Targets,Result.Outside,Result.Above,Result.Leaders,int(Result.Role),Result.Distance,Rail.Bottom,Rings,int(Sheet.Bold));
        if(Result.Targets!=7||Result.Outside!=2||Result.Above!=1||Result.Leaders!=1||
           Result.Role!=ScopeGoals::ERole::Jump||Result.Distance<=0||!Rail.Scope||Rail.Bottom>294||
           (Stage==2&&!Rail.SideHold)||F.P->SaveRevision()!=0)
        {End(TEXT("marker or layout mismatch"));return;}
        for(const auto& T:Sheet.Faces)
            for(P Point:{T.V0_Pos,T.V1_Pos,T.V2_Pos})
                if(Point.ContainsNaN()||FMath::Abs(Point.X)>79.01||FMath::Abs(Point.Y)>67.01)
                {End(TEXT("projection bounds"));return;}
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        {
            const FString Name=FString::Printf(TEXT("Scope%s%s%s.png"),Bold?TEXT("Bold"):TEXT(""),
                Fixed?TEXT("Fixed"):TEXT(""),Stage==0?TEXT("North"):Stage==1?TEXT("East"):TEXT("Notices"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/Name,false,false);
            ++S.Views;
        }
    }
    if(Age>2.1f&&!FScreenshotRequest::IsScreenshotRequested())End(S.Audits==3?nullptr:TEXT("missing views"));
}
#endif
}
#include "OutlandsRadar.inl"
