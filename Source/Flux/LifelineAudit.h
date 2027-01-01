#pragma once
#include <initializer_list>
#include "LifelineRules.h"
#include "LifelineRescue.h"
#include "LifelineDeck.h"
#include "LifelineTactics.h"
#include "LifelineChart.h"
#include "LifelineLearner.h"
#include "LifelineAssist.h"
#include "LifelinePressure.h"
#include "LifelineConvoy.h"

namespace LifelineOps
{
namespace Audit
{
struct FChecks
{
    int Checks=0,Pairs=0,Bosses=0,Plans=0,Wins=0,Timeouts=0;
    int Sorties=0,Types=0,Shore=0;
    const char* Reason="none";
    bool Need(bool Value,const char* What)
    {
        ++Checks;
        if(!Value)Reason=What;
        return Value;
    }
};
inline bool AssistChecks(FChecks& C)
{
    namespace P=Paired;
    using Hint=P::EAdvice;
    for(int Bits=0;Bits<64;++Bits)
    {
        const bool Up=(Bits&1)!=0,Assigned=(Bits&2)!=0,Busy=(Bits&4)!=0;
        const bool Match=(Bits&8)!=0,Ready=(Bits&16)!=0,Breach=(Bits&32)!=0;
        const auto Kit=P::KitAdvice(Up,Assigned,Busy,Match,Ready);
        const auto Lance=P::StrikeAdvice(Up,Busy,Assigned,Match,Ready,Breach);
        if(!C.Need((Kit==Hint::Missing)==!Up&&(Lance==Hint::Missing)==!Up&&
            (Kit==Hint::Triage)==(Up&&Assigned&&Busy&&Match&&Ready)&&
            (Kit==Hint::Patched)==(Up&&Busy&&!Match)&&
            (Lance==Hint::Busy)==(Up&&Busy)&&
            (Lance==Hint::Disrupt)==(Up&&!Busy&&Assigned&&Match&&Ready&&Breach)&&
            (Lance==Hint::Guide)==(Up&&!Busy&&Assigned&&Match&&Ready&&!Breach),
            "radio explains the actual helper, patient and target"))return false;
    }
    for(int W=1;W<=2*Road::Stages;++W)
    {
        if(!C.Need(P::Available(W,true)==(W>=11)&&!P::Available(W,false)&&
            P::Radius(W)==(W>60?1575.f:1075.f),"paired support unlock and field kit radius"))return false;
    }
    // Keep the deliberate sequence. Automatic cover or a global order
    // must not consume a personal bonus.
    for(int Bits=0;Bits<16;++Bits)
    {
        const bool A=(Bits&1)!=0,B=(Bits&2)!=0,D=(Bits&4)!=0,E=(Bits&8)!=0;
        if(!C.Need(P::Ordered(A,B?EOrder::Cover:EOrder::Focus,D?2.f:0.f,EOrder::Cover)==(A&&B&&D)&&
            P::Ordered(A,B?EOrder::Focus:EOrder::Post,D?1.f:0.f,EOrder::Focus)==(A&&B&&D)&&
            P::Treat(A?1.f:0.f,!B,D,E,2.f)==(Bits==15)&&!P::Treat(2.f,false,true,true,1.f),
            "paired support standing order and urgent patient"))return false;
        if(!C.Need(P::Follow(A,B,D,E,450.*450.,-140.)==(Bits==15)&&
            P::Interrupt(A,B,D,E,1200.*1200.,135.*135.)==(Bits==15),
            "paired support needs sight, roles and a matching target"))return false;
    }
    return C.Need(P::Stabilize(0)==.95f&&P::Stabilize(1.8f)==1.8f&&P::FirstAid<1.9f&&
        !P::Follow(true,true,true,true,451.*451.,0)&&!P::Follow(true,true,true,true,0,141.)&&
        !P::Follow(true,true,true,true,0,-141.)&&!P::Interrupt(true,true,true,true,1201.*1201.,0)&&
        !P::Interrupt(true,true,true,true,0,136.*136.),
        "paired support cannot auto-revive, track through floors or reach across the map");
}
inline bool LearnerChecks(FChecks& C)
{
    using namespace LifelineHarbor;
    for(int Hz:{20,30,60,90,120,144,240})
    {
        FLanceLesson Lesson;
        const float Step=1.f/Hz;
        for(int I=0;I<Hz;++I)Lesson.Observe(Step,true);
        if(!C.Need(!Lesson.TryCall(true,true,17),"default learner never calls a lance"))return false;
        Lesson.Enabled=true;
        Lesson.Observe(Step,false);
        for(int I=0;I<Hz/4;++I)Lesson.Observe(Step,true);
        if(!C.Need(!Lesson.TryCall(true,true,17),"read the visible tip before acting"))return false;
        for(int I=0;I<Hz/2;++I)Lesson.Observe(Step,true);
        if(!C.Need(!Lesson.TryCall(false,true,17)&&!Lesson.TryCall(true,false,17)&&
            Lesson.TryCall(true,true,17)&&!Lesson.TryCall(true,true,18)&&Lesson.Attempts==1&&
            Lesson.Before==17&&Lesson.Frames==Hz+Hz/4+Hz/2&&Lesson.Exposed>1.65f,
            "one new controller action only while aimed and prompted"))return false;
    }
    for(int Bits=0;Bits<8;++Bits)
    {
        const bool Docked=(Bits&2)!=0,Returning=(Bits&1)!=0;
        const bool Guard=StayAtPad(Returning,Docked,(Bits&4)!=0);
        if(!C.Need(Guard==(Bits==1||Bits==3||Bits==7),"return-trip rescue pilot boundary"))return false;
    }
    if(!C.Need(InReach(1000.,-1.,false,false)&&!InReach(1500.,-1.,false,false)&&
        InReach(3400.,-1.,false,true)&&!InReach(4000.,1.,false,true)&&InReach(4400.,0.,true,false)&&
        !PatientTrigger(.319,0.,100.)&&PatientTrigger(.32,3.,100.)&&!PatientTrigger(1.,2.,1900.),
        "learner visibility and trigger delay"))return false;
    // Simulate one input update of latency. Integrate both real response
    // filters with hip fire and ADS. Orbit through all four quadrants.
    for(int Rate:{20,24,30,50,60,90,120})for(double Aim:{.48,1.})
    for(int Side:{-1,1})for(int Up:{-1,1})for(int Angle:{1,17,44,92,178})
    {
        FTrainingStick Control;
        FluxPad::FPair Prior{},Pending{};
        double X=Side*Angle,Y=Up*37.;
        const double Dt=1./Rate,SX=225.*Aim,SY=165.*Aim;
        bool Safe=true;
        for(int Tick=0;Tick<4*Rate;++Tick)
        {
            const auto Raw=Control.Move(X,Y,Prior.X,Prior.Y,SX,SY,Dt,.13);
            Safe=Safe&&std::isfinite(Raw.X)&&std::isfinite(Raw.Y)&&Raw.Radius()<=.840001;
            const auto Shaped=FluxPad::ClassicPair(Pending,.13,true);
            const auto Advance=FocusPad::Turn(Prior,Shaped,Dt,false);
            X-=Advance.Mean.X*SX*Dt;Y-=Advance.Mean.Y*SY*Dt;
            Prior=Advance.End;
            Pending=Raw;
        }
        if(!C.Need(Safe&&std::abs(X)<.22&&std::abs(Y)<.22,"bounded raw stick reaches visible target"))return false;
        Control.Center();
        if(!C.Need(Control.Move(0.,0.,0.,0.,SX,SY,Dt,.13).Radius()==0.,"neutral stick after chart"))return false;
    }
    return true;
}
inline bool ChartChecks(FChecks& C)
{
    // Include all four margins, corners, a lift cluster and a moving
    // column. A role must not obscure the local arrow or a tender stamp.
    for(int X=-300;X<=300;X+=60)for(int Y=-300;Y<=300;Y+=60)
    for(int Spread=0;Spread<2;++Spread)
    {
        FChartLabels Slots;
        for(int K=0;K<FChartLabels::Capacity;++K)
        {
            const double Half=K==0?12.:K<11?15.:10.;
            const double A=X+Spread*(13*K-70),B=Y+Spread*(9*K-50);
            const auto P=Slots.Next(A,B,Half);
            const double Rim=FChartLabels::Edge-Half;
            if(!C.Need(Slots.Count==K+1&&P.X>=-Rim&&P.X<=Rim&&P.Y>=-Rim&&P.Y<=Rim,
                       "chart marker inside frame"))return false;
            if(K==0&&!C.Need(P.X==FChartLabels::Limit(A,Rim)&&P.Y==FChartLabels::Limit(B,Rim),
                            "free player marker stays centered"))return false;
            for(int I=0;I<K;++I)
                if(!C.Need(!FChartLabels::Collides(P,Slots.Spots[I]),"overlapping chart labels"))return false;
        }
    }
    for(int Mask=0;Mask<32;++Mask)
    {
        const auto Cue=FieldCue((Mask&1)!=0,(Mask&2)!=0,(Mask&4)!=0,(Mask&8)!=0,(Mask&16)!=0);
        if(!C.Need(Cue==((Mask&1)?EFieldCue::Stay:(Mask&2)?EFieldCue::Aid:(Mask&4)?EFieldCue::Cut:
                   (Mask&8)?EFieldCue::Rush:(Mask&16)?EFieldCue::Rally:EFieldCue::Radio),"radio cue priority"))return false;
    }
    return C.Need(StartCue(1,6,2,true)==EStartCue::Camera&&StartCue(2,14,14,true)==EStartCue::Shoulder&&
        StartCue(1,5,5,true)==EStartCue::None&&StartCue(1,15,5,true)==EStartCue::None&&
        StartCue(1,9,1,true)==EStartCue::None&&StartCue(2,9,7,false)==EStartCue::None&&
        StartCue(3,8,8,true)==EStartCue::None&&StartCue(121,8,8,true)==EStartCue::None,"first quiet job only");
}
inline bool ConvoyChecks(FChecks& C)
{
    namespace Route=RescueRoute;
    if(!C.Need(Route::Covers(0.,0.,-62.,false,false)&&Route::Covers(111.,67.,-62.,false,false)&&
        !Route::Covers(159.,0.,-62.,false,false)&&Route::Covers(159.,0.,-62.,true,false)&&
        !Route::Covers(0.,116.,-62.,false,false)&&Route::Covers(0.,116.,-62.,true,false)&&
        !Route::Covers(0.,0.,-224.,false,false)&&!Route::Covers(0.,0.,112.,true,false)&&
        Route::Covers(0.,0.,-7.,false,true)&&!Route::Covers(0.,0.,-72.,false,true)&&
        !Route::Covers(0.,89.,29.,false,true)&&Route::Covers(0.,89.,29.,true,true),
        "tender hull, lens and floor isolation"))return false;
    for(int Bits=0;Bits<16;++Bits)
    {
        const bool Landed=Bits&1,Inside=Bits&2,Pinned=Bits&4,Sliding=Bits&8;
        if(!C.Need(Route::Slide(Landed,Inside,Pinned,Sliding,188.)==((Bits&7)==3)&&
            Route::Slide(Landed,Inside,Pinned,Sliding,190.)==(Bits==11),
            "a blocked or undocked tender cannot slide"))return false;
    }
    for(int Hz:{10,20,30,60,90,120,144,240})
    {
        const double Dt=1./Hz;
        double Gap=0.;
        for(int Frame=0;Frame<Hz*2&&Gap<282.;++Frame)
        {
            const double Step=Route::BerthStep(282.-Gap,Dt);
            if(!C.Need(Step>0.&&Step<=28.&&Step<=350.*Dt+.00001&&Gap+Step<=282.,
                "no jump during tender berth"))return false;
            Gap+=Step;
        }
        if(!C.Need(Gap==282.&&Route::BerthStep(5.,0.)==0.&&Route::BerthStep(5.,1.)==5.,
            "profiled berth reaches a stable stop"))return false;
    }
    for(int DX=-110;DX<=110;DX+=2)for(int DY=-48;DY<=56;DY+=2)
    {
        const bool Badge=DX+9>=-31&&DX-9<=31&&DY+9>=0&&DY-9<=5;
        const bool Label=DX+55>=-31&&DX-55<=31&&DY-13>=0&&DY-34<=5;
        if(!C.Need((!Badge||CoversBar(DX,DY,0.))&&(!(Badge||Label)||CoversBar(DX,DY,55.))&&
            CoversBar(DX,DY,55.)==CoversBar(-DX,DY,55.)&&!CoversBar(DX,66,55.),
            "badge and revive label leave room for hostile health"))return false;
    }
    {
        // Standby and launch at 1080p. The original 129 readout sat at
        // (924,315) between the CLEAR RING and MARKED backings.
        constexpr float Row=BeaconRow(616.f,241.f,1280.f,720.f,36.f,true);
        constexpr auto Fresh=HitPoint(616.,210.,616.,Row,241.,.65,1280.,720.,false);
        constexpr auto Prior=HitPoint(616.,168.,616.,Row,241.,.38,1280.,720.,false);
        constexpr auto Unmarked=HitPoint(616.,210.,616.,-1.,241.,.65,1280.,720.,false);
        if(!C.Need(Row==222.f&&!ShowKite(Row,241.f,true)&&ShowKite(Row,241.f,false)&&
            ShowKite(Row,258.f,true)&&Fresh.X==616.&&Fresh.Y+36.<Row-34.&&Prior.Y+34.<Fresh.Y&&
            Unmarked.X==616.&&Unmarked.Y==210.&&BeaconRow(616.f,241.f,1280.f,720.f,36.f,false)<0.f,
            "lift total clears the command, mark and fading prior hit"))return false;
    }
    for(int Width:{1280,1600,1920})for(int Height:{720,960})
    for(int X:{92,364,616,820,930,1188})for(int Y:{104,241,302,383,528})
    for(int Alert:{0,1})for(int Burst:{0,1,2})
    {
        const double Row=BeaconRow(float(X),float(Y),float(Width),float(Height),36.f,true);
        const auto At=HitPoint(X,Y-36.-Burst*25.,X,Row,Y,.65-Burst*.27,Width,Height,Alert!=0);
        const bool ClearX=At.X<=X-154.||At.X>=X+154.;
        const bool ClearY=At.Y+36.<Row-34.&&At.Y+36.<Y-24.;
        if(!C.Need((ClearX||ClearY)&&At.X>=64.&&At.X<=Width-64.&&
            At.Y>=ReadoutFloor(At.X,Width,Alert!=0)&&At.Y+36.<Height-120.,
            "damage stays outside side panels and mission tags"))return false;
    }
    if(!C.Need(Route::Stops(1)==1&&Route::Stops(4)==2&&Route::Stops(9)==3&&
        Route::Stops(10)==5&&Route::Stops(11)==4&&Route::Stops(120)==6&&
        Route::Budget(1)==151&&Route::Budget(6)==631,"crew progression and reserve"))return false;
    if(!C.Need(Route::Return(false,2260)&&!Route::Return(false,2200)&&
        Route::Return(true,1300)&&!Route::Return(true,1060)&&
        Route::Travel(120,false)>Route::Travel(120,true),"skiff recall hysteresis"))return false;
    for(int Wave=1;Wave<=240;++Wave)
    {
        const int Count=Route::Stops(Wave);
        if(!C.Need(Count>=1&&Count<=6&&Route::Endurance(Wave,1)>3000.f&&
            Route::Endurance(Wave,1000)==Route::Endurance(Wave,71),"route length and boss bounds"))return false;
        for(int Mask=0;Mask<(1<<Count);++Mask)
        {
            Route::FTrip Trip;
            Trip.Count=Count;
            if(!C.Need(!Trip.Change()&&!Trip.Commit()&&!Trip.Moving(),"rescue waits for both jobs"))return false;
            Trip.Started=true;
            int Stores=0;
            for(int I=0;I<Count;++I)
            {
                const bool Supply=!!(Mask&(1<<I));
                if(!C.Need(Trip.Moving()&&!Trip.Chosen&&!Trip.Embarked&&!Trip.Supply&&
                    Trip.Change()&&Trip.Change()&&(!Supply||Trip.Change())&&Supply==Trip.Supply&&
                    Route::Work(Wave,I,true)!=Route::Work(Wave,I,false)&&
                    Route::Distance(Wave,I,true)>Route::Distance(Wave,I,false),"distinct alternate rescue"))return false;
                if(!C.Need(!Trip.Complete(true,true,false)&&Trip.Commit()&&!Trip.Change()&&!Trip.Commit()&&
                    !Trip.Complete(true,true,false),"crew and depot lock when entering"))return false;
                Trip.Embarked=true;Stores+=int(Supply);
                if(!C.Need(!Trip.Complete(false,true,false)&&!Trip.Complete(true,false,false)&&
                    !Trip.Complete(true,true,true)&&Trip.Complete(true,true,false)&&
                    Trip.Done==I+1&&Trip.Stores==Stores,"all hands present and guard defeated"))return false;
            }
            if(!C.Need(Trip.Delivered()&&!Trip.Change()&&!Trip.Commit()&&!Trip.Complete(true,true,false)&&
                Trip.Stores==Stores,"rescue pays once"))return false;
        }
    }
    return true;
}
inline bool RescueChecks(FChecks& C)
{
    FRescueGrid G;
    G.Ready[0]=G.Ready[Wing]=true;
    G.Left[1]=14;G.Left[2]=10;
    G.Touch[Wing][1]=G.Touch[0][2]=true;
    const auto Split=G.Assign({});
    if(!C.Need(Split.To[Wing]==1&&Split.To[0]==2,"simultaneous hands-on rescue"))return false;
    G.Ready[Wing]=false;G.Left[Wing]=6;G.Ready[1]=true;G.Left[1]=0;
    G.Touch[1][Wing]=true;
    const auto Pair=G.Assign(Split);
    if(!C.Need(Pair.To[1]==Wing&&Pair.To[0]==2,"independent pair rescue"))return false;
    G.Pressure=true;
    if(!C.Need(G.Assign(Pair).To[0]==-1,"reserve a covering gun"))return false;
    G.Left[2]=3.5f;
    if(!C.Need(G.Assign(Pair).To[0]==2,"last chance triage"))return false;
    G.Ready[1]=false;G.Left[1]=7;
    if(!C.Need(G.Assign(Pair).To[0]==Wing,"fallen helper reassigned to operator"))return false;
    G=FRescueGrid{};
    G.Ready[0]=G.Ready[1]=G.Ready[Wing]=true;G.Left[2]=9;
    G.Travel[0][2]=650;G.Travel[1][2]=360;
    const auto Nearby=G.Assign({});
    G.Travel[0][2]=515;
    if(!C.Need(Nearby.To[1]==2&&G.Assign(Nearby).To[1]==2,"distance jitter must not steal a job"))return false;
    G.Travel[1][2]=-1;
    if(!C.Need(G.Assign(Nearby).To[0]==2,"reassign around a closed route"))return false;
    if(!C.Need(LiftPriority(1,true,false,false,false)>LiftPriority(1,false,true,true,true)&&
        LiftPriority(2,false,true,true,true)>LiftPriority(2,true,false,false,false),"different defensive roles"))return false;
    for(int Fallen=0;Fallen<16;++Fallen)
    for(int Access=0;Access<16;++Access)
    for(int Hands=0;Hands<8;++Hands)
    for(int Danger=0;Danger<2;++Danger)
    {
        G=FRescueGrid{};G.Pressure=Danger!=0;
        for(int I=0;I<=Wing;++I)
        {
            G.Ready[I]=(Fallen&(1<<I))==0;
            G.Left[I]=G.Ready[I]?0.f:float(8+I);
            for(int J=0;J<=Wing;++J)
            {
                G.Touch[I][J]=(Hands&(1<<J))!=0;
                G.Travel[I][J]=(Access&(1<<I))?200.f+I*50.f:-1.f;
            }
        }
        const auto Next=G.Assign(Split);
        int Patients=0;
        for(int I=0;I<=Wing;++I)
        {
            const int J=Next.To[I];
            if(J<0)continue;
            if(!C.Need(J<=Wing&&I!=J&&G.Ready[I]&&G.Left[J]>0&&!(Patients&(1<<J))&&
               (I==Wing?G.Touch[I][J]:G.Travel[I][J]>=0),"invalid or duplicate assignment"))return false;
            Patients|=1<<J;
        }
        if(G.Left[Wing]>0&&((~Fallen)&Access&7))
            if(!C.Need(Next.Duty(Wing)>=0,"missed available operator rescue"))return false;
    }
    return true;
}
inline bool PatrolChecks(FChecks& C)
{
    namespace P=PatrolRules;
    for(int W=1;W<=Road::Stages*2;++W)
    {
        const int G=P::TierAt(W);
        const int N=P::Posts(W);
        if(!C.Need(G>=0&&G<=5&&G>=P::TierAt(W-1)&&N>=0&&N<=2&&P::Warning(G)>=1.5f&&
            P::TroopScale(G)>=1.f&&P::TroopScale(G)<=2.6f&&P::LeaderScale(G)>=1.f&&P::LeaderScale(G)<2.4f,
            "bounded patrol tiers and warning"))return false;
        if(!C.Need(W>=3||(G==0&&N==0&&P::TroopScale(G)==1&&P::LeaderScale(G)==1),
            "introduction stays unchanged"))return false;
        for(int Role=0;Role<Wing;++Role)
        {
            const float Ordinary=P::TeamScale(G,Role,false),Urgent=P::TeamScale(G,Role,true);
            if(!C.Need(Ordinary>=1.f&&Urgent>=Ordinary&&Urgent<5.f&&(G!=0||Urgent==1.f),
                "targeted squad contribution"))return false;
        }
        for(int Roll=0;Roll<10;++Roll)
        for(int Mask=0;Mask<8;++Mask)
        {
            const bool Dock=Mask&1,Relief=Mask&2,Hard=Mask&4;
            const auto Style=P::Pattern(W,Roll,Dock,Hard);
            const auto Total=P::BodyCount(G,3,Hard,Relief,Dock);
            const float Delay=P::Gap(G,Roll,Relief,Dock);
            if(!C.Need(Total>=2&&Total<=5&&Delay>=.75f&&Delay<=1.5f&&
               (Roll>0||Style==P::EPattern::Column)&&
               (Style!=P::EPattern::Boarding||(Dock&&W>=5))&&
               (G==0||(Relief?(Total==2&&Delay>1.4f):Total>=3)),
               "staggered reinforcements and relief"))return false;
        }
    }
    for(int Count=0;Count<=3;++Count)
    {
        const float Full=P::Net(Count,false,false),Crit=P::Net(Count,true,false);
        const float Jam=P::Net(Count,false,true),Both=P::Net(Count,true,true);
        if(!C.Need(Full>.25f&&Full<=Crit&&Crit<=Jam&&Jam<=Both&&Both<=1.f&&
            (Count?Full<Both:Full==1.f),"link penetration, disruption and high burst"))return false;
        if(!C.Need(P::Net(Count+1,false,false)<=Full&&
            1000000.f*Full>250000.f&&P::Net(99,true,true)==P::Net(2,true,true),
            "guard mitigation never grants immunity"))return false;
    }
    for(int Mask=0;Mask<32;++Mask)
        if(!C.Need(P::Live(!(Mask&1),Mask&2?2351.*2351.:2350.*2350.,Mask&4?1.f:0.f,
            Mask&8?1.f:0.f,Mask&16?1.f:0.f)==(Mask==0),"line, range, stun, mark and disruption"))return false;
    if(!C.Need(P::Ease(3,.25f,false)&&P::Ease(1,1.f,false)&&P::Ease(3,1.f,true)&&
        !P::Ease(2,.6f,false),"give a wounded squad room for aid"))return false;
    constexpr int Rates[]={20,30,60,90,120,144,240};
    for(int Hz:Rates)
    {
        float Previous=0;
        for(int Step=0;Step<=Hz;++Step)
        {
            const float Part=P::Sprint(float(Step)/(P::LungeTime*Hz));
            if(!C.Need(Part>=Previous&&Part<=1.f&&(Part-Previous)*870.f<=1981.f/Hz,
                "rush follows a continuous lane"))return false;
            Previous=Part;
        }
        if(!C.Need(Previous==1.f,"rush finishes inside zone"))return false;
    }
    return true;
}
inline bool StanceChecks(FChecks& C)
{
    using Pose=FCrewStance;
    for(int Sign:{-1,1})
    {
        const double Side=Sign*142.;
        if(!C.Need(Pose::Crosses(15.,Side,-Sign*520.,140.)&&
            Pose::Crosses(500.,0.,Sign*750.,145.)&&
            !Pose::Crosses(500.,Side,Sign*530.,140.)&&
            !Pose::Crosses(500.,Side,0.,140.)&&
            !Pose::Crosses(11.,0.,0.,140.)&&!Pose::Crosses(636.,0.,0.,140.)&&
            !Pose::Crosses(200.,0.,0.,115.)&&!Pose::Crosses(200.,0.,0.,193.),
            "only lower for a near shot-line crossing"))return false;
    }
    for(int Hz:{20,30,60,90,120,144,240})
    {
        const float Dt=1.f/Hz;
        Pose S;
        for(int Tick=0;Tick<Hz;++Tick)
        {
            const float Before=S.Duck;
            S.Step(Dt,Tick%2?67.*67.:30.*30.,true,false,false);
            if(!C.Need(S.Planted&&S.Duck>=Before&&S.Duck-Before<=7.501f*Dt,
                "guard crouch transitions smoothly through speed jitter"))return false;
        }
        if(!C.Need(S.Duck==.76f,"guard settles"))return false;
        S.Obstructed();
        for(int Tick=0;Tick<Hz;++Tick)
        {
            const float Before=S.Duck;
            S.Step(Dt,0,true,false,false);
            if(!C.Need(S.Duck>=0&&S.Duck<=.76f&&Before-S.Duck<=4.001f*Dt&&
                (!(Tick>Hz/4&&Tick<Hz/2)||S.Duck==0.f),
                "blocked muzzle can clear cover"))return false;
        }
        if(!C.Need(S.Duck==.76f&&S.Peek==0,"guard returns after clearing cover"))return false;
        S.Obstructed();
        for(int Tick=0;Tick<Hz/2;++Tick)
            S.Step(Dt,420.*420.,false,false,true);
        if(!C.Need(!S.Planted&&S.Duck==.90f,
            "shot line has priority over peeking"))return false;
        for(int Tick=0;Tick<Hz/2;++Tick)
            S.Step(Dt,0,false,true,true);
        if(!C.Need(S.Duck==.76f,"active treatment keeps the contact pose"))return false;
        for(int Tick=0;Tick<Hz;++Tick)
            S.Step(Dt,450.*450.,false,false,false);
        if(!C.Need(S.Duck==0.f&&!S.Planted&&S.Peek==0&&S.Rest==0&&S.Clearance==0,
            "turning away clears the crouch"))return false;
    }
    return true;
}
inline bool TacticalChecks(FChecks& C)
{
    if(!StanceChecks(C))return false;
    for(int Bits=0;Bits<64;++Bits)
    {
        FLancePrompt Prompt;
        for(int K=0;K<70;++K)
            Prompt.Step(.1f,(Bits&1)!=0,(Bits&2)!=0,(Bits&4)!=0,(Bits&8)?2:1,
                (Bits&16)?1.f:0.f,(Bits&32)?1:0);
        if(!C.Need(Prompt.Visible()==(Bits==11),
            "lift tip requires a visible target, quiet radio and ready charges"))return false;
    }
    for(int Hz:{20,30,60,90,120,144,240})
    {
        FLancePrompt Prompt;
        const float Dt=1.f/Hz;
        auto Run=[&](int Frames,bool Alert=false)
        {
            for(int K=0;K<Frames;++K)Prompt.Step(Dt,true,true,Alert,2,0,0);
        };
        Run(Hz*5);
        if(!C.Need(!Prompt.Visible(),"ordinary contests keep standard controls"))return false;
        // A real clear or stepping off the lift restarts the timer. A
        // sub-second handoff hides guidance while preserving combat time.
        for(int K=0;K<=Hz;++K)Prompt.Step(Dt,false,true,false,2,0,0);
        Run(Hz*5);
        if(!C.Need(!Prompt.Visible(),"a clear ring restarts the intro delay"))return false;
        for(int K=0;K<Hz/2;++K)Prompt.Step(Dt,false,true,false,2,0,0);
        if(!C.Need(!Prompt.Visible()&&!Prompt.Soon()&&Prompt.ContestedTime>4.9f,
            "a short intruder handoff hides the hint and saves progress"))return false;
        Run(Hz*2);
        if(!C.Need(Prompt.Visible(),"stalled lift suggests an available strike"))return false;
        const float Left=Prompt.Left;
        Run(Hz,true);Run(Hz/2);
        if(!C.Need(!Prompt.Visible()&&Prompt.Left==Left,
            "busy radio suppresses a suggestion without consuming it"))return false;
        Run(Hz);
        if(!C.Need(Prompt.Visible()&&Prompt.Left<Left,"radio settles before resuming"))return false;
        FLancePrompt Answered=Prompt;
        Answered.Used();
        Answered.Step(Dt,true,true,false,2,0,0);
        Run(Hz*8);
        if(!C.Need(!Prompt.Visible()&&!Answered.Visible()&&Prompt.Left==0.f&&Answered.Left==0.f,
            "one short lift tip ends on use or expiry"))return false;
        for(int Case=0;Case<4;++Case)
        {
            FLancePrompt Refill;
            int Shown=0;
            for(int K=0;K<8*Hz;++K)
            {
                const float Remaining=8.f-K*Dt;
                const float Wait=Case==0?0.f:Remaining;
                const int Charges=Case==1?2:Case==3?0:1;
                Refill.Step(Dt,true,true,false,Charges,Wait,0,Remaining);
                if(Refill.Soon())++Shown;
                if(!C.Need(!Refill.Visible()&&Refill.Left==4.5f&&(!Refill.Soon()||
                    (Remaining<=2.5f&&Charges>=1&&Refill.Delay>0)),
                    "cooldown preview cannot spend the ready hint"))return false;
            }
            if(!C.Need(Case==3?Shown==0:Shown>=2*Hz,"preview needs at most one missing charge"))return false;
            Refill.Step(Dt,true,true,false,2,0,0,0);
            if(!C.Need(Refill.Visible()&&!Refill.Soon(),"preview hands off to the ready action"))return false;
            Refill.Step(Dt,false,true,false,2,0,0,0,false);
            if(!C.Need(!Refill.Visible()&&!Refill.Soon()&&Refill.ContestedTime==0,
                "leaving the lift always restarts the delay"))return false;
        }
    }
    using AimPoint=ERescueBearing;
    if(!C.Need(AidBearing(0.,0.)==AimPoint::Here&&AidBearing(0.,39.)==AimPoint::Here&&
        AidBearing(40.,0.)==AimPoint::Ahead&&AidBearing(-41.,40.)==AimPoint::Behind&&
        AidBearing(10.,-700.)==AimPoint::Left&&AidBearing(-700.,701.)==AimPoint::Right,
        "offscreen rescue bearing"))return false;
    for(int X=-5;X<=5;++X)
    for(int Y=-5;Y<=5;++Y)
    {
        const auto Dir=AidBearing(X*100.,Y*100.);
        const auto Reverse=AidBearing(-X*100.,-Y*100.);
        if(!C.Need(Dir==AimPoint::Here?X==0&&Y==0:Dir==AimPoint::Ahead?Reverse==AimPoint::Behind:
            Dir==AimPoint::Behind?Reverse==AimPoint::Ahead:Dir==AimPoint::Left?Reverse==AimPoint::Right:
            Reverse==AimPoint::Left,"opposite rescue bearings"))return false;
    }
    // The six analog sectors wrap through north. Once a direction is
    // chosen a little drift cannot commit the neighbour on release.
    for(int K=0;K<CallCount;++K)
    for(int Side=-1;Side<=1;Side+=2)
    {
        auto Pick=[&](double Gap,bool Latched)
        {
            double A=K+Side*Gap;
            if(A>3.)A-=CallCount;
            return WheelChoice(A,ECall(K),Latched);
        };
        const auto Other=ECall((K+Side+CallCount)%CallCount);
        if(!C.Need(Pick(.49,false)==ECall(K)&&Pick(.54,false)==Other&&
            Pick(.54,true)==ECall(K)&&Pick(.62,true)==Other,"wheel edge hysteresis"))return false;
    }
    if(!C.Need(HoldForRadio>.1f&&HoldForRadio<.19f,"quick tap separation"))return false;
    for(int To=-1;To<Wing;++To)
    {
        for(int Step=-8;Step<=8;++Step)
        {
            const int Next=ChangeRecipient(To,Step);
            if(!C.Need(Next>=-1&&Next<Wing&&ChangeRecipient(Next,-Step)==To,
                "stable radio recipient wrap"))return false;
        }
        for(int K=0;K<CallCount;++K)
        {
            const ECall Call=ECall(K);
            const bool Support=Call==ECall::Shelters||Call==ECall::Barrage;
            if(!C.Need(RecipientFor(Call,To)==(Support?-1:To),"radio support cannot become a personal order"))return false;
        }
    }
    for(int TeamTask=0;TeamTask<4;++TeamTask)for(int Job=0;Job<4;++Job)
    {
        FAssignment Order{EOrder(Job),.5f};
        if(!C.Need(Order.Follow(EOrder(TeamTask))==EOrder(Job)&&!Order.Advance(.25f,true)&&
            Order.Advance(.25f,true)&&Order.Follow(EOrder(TeamTask))==EOrder(TeamTask)&&
            !Order.Advance(.25f,true),"order expires once and resumes team task"))return false;
        Order.Left=1.f;
        if(!C.Need(Order.Advance(.1f,false)==(EOrder(Job)==EOrder::Focus),"focus ends on target loss only"))return false;
    }
    for(int W=1;W<=Road::Stages*2;++W)
    {
        const auto Route=Plan(351,W,0);
        const float Span=Road::RadioPeriod(W);
        if(!C.Need(Recharge(W,0,Span-1.f)==1.f&&Recharge(W,2,Span+1.f)==0.f&&
                   Recharge(W,3,0)==0.f,"route charge countdown"))return false;
        for(int Prism=0;Prism<=1;++Prism)
        for(int Home=0;Home<=Wing;++Home)
        {
            FManifest Work;Work.Time=Route.Time;
            Work.Complete(EStage::First);
            if(Prism)Work.Bonus();
            Work.Complete(EStage::Second);Work.Intercept();
            Work.Depart(Route.Hold,Route.Hold,true,false);
            const auto Paid=Pay(Work,Home,Route.Pressure);
            if(!C.Need(Paid.Freight+Road::Risk(W)==FreightAtLift(W,Route.Pressure,Prism!=0,Home==Wing),
                "extraction forecast differs from payout"))return false;
            for(int Stores=0;Stores<=RescueRoute::Stops(W);++Stores)
            {
                FManifest Delivered=Work;
                Delivered.Load+=Stores;
                const auto Account=Breakdown(W,Route.Pressure,Prism!=0,Home==Wing,Stores);
                if(!C.Need(Account.Total()==Pay(Delivered,Home,Route.Pressure).Freight+Road::Risk(W)&&
                    Account.Jobs==2&&Account.Warden==2&&Account.Depots==Stores&&Account.Prism==Prism*3&&
                    Account.Crew==int(Home==Wing),"receipt tallies all freight sources"))return false;
            }
        }
    }
    for(int Role=0;Role<Wing;++Role)
    for(int I=0;I<4;++I)
    for(int M=0;M<32;++M)
    {
        const bool Assigned=(M&1)!=0,Dock=(M&2)!=0,Sprint=(M&4)!=0,Crisis=(M&8)!=0,Recovering=(M&16)!=0;
        const auto Mode=EOrder(I);
        const auto P=Formation(Role,Mode,Dock,Assigned,Sprint,Crisis,Recovering);
        if(!C.Need(Assigned?P==EPosture::Treat:
            Mode==EOrder::Post?P==EPosture::Guard:
            Dock?P==(Role==0?EPosture::Standard:Role==1?EPosture::Screen:EPosture::Watch):
            Recovering?P==EPosture::Return:
            Mode==EOrder::Focus?P==EPosture::Standard:
            Sprint&&Mode==EOrder::Rally?P==EPosture::Trail:
            Crisis?P==(Role==0?EPosture::Guard:Role==1?EPosture::Screen:EPosture::Watch):
            P==EPosture::Standard,"roaming assignment priority"))return false;
        if(!C.Need(ClearLane(Role,180.,-60.,0.,Assigned)==(Assigned?0:-1)&&
            ClearLane(Role,180.,60.,0.,Assigned)==(Assigned?0:1)&&
            ClearLane(Role,180.,0.,0.,false)==(Role==2?-1:1)&&
            !ClearLane(Role,180.,0.,190.,false)&&!ClearLane(Role,-170.,0.,0.,false)&&
            !ClearLane(Role,750.,0.,0.,false),"avoid sightline without abandoning treatment"))return false;
    }
    if(!C.Need(EscortPriority(1,true,false,false)>EscortPriority(2,true,false,false)&&
        EscortPriority(2,false,true,false)>EscortPriority(1,false,true,false)&&
        EscortPriority(1,false,false,true)>EscortPriority(0,false,false,true),"escort roles"))return false;
    for(int Mask=0;Mask<256;++Mask)
    {
        const bool Cast=InterruptReady(!!(Mask&1),!!(Mask&2),!!(Mask&4),!!(Mask&8),!!(Mask&16),!!(Mask&32),!!(Mask&64),!!(Mask&128));
        const bool Automatic=(Mask&1)&&!(Mask&2);
        const bool Ready=(Mask&248)&&!(Mask&4);
        if(!C.Need(Cast==(!Automatic||Ready),"breacher waits for a committed threat or order"))return false;
    }
    for(int Role=0;Role<Wing;++Role)
    {
        const auto Maximum=EscortPriority(Role,true,false,false)+Protect(Role,true,true,true,true)+
            LiftPriority(Role,true,true,true,true)+6600+int(Range(Role));
        if(!C.Need(Maximum<30000,"focus outranks escort fire"))return false;
    }
    return C.Need(Protect(1,false,true,false,false)>Protect(2,false,true,false,false)&&
        Protect(2,false,false,true,true)>Protect(1,false,false,true,true)&&
        Protect(0,true,false,false,false)>Protect(0,false,true,true,true),"role-specific cover");
}
inline bool Verify(FChecks& C)
{
    if(!AssistChecks(C)||!LearnerChecks(C)||!ChartChecks(C)||!ConvoyChecks(C)||!RescueChecks(C)||!TacticalChecks(C)||!PatrolChecks(C))return false;
    if(!C.Need(PosePeriod(900.*900.,-1.,false)==0&&PosePeriod(2400.*2400.,1.,false)==0&&
               PosePeriod(2000.*2000.,-1.,false)==.05f&&PosePeriod(4000.*4000.,1.,false)<=.034f&&
               PosePeriod(1600.*1600.,1.,true)==.05f,"presentation cadence"))return false;
    bool Roster[145]={};
    for(int W=1;W<=Road::Stages;++W)
    {
        const auto& Group=Road::Group(W);
        // Cover every residue of the random second seat. The opening
        // specialist must survive both the guest cap and healer exclusion.
        for(unsigned Ticket=0;Ticket<7;++Ticket)
        {
            const unsigned Roll=Ticket==6?~0u:Ticket;
            const int First=Road::Seat(W,0,Roll),Second=Road::Seat(W,1,Roll);
            const int Third=Road::Seat(W,2,Roll);
            if(!C.Need(Road::Ordinary(First)&&Road::Ordinary(Second)&&Third==Road::Lead(W,0)&&
               (Road::Base(Third)!=10||(First!=10&&Second!=10)),"opening guest displaced by regular"))return false;
        }
        for(const int K:Group.Regular)
        {
            if(!C.Need(Road::Ordinary(K),"invalid stock host"))return false;
            Roster[K]=true;
        }
        int Visitors=0;
        for(int I=0;I<20;++I)
        {
            const int K=Road::Seat(W,I,Mix(unsigned(I+W)));
            if(!C.Need(K>=0&&K<145&&Road::Ordinary(Road::Base(K)),"invalid reinforcement seat"))return false;
            for(int J=0;J<4;++J)if(Group.Visitor[J]==K)Visitors|=1<<J;
            Roster[K]=true;
        }
        if(!C.Need(Visitors==15,"unreachable visitor")||
           !C.Need(Road::Stage(W+Road::Stages)==W&&Road::Cycle(W+Road::Stages)==1,"campaign wrap")||
           !C.Need(Road::Veteran(W+1)==W/10,"chapter progression")||
           !C.Need(Road::Browse(Road::Browse(W,10),-10)==W&&Road::Browse(Road::Browse(W,1),-1)==W,"chart controls")||
           !C.Need(!Road::Final(W)||Plan(1000,W,0).Boss==Group.Warden,"sector warden"))return false;
    }
    for(bool Used:Roster)C.Types+=int(Used);
    if(!C.Need(C.Types==38,"enemy coverage"))return false;
    for(int K:Road::GuestsById)if(!C.Need(Roster[K],"missing guest"))return false;
    constexpr unsigned Seeds[]={0u,1u,757u,9861331u,0x80000000u,0xffffffffu};
    for(unsigned Seed:Seeds)for(int Lap=0;Lap<3;++Lap)
    {
        bool Visited[Breakshore::Count]={};
        int Tides[4]={};
        for(int W=1;W<=Road::Stages;++W)
        {
            const int Oper=Lap*Road::Stages+W;
            const auto A=Road::Draw(Seed,Oper),B=Road::Draw(Seed,Oper);
            if(!C.Need(A.Area>=0&&A.Area<Breakshore::Count&&!Visited[A.Area],"unique district")||
               !C.Need(A.Area==B.Area&&A.Layout==B.Layout&&A.Selector==B.Selector,"pinned district")||
               !C.Need(Breakshore::Card(A.Layout,A.Selector)==A.Area,"arena selector")||
               !C.Need(Road::Seaward(Oper)==(Road::Coast(A.Area)>0),"shore schedule"))return false;
            Visited[A.Area]=true;++Tides[Road::Coast(A.Area)];++C.Sorties;
            C.Shore+=int(Road::Seaward(W));
        }
        if(!C.Need(Tides[0]==90&&Tides[1]==10&&Tides[2]==10&&Tides[3]==10,"beach, sea and channels"))return false;
    }
    bool Pairs[JobCount][JobCount]={};
    bool Bosses[36]={};
    for(int I=1;I<=4096;++I)
    {
        const int Wave=1+(I%114);
        const auto P=Plan(unsigned(I),Wave,0);
        if(!C.Need(P.Jobs[0]!=P.Jobs[1],"duplicate jobs")||
           !C.Need(P.Seed==Plan(unsigned(I),Wave,0).Seed,"unstable plan")||
           !C.Need(P.Seed!=Plan(unsigned(I),Wave,1).Seed,"retry plan")||
           !C.Need(P.Hold>0&&P.Hold<23&&P.Time>185&&P.Time<280,"clock bounds")||
           !C.Need(P.Boss>=5&&P.Boss<=32,"boss bounds"))return false;
        Pairs[int(P.Jobs[0])][int(P.Jobs[1])]=true;
        Bosses[P.Boss]=true;++C.Plans;
    }
    for(auto& Row:Pairs)for(bool Used:Row)C.Pairs+=Used?1:0;
    for(bool Used:Bosses)C.Bosses+=Used?1:0;
    if(!C.Need(C.Pairs==12&&C.Bosses==15,"plan coverage"))return false;
    const int Rates[]={20,30,60,90,120,144,240};
    for(int Hz:Rates)for(int Route=0;Route<6;++Route)for(int Side=0;Side<2;++Side)
    {
        const float Dt=1.f/Hz;
        const float Hold=14.f+1.5f*Route;
        FManifest R;R.Time=195.f;
        if(!C.Need(!R.Intercept()&&!R.Bonus()&&!R.Depart(30.f,Hold,true,false),"skip blocked")||
           !C.Need(!R.Spend(3)&&R.Spend(2)&&!R.Spend(1)&&R.OrderCharge==0,"radio check")||
           !C.Need(R.Complete(EStage::First)&&!R.Complete(EStage::First),"first dispatch")||
           !C.Need(!Side||(R.Bonus()&&!R.Bonus()),"single detour")||
           !C.Need(R.Complete(EStage::Second)&&R.Intercept()&&!R.Intercept(),"warden dispatch"))return false;
        for(int I=0;I<Hz*4;++I)
        {
            R.Clock(Dt);
            if(R.Depart(Dt,Hold,I%2==0,I%2==0))return C.Need(false,"illegal boarding");
        }
        if(!C.Need(R.Hold==0,"unattended or blocked"))return false;
        int Step=0;
        while(Step<Hz*30&&R.Running())
        {
            ++Step;R.Clock(Dt);R.Depart(Dt,Hold,true,false);
        }
        if(!C.Need(R.Reason==EEnd::Lift&&Step<=Hz*Hold+2&&Step+1>=Hz*Hold,"frame rate independence")||
           !C.Need(!R.Bonus()&&!R.Finish(EEnd::Wipe)&&!R.Depart(10,Hold,true,false),"settled latch"))return false;
        const auto PayWhole=Pay(R,3,Route);
        if(!C.Need(PayWhole.Freight==5+3*Side+Route/2&&PayWhole.Freight==Pay(R,2,Route).Freight+1,"pay scale"))return false;
        ++C.Wins;
        FManifest L;L.Time=Dt;L.Stage=EStage::Lift;L.Load=9;L.Hold=Hold-Dt;
        if(!C.Need(L.Clock(Dt)&&!L.Depart(Dt,Hold,true,false)&&Pay(L,3,Route).Freight==0,"timeout precedence"))return false;
        ++C.Timeouts;
    }
    for(int Rank=0;Rank<5;++Rank)
        if(!C.Need(Tier(Next(Rank)-1)==Rank&&Tier(Next(Rank))==Rank+1,"tier thresholds"))return false;
    for(int Human=0;Human<60;++Human)for(int A=0;A<Wing;++A)
    {
        if(!C.Need(Officer(A,Human)!=Human&&Gun(A)>=0&&Range(A)>1300.f&&Magazine(A)>0,"crew configuration"))return false;
        for(int B=A+1;B<Wing;++B)
            if(!C.Need(Officer(A,Human)!=Officer(B,Human)&&Gun(A)!=Gun(B),"distinct teammates"))return false;
    }
    return C.Need(Bump(BankCap-1,30)==BankCap&&Bump(0,3)==3,"saturating bank");
}
}
}
