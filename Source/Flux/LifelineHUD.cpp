#include "LifelinePrivate.h"
#include "LifelineChart.h"
#include "Field.h"
#include "FieldContacts.h"
#include "Hero.h"
#include "CrewPanel.h"
#include "Engine/Texture2D.h"
#include "Type.h"
#include "Highcourt.h"
#include "Campaign.h"
#include "PetBond.h"
#include "LifelineDeck.h"
#include "Engine/Canvas.h"

namespace LifelineOps
{
struct FRouteCue
{
    const TCHAR* Word;
    bool Hostile,Skiff;
};
static FRouteCue RouteCue(const FRun& R,const FVector& Goal)
{
    const bool Skiff=R.Guiding()&&FVector::DistSquared2D(Goal,R.Tender.Feet)<64.*64.;
    if(R.InDetour())return {TEXT("PRISM"),false,Skiff};
    if(R.Hunting)return {TEXT("COURIER"),true,Skiff};
    if(R.Ward.IsValid())return {TEXT("WARDEN"),true,Skiff};
    if(R.Tender.Paused||R.Tender.Patrol.IsValid())return {TEXT("GUARD"),true,Skiff};
    if(Skiff)return {TEXT("TENDER"),false,true};
    if(R.Manifest.Stage==EStage::Lift)return {TEXT("LIFT"),false,false};
    if(R.Tender.Leg.Moving())return {R.Tender.Leg.Supply?TEXT("DEPOT"):TEXT("CREW"),false,false};
    return {TEXT("JOB"),false,false};
}
const TCHAR* JobName(EJob Job)
{
    switch(Job)
    {
    case EJob::Beacon:return TEXT("Raise the signal");
    case EJob::Courier:return TEXT("Recover the cell");
    case EJob::Hunt:return TEXT("Trace the courier");
    default:return TEXT("Read the antenna");
    }
}
FString FRun::Task()const
{
    if(Recovery>0)return TEXT("Operator down");
    if(InDetour())return TEXT("Steal the prism");
    if(Guiding())return Tender.Task(*this);
    if(Manifest.Stage==EStage::Warden)return TEXT("Defeat the Warden");
    if(Manifest.Stage==EStage::Lift)
        return !Aboard?TEXT("Reach the windlift"):Contested?TEXT("Clear the ring"):TEXT("Hold the windlift");
    if(Hunting)return TEXT("Stop the courier");
    if(Carrying)return TEXT("Deliver the cell");
    return JobName(Job());
}
FString FRun::Hint()const
{
    if(Recovery>0)return TEXT("Waiting for a squadmate");
    if(InDetour()||BonusTime>0)return TEXT("Stay 2.3 s for +3    /    Leave to skip");
    if(Guiding())return Tender.Hint(*this);
    if(Manifest.Stage==EStage::Warden)
    {
        const int32 ActiveLinks=Patrol.Active();
        if(ActiveLinks>0)return FString::Printf(TEXT("%d %s    /    Mark a guard to cut"),ActiveLinks,
            ActiveLinks==1?TEXT("shield link"):TEXT("shield links"));
        return Patrol.Spawned>0?TEXT("Links open    /    Hit the Warden"):TEXT("Tap LT + View or Y key to mark");
    }
    if(Manifest.Stage==EStage::Lift)
    {
        if(!Aboard)return TEXT("Enter the green ring together");
        const int32 Left=FMath::Max(0,FMath::CeilToInt(Route.Hold-Manifest.Hold));
        if(!Contested&&(Patrol.Raiders[0].Source.IsValid()||Patrol.Raiders[1].Source.IsValid()))
            return FString::Printf(TEXT("Ping a rusher    /    %d s left"),Left);
        return Contested?FString::Printf(TEXT("Contested    /    %d s paused"),Left):
            FString::Printf(TEXT("Stay inside    /    %d s left"),Left);
    }
    switch(Job())
    {
    case EJob::Beacon:return TEXT("Hold the ring with your squad");
    case EJob::Courier:return Carrying?TEXT("Walk up to the brass socket"):TEXT("Walk up to collect the cell");
    case EJob::Hunt:return Hunting?TEXT("Defeat the marked courier"):TEXT("Approach the three-prong tracker");
    default:return TEXT("Aim at dish with LT or RMB within 22 m");
    }
}

namespace Display
{
using Color=FLinearColor;
static const Color Ink(.004f,.012f,.023f,.92f),Deep(.014f,.041f,.059f,.96f),Rule(.077f,.16f,.202f),
    Chalk(.95f,.98f,1),Muted(.55f,.73f,.79f),Green(.19f,.96f,.71f),Blue(.29f,.75f,1),
    Amber(1,.63f,.19f),Red(1,.26f,.13f),Violet(.79f,.57f,1);
struct FBrush
{
    AFluxHUD& H;
    UCanvas& C;
    float S,W,T,X,Y;
    FBrush(AFluxHUD& DisplayHUD,UCanvas& Canvas):H(DisplayHUD),C(Canvas)
    {
        S=FMath::Max(.01f,FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f));
        W=Canvas.SizeX/S;T=Canvas.SizeY/S;X=W*.5f;Y=T*.5f;
    }
    void Rect(float L,float Top,float Width,float Height,Color Tone)const
    {
        if(Width>0&&Height>0)H.DrawRect(Tone,L*S,Top*S,Width*S,Height*S);
    }
    void Line(float X0,float Y0,float X1,float Y1,Color Tone,float Weight=1.f)const
    {
        H.DrawLine(X0*S,Y0*S,X1*S,Y1*S,Tone,Weight*S);
    }
    void Text(const FString& Word,float Left,float Top,float Size,Color Tone,float Limit=600,bool Center=false)const
    {
        const float Fit=FMath::Min(Size,Size*Limit/FMath::Max(1.f,FluxTextWidth(Word,Size)));
        FluxText(&C,Word,Left*S,(Top+(Size-Fit)*.5f)*S,Fit*S,Tone,Center);
    }
    void Center(const FString& Word,float Left,float Top,float Size,Color Tone,float Limit=600)const
    {
        Text(Word,Left,Top,Size,Tone,Limit,true);
    }
    void Bar(float L,float Top,float Span,float Part,Color Tone,float Depth=4.f)const
    {
        Rect(L,Top,Span,Depth,Rule);Rect(L,Top,Span*FMath::Clamp(Part,0.f,1.f),Depth,Tone);
    }
    void Kite(float L,float Top,float Radius,Color Tone)const
    {
        for(int32 Side:{-1,1})
        {
            Line(L,Top-Radius,L+Side*Radius,Top,Tone,2.f);
            Line(L,Top+Radius,L+Side*Radius,Top,Tone,2.f);
        }
    }
};
static FString Timer(float Seconds)
{
    const int32 Amount=FMath::Max(0,FMath::CeilToInt(Seconds));
    return FString::Printf(TEXT("%d:%02d"),Amount/60,Amount%60);
}
static const TCHAR* Stance(EOrder Order)
{
    return Order==EOrder::Post?TEXT("POSTED"):Order==EOrder::Cover?TEXT("GUARD"):
        Order==EOrder::Focus?TEXT("FOCUS"):TEXT("RALLY");
}
static const TCHAR* Award(int32 Row)
{
    static const TCHAR* const Ledger[]={
        TEXT("Medic pulse every 11 s"),TEXT("Radio recharge 5 s faster"),
        TEXT("Close guard absorbs 31% of squad damage"),TEXT("Revive speed +25%"),
        TEXT("Scout marks last 8 s"),TEXT("Field kit range +5 m"),
        TEXT("Relay bonus +32% per nearby squadmate"),TEXT("Squad reloads in 1.19 s"),
        TEXT("Sky lance radius +1.4 m"),TEXT("Breacher reach +2.65 m"),
        TEXT("10 extra seconds to revive a squadmate"),TEXT("One extra operator rescue per stage")
    };
    static_assert(UE_ARRAY_COUNT(Ledger)==Road::Fronts);
    return Ledger[Row];
}
static const TCHAR* GuestName(int32 Code)
{
    static const TCHAR* const Roster[]={
        TEXT("Loom"),TEXT("Kilnback"),TEXT("Haven"),TEXT("Zenith"),
        TEXT("Tollhorn"),TEXT("Waxwing"),TEXT("Caskguard"),
        TEXT("Riftclaw"),TEXT("Quillwright"),TEXT("Veilmoth"),TEXT("Gongkeeper"),
        TEXT("Dart"),TEXT("Skitter"),TEXT("Kite"),TEXT("Crawler"),TEXT("Roller"),
        TEXT("Slipfin"),TEXT("Embermoth"),TEXT("Rimehorn"),TEXT("Forkfin")
    };
    static_assert(UE_ARRAY_COUNT(Roster)==Road::Guests);
    for(int I=0;I<Road::Guests;++I)if(Code==Road::GuestsById[I])return Roster[I];
    return FluxRun::Name(Code);
}
static const TCHAR* Condition(int32 Stage)
{
    static const TCHAR* const Words[]={
        TEXT("Patrol"),TEXT("Ambush"),TEXT("Reinforced"),TEXT("Airlift"),TEXT("Convoy"),
        TEXT("Static"),TEXT("Crossfire"),TEXT("Relief"),TEXT("Overrun"),TEXT("Last stand")
    };
    return Words[int(Road::Rule(Stage))];
}
static void Book(const FBrush& B,const FRun& R,const AField& F)
{
    static const TCHAR* const FrontNames[]={
        TEXT("Bell Quay"),TEXT("Tern Line"),TEXT("Iron Orchard"),TEXT("Paper Moon"),
        TEXT("The Hospice"),TEXT("Kite Season"),TEXT("Brine Run"),TEXT("Salt Caravan"),
        TEXT("The Four Trades"),TEXT("Storm Nursery"),TEXT("Red Anchorage"),TEXT("The Last Harbour")
    };
    static const TCHAR* const Tactics[]={
        TEXT("Mixed patrols. Pick off the lead specialist first."),
        TEXT("Fast waves with close guards. Stay out of corners."),
        TEXT("Armoured troops take less body damage. Aim high."),
        TEXT("Extra fliers. Mark airborne targets for the scout."),
        TEXT("A specialist every four seats. Focus one at a time."),
        TEXT("Radio charge takes 9 s longer. Jobs grant a charge."),
        TEXT("Faster enemy attacks. Break sight to regroup."),
        TEXT("Menders reinforce patrols. Cut the healing line."),
        TEXT("Fast attackers and shorter gaps. Guard the lift."),
        TEXT("Commander escort. An extra elite roll on extraction.")
    };
    const int32 S=R.Preview,Front=Road::Front(S),Now=Road::Stage(R.Wave);
    const auto& Cell=Road::Group(S);
    const float X=B.X,Y=B.Y,L=X-530,Pane=X+59;
    const int32 Kind=Road::Coast(Road::Draw(uint32(F.Seed),Road::Cycle(R.Wave)*Road::Stages+S).Area);
    const TCHAR* Water=Kind==1?TEXT("BEACH"):Kind==2?TEXT("OCEAN"):Kind==3?TEXT("CHANNELS"):TEXT("DISTRICT");
    B.Text(FString::Printf(TEXT("CAMPAIGN %d    /    %d OF 120 CLEARED"),1+Road::Cycle(R.Wave),Now-1),L,Y-280,20,Green,505);
    B.Bar(L,Y-246,512,(Now-1)/120.f,Green,4);
    for(int32 Row=0;Row<Road::Fronts;++Row)
    {
        const float Top=Y-219+Row*36.f;
        B.Text(FString::Printf(TEXT("%02d"),Row+1),L,Top+5,15,Row==Front?Green:Muted);
        for(int32 Col=0;Col<Road::Length;++Col)
        {
            const int32 Id=1+Row*Road::Length+Col;
            const float Left=L+36+48*Col;
            const bool Open=Id<Now,Active=Id==Now,Focus=Id==S;
            const auto Tone=Active?Amber:Open?Green:Muted;
            B.Rect(Left,Top,43,30,Focus?Chalk:Open?Rule:Deep);
            B.Center(FString::Printf(TEXT("%03d"),Id),Left+21,Top+5,16,Focus?Ink:Tone,38);
            if(Road::Seaward(Id))B.Rect(Left+5,Top+26,33,2,Blue);
            if(Active)B.Rect(Left,Top,43,3,Amber);
        }
    }
    B.Text(TEXT("Blue marks water    /    Gold marks your current stage"),L,Y+225,16,Muted,519);
    B.Text(TEXT("D-pad or arrows browse    /    A or Enter finds current"),L,Y+254,16,Green,519);
    B.Text(FString::Printf(TEXT("STAGE %03d    /    %s    /    %s"),S,Water,
        S<Now?TEXT("CLEARED"):S==Now?TEXT("CURRENT"):TEXT("AHEAD")),Pane,Y-278,17,Blue,464);
    B.Text(FrontNames[Front],Pane,Y-239,29,Chalk,463);
    B.Text(Condition(S),Pane,Y-193,21,Amber,455);
    B.Text(Tactics[int(Road::Rule(S))],Pane,Y-165,17,Chalk,455);
    B.Rect(Pane,Y-126,459,1,Rule);
    B.Text(TEXT("REGULARS"),Pane,Y-108,15,Muted);
    for(int32 I=0;I<2;++I)
        B.Text(FString::Printf(TEXT("%s   /   %s   /   %s"),FluxRun::Name(Cell.Regular[I*3]),
            FluxRun::Name(Cell.Regular[I*3+1]),FluxRun::Name(Cell.Regular[I*3+2])),Pane,Y-81+I*24,17,Chalk,458);
    B.Text(TEXT("SPECIALISTS    /    IN PATROL ORDER"),Pane,Y-18,15,Muted);
    for(int32 I=0;I<2;++I)
        B.Text(FString::Printf(TEXT("%s   /   %s"),GuestName(Road::Lead(S,I*2)),
            GuestName(Road::Lead(S,I*2+1))),Pane,Y+8+I*24,17,Chalk,458);
    B.Rect(Pane,Y+67,459,1,Rule);
    B.Text(FString::Printf(TEXT("Stage %03d   /   Warden family   /   %s"),(Front+1)*10,FluxRun::Name(Cell.Warden)),Pane,Y+86,18,Violet,456);
    B.Text(Front<Road::Veteran(R.Wave)?TEXT("SQUAD UPGRADE EARNED"):TEXT("CHAPTER UPGRADE"),Pane,Y+125,15,Green);
    B.Text(Award(Front),Pane,Y+150,18,Chalk,453);
    const int32 Length=RescueRoute::Stops(R.Wave-Road::Stage(R.Wave)+S);
    B.Text(FString::Printf(TEXT("Escort    /    %d %s    /    Depot choice at every stop"),
        Length,Length==1?TEXT("stop"):TEXT("stops")),Pane,Y+181,16,Blue,455);
    if(Road::Risk(S)>0)
        B.Text(FString::Printf(TEXT("This stage    /    +%d freight for extraction"),Road::Risk(S)),Pane,Y+206,16,Amber,455);
    B.Text(TEXT("LB, RB, B or Tab    /    Back to operations"),Pane,Y+254,16,Green,457);
}
static void Circle(const FBrush& B,float X,float Y,float Radius,Color Tone)
{
    static constexpr float RingPoints[][2]={
        {0,-1},{.5f,-.866f},{.866f,-.5f},{1,0},{.866f,.5f},{.5f,.866f},{0,1},
        {-.5f,.866f},{-.866f,.5f},{-1,0},{-.866f,-.5f},{-.5f,-.866f},{0,-1}};
    for(int K=0;K<12;++K)
        B.Line(X+Radius*RingPoints[K][0],Y+Radius*RingPoints[K][1],
               X+Radius*RingPoints[K+1][0],Y+Radius*RingPoints[K+1][1],Tone,1.6f);
}
static void Arrow(const FBrush& B,FVector2D At,FVector2D Heading,float Size)
{
    const FVector2D Side(-Heading.Y,Heading.X);
    const auto Tip=At+Heading*Size,Back=At-Heading*(Size*.66);
    for(int Pass=0;Pass<2;++Pass)
    {
        const auto Tone=Pass?Chalk:Ink;
        const float Weight=Pass?2.f:4.6f;
        for(int Sign:{-1,1})
        {
            const auto Wingtip=Back+Side*(Size*.65*Sign);
            B.Line(Tip.X,Tip.Y,Wingtip.X,Wingtip.Y,Tone,Weight);
            B.Line(Wingtip.X,Wingtip.Y,At.X,At.Y,Tone,Weight);
        }
        B.Line(Tip.X,Tip.Y,At.X,At.Y,Tone,Weight);
    }
}
static void Badge(const FBrush& B,float X,float Y,int32 Role,Color Tone,float Radius=11.f,
                  bool Fallen=false,bool Assigned=false)
{
    if(Role<0)
    {
        B.Kite(X,Y-6,6,Tone);B.Kite(X-8,Y+5,5,Tone);B.Kite(X+8,Y+5,5,Tone);return;
    }
    const float R=Radius,Stroke=FMath::Max(1.7f,R*.253f);
    // These shapes also appear on the rotating scope. They must remain
    // distinguishable in grayscale and independent of a player's hero.
    if(Role==0)
    {
        const float T=FMath::Max(1.45f,R*.283f);
        B.Rect(X-T,Y-R,T*2,2*R,Tone);B.Rect(X-R,Y-T,2*R,T*2,Tone);
    }
    else if(Role==1)
    {
        B.Line(X-R,Y-R*.82f,X+R,Y-R*.82f,Tone,Stroke);
        for(int S:{-1,1})
        {
            B.Line(X+R*S,Y-R*.82f,X+S*R*.82f,Y+R*.3f,Tone,Stroke);
            B.Line(X+S*R*.82f,Y+R*.3f,X,Y+R,Tone,Stroke);
        }
    }
    else
    {
        B.Line(X-R,Y+R*.77f,X+R,Y+R*.77f,Tone,Stroke);
        for(int S:{-1,1})B.Line(X,Y-R,X+S*R,Y+R*.77f,Tone,Stroke);
    }
    if(Fallen)Circle(B,X,Y,R+3.3f,Chalk);
    else if(Assigned)B.Rect(X-1.5f,Y-R-4.5f,3,3,Tone);
}
static FString FieldReport(const FRun& R,const FMember& A)
{
    switch(A.Signal)
    {
    case EOperatorSignal::Heal:
        return A.Healed>=0&&A.Healed<Wing?FString(TEXT("HEAL "))+Crew::Name(R.Team[A.Healed].Hero):
            FString(TEXT("HEAL YOU"));
    case EOperatorSignal::Stun:return TEXT("STUN HIT");
    case EOperatorSignal::Disrupt:return TEXT("JAM HIT");
    case EOperatorSignal::Expose:return TEXT("ARMOR OFF");
    case EOperatorSignal::Mark:return TEXT("MARK SET");
    default:return FString();
    }
}
static FString RescueLead(const AField& F,const FMember& A,bool Treating)
{
    if(Treating)return TEXT("STAY CLOSE");
    const auto Gap=A.Feet-Floor(F);
    const auto Yaw=F.GetControlRotation().Yaw;
    const auto Heading=AidBearing(Gap|FRotator(0,Yaw,0).Vector(),Gap|FRotator(0,Yaw+90.,0).Vector());
    using D=ERescueBearing;
    if(Heading==D::Here)return TEXT("HERE");
    const TCHAR* Side=Heading==D::Right?TEXT("RIGHT"):Heading==D::Left?TEXT("LEFT"):
        Heading==D::Behind?TEXT("BEHIND"):TEXT("AHEAD");
    return FString::Printf(TEXT("%dm %s"),int32(FMath::CeilToInt(Gap.Size2D()*.01)),Side);
}
static FString Duty(const FRun& R,int32 I)
{
    if(I>=0)
    {
        const auto& Peer=R.Team[I];
        if(Peer.Down())return FString::Printf(TEXT("Down    /    %d s left"),FMath::CeilToInt(Peer.Bleed));
        if(!Peer.Up())return TEXT("Out of action");
        if(Peer.Supporting)
        {
            const int32 Patient=R.Rescue.To[I];
            if(Patient>=0&&Patient<Wing)
                return FString::Printf(TEXT("Helping %s"),Crew::Name(R.Team[Patient].Hero));
            return Patient==Wing?TEXT("Helping you"):TEXT("Returning to duty");
        }
    }
    const float Left=I>=0&&R.Team[I].Personal.Active()?R.Team[I].Personal.Left:R.OrderTime;
    return Left>0?FString::Printf(TEXT("%s    /    %d s"),Stance(R.OrderAt(I)),FMath::CeilToInt(Left)):
        FString(Stance(R.OrderAt(I)));
}
static void Recipients(const FBrush& B,const FRun& R,const AField& F)
{
    const float L=B.X-527.f,Y=B.Y;
    const bool Support=Cost(R.Selection)>0;
    B.Rect(L,Y-213,260,428,Ink);
    B.Text(Support?TEXT("SQUAD"):TEXT("SEND TO"),L+15,Y-199,19,Chalk);
    B.Text(Support?TEXT("Everyone"):R.OnPad?TEXT("RB cycles crew"):TEXT("Up / down arrows"),L+116,Y-197,16,Muted,131);
    for(int32 I=-1;I<Wing;++I)
    {
        const float Row=Y-163+(I+1)*74;
        const bool All=I<0,Seen=I==RecipientFor(R.Selection,R.Recipient),Lost=!All&&!R.Team[I].Up();
        const auto Accent=Lost?Red:All?Green:Tint(I);
        const auto Hue=Seen?Ink:Accent;
        B.Rect(L+10,Row,240,66,Seen?Accent:Deep);
        B.Rect(L+10,Row,3,66,Accent);
        Badge(B,L+38,Row+32,I,Hue,11.f,!All&&R.Team[I].Down(),
            !All&&!Lost&&R.Team[I].Personal.Active());
        B.Text(All?TEXT("EVERYONE"):Crew::Name(R.Team[I].Hero),L+67,Row+9,19,Seen?Ink:Chalk,97);
        const FString Role=All?FString::Printf(TEXT("%d / 3 UP"),R.Upright()):FString(I==1?TEXT("BREACHER"):Specialty(I));
        B.Text(Role,L+166,Row+11,15,Hue,75);
        B.Text(Duty(R,I),L+67,Row+32,15,Seen?Ink:Lost?Red:Muted,173);
        if(!All&&!Lost)
        {
            const auto& A=R.Team[I];
            B.Bar(L+67,Row+53,168,A.HP/A.Max,Hue,3);
        }
    }
    if(R.PairedCalls()&&Support)
    {
        const bool Kit=R.Selection==ECall::Shelters;
        const auto& Peer=R.Team[Kit?0:2];
        const bool Prepared=Paired::Ordered(Peer.Up(),Peer.Personal.Action,Peer.Personal.Left,
            Kit?EOrder::Cover:EOrder::Focus);
        using Advice=Paired::EAdvice;
        const int32 Patient=Kit&&Prepared?R.KitPatient(F):INDEX_NONE;
        Advice Status=Advice::Order;
        if(Kit)
        {
            const bool Fallen=R.Team[1].Down()||R.Team[2].Down();
            const bool Needs=(R.Team[1].Down()&&!R.Team[1].Patched)||(R.Team[2].Down()&&!R.Team[2].Patched);
            Status=Paired::KitAdvice(Peer.Up(),Prepared,Fallen,Needs,Patient>=0);
        }
        else
        {
            int32 Enemy=INDEX_NONE;
            const auto Spot=Prepared&&!Peer.Supporting?RadioPoint(F,Enemy):FVector::ZeroVector;
            const bool Matched=F.Bots.IsValidIndex(Enemy)&&Peer.Personal.Target.IsValid()&&
                Peer.Personal.Target.Get()==F.Bots[Enemy].Actor;
            const bool Tracking=Matched&&R.ScoutReady(F,Enemy);
            Status=Paired::StrikeAdvice(Peer.Up(),Peer.Supporting,Prepared,Matched,Tracking,
                Tracking&&R.BreachReady(F,Enemy,Spot));
        }
        const bool CanPay=R.Manifest.OrderCharge>=Cost(R.Selection)&&(Kit?R.SupportCD:R.StrikeCD)<=0;
        const bool Ready=CanPay&&(Status==Advice::Triage||Status==Advice::Guide||Status==Advice::Disrupt);
        FString Headline=Kit?TEXT("Medic + Field Kit"):TEXT("Scout + Sky Lances");
        const TCHAR* Tip=Kit?TEXT("Order medic to Close Guard."):TEXT("Give the scout a direct Ping.");
        const TCHAR* Detail=Kit?TEXT("Use kit near a fallen ally."):TEXT("Call lances on that target.");
        switch(Status)
        {
        case Advice::Missing:
            Tip=Kit?TEXT("Medic unavailable."):TEXT("Scout unavailable.");
            Detail=Kit?TEXT("Kit still heals and reloads."):TEXT("Strikes stay where you aim.");
            break;
        case Advice::Busy:
            Tip=TEXT("Scout on rescue duty.");
            Detail=TEXT("Strikes stay where you aim.");
            break;
        case Advice::Patched:
            Tip=TEXT("First aid already given.");
            Detail=TEXT("Stand close to finish a revive.");
            break;
        case Advice::Nobody:
            Tip=TEXT("No teammate is down.");
            Detail=TEXT("Kit still heals and reloads.");
            break;
        case Advice::Range:
            Tip=TEXT("Keep both allies near you.");
            Detail=TEXT("Medic needs a clear view.");
            break;
        case Advice::Triage:
            if(Ready)Headline=FString::Printf(TEXT("Triage    /    %s"),Crew::Name(R.Team[Patient].Hero));
            Tip=TEXT("+6 s and at least 50% aid.");
            Detail=TEXT("Stand close to finish reviving.");
            break;
        case Advice::Retarget:
            Tip=TEXT("Aim at the scout's target.");
            Detail=TEXT("Other strikes stay fixed.");
            break;
        case Advice::Sight:
            Tip=TEXT("Scout needs range and sight.");
            Detail=TEXT("Strikes stay where you aim.");
            break;
        case Advice::Guide:
        case Advice::Disrupt:
            if(Ready)Headline=TEXT("Guidance ready");
            Tip=TEXT("Tracks up to 4.5 m.");
            Detail=Status==Advice::Disrupt?TEXT("Breacher can disrupt too."):TEXT("Aim locks on first impact.");
            break;
        case Advice::Order:break;
        }
        B.Text(Headline,L+16,Y+146,17,Ready?Green:Chalk,228);
        B.Text(Tip,L+16,Y+170,15,Muted,228);
        B.Text(Detail,L+16,Y+191,14,Blue,228);
        return;
    }
    B.Text(Support?TEXT("Shared radio charges"):TEXT("Revives take priority."),L+16,Y+146,17,Chalk,230);
    B.Text(Support?(R.Selection==ECall::Barrage?TEXT("Strikes land where you aim."):TEXT("Heals teammates in reach.")):
        TEXT("Team orders replace solo orders."),
        L+16,Y+172,15,Muted,228);
    if(!Support&&R.OnPad)B.Text(TEXT("D-pad up / down also selects."),L+16,Y+192,14,Blue,228);
}
static void Wheel(const FBrush& B,const FRun& R,const AField& F)
{
    const TCHAR* Names[]={TEXT("PING"),TEXT("HOLD"),TEXT("FIELD KIT"),TEXT("RALLY"),TEXT("SKY LANCES"),TEXT("CLOSE GUARD")};
    const TCHAR* Details[]={TEXT("Mark a target or send the squad to your aim point"),
        TEXT("Hold the aimed position for 25 seconds"),TEXT("Heal nearby allies, reload, and shield yourself"),
        TEXT("Regroup around you and cancel the last order"),TEXT("Call three strikes at the aim point"),
        TEXT("Draw fire and guard nearby allies for 21 seconds")};
    const int32 Current=int32(R.Selection);
    const bool Split=IndividualOrders();
    const float X=B.X+(Split?153.f:0.f),Y=B.Y;
    const int32 To=RecipientFor(R.Selection,R.Recipient);
    const bool Lost=To>=0&&!R.Team[To].Up();
    B.Rect(0,0,B.W,B.T,Color(.002f,.008f,.019f,.77f));
    if(Split)Recipients(B,R,F);
    B.Center(TEXT("SQUAD RADIO"),B.X,Y-305,31,Chalk);
    const float Remaining=Recharge(R.Wave,R.Manifest.OrderCharge,R.Radio);
    B.Center(Remaining>0?FString::Printf(TEXT("%d / 3 CHARGES    /    +1 PER JOB OR IN %d s"),
        R.Manifest.OrderCharge,FMath::CeilToInt(Remaining)):FString(TEXT("3 / 3 CHARGES    /    FULL")),B.X,Y-260,16,Green);
    for(int32 I=0;I<CallCount;++I)
    {
        const double A=I*UE_DOUBLE_PI/3.;
        const float DX=float(FMath::Sin(A)),DY=float(-FMath::Cos(A));
        const float CX=X+310*DX,CY=Y+181*DY;
        const int32 CostNow=Cost(ECall(I));
        const float Time=I==int32(ECall::Barrage)?R.StrikeCD:I==int32(ECall::Shelters)?R.SupportCD:0;
        const bool Blocked=Time>0||CostNow>R.Manifest.OrderCharge;
        const bool Selected=Current==I;
        const auto Tone=Blocked?Red:CostNow?Amber:Green;
        B.Line(X+DX*71,Y+DY*51,CX,CY,Selected?Tone:Rule,Selected?3.f:1.f);
        B.Rect(CX-94,CY-33,188,66,Selected?Tone:Ink);
        B.Rect(CX-94,CY-33,188,3,Tone);
        B.Center(FString::Printf(TEXT("%d   %s"),I+1,Names[I]),CX,CY-21,20,Selected?Ink:Chalk,174);
        const FString State=Time>0?FString::Printf(TEXT("%.1f s    /    %d %s"),Time,CostNow,CostNow==1?TEXT("charge"):TEXT("charges")):CostNow>R.Manifest.OrderCharge?
            FString::Printf(TEXT("Need %d more"),CostNow-R.Manifest.OrderCharge):CostNow?
            (CostNow==1?FString(TEXT("1 charge")):FString(TEXT("2 charges"))):
            R.Recipient>=0?FString(Crew::Name(R.Team[R.Recipient].Hero)):FString(TEXT("Squad order"));
        B.Center(State,CX,CY+4,15,Selected?Ink:Tone,174);
    }
    B.Rect(X-116,Y-44,232,88,Deep);
    B.Center(Names[Current],X,Y-27,23,Chalk,213);
    if(Split)
    {
        const TCHAR* TargetName=Lost?TEXT("UNAVAILABLE"):To>=0?Crew::Name(R.Team[To].Hero):
            Cost(R.Selection)?TEXT("TEAM SUPPORT"):TEXT("EVERYONE");
        B.Center(TargetName,X,Y+3,17,Lost?Red:To>=0?Tint(To):Green,207);
    }
    else B.Center(FString(TEXT("Now    "))+Duty(R,-1),X,Y+3,16,Green,207);
    const TCHAR* Advice=Lost?TEXT("Choose a standing teammate to give this order"):
        R.PairedCalls()&&To==0&&R.Selection==ECall::Cover?TEXT("Guard for 21 s. Follow with Field Kit near a fallen ally for first aid."):
        R.PairedCalls()&&To==2&&R.Selection==ECall::Mark?TEXT("Ping one enemy. Call Sky Lances on it for scout guidance."):
        To>=0&&R.Selection==ECall::Mark?TEXT("Focus one enemy or move to the point in your sights"):
        To>=0&&R.Selection==ECall::Rally?TEXT("Rejoin you while the others continue their orders"):
        To>=0&&R.Selection==ECall::Cover?TEXT("Guard you and draw enemy fire for 21 seconds"):Details[Current];
    B.Center(Advice,B.X,Y+243,20,Lost?Red:Chalk,820);
    B.Center(R.OnPad?(R.Engaged?TEXT("Center right stick to steer or use D-pad left / right    /    A sends    /    B cancels"):
        TEXT("Right stick or D-pad left / right    /    Release View or press A    /    B cancels")):
        TEXT("Mouse or 1-6    /    Release Y to issue    /    Esc cancels"),B.X,Y+284,17,R.OnPad&&R.Engaged?Amber:Muted,810);
}
static const FMember* Contributor(const FRun& R)
{
    const FMember* Best=&R.Team[0];
    auto Value=[](const FMember& A){return A.Rescues*20+A.Kills*3+A.Skills;};
    for(const auto& A:R.Team)if(Value(A)>Value(*Best))Best=&A;
    return Value(*Best)>0?Best:nullptr;
}
static FString RankPrize(int32 Rank)
{
    const TCHAR* Prizes[]={TEXT(""),TEXT("Start with a full radio"),TEXT("Stronger medic pulse"),
        TEXT("Two operator rescues"),TEXT("Support cooldowns 3 s shorter"),TEXT("Stronger sky lances")};
    return FString(Prizes[FMath::Clamp(Rank,0,5)]);
}
static FString FreightReceipt(const FRun& R)
{
    const auto Cargo=Breakdown(R.Wave,R.Route.Pressure,R.Manifest.Side,R.Spared==Wing,R.Tender.Leg.Stores);
    FString Row=FString::Printf(TEXT("Jobs %d     Warden %d"),Cargo.Jobs,Cargo.Warden);
    if(Cargo.Depots)Row+=FString::Printf(TEXT("     Depot %d"),Cargo.Depots);
    if(Cargo.Prism)Row+=FString::Printf(TEXT("     Prism %d"),Cargo.Prism);
    if(Cargo.Crew)Row+=FString::Printf(TEXT("     Crew %d"),Cargo.Crew);
    if(Cargo.Risk)Row+=FString::Printf(TEXT("     Risk %d"),Cargo.Risk);
    return Row;
}
static const TCHAR* DebriefTip(EEnd Reason)
{
    if(Reason==EEnd::Clock)return TEXT("Take direct rescues and skip the prism when time runs short.");
    if(Reason==EEnd::Fall)return TEXT("Stay on solid ground. A fall puts you beyond rescue range.");
    return TEXT("Save a radio charge for a Field Kit and rally before reloading.");
}
static void Results(const FBrush& B,const FRun& R,const AField& F)
{
    const bool Won=R.Manifest.Reason==EEnd::Lift;
    const auto Tone=Won?Green:Amber;
    const float X=B.X,Y=B.Y;
    B.Rect(0,0,B.W,B.T,Color(.001f,.006f,.014f,.62f));
    B.Rect(X-337,Y-237,674,474,Ink);
    B.Rect(X-337,Y-237,674,4,Tone);
    B.Text(FString::Printf(TEXT("LIFELINE    /    STAGE %03d OF 120"),Road::Stage(R.Wave)),X-307,Y-214,18,Tone,290);
    B.Text(F.District.ToUpper(),X+50,Y-214,17,Muted,250);
    B.Center(Won?TEXT("FREIGHT SECURED"):R.Manifest.Reason==EEnd::Clock?TEXT("LIFT WINDOW CLOSED"):
        R.Manifest.Reason==EEnd::Fall?TEXT("OPERATOR LOST"):TEXT("RECOVERY FAILED"),X,Y-181,36,Chalk,608);
    B.Center(Won?FString::Printf(TEXT("+%d freight     +%d alloy     +%d weapon XP"),R.Reward.Freight,R.Reward.Alloy+10,R.Reward.Mastery):
        FString::Printf(TEXT("%d freight lost    /    Field XP and gear retained"),R.Manifest.Load),X,Y-132,21,Tone,610);
    const FString Return=R.Spared==Wing?FString(TEXT("Everyone home    /    +1 freight included")):
        FString::Printf(TEXT("%d of 3 squadmates made the lift"),R.Spared);
    B.Center(Won?(R.Tender.Leg.Delivered()?FString::Printf(TEXT("%d rescued    /    %s"),R.Tender.Leg.Done,*Return):Return):
        FString(DebriefTip(R.Manifest.Reason)),X,Y-99,17,Chalk,602);
    B.Rect(X-306,Y-65,612,1,Rule);
    // Crew::Picture uses four direct-mapped slots. Show a single standout
    // after combat, so two allies sharing one slot never stream every frame.
    const auto* Best=Contributor(R);
    const float SummaryX=Best?X+37:X;
    const float Span=Best?504:598;
    if(Best)
    {
        B.Rect(X-289,Y-57,72,80,Deep);
        B.Rect(X-292,Y-57,3,80,Tone);
        if(auto* Pic=Crew::Picture(Best->Hero))
            B.H.DrawTexture(Pic,(X-287)*B.S,(Y-56)*B.S,68*B.S,78*B.S,0,0,1,1);
        B.Center(FString::Printf(TEXT("%s    /    Revives  %d     Kills  %d     Skills  %d"),
            Crew::Name(Best->Hero),Best->Rescues,Best->Kills,Best->Skills),SummaryX,Y-55,19,Tone,Span);
    }
    else B.Center(TEXT("SQUAD REPORT"),SummaryX,Y-55,18,Tone,Span);
    B.Center(FString::Printf(TEXT("Kills  %d     By squad  %d     Revives  %d     Calls  %d"),
        F.P->Kills-R.StartKills,R.Assists,R.Saves,R.Support),SummaryX,Y-25,17,Chalk,Span);
    if(FieldPet::Valid(F.Pets.Id))
        B.Center(FString::Printf(TEXT("%s    /    Assists  %d     Spell replies  %d"),
            ANSI_TO_TCHAR(FieldPet::Card(F.Pets.Id).Name),F.Pets.Assists,F.Pets.Answers),SummaryX,Y+1,16,Blue,Span);
    B.Rect(X-306,Y+31,612,1,Rule);
    const int32 Banked=F.P->LifelineFreight,Current=Tier(Banked);
    const FString Ledger=Current>=5?FString::Printf(TEXT("Squad rank 5    /    %d freight banked    /    MAX"),Banked):
        FString::Printf(TEXT("Squad rank %d    /    %d banked    /    %d to next rank"),Current,Banked,Next(Current)-Banked);
    B.Center(Ledger,X,Y+43,17,Chalk,603);
    const int32 Threshold=Current>0?Next(Current-1):0;
    B.Bar(X-241,Y+70,482,Current>=5?1.f:float(Banked-Threshold)/(Next(Current)-Threshold),Green,4);
    const bool NewRank=Won&&Current>R.Rank;
    const FString Prize=NewRank?FString(TEXT("Unlocked    /    "))+RankPrize(Current):
        Current>=5?FString(TEXT("All freight upgrades active")):FString(TEXT("Next    /    "))+RankPrize(Current+1);
    B.Center(Prize,X,Y+82,17,NewRank?Amber:Muted,603);
    const FString Detail=Won?(R.Receipt.IsEmpty()?FString(TEXT("Crew returned to base")):FString(TEXT("Recovered    /    "))+R.Receipt):
        FString(TEXT("Same district    /    New contract on redeployment"));
    B.Center(Detail,X,Y+113,18,Won?Green:Chalk,604);
    if(Won&&Road::Final(R.Wave)&&R.Wave<=Road::Stages)
        B.Center(FString(TEXT("Chapter upgrade    /    "))+Award(Road::Front(R.Wave)),X,Y+145,17,Amber,602);
    else if(Won)B.Center(FreightReceipt(R),X,Y+145,17,Muted,602);
    B.Center(FString::Printf(TEXT("+%d class XP    /    %s R%d    /    Unspent   %d skill   %d echo"),
        R.ClassDelta,*F.P->CallingName(),F.P->ClassRank(),R.SkillBalance,R.EchoBalance),
        X,Y+174,17,Blue,603);
    B.Center(F.SaveFail?TEXT("Save failed    /    Current session only"):
        FString::Printf(TEXT("%s    /    %.1f s"),Won?TEXT("Next district"):TEXT("Redeploying"),FMath::Max(0.f,F.Wait)),
        X,Y+205,18,F.SaveFail?Red:Muted,600);
    B.Bar(X-337,Y+233,674,1.f-F.Wait/5.8f,Tone);
}
static FString RadioTip(const FRun& R,const AField& F)
{
    bool Falling=false;
    for(const auto& Peer:R.Team)Falling|=Peer.Down();
    const int32 Help=R.Rescue.To[Wing];
    const bool Treating=Help>=0&&Help<Wing&&R.Team[Help].Down();
    const bool Linked=!R.InDetour()&&R.Patrol.Active()>0;
    const bool Rush=R.Aboard&&(R.Patrol.Raiders[0].Source.IsValid()||R.Patrol.Raiders[1].Source.IsValid());
    const bool Gather=R.Aboard&&!R.Contested&&R.Upright()>R.Together(F);
    switch(FieldCue(Treating,Falling,Linked,Rush,Gather))
    {
    case EFieldCue::Stay:return TEXT("Reviving    /    Stay until the bar fills");
    case EFieldCue::Aid:return TEXT("Auto-revive    /    Stay within 2 m");
    case EFieldCue::Cut:return TEXT("LT + tap View or Y key    Ping LINK");
    case EFieldCue::Rush:return TEXT("LT + tap View or Y key    Stop RUSH");
    case EFieldCue::Rally:return TEXT("Hold LT + View or Y key    Rally crew");
    default:
        if(R.LanceTip.Soon())return FString::Printf(TEXT("Sky Lances in %d s   /   Aim inside ring"),
            FMath::CeilToInt(R.LanceTip.Delay));
        if(R.LanceTip.Visible())return TEXT("Lances   Hold LT+View   RS down-left / Y+5");
        if(R.Wave==Paired::FirstStage&&R.PairedCalls()&&F.Age>=6.f&&F.Age<22.f)
            return TEXT("Paired calls    /    Hold LT + View or Y");
        if(IndividualOrders()&&R.Wave<=2&&F.Age>=6.f&&F.Age<15.f)
            return TEXT("Hold LT + View    /    RB picks crew");
        return TEXT("LT + View or Y key    Tap ping / Hold orders");
    }
}
static void Beacon(const FBrush& B,const AField& F,FVector At,const FString& Word,Color Tone,bool Primary,
                   int32 Role=INDEX_NONE,bool Fallen=false,bool Assigned=false,float Above=0.f,
                   TConstArrayView<FVector2D> Bars={},bool Caption=false)
{
    const auto Ray=At-F.GetPawnViewLocation();
    const auto Aim=F.GetControlRotation();
    const double Dot=FVector::DotProduct(Aim.Vector(),Ray);
    const FVector Screen=B.H.Project(At);
    float X=float(Screen.X)/B.S,Y=float(Screen.Y)/B.S;
    const bool Off=Dot<1.||Screen.ContainsNaN()||X<90||X>B.W-90||Y<92||Y>B.T-189;
    if(Off)
    {
        if(!Primary)return;
        const double Side=FVector::DotProduct(Ray,FRotator(0,Aim.Yaw+90.,0).Vector());
        X=Side>0?B.W-115.f:115.f;
        Y=B.Y+12;
        B.Line(X,Y-8,X+(Side>0?12:-12),Y,Tone,3);
        B.Line(X,Y+8,X+(Side>0?12:-12),Y,Tone,3);
    }
    Y=BeaconRow(X,Y,B.W,B.T,Off?0.f:Above,Primary);
    if(Y<0.f)return;
    const float Span=Word.IsEmpty()?0.f:FMath::Clamp(FluxTextWidth(Word,15.f)+18.f,54.f,174.f);
    if(!Off&&Role>=0)
    {
        auto Crowded=[&](float Row)
        {
            for(const auto& Point:Bars)if(CoversBar(X-Point.X,Row-Point.Y,Span*.5f))return true;
            return false;
        };
        if(Crowded(Y))
        {
            // Keep the role on its operator. A downed or personally
            // ordered ally gets a second row before yielding to the HUD.
            const float MinY=X<364?278.f:X>B.W-439?307.f:92.f;
            bool Free=false;
            for(float Shift:{-30.f,-59.f,31.f})
            {
                const float Row=Y+Shift;
                if(!(Fallen||Assigned)&&Shift!= -30.f)break;
                if(Row<MinY||Row>B.T-189||(FMath::Abs(X-B.X)<83&&FMath::Abs(Row-B.Y)<64)||Crowded(Row))continue;
                Y=Row;Free=true;break;
            }
            if(!Free)return;
        }
        B.Rect(X-9,Y-9,18,18,Ink);
        Badge(B,X,Y,Role,Tint(Role),5.75f,Fallen,Assigned);
    }
    else if(!Off&&ShowKite(Y,float(Screen.Y)/B.S,Caption))B.Kite(X,Y,Primary?9.f:6.f,Tone);
    if(!Word.IsEmpty())
    {
        B.Rect(X-Span*.5f,Y-34,Span,21,Ink);
        B.Center(Word,X,Y-32,15,Tone,Span-9.f);
    }
}
static FVector EnemyPoint(const FHostile& Target)
{
    const float Height=Target.Maneuver.Standard?257.f:Target.Maneuver.Custom()?FluxLife::RoomHeight(Target)+14.f:237.f;
    return Target.At(Height);
}
static void EnemyTag(const FBrush& B,const AField& F,const FHostile& Target,const TCHAR* Name,Color Tone,bool Main)
{
    const bool Caption=Target.Marked>0||Target.Variant||Target.Burn>0||Target.Guard>0||
        Target.SoakedUntil>F.Age||Target.Maneuver.Standard||Target.Maneuver.ShelteredUntil>F.Age;
    Beacon(B,F,EnemyPoint(Target),Name,Tone,Main,INDEX_NONE,false,false,36.f,{},Caption);
}
}
void FRun::Paint(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
    using namespace Display;
    const FBrush B(HUD,Canvas);
    if(!Manifest.Running()){Results(B,*this,F);return;}
    if(Choosing){Wheel(B,*this,F);return;}
    const bool Low=Manifest.Time<35.f;
    const auto Tone=InDetour()?Violet:Contested?Amber:Green;
    B.Rect(30,28,266,184,Ink);B.Rect(30,28,4,77,Tone);
    B.Text(FString::Printf(TEXT("STAGE %03d/120    /    %d CARGO"),Road::Stage(Wave),Manifest.Load),44,35,15,Tone,180);
    B.Center(Timer(Manifest.Time),258,32,20,Low?Red:Chalk,62);
    const FString Head=Manifest.Working()&&!InDetour()?FString::Printf(TEXT("%d/2    %s"),Manifest.JobIndex()+1,*Task()):Task();
    B.Text(Head,44,56,20,Chalk,239);
    B.Text(Hint(),44,80,15,Muted,242);
    const int32 LeaderId=Ward.IsValid()&&!InDetour()?Find(F,Ward):INDEX_NONE;
    const float Fraction=LeaderId>=0?F.Bots[LeaderId].HP/FMath::Max(1.f,F.Bots[LeaderId].Max):Progress();
    B.Bar(44,101,238,BonusTime>0?BonusTime/2.3f:Fraction,Patrol.Active()>0?Amber:Tone);
    for(int32 I=0;I<Wing;++I)
    {
        const auto& Peer=Team[I];
        const float Y=111.f+I*20.f;
        const auto InkNow=Peer.Down()||Peer.Hurt>0?Red:Peer.Up()?Tint(I):Muted;
        Badge(B,46,Y+8,I,Peer.Up()||Peer.Down()?Tint(I):Muted,5.f,Peer.Down(),Peer.Up()&&Peer.Personal.Active());
        B.Text(Crew::Name(Peer.Hero),59,Y,14,InkNow,50);
        if(Peer.Down())
        {
            B.Center(RescueLead(F,Peer,Rescue.To[Wing]==I),150,Y-1,14,Chalk,78);
            B.Bar(111,Y+15,78,Peer.Help/1.9f,Green,2.5f);
            B.Text(FString::Printf(TEXT("DOWN %ds"),FMath::CeilToInt(Peer.Bleed)),198,Y,14,Red,84);
            continue;
        }
        B.Bar(111,Y+6,78,Peer.HP/Peer.Max,InkNow,5);
        const bool Reporting=Peer.Up()&&Peer.Report>0&&!Peer.Supporting;
        const int32 Patient=Rescue.To[I];
        const FString Mode=!Peer.Up()?FString(TEXT("LOST")):Peer.Supporting?
            (Patient>=0&&Patient<Wing?FString(TEXT("AID "))+Crew::Name(Team[Patient].Hero):FString(TEXT("AID YOU"))):
            Reporting?FieldReport(*this,Peer):
            Peer.Personal.Active()?FString::Printf(TEXT("%s %d"),Stance(Peer.Personal.Action),FMath::CeilToInt(Peer.Personal.Left)):
            Peer.Reload>0?FString(TEXT("RELOAD")):Peer.Posture==EPosture::Screen?FString(TEXT("SCREEN")):
            Peer.Posture==EPosture::Watch?FString(TEXT("WATCH")):Peer.Posture==EPosture::Trail?FString(TEXT("TRAIL")):
            Peer.Posture==EPosture::Return?FString(TEXT("REGROUP")):Peer.Posture==EPosture::Guard?FString(TEXT("GUARD")):
            AtLift()&&I==0?FString(TEXT("TRIAGE")):
            FString(Specialty(I));
        if(Reporting)B.Rect(195,Y,91,17,Tint(I));
        B.Text(Mode,198,Y,14,Reporting?Ink:InkNow,83);
    }
    for(int32 K=0;K<3;++K)B.Rect(44+K*18,178,14,6,K<Manifest.OrderCharge?Amber:Rule);
    B.Text(FString::Printf(TEXT("%s    /    %d %s"),Stance(Order),Life,Life==1?TEXT("save"):TEXT("saves")),
        108,171,15,Chalk,176);
    B.Text(RadioTip(*this,F),44,191,14,Green,239);
    const auto Lesson=StartCue(Wave,F.Age,F.SinceHit,Manifest.Stage==EStage::First);
    if(BonusTime>0&&CanDetour()&&Recovery<=0)
    {
        B.Rect(30,216,266,27,Ink);B.Text(TEXT("+3 + elite roll    /    Pursuit inbound"),41,220,15,Violet,244);
    }
    else if(CalloutTime>0&&Recovery<=0&&!Tender.Paused&&!Tender.Returning)
    {
        B.Rect(30,216,266,27,Ink);B.Text(Callout,41,220,16,Chalk,244);
    }
    else if(Wave==Paired::FirstStage&&PairedCalls()&&F.Age>=6.f&&F.Age<22.f&&
        Recovery<=0&&Manifest.Working()&&!InDetour()&&!Hunting&&F.SinceHit>2.f)
    {
        B.Rect(30,216,266,27,Ink);
        B.Text(F.Age<14.f?TEXT("Medic Close Guard + Field Kit"):TEXT("Scout Ping + Sky Lances"),
            41,220,15,Blue,244);
    }
    else if(Lesson!=EStartCue::None&&Recovery<=0)
    {
        B.Rect(30,216,266,27,Ink);
        B.Text(Lesson==EStartCue::Camera?TEXT("LT + hold X or F6    /    Change view"):
            TEXT("LT + tap X or Left Alt    /    Shoulder"),41,220,15,Blue,244);
    }
    else if(Guiding()&&Recovery<=0&&!InDetour())
    {
        const auto Gap=Tender.Feet-F.GetActorLocation();
        const double Side=Gap|FRotator(0,F.GetControlRotation().Yaw+90.,0).Vector();
        const double Along=Gap|FRotator(0,F.GetControlRotation().Yaw,0).Vector();
        const TCHAR* Bearing=FMath::Abs(Side)>FMath::Abs(Along)?(Side>0?TEXT("RIGHT"):TEXT("LEFT")):
            Along<0?TEXT("BEHIND"):TEXT("AHEAD");
        B.Rect(30,216,266,27,Ink);
        B.Text(FString::Printf(TEXT("TENDER    %d m %s    /    %d rescued"),
            FMath::RoundToInt32(Gap.Size2D()*.01),Bearing,Tender.Leg.Done),
            41,220,15,Tender.Paused||Tender.Returning?Amber:Blue,244);
    }
    else if(Aboard&&Recovery<=0&&Manifest.Stage==EStage::Lift)
    {
        const int32 Here=Together(F);
        B.Rect(30,216,266,27,Ink);
        B.Text(FString::Printf(TEXT("%d/3 in reach    /    %d freight if clear"),Here,
            FreightAtLift(Wave,Route.Pressure,Manifest.Side,Here==Wing)+Tender.Leg.Stores),41,220,15,Here==Wing?Green:Amber,244);
    }
    else if(CanDetour()&&!InDetour()&&Recovery<=0)
    {
        B.Rect(30,216,266,27,Ink);B.Text(TEXT("D-pad right / M    Prism +3    More foes"),41,220,15,Violet,244);
    }
    if(Recovery>0)
    {
        B.Rect(B.X-205,B.Y-92,410,82,Ink);
        B.Center(FString::Printf(TEXT("RECOVERING    /    %.1f s"),Recovery),B.X,B.Y-83,21,Amber);
        B.Center(Guard>=0&&Guard<Wing?FString::Printf(TEXT("%s moving to revive"),Crew::Name(Team[Guard].Hero)):
            FString(TEXT("Waiting for aid")),B.X,B.Y-53,17,Chalk);
        B.Bar(B.X-184,B.Y-26,368,Reviving/1.9f,Green);
        return;
    }
    const auto Goal=Target(F);
    const int32 Meters=FMath::RoundToInt32(FVector::Dist2D(F.GetActorLocation(),Goal)*.01);
    const auto Cue=RouteCue(*this,Goal);
    const bool Hostile=Cue.Hostile,Skiff=Cue.Skiff;
    const FString Tag=FString::Printf(TEXT("%s   %d m"),Cue.Word,Meters);
    // An arrival cue must never send a player away from a live objective.
    const bool Docked=Aboard&&Manifest.Stage==EStage::Lift&&!InDetour();
    const int32 Invader=Docked&&Contested?Find(F,Intruder):INDEX_NONE;
    if(Invader>=0)EnemyTag(B,F,F.Bots[Invader],TEXT("CLEAR RING"),Amber,true);
    else if(!Docked&&(Hostile||Meters>0)&&(!Guiding()||Skiff||Meters>2||Hostile))
        Beacon(B,F,Goal+FVector(0,0,Hostile?243:178),Tag,Tone,true);
    if(!InDetour()&&LeaderId>=0)
    {
        // Light only the active conductors. A broken line is no longer
        // a priority target and should not compete with the Warden label.
        for(const auto& Unit:Patrol.Linkers)if(Unit.Connected)
        {
            const int32 Slot=Find(F,Unit.Source);
            if(Slot<0)continue;
            const auto At=Wildhunt::Aim(F.Bots[Slot]);
            if(Clear(F,F.GetPawnViewLocation(),At))
                EnemyTag(B,F,F.Bots[Slot],TEXT("LINK"),Amber,false);
        }
    }
    if(Docked&&Invader<0)
    {
        for(const auto& Rush:Patrol.Raiders)
        {
            const int32 Slot=Find(F,Rush.Source);
            if(Slot<0)continue;
            const auto At=Wildhunt::Aim(F.Bots[Slot]);
            if(!Clear(F,F.GetPawnViewLocation(),At))continue;
            EnemyTag(B,F,F.Bots[Slot],TEXT("RUSH"),Red,true);
            break;
        }
    }
    if(Guiding()&&!Skiff&&F.Aim<.45f&&FVector::DistSquared2D(Tender.Feet,F.GetActorLocation())>720.*720.)
        Beacon(B,F,Tender.Feet+FVector(0,0,127),TEXT("TENDER"),Blue,false);
    if(Order==EOrder::Post&&FVector::DistSquared2D(Post,Goal)>380.*380.)
        Beacon(B,F,Post+FVector(0,0,73),TEXT("HOLD"),Amber,false);
    const auto Pick=Find(F,Mark);
    if(Pick>=0&&Pick!=Invader&&!Hostile)EnemyTag(B,F,F.Bots[Pick],TEXT("FOCUS"),Amber,false);
    TArray<FVector2D,TInlineAllocator<24>> Occupied;
    const auto Facing=F.GetControlRotation().Vector();
    for(const auto& Enemy:F.Bots)
    {
        if(Enemy.Giant||Enemy.Boss()||Enemy.HP<=0||Enemy.HP>=Enemy.Max||Enemy.Cloaked||
            ((Enemy.Pos-F.GetActorLocation())|Facing)<=0.)continue;
        const auto Point=HUD.Project(Enemy.At(Enemy.Maneuver.Custom()?FluxLife::RoomHeight(Enemy):209.f));
        if(Point.Z>0&&!Point.ContainsNaN())Occupied.Emplace(Point.X/B.S,Point.Y/B.S);
    }
    for(int32 I=0;I<Wing;++I)
    {
        const auto& Peer=Team[I];
        if(!Peer.Up()&&!Peer.Down())continue;
        const auto Distance=FVector::Dist2D(Peer.Feet,F.GetActorLocation());
        if(!Peer.Down()&&(!Clear(F,F.GetPawnViewLocation(),Peer.Eye())||F.Aim>.57f))continue;
        const FString Label=Peer.Down()?FString::Printf(TEXT("REVIVE   %d m"),int32(FMath::CeilToInt(Distance*.01))):
            Distance>720.?FString(Crew::Name(Peer.Hero)):FString();
        Beacon(B,F,Peer.Feet+FVector(0,0,Peer.Down()?127:203),Label,Peer.Down()?Red:Tint(I),false,
            I,Peer.Down(),Peer.Up()&&Peer.Personal.Active(),0.f,MakeArrayView(Occupied));
    }
}
void FRun::Chart(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
    using namespace Display;
    const FBrush B(HUD,Canvas);
    const float X=B.X,Y=B.Y,L=X-529,MapX=X+249;
    const float Scale=546.f/(FluxWorldHalf*2.f);
    B.Rect(0,0,B.W,B.T,Color(.001f,.006f,.015f,.85f));
    B.Rect(X-561,Y-311,1122,622,Ink);
    if(Preview){Book(B,*this,F);return;}
    B.Text(TEXT("LIFELINE    /    OPERATIONS"),L,Y-276,17,Green);
    B.Text(F.District.ToUpper(),L,Y-245,29,Chalk,452);
    B.Text(FString::Printf(TEXT("Stage %03d/120   /   %s   /   %d cargo   /   %s left"),Road::Stage(Wave),Condition(Wave),Manifest.Load,*Timer(Manifest.Time)),L,Y-203,17,Muted,450);
    const int32 Step=Manifest.Working()?Manifest.JobIndex():Tender.Leg.Moving()?2:Manifest.Stage==EStage::Warden?3:4;
    for(int32 I=0;I<5;++I)
    {
        const float Top=Y-162+I*28.f;
        const bool Later=I==Step&&InDetour();
        const auto Tone=I==Step?(Later?Amber:Green):I<Step?Muted:Chalk;
        const FString Word=I<2?FString(JobName(Route.Jobs[I])):I==2?
            FString::Printf(TEXT("Escort tender    /    %d of %d rescued"),Tender.Leg.Done,Tender.Leg.Count):
            I==3?FString(TEXT("Intercept    /    "))+Highcourt::Name(F):FString(TEXT("Bring the tender and defend the lift"));
        B.Text(I<Step?FString(TEXT("OK")):I==Step?FString(Later?TEXT("NEXT"):TEXT("GO")):
            FString::FromInt(I+1),L,Top,15,Tone,36);
        B.Text(Word,L+42,Top-2,18,Tone,397);
    }
    const bool Pick=Tender.Leg.Moving()&&!Tender.Leg.Chosen;
    FString Goal=InDetour()?FString(TEXT("PRISM    /    Hold 2.3 s for +3 freight")):Hint();
    if(Pick)
    {
        const auto Meters=[&](int32 Choice)
        {
            return FMath::RoundToInt32(FVector::Dist2D(F.GetActorLocation(),Tender.Spot(Choice))*.01);
        };
        Goal=FString::Printf(TEXT("X / C    %s %d m    /    Switch to %s %d m"),
            Tender.Leg.Supply?TEXT("Depot"):TEXT("Direct"),Meters(Tender.Leg.Supply),
            Tender.Leg.Supply?TEXT("direct"):TEXT("depot"),Meters(!Tender.Leg.Supply));
    }
    B.Text(Goal,L,Y-16,17,InDetour()&&!Pick?Violet:Amber,453);
    const FString Option=Manifest.Side?FString(TEXT("Prism on board    +3 freight")):!CanDetour()?
        FString(Manifest.Stage==EStage::First?TEXT("Prism available after the first job"):TEXT("Prism window closed")):
        FString(InDetour()?TEXT("Y pad / T key    Return to main route"):TEXT("Y pad / T key    Track prism    +3 freight"));
    B.Text(Pick?FString(TEXT("Depot    /    More guards, +23 s, +1 cargo, health and ammo")):Option,L,Y+14,16,Pick?Amber:Violet,453);
    B.Text(Pick?Option:Manifest.Side?FString(TEXT("Elite roll on extraction. Patrols arrive more often.")):
        InDetour()?FString(TEXT("An elite roll awaits on extraction. More enemies will follow.")):
        CanDetour()||Manifest.Stage==EStage::First?FString(TEXT("Hold 2.3 s for an elite roll. More enemies will follow.")):
        FString(TEXT("Finish the current objective to secure your cargo.")),L,Y+42,15,Pick?Violet:Muted,452);
    B.Rect(L,Y+78,447,1,Rule);
    B.Text(FString::Printf(TEXT("SQUAD RANK %d   /   %d BANKED"),Rank,F.P->LifelineFreight),L,Y+95,18,Green,450);
    const int32 Base=FreightAtLift(Wave,Route.Pressure,Manifest.Side,false)+Tender.Leg.Stores+
        int32(Tender.Leg.Chosen&&Tender.Leg.Supply);
    B.Text(Pick?FString::Printf(TEXT("If extracted    /    Direct +%d    /    Depot +%d freight"),Base,Base+1):
        !Manifest.Side&&(CanDetour()||Manifest.Stage==EStage::First)?
        FString::Printf(TEXT("Finish    +%d freight    /    With prism    +%d"),Base,Base+3):
        FString::Printf(TEXT("Finish    +%d freight    /    With full crew    +%d"),Base,Base+1),L,Y+124,16,Chalk,449);
    B.Text(Rank>=5?FString(TEXT("All three home +1    /    Maximum crew rank")):
        FString::Printf(TEXT("All three home +1    /    %d to next squad rank"),Next(Rank)-F.P->LifelineFreight),L,Y+151,16,Muted,447);
    B.Text(IndividualOrders()?TEXT("Hold LT + View or Y key. RB or Up / Down picks a teammate."):
        TEXT("Tap Y key or LT + View to ping. Hold for orders."),L,Y+188,16,Chalk,451);
    B.Text(TEXT("LB or RB / Tab    Browse the 120 stages"),L,Y+218,17,Blue,450);
    B.Text(TEXT("B or M    Close map"),L,Y+250,18,Green);
    auto At=[&](FVector Point){return FVector2D(MapX+Point.Y*Scale,Y-Point.X*Scale);};
    for(int32 I=0;I<Wing;++I)
    {
        const float Lx=MapX-255+I*104;
        Badge(B,Lx,Y-293,I,Tint(I),5.8f);
        B.Text(I==1?TEXT("BREACHER"):Specialty(I),Lx+13,Y-301,15,Chalk,80);
    }
    B.Rect(MapX+56,Y-299,4,4,Chalk);
    B.Text(TEXT("ORDER"),MapX+67,Y-301,15,Chalk,75);
    Circle(B,MapX+158,Y-293,7.5f,Chalk);
    B.Text(TEXT("DOWN"),MapX+170,Y-301,15,Chalk,48);
    Arrow(B,FVector2D(MapX+230,Y-293),FVector2D(0,-1),7.f);
    B.Text(TEXT("YOU"),MapX+241,Y-301,15,Chalk,33);
    B.Rect(MapX-273,Y-273,546,546,Deep);
    for(int32 I=-3;I<=3;++I)
    {
        B.Line(MapX-273,Y+I*68.f,MapX+273,Y+I*68.f,Rule,.52f);
        B.Line(MapX+I*68.f,Y-273,MapX+I*68.f,Y+273,Rule,.52f);
    }
    for(int32 Pass=0;Pass<2;++Pass)for(const auto& R:FluxMap(F.GetWorld()))
    {
        if((R.Kind<2)!=(Pass==1))continue;
        const auto P=At(R.Center);
        const float DX=float(R.Half.Y)*Scale,DY=float(R.Half.X)*Scale;
        B.Rect(P.X-DX,P.Y-DY,2*DX,2*DY,R.Kind<2?Color(.21f,.33f,.39f):Color(.037f,.122f,.139f));
    }
    const auto& Path=F.Guideway.Path.Legs;
    if(FVector::DistSquared2D(F.Guideway.Destination,Target(F))<150.*150.)
    {
        for(int32 K=1;K<Path.Num();++K)
        {
            const auto A=At(Path[K-1]),D=At(Path[K]);B.Line(A.X,A.Y,D.X,D.Y,Green,2);
        }
    }
    for(const auto& Bot:F.Bots)if(Bot.HP>0&&!Bot.Cloaked)
    {
        const auto Pos=At(Bot.Pos);B.Rect(Pos.X-3,Pos.Y-3,6,6,Red);
        if(Bot.Boss())B.Kite(Pos.X,Pos.Y,10,Amber);
    }
    for(const auto& Item:F.Supplies)if(Item.Type==4)
    {
        const auto Pos=At(Item.Pos);B.Rect(Pos.X-2,Pos.Y-2,4,4,Violet);
    }
    // Reserve the operator first. When a tender, a responder and a lift
    // share a location, move their labels, never the physical route or icons
    // in the scope. Draw leaders first so they cannot cross the lettering.
    FChartLabels Occupied;
    const auto OperatorPoint=At(F.GetActorLocation());
    auto Room=[&](FVector2D Anchor,double Half)
    {
        const auto Spot=Occupied.Next(Anchor.X-MapX,Anchor.Y-Y,Half);
        return FVector2D(MapX+Spot.X,Y+Spot.Y);
    };
    const auto Player=Room(OperatorPoint,12.);
    struct FChartEntry
    {
        FVector2D Anchor,Center;
        const TCHAR* Letter;
        Color Tone;
        int32 Role;
        bool Main;
    };
    FChartEntry Labels[FChartLabels::Capacity];
    int32 Used=0;
    auto Stamp=[&](FVector Point,const TCHAR* Name,Color Tone,bool Main,int32 Role=INDEX_NONE)
    {
        check(Used<FChartLabels::Capacity-1);
        const auto Pos=At(Point);
        const double Half=Role>=0?11.:Main?12.:15.;
        Labels[Used++]={Pos,Room(Pos,Half),Name,Tone,Role,Main};
    };
    if(Manifest.Working())for(int32 I=Manifest.JobIndex();I<2;++I)
        Stamp(Carrying&&I==Manifest.JobIndex()?Site[Link]:Site[I],I?TEXT("2"):TEXT("1"),Green,I==Manifest.JobIndex()&&!InDetour());
    if(CanDetour())Stamp(Site[Detour],TEXT("P"),Violet,InDetour());
    Stamp(Site[Pad],TEXT("L"),Green,Manifest.Stage==EStage::Lift&&!InDetour());
    if(Tender.Leg.Started)
    {
        const auto Craft=At(Tender.Feet);
        // Green follows the walkable route. Blue is the actual tether.
        if(Guiding())B.Line(Craft.X,Craft.Y,OperatorPoint.X,OperatorPoint.Y,Blue,1.6f);
        if(Tender.Leg.Moving())
        {
            if(Pick||!Tender.Leg.Supply)Stamp(Tender.Spot(0),TEXT("R"),Green,!Tender.Leg.Supply);
            if(Pick||Tender.Leg.Supply)Stamp(Tender.Spot(1),TEXT("D"),Amber,Tender.Leg.Supply);
        }
        Stamp(Tender.Feet,TEXT("T"),Blue,false);
    }
    if(Order==EOrder::Post)Stamp(Post,TEXT("H"),Amber,true);
    for(int32 I=0;I<Wing;++I)if(Team[I].Up()||Team[I].Down())
    {
        const auto& Aide=Team[I];
        if(Aide.Personal.Active()&&Aide.Personal.Action==EOrder::Post)
        {
            const auto P=At(Aide.Feet),To=At(Aide.Personal.Point);
            if((P-To).SizeSquared()>18.*18.)B.Line(P.X,P.Y,To.X,To.Y,Tint(I),1.1f);
            Stamp(Aide.Personal.Point,TEXT("H"),Tint(I),false);
        }
        Stamp(Aide.Feet,nullptr,Tint(I),false,I);
    }
    for(int32 I=0;I<Used;++I)
    {
        const auto& Item=Labels[I];
        const auto P=Item.Anchor,Q=Item.Center;
        if((P-Q).SizeSquared()<=1.)continue;
        B.Line(P.X,P.Y,Q.X,Q.Y,Ink,3.3f);
        B.Line(P.X,P.Y,Q.X,Q.Y,Item.Tone,1.4f);
        B.Rect(P.X-2,P.Y-2,4,4,Item.Tone);
    }
    for(int32 I=0;I<Used;++I)
    {
        const auto& Item=Labels[I];
        const auto P=Item.Center;
        if(Item.Role>=0)
        {
            const auto& Aide=Team[Item.Role];
            B.Rect(P.X-9,P.Y-9,18,18,Ink);
            Badge(B,P.X,P.Y,Item.Role,Item.Tone,5.8f,Aide.Down(),Aide.Up()&&Aide.Personal.Active());
        }
        else
        {
            B.Rect(P.X-12,P.Y-12,24,24,Item.Main?Item.Tone:Ink);
            B.Center(Item.Letter,P.X,P.Y-9,17,Item.Main?Ink:Item.Tone,20);
            if(!Item.Main)B.Kite(P.X,P.Y,15,Item.Tone);
        }
    }
    const auto Heading=FRotator(0,F.GetControlRotation().Yaw,0).Vector();
    Arrow(B,Player,FVector2D(Heading.Y,-Heading.X),10.5f);
    B.Center(TEXT("1 / 2 Jobs    T Tender    R Rescue    D Depot    P Prism    L Lift    H Hold"),MapX,Y+278,15,Muted,548);
}
}

const TCHAR* FLifeline::GuideTag(const AField& F)const
{
    return Live?LifelineOps::RouteCue(*Live,Live->Target(F)).Word:TEXT("JOB");
}

void FLifeline::PlaceDamage(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,const FFloatText& Hit,FVector& Point)const
{
    using namespace LifelineOps;
    if(!Live||!Live->Manifest.Running()||Live->Choosing||Live->Recovery>0||Point.ContainsNaN())return;
    const auto* Actor=Hit.Recipient.Get();
    if(!Actor)return;
    const auto& R=*Live;
    const bool Docked=R.Aboard&&R.Manifest.Stage==EStage::Lift&&!R.InDetour();
    const bool Lift=Docked&&(R.Contested&&R.Intruder.IsValid()?R.Intruder.Get()==Actor:R.Patrol.Rushing(Actor));
    const bool Route=!Docked&&!R.InDetour()&&(R.Ward.Get()==Actor||(R.Hunting&&R.Quarry.Get()==Actor)||
        R.Tender.Patrol.Get()==Actor||(R.Tender.Paused&&R.Tender.Blocker.Get()==Actor));
    if(!Lift&&!Route&&R.Mark.Get()!=Actor&&(R.InDetour()||!R.Patrol.Feeds(Actor)))return;
    const int32 Index=Find(F,Hit.Recipient);
    if(Index<0)return;
    const auto& Bot=F.Bots[Index];
    const auto B=Display::FBrush(HUD,Canvas);
    const FVector Caption=HUD.Project(Display::EnemyPoint(Bot));
    const FVector Marker=Route?HUD.Project(Bot.Pos+FVector(0,0,243)):Caption;
    const float X=float(Marker.X)/B.S,Y=float(Marker.Y)/B.S;
    if(Caption.ContainsNaN()||Marker.ContainsNaN()||Marker.Z<=0||X<90||X>B.W-90||Y<92||Y>B.T-189)return;
    const float Row=BeaconRow(X,Y,B.W,B.T,Route?0.f:36.f,Route||Lift);
    // HasBoss reserves the encounter for the entire mission. Only a
    // deployed Warden or a live notice occupies the center display.
    const bool Notice=R.Ward.IsValid()||F.SaveFail||F.ToastTime>0||F.BossReportTime>0||
        (F.Age<F.Soundings.ShowUntil&&!F.Soundings.Receipt.IsEmpty());
    const auto At=HitPoint(Point.X/B.S,Point.Y/B.S,X,Row,Caption.Y/B.S,Hit.Life,B.W,B.T,Notice);
    Point.X=At.X*B.S;
    Point.Y=At.Y*B.S;
}
