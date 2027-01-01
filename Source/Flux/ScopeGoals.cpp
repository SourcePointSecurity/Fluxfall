#include "ScopeGoals.h"
#include "Field.h"
#include "BasinPlan.h"
#include "PassagePlan.h"
#include "SignalPlan.h"
#include "TheatrePlan.h"
#include "VaultPlan.h"
#include "WatchPlan.h"

namespace ScopeGoals
{
namespace Detail
{
// Only one destination controls the distance readout. At low health a
// med kit can also reach the rim without replacing an existing objective.
// Keep the last two slots free for the nearest kit and equipment cache.
constexpr int Limit=7, Context=Limit-2;
struct FBoard
{
    FGoals& Items;
    FVector Here;
    bool Optional;

    bool Pinned()const{return !Items.IsEmpty()&&Items[0].Priority;}
    bool Near(FVector Point,double Range=2400.)const
    {
        return FVector::DistSquared2D(Here,Point)<=Range*Range;
    }
    void Add(FVector Point,ERole Role,bool Main=false,int Max=Context)
    {
        if(Point.ContainsNaN())return;
        const bool Primary=Main&&!Pinned();
        for(int I=0;I<Items.Num();++I)
        {
            auto& Other=Items[I];
            if(FMath::Abs(Other.Pos.Z-Point.Z)>140.||FVector::DistSquared2D(Other.Pos,Point)>100.*100.)continue;
            // Promote a side activity without leaving its old symbol behind.
            if(Primary){Other={Point,Role,true};if(I)Items.Swap(0,I);}
            return;
        }
        if(Items.Num()>=Max)
        {
            if(!Primary)return;
            Items.Pop(EAllowShrinking::No);
        }
        const auto Slot=Items.Add(FGoal{Point,Role,Primary});
        if(Primary&&Slot)Items.Swap(0,Slot);
    }
    void Local(FVector Point,ERole Role,double Range=2400.)
    {
        if(Optional&&Near(Point,Range))Add(Point,Role);
    }
    void Task(FVector Point,ERole Role)
    {
        if(!Pinned()||Near(Point))Add(Point,Role,true);
    }
};

// Travel sites are the arena's own immutable records, looked up by world
// (no actor enumeration). Read live stage counters, never a previous route's
// cached enemy position. Only an explicit player pin can reveal a secret.
static void Passage(FBoard& B,const FPassageTravel& R,const PassagePlan::FSite& Site)
{
    if(R.Collected||R.Leaving||Site.Id!=R.Ticket.Venue)return;
    if(R.Passing)B.Task(Site.Landing,ERole::Exit);
    else if(R.Ticket.Room==3)B.Task(Site.Chest,ERole::Supply);
    else if(R.Ticket.Room==1)
    {
        const int I=PassageBook::Switch(R.Cut,R.Done);
        if(I<0||I>=3)return;
        if(R.Pin&&!R.Found)B.Task(Site.Secret,ERole::Waypoint);
        B.Task(Site.Switch[I],ERole::Mission);
    }
}
static void Theatre(FBoard& B,const FOperaTravel& R,const TheatrePlan::FSite& Site,int Pearls)
{
    const int Act=R.Pass.Stage;
    if(R.Collected||R.Leaving||Site.Variant!=R.Pass.Show||Act<0||Act>Playbill::Chest)return;
    if(R.Pin>=0&&R.Pin<=Act&&R.Pin<Playbill::Acts&&!(Pearls&Playbill::Flag(R.Pin)))
        B.Task(Site.Secret[R.Pin],ERole::Waypoint);
    if(R.Passing)
    {
        if(Act>0&&Act<Playbill::Chest)B.Task(Site.Landing[Act],ERole::Exit);
        return;
    }
    if(Act==Playbill::Chest){B.Task(Site.Chest,ERole::Supply);return;}
    // Match SaltStage::Seat. The opening plate is locked until the first
    // sentries fall and later acts can require a stop before their plate.
    if(R.House!=Act||R.Knots<0||R.Knots>=Playbill::Knock(Act)||(!Act&&!R.Ready))return;
    const int Pick=Act==1&&R.Knots<2?R.Knots:Act==2&&!R.Knots?2:-1;
    B.Task(Pick<0?Site.Goal[Act]:Site.Prelude[Pick],ERole::Mission);
}
static void Basin(FBoard& B,const FEstuaryTravel& R,const BasinPlan::FSite& Site,int I,int Paid,int Seen)
{
    if(R.Returning||I<0||I>=3)return;
    const auto& W=Site.Ward[I];
    if(R.Area<0)
    {
        if(!(Paid&EstuaryBook::Bit(I)))B.Task(W.Start,ERole::Mission);
        else if(!(Seen&EstuaryBook::Bit(I)))B.Task(Site.Vista[I],ERole::Waypoint);
        else B.Task(Site.Departure,ERole::Exit);
    }
    else if(R.Chest)B.Task(W.Chest,ERole::Supply);
    else if(!R.Guardian&&R.Done>=0&&R.Done<3)B.Task(W.Goal[R.Done],ERole::Mission);
    if(R.Area<0)B.Local(Site.Departure,ERole::Exit);
}
static void Peaks(FBoard& B,const FSummit& R)
{
    // Solo seals remain live after the boss falls, until the last add dies.
    if(R.Paid)return;
    const auto& Pair=R.Pair.Run;
    if(Pair.Active())
    {
        if(Pair.Won()||Pair.Phase<0||Pair.Links!=Pair.Phase)return;
        const int I=Pair.Target();
        if(I>=0&&I<3)B.Task(R.Site(I),ERole::Mission);
        return;
    }
    int Selected=-1;
    double Distance=0;
    for(int I=0;I<3;++I)if(!R.Seals.Lit(I))
    {
        const double D=FVector::DistSquared2D(B.Here,R.Site(I));
        if(Selected<0||D<Distance){Selected=I;Distance=D;}
    }
    if(Selected<0)return;
    B.Task(R.Site(Selected),ERole::Mission);
    for(int I=0;I<3;++I)if(I!=Selected&&!R.Seals.Lit(I))B.Local(R.Site(I),ERole::Mission);
}
static bool Excursion(const AField& F,FBoard& B)
{
    if(!F.Trek.Mode(F))return false;
    auto* World=F.GetWorld();
    if(F.Redoubt.Active())
    {
        if(!F.Redoubt.Cashed&&F.Redoubt.Core>0)
            if(const auto* Site=WatchPlan::Read(World);Site&&Site->Id==F.Redoubt.Area)
                B.Task(Site->Center,ERole::Defend);
    }
    else if(F.Passage.Active())
    {
        if(const auto* Site=PassagePlan::Read(World))Passage(B,F.Passage,*Site);
    }
    else if(F.Opera.Active())
    {
        if(const auto* Site=TheatrePlan::Read(World))Theatre(B,F.Opera,*Site,F.P->OperaFound);
    }
    else if(F.Estuary.Active())
    {
        if(const auto* Site=BasinPlan::Read(World))
            Basin(B,F.Estuary,*Site,F.Estuary.Track(F),F.P->EstuaryPaid,F.P->EstuaryViews);
    }
    else if(F.Lantern.Active())
    {
        const auto& R=F.Lantern;
        if(const auto* Site=SignalPlan::Read(World);Site&&!R.Won)
        {
            const int Deck=R.Ticket.Stage;
            if(Deck>=0&&Deck<3)B.Task(Site->Goal[Deck],ERole::Mission);
            else if(Deck==3&&R.Secured)B.Task(Site->Escape,ERole::Exit);
        }
    }
    else if(F.Dungeon.Active())
    {
        const auto& Visit=F.Dungeon.Visit;
        const auto* Room=VaultPlan::Get(World);
        const auto* Record=FDungeonTrail::Checkpoint(*F.P,Visit.Zone);
        if(!F.Dungeon.Paid&&Record&&Room&&Room->Room==Visit.Room&&Room->Dungeon==Visit.Zone&&Visit.At(*Record))
        {
            const int I=Visit.Need(*Record);
            if(I>=0&&I<VaultPlan::Stations)B.Task(Room->Goal[I],ERole::Mission);
            else if(AuroraRoute::Ready(*Record))B.Task(Room->Exit,ERole::Exit);
        }
    }
    else if(F.Summit.Active())Peaks(B,F.Summit);
    else return false;
    return true;
}

static bool LiveFlight(const Skystep::FFlight& R,const UFluxSave& P)
{
    return R.Owner.IsValid()&&R.Steps>=2&&R.Steps<=Skystep::MaxPads&&
           R.Prize>=0&&R.Prize<Skystep::Styles&&!R.Claimed(P);
}
static FVector JumpPoint(const Skystep::FFlight& R,FVector Here,int Next,FVector Motion=FVector::ZeroVector)
{
    if(Next>0&&Next<R.Steps)return R.At(Next);
    const FVector Start=R.Launch(),First=R.At(0),Offset=Here-Start;
    const auto Side=[&](FVector V){return FMath::Abs(V.X*R.Direction.Y-V.Y*R.Direction.X);};
    if(Side(Offset)>Skystep::HalfWidth)return Start;
    if(Offset.SizeSquared2D()<220.*220.)return First;
    // The first centre is 335 cm from launch. Keep the cue on the tread
    // through the last part of the jump, before the landing registers.
    // Crossing the side of the stack must not bypass the flat run-up.
    const double Along=Offset|R.Direction;
    if(Along>0.&&Along<=((First-Start)|R.Direction)&&
       Side(Offset)<=Skystep::HalfWidth*.75&&(Motion|R.Direction)>=Side(Motion))return First;
    return Start;
}
static void Course(FBoard& B,const AField& F,int Pin)
{
    const auto& T=F.SkySteps;
    if(T.Lesson)return;
    const auto Track=[&](int I,int Step)
    {
        if(!T.Routes.IsValidIndex(I)||!LiveFlight(T.Routes[I],*F.P))return false;
        B.Task(JumpPoint(T.Routes[I],B.Here,Step,F.GetVelocity()),ERole::Jump);
        return true;
    };
    if(T.Next>0&&T.Routes.IsValidIndex(T.Active)&&T.Next<T.Routes[T.Active].Steps&&Track(T.Active,T.Next))return;
    if(B.Optional)Track(Pin,0);
}
static void Race(FBoard& B,const FRelayRun& R,FBreadcrumbs::EGoal Goal,FBreadcrumbs::EFocus Mode)
{
    if(R.Step==FRelayRun::EStep::Finish)
    {
        if(R.Stops.IsValidIndex(R.Path.Finish))B.Task(R.Stops[R.Path.Finish],ERole::Exit);
        return;
    }
    if(R.Step!=FRelayRun::EStep::Fork)return;
    int A=R.Path.Via,C=R.Path.Alternate;
    if(R.Stops.IsValidIndex(C))
    {
        const bool Auto=Mode!=FBreadcrumbs::EFocus::First&&Mode!=FBreadcrumbs::EFocus::Second;
        const bool Missing=!R.Stops.IsValidIndex(A);
        const bool Closer=!Missing&&FVector::DistSquared2D(B.Here,R.Stops[C])<FVector::DistSquared2D(B.Here,R.Stops[A]);
        const bool Prefer=Goal==FBreadcrumbs::EGoal::GateB||(Goal!=FBreadcrumbs::EGoal::GateA&&Closer);
        if(Missing||Mode==FBreadcrumbs::EFocus::Second||(Auto&&Prefer))Swap(A,C);
    }
    if(R.Stops.IsValidIndex(A))B.Task(R.Stops[A],ERole::Mission);
    if(R.Stops.IsValidIndex(C))B.Local(R.Stops[C],ERole::Mission);
}
static void Route(const AField& F,FBoard& B)
{
    using Focus=FBreadcrumbs::EFocus;
    const auto& G=F.Guideway;
    // A timed run supersedes an old pin and can change stages between
    // breadcrumb refreshes. Validate each destination against its owner.
    if(F.Courier.Running()){Race(B,F.Courier,G.Goal,G.Mode);return;}
    Course(B,F,G.Mode==Focus::Ascent?G.Climb:INDEX_NONE);
    if(!B.Optional||B.Pinned())return;
    const auto& Valve=F.Sluice;
    const int I=Valve.Pin;
    const int Wave=F.P->Wave;
    if(Canal::ValidSite(I)&&Valve.Wave==Wave&&Valve.Rig[I].IsValid()&&
       Canal::Open(Canal::Read(Wave,F.P->SluiceWave,F.P->SluiceState),I))
    {
        B.Task(Valve.Stand[I],ERole::Waypoint);
        return;
    }
    const int Post=G.PostPin(F);
    if(Post>=0)
    {
        B.Task(F.FieldPosts.Site[Post].Approach(),ERole::Waypoint);
        return;
    }
    const auto& Box=F.Cabinet;
    if(G.Mode==Focus::Strongbox&&Box.Wave==Wave&&Box.Stand.IsValid())
    {
        B.Task(Box.Place+Box.Facing*216.,ERole::Supply);
        return;
    }
    const auto& Scan=F.Soundings;
    const int J=Scan.Next;
    if(Scan.Track&&Scan.Wave==Wave&&J>=0&&J<3&&J<Scan.Count&&Scan.Rig[J].IsValid())
    {
        const auto Log=F.P->SurveyLog();
        if(!Log.Paid&&!(Log.Mask&Sounding::Bit(J)))B.Task(Scan.Site[J],ERole::Waypoint);
    }
}
static void Events(const AField& F,FBoard& B)
{
    const auto& Anvil=F.Foundry;
    if(Anvil.Heat.Busy()&&Anvil.Wave==F.P->Wave&&Anvil.Rig.IsValid())
    {
        if(Anvil.Heat.Phase==Ironwork::EPhase::Offer)
        {
            B.Task(Anvil.Socket(-1),ERole::Supply);
            B.Task(Anvil.Socket(1),ERole::Mission);
        }
        else B.Task(Anvil.Center,Anvil.Heat.Work()?ERole::Defend:ERole::Mission);
    }
    if(F.Swarm.Resting(F)&&F.Swarm.District==F.P->Wave&&F.Swarm.Placed&&!F.Swarm.Choice)
    {
        for(const auto& Pad:F.Swarm.Pad)B.Task(Pad,ERole::Supply);
    }
    if(!F.Trek.Mode(F))return;
    const auto& Parcel=F.Rescue;
    if(Parcel.Body.IsValid()&&Parcel.Run.Escort())B.Task(Parcel.At,ERole::Defend);
    if(F.BossPending)
    {
        if(Parcel.Body.IsValid()&&Parcel.Run.State==DeadLetter::EState::Asleep)
            B.Local(Parcel.At,ERole::Mission);
        const auto& Ferry=F.Skiff;
        if(Ferry.VisibleEvent())
        {
            if(Ferry.IsRunning())B.Task(Ferry.Run.Stage==SkyTithe::EStage::Fly?Ferry.Goal():Ferry.Lane.B,ERole::Mission);
            else B.Local(Ferry.At,ERole::Mission);
        }
        const auto& Run=F.Spillway;
        if(Run.Panel())
        {
            if(Run.Active())B.Task(Run.Track.Grate,ERole::Defend);
            else if(Run.Run.Stage==Sliprace::EStage::Rest)B.Local(Run.Track.Grate,ERole::Mission);
        }
    }
    const auto& Gate=F.Trek.Arch;
    if(Gate.Visible&&Gate.Root.IsValid()&&Gate.Run.Working())B.Local(Gate.Position,ERole::Mission);
    const auto& Crown=F.Trek.Crown;
    if(Crown.Active()&&!Crown.Defeated&&Crown.Score.Open()&&Crown.Stage.IsValid())
        for(const auto& Site:Crown.Site)B.Local(Site,ERole::Mission);
}
static void Other(const AField& F,FBoard& B)
{
    if(!B.Optional||F.Courier.Running())return;
    // Enemy is intentionally omitted. It already has a live, moving
    // hostile glyph, which must disappear immediately on death or cloak.
    const auto Goal=F.Guideway.Goal;
    if(F.LineOps.Present&&F.P->BeaconWave!=F.P->Wave&&!F.HasBoss)
    {
        if(Goal==FBreadcrumbs::EGoal::Relay)B.Task(F.LineOps.Site,ERole::Mission);
        else B.Local(F.LineOps.Site,ERole::Mission);
    }
    if(F.Courier.Step==FRelayRun::EStep::Offer&&F.Courier.Stops.IsValidIndex(F.Courier.Path.Start))
    {
        const auto Start=F.Courier.Stops[F.Courier.Path.Start];
        if(Goal==FBreadcrumbs::EGoal::Start)B.Task(Start,ERole::Mission);
        else B.Local(Start,ERole::Mission);
    }
    if(F.SkySteps.Active>=0||F.SkySteps.Lesson||F.Guideway.Mode==FBreadcrumbs::EFocus::Ascent)return;
    const Skystep::FFlight* Nearest=nullptr;
    double Best=1900.*1900.;
    for(const auto& Flight:F.SkySteps.Routes)
    {
        const double Range=FVector::DistSquared2D(Flight.Launch(),B.Here);
        if(Range>=Best||!LiveFlight(Flight,*F.P))continue;
        Best=Range;Nearest=&Flight;
    }
    if(Nearest)B.Local(JumpPoint(*Nearest,B.Here,0,F.GetVelocity()),ERole::Jump);
}
static void Supplies(const AField& F,FBoard& B)
{
    if(!B.Optional||B.Items.Num()>=Limit)return;
    // Keep the nearest of each kind so two first-aid kits cannot hide gear.
    // A collected cache can leave an actor behind for its opening animation.
    const bool Urgent=F.HP>0.f&&F.HP<=.35f*F.P->MaxHP();
    const FSupply* Pick[2]{};
    double Best[2]={Urgent?6000.*6000.:1800.*1800.,2400.*2400.};
    for(const auto& S:F.Supplies)
    {
        if(S.Type!=3&&S.Type!=4)continue;
        const int I=S.Type-3;
        const double D=FVector::DistSquared2D(S.Pos,B.Here);
        if(D>=Best[I]||!Available(F,S))continue;
        Pick[I]=&S;Best[I]=D;
    }
    if(Pick[0])B.Add(Pick[0]->Pos,Urgent?ERole::FirstAid:ERole::Supply,Urgent,Limit);
    if(Pick[1])B.Add(Pick[1]->Pos,ERole::Gear,false,Limit);
}
}

bool Contact(const FHostile& Bot)
{
    return Bot.HP>0&&!Bot.Cloaked&&IsValid(Bot.Actor)&&!Bot.Actor->IsHidden()&&!Bot.Pos.ContainsNaN();
}

bool Available(const AField& F,const FSupply& Item)
{
    if(!F.P||!IsValid(Item.Actor)||Item.Actor->IsHidden()||Item.Pos.ContainsNaN())return false;
    return Item.Type!=4||!Item.CacheBit||F.P->CacheWave!=F.P->Wave||!(F.P->CacheMask&Item.CacheBit);
}

void Gather(const AField& F,FGoals& Out)
{
    Out.Reset();
    if(!F.P||!F.Ready||F.Dead||F.Clear||F.HP<=0||F.Wait>0||F.Practice||F.Proof.Active||F.Menu||F.Chart)return;
    Detail::FBoard Board{Out,F.GetActorLocation(),!F.Guideway.Classic&&F.Guideway.Mode!=FBreadcrumbs::EFocus::Off};
    if(F.Lifeline.Active())Board.Task(F.Lifeline.Target(F),ERole::Mission);
    else if(!Detail::Excursion(F,Board))
    {
        Detail::Route(F,Board);
        Detail::Events(F,Board);
        Detail::Other(F,Board);
    }
    Detail::Supplies(F,Board);
}

// Exercise real pickup availability without consuming a kit or saving.
#if !UE_BUILD_SHIPPING
bool CheckAid(AField& F)
{
    const auto* Item=F.Supplies.FindByPredicate([&](const FSupply& S){return S.Type==3&&Available(F,S);});
    if(!Item)return false;
    const auto Kit=*Item;
    TGuardValue<TArray<FSupply>> Backup(F.Supplies,TArray<FSupply>());
    TGuardValue<float> Health(F.HP,F.P->MaxHP()*.35f);
    FGoals Marks;
    Detail::FBoard Board{Marks,FVector::ZeroVector,true};
    const FVector Near(0,-4500,0),Far(5400,0,0),Route(4200,0,0);
    F.Supplies.Add({Kit.Actor,Far,3});F.Supplies.Add({Kit.Actor,Near,3});
    F.Supplies.Add({nullptr,FVector(200,0,0),3});
    Detail::Supplies(F,Board);
    if(Marks.Num()!=1||!Board.Pinned()||Marks[0].Role!=ERole::FirstAid||Marks[0].Pos!=Near)return false;
    Marks.Reset();Board.Task(Route,ERole::Exit);
    Detail::Supplies(F,Board);
    if(Marks.Num()!=2||Marks[0].Role!=ERole::Exit||!Marks[0].Priority||Marks[1].Priority||
       Marks[1].Role!=ERole::FirstAid||Marks[1].Pos!=Near)return false;
    F.Supplies.RemoveAt(1);Marks.Reset();Detail::Supplies(F,Board);
    if(!Board.Pinned()||Marks[0].Pos!=Far)return false;
    F.Supplies[0].Pos.X=6100.;Marks.Reset();Detail::Supplies(F,Board);
    if(!Marks.IsEmpty())return false;
    F.Supplies[0].Pos=Near;Board.Optional=false;Detail::Supplies(F,Board);
    if(!Marks.IsEmpty())return false;
    Board.Optional=true;F.HP=F.P->MaxHP()*.36f;Detail::Supplies(F,Board);
    if(!Marks.IsEmpty())return false;
    F.Supplies[0].Pos=FVector(1000,0,0);Detail::Supplies(F,Board);
    return Marks.Num()==1&&!Board.Pinned()&&Marks[0].Role==ERole::Supply;
}
#endif
int Check()
{
#if !UE_BUILD_SHIPPING
    using namespace Detail;
    FGoals Rows;
    FBoard B{Rows,FVector::ZeroVector,true};
    const auto Main=[&](FVector Target,ERole Role)
    {
        if(!B.Pinned()||Rows[0].Role!=Role||!Rows[0].Pos.Equals(Target,.01))return false;
        for(int I=1;I<Rows.Num();++I)if(Rows[I].Priority)return false;
        return true;
    };
    B.Local(FVector(2500,0,0),ERole::Supply);
    if(!Rows.IsEmpty())return 1;
    B.Optional=false;B.Local(FVector(600,0,0),ERole::Mission);
    if(!Rows.IsEmpty())return 2;
    B.Optional=true;
    for(int I=0;I<20;++I)B.Add(FVector(300*I,0,0),ERole::Supply);
    B.Task(FVector(601,0,0),ERole::Defend);
    B.Task(FVector(3000,0,0),ERole::Exit);
    if(Rows.Num()!=Context||!Main(FVector(601,0,0),ERole::Defend))return 3;
    for(int I=0;I<8;++I)B.Add(FVector(600,0,(I+1)*512),ERole::Supply,false,Limit);
    if(Rows.Num()!=Limit||!FMath::IsNearlyEqual(Rows[Context].Pos.Z,512.))return 4;

    FRelayRun Run;
    Run.Stops={FVector(1600,0,0),FVector(0,550,0),FVector(8700,0,0)};
    Run.Step=FRelayRun::EStep::Fork;Run.Path.Via=0;Run.Path.Alternate=1;Run.Path.Finish=2;
    for(int I=0;I<3;++I)
    {
        Rows.Reset();
        Race(B,Run,FBreadcrumbs::EGoal::GateA,I==0?FBreadcrumbs::EFocus::Auto:
             I==1?FBreadcrumbs::EFocus::First:FBreadcrumbs::EFocus::Second);
        if(Rows.Num()!=2||!Main(Run.Stops[I==2?1:0],ERole::Mission))return 5;
    }
    Run.Step=FRelayRun::EStep::Finish;Rows.Reset();
    Race(B,Run,FBreadcrumbs::EGoal::GateA,FBreadcrumbs::EFocus::First);
    if(Rows.Num()!=1||!Main(Run.Stops[2],ERole::Exit))return 6;
    Run.Step=FRelayRun::EStep::Won;Rows.Reset();
    Race(B,Run,FBreadcrumbs::EGoal::Finish,FBreadcrumbs::EFocus::Auto);
    if(!Rows.IsEmpty())return 7;

    Skystep::FFlight Flight;
    Flight.Foot=FVector(4800,0,0);Flight.Bend=-84;Flight.Steps=4;
    if(!JumpPoint(Flight,B.Here,0).Equals(Flight.Launch())||
       !JumpPoint(Flight,Flight.Launch(),0).Equals(Flight.At(0))||
       !JumpPoint(Flight,Flight.At(1),2).Equals(Flight.At(2)))return 8;
    for(const FVector Axis:{FVector::ForwardVector,FVector::RightVector,-FVector::ForwardVector,-FVector::RightVector})
    {
        Flight.Direction=Axis;
        const FVector Side(-Axis.Y,Axis.X,0),Start=Flight.Launch(),First=Flight.At(0);
        const FVector Air=Start+Axis*280.+Side*48.+FVector(0,0,197);
        if(!JumpPoint(Flight,Air,0,Axis*340.+Side*35.).Equals(First)||
           !JumpPoint(Flight,First,0).Equals(First)||
           !JumpPoint(Flight,First,1).Equals(Flight.At(1))||
           !JumpPoint(Flight,Air,0,-Axis*300.).Equals(Start)||
           !JumpPoint(Flight,Air,0,Side*300.).Equals(Start)||
           !JumpPoint(Flight,Start+Side*205.,0,Axis*300.).Equals(Start)||
           !JumpPoint(Flight,Start-Axis*780.,0,Axis*300.).Equals(Start)||
           !JumpPoint(Flight,First+Axis*680.,0,-Axis*300.).Equals(Start))return 8;
    }

    FPassageTravel Road;
    PassagePlan::FSite Cut;
    Road.Ticket.Room=1;
    for(int I=0;I<9;++I)
    {
        Road.Cut=Road.Ticket.Venue=I;Cut.Dress(I);
        for(int K=0;K<3;++K)
        {
            Rows.Reset();Road.Done=K;
            Passage(B,Road,Cut);
            if(!Main(Cut.Switch[PassageBook::Switch(I,K)],ERole::Mission))return 9;
        }
    }
    Rows.Reset();Road.Pin=true;
    Passage(B,Road,Cut);
    if(!Main(Cut.Secret,ERole::Waypoint))return 10;
    Rows.Reset();Road.Found=true;
    Passage(B,Road,Cut);
    if(!Main(Cut.Switch[PassageBook::Switch(8,2)],ERole::Mission))return 11;
    Rows.Reset();Road.Done=3;
    Passage(B,Road,Cut);
    if(!Rows.IsEmpty())return 12;
    Road.Passing=true;Passage(B,Road,Cut);
    if(!Main(Cut.Landing,ERole::Exit))return 13;

    FOperaTravel Show;
    TheatrePlan::FSite Stage;
    Show.House=Show.Pass.Stage=1;Show.Pass.Show=Stage.Variant;
    Rows.Reset();Theatre(B,Show,Stage,0);
    if(!Main(Stage.Prelude[0],ERole::Mission))return 14;
    Show.Knots=2;Show.Pin=1;Rows.Reset();Theatre(B,Show,Stage,0);
    if(!Main(Stage.Secret[1],ERole::Waypoint))return 15;
    Rows.Reset();Theatre(B,Show,Stage,Playbill::Flag(1));
    if(!Main(Stage.Goal[1],ERole::Mission))return 16;

    FEstuaryTravel Ward;
    BasinPlan::FSite Garden;
    Rows.Reset();Basin(B,Ward,Garden,2,0,0);
    if(!Main(Garden.Ward[2].Start,ERole::Mission))return 17;
    Ward.Area=2;Ward.Done=1;Rows.Reset();Basin(B,Ward,Garden,2,0,0);
    if(!Main(Garden.Ward[2].Goal[1],ERole::Mission))return 18;
    Ward.Chest=true;Rows.Reset();Basin(B,Ward,Garden,2,0,0);
    if(!Main(Garden.Ward[2].Chest,ERole::Supply))return 19;

    FSummit Peak;
    Peak.Order.Zone=0;Peak.Seals.Mask=5;
    Rows.Reset();Peaks(B,Peak);
    if(!Main(Peak.Site(1),ERole::Mission))return 20;
    Peak.Seals.Mask=7;Rows.Reset();Peaks(B,Peak);
    if(!Rows.IsEmpty())return 21;
    auto& Team=Peak.Pair.Run;
    Team.Z=1;Team.Phase=0;Team.Links=0;
    Peaks(B,Peak);
    if(!Main(Peak.Site(Team.Partner(1,0)),ERole::Mission))return 22;
    Team.Charged=true;Rows.Reset();Peaks(B,Peak);
    if(!Main(Peak.Site(Team.Goal()),ERole::Mission))return 23;
    Team.Links=1;Rows.Reset();Peaks(B,Peak);
    if(!Rows.IsEmpty())return 24;
#endif
    return 0;
}
}
