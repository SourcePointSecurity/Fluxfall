#include "Breadcrumbs.h"
#include "Field.h"
#include "Highcourt.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Camera/CameraComponent.h"

namespace HeadingHints
{
using G=FBreadcrumbs::EGoal;
using M=FBreadcrumbs::EFocus;
static bool Fork(const AField& F){return F.Courier.Step==FRelayRun::EStep::Fork;}
static bool Two(const AField& F){return Fork(F)&&F.Courier.Stops.IsValidIndex(F.Courier.Path.Alternate);}
static bool Case(const AField& F){return !F.Courier.Running()&&F.Cabinet.Stand.IsValid()&&F.Cabinet.Wave==F.P->Wave;}
// A map pin always ends on open ground, never on top of a blocked tread.
// Use the same launch point as the flood-fill and capsule probes.
static const Skystep::FFlight* Flight(const AField& F,int32 I)
{
    if(!F.P||F.Courier.Running()||!F.SkySteps.Routes.IsValidIndex(I))return nullptr;
    const auto& R=F.SkySteps.Routes[I];
    return R.Owner.IsValid()&&!R.Claimed(*F.P)?&R:nullptr;
}
static const TCHAR* Cargo(const Skystep::FFlight* R)
{
    return !R?TEXT("JUMP"):R->Prize==0?TEXT("ALLOY"):R->Prize==1?TEXT("GUN"):TEXT("TOME");
}
static const TCHAR* Name(G Goal)
{
    switch(Goal)
    {
        case G::Relay:return TEXT("RELAY");
        case G::Start:return TEXT("START");
        case G::GateA:return TEXT("GATE A");
        case G::GateB:return TEXT("GATE B");
        case G::Finish:return TEXT("FINISH");
        case G::Enemy:return TEXT("ENEMY");
        case G::Survey:return TEXT("SURVEY");
        case G::Chest:return TEXT("BOX");
        case G::Valve:return TEXT("VALVE");
        case G::PostA:return TEXT("POST A");
        case G::PostB:return TEXT("POST B");
        default:return TEXT("");
    }
}
static G Select(AField& F,M Mode,FVector& Place,bool Hidden,G Last)
{
    const auto& Run=F.Courier;
    if(Run.Running())
    {
        bool SideB=Two(F)&&Mode==M::Second;
        if(Two(F)&&Mode==M::Auto&&Run.Stops.IsValidIndex(Run.Path.Via))
        {
            SideB=FBreadcrumbPath::PreferB((Run.Stops[Run.Path.Via]-F.GetActorLocation()).Size2D(),
                (Run.Stops[Run.Path.Alternate]-F.GetActorLocation()).Size2D(),
                Last==G::GateA?1:Last==G::GateB?2:0);
        }
        const int Slot=Fork(F)?SideB?Run.Path.Alternate:Run.Path.Via:Run.Path.Finish;
        if(!Run.Stops.IsValidIndex(Slot))return G::None;
        Place=Run.Stops[Slot];
        return !Fork(F)?G::Finish:SideB?G::GateB:G::GateA;
    }
    const int32 Post=F.Guideway.PostPin(F);
    if(Post>=0){
        Place=F.FieldPosts.Site[Post].Approach();
        return Post?G::PostB:G::PostA;
    }
    if(Mode==M::Ascent)
    {
        if(const auto* R=Flight(F,F.Guideway.Climb))
        {
            Place=R->Launch();
            return G::Ascent;
        }
    }
    if(F.Lifeline.Active()){Place=F.Lifeline.Target(F);return G::Survey;}
    if(F.Sluice.Destination(F,Place))return G::Valve;
    if(Mode==M::Strongbox&&Case(F))
    {
        Place=F.Cabinet.Place+F.Cabinet.Facing*216.;
        return G::Chest;
    }
    const auto& Scan=F.Soundings;
    if(Scan.Track&&Scan.Next>=0&&Scan.Next<Scan.Count&&Scan.Next<3&&Scan.Rig[Scan.Next].IsValid())
    {
        Place=Scan.Site[Scan.Next];return G::Survey;
    }
    if(Hidden)
    {
        Place=F.Bots[0].Pos;return G::Enemy;
    }
    if(F.LineOps.Present){Place=F.LineOps.Site;return G::Relay;}
    if(Run.Step==FRelayRun::EStep::Offer&&Run.Stops.IsValidIndex(Run.Path.Start))
    {
        Place=Run.Stops[Run.Path.Start];return G::Start;
    }
    return G::None;
}
}

void FBreadcrumbs::Reset()
{
    const bool Off=Mode==EFocus::Off;
    Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicGuidance"));
    Mode=Off?EFocus::Off:EFocus::Auto;Goal=EGoal::None;Climb=-1;
    PostKey=0;LinkedLeg=false;
    Hidden=Refresh=Steady=0;Obstructed=false;Path.Reset();Other.Reset();
}

bool FBreadcrumbs::CanPinPost(const AField& F)const
{
    const auto& Pair=F.FieldPosts;
    return !Classic&&F.P&&F.Ready&&!F.Practice&&!F.Proof.Active&&!F.Dead&&!F.Clear&&
        Pair.Live&&Pair.Decision.State!=BreakshorePosts::EStep::Spent&&!F.Courier.Running()&&
        !F.Swarm.Resting(F)&&Pair.Site[0].Body.IsValid()&&Pair.Site[1].Body.IsValid();
}

int32 FBreadcrumbs::PostPin(const AField& F)const
{
    if(!TrackingPost()||PostKey!=F.FieldPosts.Order.Key||!CanPinPost(F))return INDEX_NONE;
    const auto& Pick=F.FieldPosts.Decision;
    if(Pick.State==BreakshorePosts::EStep::Carrying)
        return Pick.Start==0?1:Pick.Start==1?0:INDEX_NONE;
    if(LinkedLeg)return INDEX_NONE;
    return Mode==EFocus::PostB?1:0;
}

int32 FBreadcrumbs::NextPost(const AField& F)const
{
    if(!CanPinPost(F))return INDEX_NONE;
    const auto& Pick=F.FieldPosts.Decision;
    const int32 Current=PostPin(F);
    if(Pick.State==BreakshorePosts::EStep::Carrying)
        return Current<0&&Pick.Start>=0&&Pick.Start<=1?1-Pick.Start:INDEX_NONE;
    return Current<1?Current+1:INDEX_NONE;
}

bool FBreadcrumbs::CyclePost(AField& F)
{
    if(!F.Chart||!F.Menu||F.Dossier.Active||F.TrailHunt.Details||F.Foundry.Panel||F.Soundings.Panel||
       (F.Sluice.District>=0&&!F.Sluice.Ground(F))||!CanPinPost(F))return false;
    const int32 Post=NextPost(F);
    Climb=-1;
    Mode=Post<0?EFocus::Auto:Post?EFocus::PostB:EFocus::PostA;
    PostKey=Post<0?0:F.FieldPosts.Order.Key;
    LinkedLeg=Post>=0&&F.FieldPosts.Decision.State==BreakshorePosts::EStep::Carrying;
    if(Post>=0){F.Soundings.Track=false;F.Sluice.Pin=-1;}
    Tick(F,0,true);
    return true;
}

bool FBreadcrumbs::CycleClimb(AField& F)
{
    if(Classic||F.Practice||F.Proof.Active||F.Sluice.District>=0||!F.Chart||
       !F.Menu||F.Dossier.Active||F.TrailHunt.Details||F.Soundings.Panel||F.Foundry.Panel)return false;
    const int32 First=Mode==EFocus::Ascent?Climb+1:0;
    for(int32 I=First;I<F.SkySteps.Routes.Num();++I)
    {
        if(!HeadingHints::Flight(F,I))continue;
        Climb=I;
        F.Soundings.Track=false;
        Mode=EFocus::Ascent;
        Tick(F,0,true);
        return true;
    }
    if(Mode!=EFocus::Ascent)return false;
    Climb=-1;Mode=EFocus::Auto;
    Tick(F,0,true);
    return true;
}

void FBreadcrumbs::Cycle(AField& F)
{
    if(Classic||F.Proof.Active||F.Practice)return;
    using namespace HeadingHints;
    Climb=-1;
    if(Mode==EFocus::Off||Mode==EFocus::Ascent||TrackingPost())Mode=EFocus::Auto;
    else if(Mode==EFocus::Auto&&Two(F))Mode=EFocus::First;
    else if(Mode==EFocus::First&&Two(F))Mode=EFocus::Second;
    else if(Mode==EFocus::Auto&&Case(F))Mode=EFocus::Strongbox;
    else Mode=EFocus::Off;
    Tick(F,0,true);
}

void FBreadcrumbs::Tick(AField& F,float Dt,bool Force)
{
    using namespace HeadingHints;
    if(Classic||Mode==EFocus::Off||!F.P||!F.Ready||F.Practice||F.Proof.Active||F.Dead||F.Clear||F.Wait>0)
    {
        Goal=EGoal::None;Path.Reset();Other.Reset();Hidden=Refresh=Steady=0;Obstructed=false;return;
    }
    if((Mode==EFocus::Strongbox&&!Case(F))||((Mode==EFocus::First||Mode==EFocus::Second)&&!Two(F)))Mode=EFocus::Auto;

    if(Mode==EFocus::Ascent&&!Flight(F,Climb))
    {
        Mode=EFocus::Auto;Climb=-1;Force=true;
    }

    // A timed handoff follows only an explicit map pin. On expiry, spend,
    // a new surge or a courier race, abandon the pin before the next draw.
    if(TrackingPost()){
        const int32 Post=PostPin(F);
        if(Post<0){Mode=EFocus::Auto;PostKey=0;LinkedLeg=false;Force=true;}
        else if(!LinkedLeg&&F.FieldPosts.Decision.State==BreakshorePosts::EStep::Carrying){
            LinkedLeg=true;Mode=Post?EFocus::PostB:EFocus::PostA;Force=true;
        }
    }

    // Only reveal an existing radar contact once the fight has stalled.
    // The chart and ring retain the original enemy bearings.
    const bool Last=!F.Left&&!F.BossPending&&F.Bots.Num()==1&&F.Bots[0].HP>0&&!F.Bots[0].Cloaked&&
        IsValid(F.Bots[0].Actor)&&!F.Bots[0].Actor->IsHidden();
    Hidden=Last?Hidden+Dt:0.f;
    const auto Here=F.GetActorLocation();
    if((Refresh-=Dt)>0&&!Force&&!(Goal==EGoal::Enemy&&!Last)&&
       (Path.Legs.Num()<2||((Path.Legs[1]-Here).Size2D()>118.&&FBreadcrumbPath::Straight(F.Nav,Here,Path.Legs[1]))))
        return;
    const float Passed=Force?0.f:FMath::Clamp(.16f-Refresh,0.f,.21f);
    Refresh=.16f;
    if(Last)
    {
        const auto Eye=F.Eye->GetComponentLocation();
        const auto& B=F.Bots[0];
        const FCollisionQueryParams Q(NAME_None,false,&F);
        if(!F.GetWorld()->LineTraceTestByChannel(Eye,B.At(108),ECC_Visibility,Q)||
           !F.GetWorld()->LineTraceTestByChannel(Eye,Wildhunt::Aim(B),ECC_Visibility,Q))Hidden=0;
    }
    FVector Place{};
    const auto New=HeadingHints::Select(F,Mode,Place,Last&&Hidden>=1.8f,Goal);
    const bool Same=Goal==New&&(Place-Destination).Size2D()<125.;
    if(!Same)Steady=0;
    Goal=New;
    Destination=Place;
    if(New==EGoal::None||!Path.Build(F.Nav,Here,Place,Same))
    {
        Path.Reset();Other.Reset();Obstructed=false;Steady=0;return;
    }
    if(Two(F)&&F.Courier.Stops.IsValidIndex(F.Courier.Path.Via))
    {
        const int OtherIndex=Goal==EGoal::GateA?F.Courier.Path.Alternate:F.Courier.Path.Via;
        Other.Build(F.Nav,Here,F.Courier.Stops[OtherIndex],Same);
    }
    else Other.Reset();
    Obstructed=Path.Legs.Num()>2;
    Steady=Obstructed?Steady+Passed:0;
}

bool FBreadcrumbs::Guided(FVector Target)const
{
    return Goal!=EGoal::None&&Path.Legs.Num()>2&&Obstructed&&(Target-Destination).Size2D()<50.;
}

static bool StageHidden(const AField& F)
{
    return F.Menu||F.Dead||F.Clear||F.Wait>0||F.Firing||F.SpellAim||F.Reload>0||F.Aim>.35f||
        F.SinceHit<.7f||F.Hurt>0||F.Hit>0||F.Quick.Active||F.Cast>0||F.Slip.Traveling()||F.Cabinet.Near||F.Foundry.Heat.Busy()||
        F.ToastTime>0||F.BossReportTime>0||F.ContractFlash>0||F.Courier.Banner>0||F.LineOps.Rewards>0;
}
bool FBreadcrumbs::Visible(const AField& F)const
{
    const bool Jump=Goal==EGoal::Ascent;
    if(Jump&&(F.SkySteps.Active>=0||F.SkySteps.Held>0||!HeadingHints::Flight(F,Climb)))return false;
    const bool Post=Goal==EGoal::PostA||Goal==EGoal::PostB;
    if(Post&&(PostPin(F)<0||F.SkySteps.Active>=0||F.FieldPosts.Decision.Dwell>0||
        F.FieldPosts.Decision.State==BreakshorePosts::EStep::Charged))return false;
    const bool Pinned=Goal==EGoal::Valve||Jump||Post;
    if((!Pinned&&!Obstructed)||Path.Legs.Num()<(Pinned?2:3)||StageHidden(F)||F.Sluice.Near>=0)return false;
    if(Goal==EGoal::Enemy&&(!F.Bots.Num()||F.Bots.Num()>1||F.Bots[0].Cloaked))return false;
    const auto Here=F.GetActorLocation();
    const auto Ahead=Destination-Here;
    const bool OtherFloor=F.Sluice.District>=0&&FMath::Abs(Destination.Z-(Here.Z-98.))>210.;
    if((!OtherFloor&&Ahead.Size2D()<(Post?108.:385.))||(Path.Legs[1]-Here).Size2D()<90.||!FBreadcrumbPath::Straight(F.Nav,Here,Path.Legs[1]))return false;
    if(Goal==EGoal::Relay||Goal==EGoal::Start)
    {
        // No automatic nag while exploring or looking away from an optional objective.
        if(Steady<.75f||FMath::Abs(FRotator::NormalizeAxis(Ahead.Rotation().Yaw-F.GetControlRotation().Yaw))>53.)return false;
    }
    for(const auto& Z:F.Zones)if(!Z.Wave&&FVector::DistSquared2D(Here,Z.Pos)<FMath::Square(Z.Radius+95.f))return false;
    for(const auto& B:F.Bots)if(B.Wind>0||B.Dash>0||(B.Diadem&&B.Diadem->Run.Live()))return false;
    return true;
}

void FBreadcrumbs::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas,bool Chart)const
{
    using namespace HeadingHints;
    if(Classic||F.Practice||F.Proof.Active||!F.Ready||F.Dead||F.Clear)return;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float C=Canvas.SizeX*.5f/U,Y=Canvas.SizeY*.5f/U;
    const FLinearColor Ink(.0024f,.0086f,.0203f,1),Paper(.87f,.958f,1),Glow(.14f,.94f,.92f);
    auto Line=[&](FVector2D P,FVector2D Q,float Width,FLinearColor Color)
    {
        HUD.DrawLine(P.X*U,P.Y*U,Q.X*U,Q.Y*U,Color,FMath::Max(1.f,Width*U));
    };
    auto Label=[&](FString S,float X,float At,float Size,FLinearColor Color,bool Centered)
    {
        FluxText(&Canvas,S,X*U,At*U,Size*U,Color,Centered);
    };
    const auto* Selected=Goal==EGoal::Ascent?Flight(F,Climb):nullptr;
    auto GuideName=[&](){return Goal==EGoal::Survey&&F.Lifeline.Active()?F.Lifeline.GuideTag(F):Name(Goal);};
    const bool Post=(Goal==EGoal::PostA||Goal==EGoal::PostB)&&PostPin(F)>=0;
    const auto RouteInk=Selected?Skystep::FTrail::Color(Selected->Prize):Post?FLinearColor(1.f,.72f,.25f):Glow;
    if(Chart)
    {
        if(F.Foundry.Panel||F.TrailHunt.Details||F.Soundings.Panel||F.Dossier.Active)return;
        const auto Focus=Goal==EGoal::Valve?TEXT("VALVE"):Mode==EFocus::Off?TEXT("OFF"):Mode==EFocus::Auto?TEXT("AUTO"):TEXT("PINNED");
        const auto Next=Mode==EFocus::Off?TEXT("AUTO"):Mode==EFocus::First?TEXT("B"):
            Mode!=EFocus::Auto?TEXT("OFF"):Two(F)?TEXT("A"):Case(F)?TEXT("BOX"):TEXT("OFF");
        auto At=[&](FVector P)
        {
            const float K=548.f/(FluxWorldHalf*2);
            return FVector2D(C+220+P.Y*K,Y-P.X*K);
        };
        int32 Options=0,Number=0;
        for(int I=0;I<F.SkySteps.Routes.Num();++I)
        {
            const auto* R=Flight(F,I);
            if(!R)continue;
            ++Options;
            if(R==Selected)Number=Options;
            if(Mode==EFocus::Off)continue;
            const auto Low=At(R->Launch());
            const auto High=At(R->At(R->Steps-1));
            const auto D=(High-Low).GetSafeNormal();
            const FVector2D Side(-D.Y,D.X);
            const auto Hue=Skystep::FTrail::Color(R->Prize)*(Selected&&Selected!=R?.42f:1.f);
            // Pairs of sawteeth read as jumps even in monochrome.
            for(int Pass=0;Pass<2;++Pass)
            {
                const auto Tone=Pass?Hue:Ink;
                const double W=Pass?2.4:5.5;
                if(R==Selected)Line(Low,High,Pass?2:4,Pass?Paper:Ink);
                for(int J=0;J<2;++J)for(int S:{-1,1})
                {
                    const auto Peak=High-D*(J*6.);
                    Line(Peak-D*4.+Side*(5.*S),Peak,W,Tone);
                }
                if(R==Selected)Line(Low-Side*6.,Low+Side*6.,W,Tone);
            }
        }
        const auto Status=Selected||Post?FString(TEXT("L3 / T   Clear pin")):
            Options?FString::Printf(TEXT("L3 / T   %s > %s"),Focus,Next):FString::Printf(TEXT("L3 / T    Route    %s   >   %s"),Focus,Next);
        Label(Status,C-48,Y-301,Options?15:16,Glow,false);
        if(Options)
        {
            const FString Pin=Selected?FString::Printf(TEXT("R3 / N   %d/%d   %s"),Number,Options,Cargo(Selected)):
                FString::Printf(TEXT("R3 / N   Jumps   %d"),Options);
            Label(Pin,C+228,Y-301,15,RouteInk,true);
        }
        if(Path.Legs.Num()<2||Goal==EGoal::None)return;
        const int32 Meters=FMath::CeilToInt32(Path.Length/100.);
        const FString Info=Selected?FString::Printf(TEXT("%d steps  %s  %dm"),Selected->Steps,Selected->Bridge?TEXT("DECK"):TEXT(""),Meters):
            FString::Printf(TEXT("%s    %dm"),GuideName(),Meters);
        Label(Info,C+(Options?411:385),Y-301,Options?15:16,Paper,true);
        // All pins are painted by the original map after the path.
        if(Two(F))for(int Pass=0;Pass<2;++Pass)
        for(int I=1;I<Other.Legs.Num();++I)
        {
            auto Start=Other.Legs[I-1],End=Other.Legs[I];
            if(!F.Sluice.Segment(F,Start,End))continue;
            const auto A=At(Start),B=At(End);
            Line(A,B,Pass?1.6f:3.5f,Pass?Paper:Ink);
        }
        for(int Pass=0;Pass<2;++Pass)
        for(int I=1;I<Path.Legs.Num();++I)
        {
            auto Start=Path.Legs[I-1],End=Path.Legs[I];
            if(!F.Sluice.Segment(F,Start,End))continue;
            const auto A=At(Start),B=At(End);
            if(!Pass){Line(A,B,5.1f,Ink);continue;}
            const auto D=B-A;
            const int N=FMath::Clamp(FMath::RoundToInt32(D.Size()/14.),1,48);
            for(int K=0;K<N;++K)
                Line(A+D*(double(K)/N),A+D*((K+(K+1==N?1.:.76))/N),2.45f,RouteInk);
            if(I>1)HUD.DrawRect(Paper,(A.X-2)*U,(A.Y-2)*U,4*U,4*U);
        }
        return;
    }
    if(!Visible(F))return;
    const auto Turn=Path.Legs[1]-F.GetActorLocation();
    const double Angle=FMath::DegreesToRadians(Turn.Rotation().Yaw-F.GetControlRotation().Yaw);
    const FVector2D D(FMath::Sin(Angle),-FMath::Cos(Angle)),R(-D.Y,D.X);
    const FVector2D Hub(C-51,Y+118);
    HUD.DrawRect(Ink,(C-69)*U,(Y+102)*U,138*U,32*U);
    Line(Hub-D*9.,Hub+D*9.,3.3f,Paper);
    for(int I:{-1,1})Line(Hub+D*9.,Hub+R*(7.*I),3.7f,RouteInk);
    const int Metres=FMath::Max(1,FMath::CeilToInt32(Turn.Size2D()*.01));
    const double Rise=Path.Legs[1].Z-(F.GetActorLocation().Z-98.);
    const auto* Verb=F.Sluice.District>=0&&Rise>115.?TEXT("RAMP UP"):F.Sluice.District>=0&&Rise< -115.?TEXT("RAMP DOWN"):GuideName();
    Label(Selected?Cargo(Selected):Verb,C+15,Y+102,13,Selected?RouteInk:Paper,true);
    Label(FString::Printf(TEXT("%s in %dm"),(Selected||Post)&&Path.Legs.Num()==2?TEXT("Arrive"):TEXT("Turn"),Metres),C+15,Y+117,14,Paper,true);
}
