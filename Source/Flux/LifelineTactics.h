#pragma once
#include "LifelineRules.h"

namespace LifelineOps
{
// Signed sector units. Keep the previous sector through five degrees of
// stick jitter. The first selection uses the closest of all six orders.
constexpr ECall WheelChoice(double Units,ECall Previous,bool Latched)
{
    const double Turn=Units<0.?Units+CallCount:Units;
    double Distance=Turn-int(Previous);
    if(Distance<0.)Distance=-Distance;
    if(Latched&&(Distance<.585||Distance>CallCount-.585))return Previous;
    return ECall(int(Turn+.5)%CallCount);
}
constexpr float HoldForRadio=.16f;
// Recipient -1 means the whole team. Keep the three positions fixed when an
// ally falls so an order never switches to a different specialist by surprise.
constexpr int ChangeRecipient(int Current,int Direction)
{
    constexpr int Count=Wing+1;
    return (Current+1+Count+Direction%Count)%Count-1;
}
constexpr int RecipientFor(ECall Request,int Recipient)
{
    return !Cost(Request)&&Recipient>=0&&Recipient<Wing?Recipient:-1;
}
// Same 1280-unit layout as the ordinary hostile health bar. The role
// emblem spans 18 units. Its optional name starts 34 units above it.
constexpr bool CoversBar(double DX,double DY,double LabelHalf)
{
    if(DX<0)DX=-DX;
    return (DX<=44.&&DY>=-13.&&DY<=18.)||
        (LabelHalf>0.&&DX<=35.+LabelHalf&&DY>=9.&&DY<=43.);
}
// Shared by the visible objective badge and the floating combat totals.
// Coordinates are logical pixels. A negative row means a secondary tag
// yielded to a fixed HUD element or the reticle.
constexpr float BeaconRow(float X,float Y,float W,float H,float Above,bool Primary)
{
    Y-=Above;
    const float Min=X<364.f?278.f:X>W-439.f?307.f:Above>0.f?222.f:0.f;
    if(Y<Min){if(!Primary)return -1.f;Y=Min;}
    if(X>W*.5f-83.f&&X<W*.5f+83.f&&Y>H*.5f-64.f&&Y<H*.5f+64.f)
    {
        if(!Primary)return -1.f;
        Y=H*.5f-80.f;
    }
    return Y;
}
constexpr bool ShowKite(float Row,float Anchor,bool Caption)
{
    return !Caption||Row+12.f<=Anchor-23.f;
}
struct FHitPoint
{
    double X,Y;
};
constexpr double ReadoutFloor(double X,double W,bool Notice)
{
    if(X<365.)return 248.;
    if(X>W-460.)return 307.;
    return Notice&&X>W*.5-313.&&X<W*.5+313.?194.:6.;
}
constexpr FHitPoint HitPoint(double X,double Y,double BadgeX,double Row,double CaptionY,
                             double Life,double W,double H,bool Notice)
{
    // The same actor can have a fading old total and a fresh burst. The
    // 260 ms pooling window separates two readouts by at least 33 pixels.
    if(Row<0.||X<BadgeX-154.||X>BadgeX+154.||Y>CaptionY+54.)return {X,Y};
    const double Top=Row-34.<CaptionY-24.?Row-34.:CaptionY-24.;
    const double Above=Top-39.;
    const double Floor=ReadoutFloor(X,W,Notice);
    if(Above>=Floor)
    {
        const double Age=Life>.65?0.:Life<0.?.65:.65-Life;
        const double Cap=Above-128.*Age;
        const double Raised=Y<Cap?Y:Cap;
        return {X,Raised<Floor?Floor:Raised};
    }
    // A fixed alert leaves no headroom. Prefer the open side of the
    // badge. Account for the widest critical total plus its shadow.
    const double Side=BadgeX<W*.5?1.:-1.;
    const double Alternate=BadgeX+Side*154.;
    const double Other=BadgeX-Side*154.;
    const double Target=Other>=64.&&Other<=W-64.&&
        ReadoutFloor(Other,W,Notice)<ReadoutFloor(Alternate,W,Notice)?Other:Alternate;
    const double Bottom=ReadoutFloor(Target,W,Notice);
    const double Raised=Y<Bottom?Bottom:Y;
    const double Safe=Target>W*.5-121.&&Target<W*.5+121.&&Raised>H*.5-85.&&Raised<H*.5+48.?
        H*.5-85.:Raised;
    return {Target,Safe};
}
struct FAssignment
{
    EOrder Action=EOrder::Rally;
    float Left=0;
    bool Active()const{return Left>0;}
    EOrder Follow(EOrder Squad)const{return Active()?Action:Squad;}
    bool Advance(float Dt,bool HasTarget)
    {
        if(!Active())return false;
        Left-=Dt;
        if(Left>0&&(Action!=EOrder::Focus||HasTarget))return false;
        Left=0;return true;
    }
};
struct FCargoAccount
{
    int Jobs,Warden,Depots,Prism,Crew,Risk;
    constexpr int Total()const{return Jobs+Warden+Depots+Prism+Crew+Risk;}
};
constexpr FCargoAccount Breakdown(int Wave,int Pressure,bool Prism,bool All,int Depots)
{
    return {2,2,Depots,Prism?3:0,All?1:0,Road::Risk(Wave)+Pressure/2};
}
constexpr int FreightAtLift(int Wave,int Pressure,bool Prism,bool All)
{
    return Breakdown(Wave,Pressure,Prism,All,0).Total();
}
// Use the existing radio and callout lines. The first two deployments
// teach one camera shortcut each. Active alerts and a revive take priority.
enum class EFieldCue : unsigned char { Radio, Aid, Stay, Cut, Rush, Rally };
constexpr EFieldCue FieldCue(bool Helping,bool Fallen,bool Linked,bool Rushing,bool Away)
{
    return Helping?EFieldCue::Stay:Fallen?EFieldCue::Aid:Linked?EFieldCue::Cut:
        Rushing?EFieldCue::Rush:Away?EFieldCue::Rally:EFieldCue::Radio;
}
// One short suggestion per lift. Only spend its time while it can be read.
// An interruption must settle before the suggestion can reappear.
struct FLancePrompt
{
    float ContestedTime=0,Quiet=0,Left=4.5f,Gap=0,Delay=0,Lead=2.5f;
    bool Visible()const{return ContestedTime>=6.f&&Quiet>=.85f&&Delay<=0&&Left>0;}
    bool Soon()const
    {
        return Quiet>=.85f&&Left>0&&Lead>0&&Delay>0&&Delay<=2.5f&&ContestedTime+Delay>=6.f;
    }
    void Used(){Lead=Left=0;}
    void Step(float Dt,bool Holding,bool Target,bool Alert,int Charges,float Cooldown,int Pulses,
        float NextCharge=100.f,bool Aboard=true)
    {
        if(Left<=0)return;
        if(!Holding||!Aboard)
        {
            // Two intruders exchanging places for a few frames are still
            // one fight. Hide the tip immediately and count only contested
            // time. Leaving the lift or clearing it for a second starts over.
            Quiet=0;Gap+=Dt;
            if(!Aboard||Gap>=1.f)ContestedTime=0;
            return;
        }
        Gap=0;
        ContestedTime+=Dt;
        if(!Target||Alert||Pulses>0)
        {
            Quiet=0;
            return;
        }
        const int Missing=Cost(ECall::Barrage)-Charges;
        const float Refill=Missing<=0?0.f:Missing==1&&NextCharge>0?NextCharge:100.f;
        Delay=Refill>Cooldown?Refill:Cooldown;
        Quiet+=Dt;
        if(Visible())Left=Left>Dt?Left-Dt:0.f;
        else if(Soon())Lead=Lead>Dt?Lead-Dt:0.f;
    }
};
enum class EStartCue : unsigned char { None, Camera, Shoulder };
constexpr EStartCue StartCue(int Wave,float Age,float Quiet,bool FirstJob)
{
    return !FirstJob||Age<6.f||Age>=15.f||Quiet<2.f?EStartCue::None:
        Wave==1?EStartCue::Camera:Wave==2?EStartCue::Shoulder:EStartCue::None;
}
constexpr float Recharge(int Wave,int Charge,float Used)
{
    const float Left=Road::RadioPeriod(Wave)-Used;
    return Charge>=3||Left<0?0.f:Left;
}
// Horizontal bearing relative to the operator, independent of the camera
// shoulder. A casualty above the player must not flip left/right on pitch.
enum class ERescueBearing : unsigned char { Here, Ahead, Behind, Left, Right };
constexpr ERescueBearing AidBearing(double Forward,double Side)
{
    if(Forward*Forward+Side*Side<40.*40.)return ERescueBearing::Here;
    if(Side*Side>Forward*Forward)return Side>0?ERescueBearing::Right:ERescueBearing::Left;
    return Forward<0?ERescueBearing::Behind:ERescueBearing::Ahead;
}
enum class EOperatorSignal : unsigned char { None, Heal, Stun, Disrupt, Mark, Expose };
// Ease into a covered stance and stay there through short changes of speed.
// These values drive the visual pose. Visibility still uses the
// actual muzzle after posing. Movement and patient selection stay independent.
struct FCrewStance
{
    float Duck=0,Clearance=0,Rest=0,Peek=0;
    bool Planted=false;

    // Horizontal offsets are in cm in the operator's aiming frame.
    // Anticipate only an imminent crossing, excluding rays already below
    // the chest, above a standing ally or on another storey.
    static bool Crosses(double Ahead,double Side,double LateralSpeed,double Height)
    {
        if(Ahead<12.||Ahead>635.||Height<116.||Height>192.)return false;
        const double Next=Side+.14*LateralSpeed;
        return (Side<=72.&&Next>=-72.)||(Side>=-72.&&Next<=72.);
    }

    void Obstructed(){Peek=.58f;}
    static float Fade(float Left,float Dt){return Left>Dt?Left-Dt:0.f;}
    float Step(float Dt,double SpeedSq,bool Guard,bool Treat,bool Crossing)
    {
        Planted=SpeedSq<(Planted?93.*93.:35.*35.);
        Clearance=Crossing?.17f:Fade(Clearance,Dt);
        Rest=Guard&&Planted?.14f:Fade(Rest,Dt);
        Peek=Fade(Peek,Dt);
        const float Goal=Treat?.76f:Clearance>0?.90f:Guard&&Rest>0&&Peek<=0?.76f:0.f;
        const float Delta=Goal-Duck;
        Duck+=Delta>7.5f*Dt?7.5f*Dt:Delta< -4.f*Dt?-4.f*Dt:Delta;
        return Duck;
    }
};
enum class EPosture : unsigned char { Standard, Trail, Screen, Watch, Treat, Guard, Return };
constexpr EPosture Formation(int Role,EOrder Order,bool Dock,bool Assigned,bool Sprint,
                             bool Crisis,bool Recovering)
{
    if(Assigned)return EPosture::Treat;
    if(Order==EOrder::Post)return EPosture::Guard;
    if(Dock)return Role==1?EPosture::Screen:Role==2?EPosture::Watch:EPosture::Standard;
    if(Recovering)return EPosture::Return;
    if(Sprint&&Order==EOrder::Rally)return EPosture::Trail;
    if(!Crisis||Order==EOrder::Focus)return EPosture::Standard;
    return Role==1?EPosture::Screen:Role==2?EPosture::Watch:EPosture::Guard;
}
// Nearby teammates clear the weapon axis on their current side. In a tie
// the scout takes the left. Do not send a treating ally away from a patient.
constexpr int ClearLane(int Role,double Ahead,double Side,double Height,bool Committed)
{
    if(Committed||Ahead< -22.||Ahead>685.||Height>134.||Height< -134.||
       Side< -119.||Side>119.)return 0;
    return Side< -5.?-1:Side>5.?1:Role==2?-1:1;
}
// The breacher clears a pinned hull or the closest visible intruder.
// The scout works on a marked rescue guard before distant attackers.
constexpr int EscortPriority(int Role,bool Pin,bool Officer,bool Intruder)
{
    return (Pin?(Role==1?8100:3400):0)+(Officer?(Role==2?5100:1800):0)+
        (Intruder?(Role==1?3000:Role==0?920:180):0);
}
constexpr bool InterruptReady(bool Reserve,bool Directed,bool Staggered,bool Inside,bool Pin,
                              bool Threat,bool NearOperator,bool Attack)
{
    if(!Reserve||Directed)return true;
    return !Staggered&&(Inside||Pin||Threat||NearOperator||Attack);
}
constexpr int Protect(int Role,bool Rescue,bool CloseRush,bool Committed,bool Armored)
{
    // Even combined with the normal firing bonuses these scores leave
    // room for an explicit focus-fire order against a distant threat.
    if(Role==1)return (Rescue?2450:0)+(CloseRush?1600:0)+(Committed?650:0);
    if(Role==2)return (Rescue?1900:0)+(Committed?2050:0)+(Armored?910:0);
    return (Rescue?2700:0)+(CloseRush?1100:0)+(Committed?450:0);
}
}
