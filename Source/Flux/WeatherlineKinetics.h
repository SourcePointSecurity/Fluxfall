#pragma once
#include <cmath>
#include <cstdint>
#include <initializer_list>

// Centimetres, world Z up, seconds of simulated time. Shared with the
// portable replay. These functions never touch the campaign random stream.
namespace Weatherline
{
enum class EBed:int { Dry, Wet, Snow, Kiln };
enum class EContact:int { Walk, Land, Skate, Pet };
enum class EShape:int { Sole, Hoof, Paw, Skid, Ripple, Drop, Dust, Spark, Crest, Scuff };
constexpr int Species=20;
constexpr bool Tripod(int Id){return Id==2||Id==15||Id==17;}
constexpr int Legs(int Id)
{
    return Tripod(Id)?6:
        (Id==1||Id==5||Id==6||Id==7||Id==9||Id==11||Id==13||Id==19)?4:0;
}
constexpr int Capacity=48;
constexpr int Batch=96;
constexpr double Pi=3.14159265358979323846;
constexpr double Radians=Pi/180.;
constexpr double Sat(double X){return X<=0.?0.:X>=1.?1.:X;}
constexpr double Blend(double A,double B,double U){return A+(B-A)*U;}
constexpr double Smooth(double X){X=Sat(X);return X*X*(3.-2.*X);}
constexpr double Max(double X,double Y){return X>Y?X:Y;}

struct V
{
    double X=0,Y=0,Z=0;
    constexpr V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    constexpr V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    constexpr V operator*(double S)const{return {X*S,Y*S,Z*S};}
    constexpr double Dot(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    constexpr V Cross(V B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    constexpr V XY()const{return {X,Y,0.};}
    constexpr double Squared()const{return Dot(*this);}
    double Len()const{return std::sqrt(Squared());}
    V Unit()const{return (*this)*(1./Max(1.e-7,Len()));}
};
constexpr V Up{0,0,1};
inline V Heading(double Yaw){return {std::cos(Yaw*Radians),std::sin(Yaw*Radians),0.};}
struct FRequest
{
    V Foot,Facing;
    EContact Event=EContact::Walk;
    int Pet=0,Side=1;
    double Force=0;
    bool Mate=false;
};
struct FPlayer
{
    V Foot,Facing;
    double Age=0,Vertical=0;
    bool Ground=false,Skating=false;
};
struct FStride
{
    FPlayer Old;
    double Phase=.55,Skid=0,Fall=0,Air=0,High=0,Last=-1;
    int Side=-1;
    bool Valid=false,Slide=false;
    int Pet=0,Mask=0,Next=0;
    std::uint32_t Serial=0,Planted[6]{};
    double PawAt=0;
    V LastPaw;
    void Sleep(){Valid=false;Pet=Mask=0;}
    template<class Emit>
    void Advance(const FPlayer& P,Emit&& Touch)
    {
        const auto Prev=Old;
        const V Shift=P.Foot-Prev.Foot;
        const double Dt=P.Age-Prev.Age;
        Old=P;
        // Never join two sides of a portal, a menu cut or a checkpoint.
        if(!Valid||Dt<=0||Dt>.12||Shift.XY().Squared()>160.*160.||std::abs(Shift.Z)>139.)
        {
            Valid=true;Phase=.55;Skid=Air=Fall=0;High=P.Foot.Z;
            Last=P.Age-.25;Slide=false;return;
        }
        const double D=Shift.XY().Len();
        const double Run=D/Dt;
        const V Forward=P.Facing,Right=Up.Cross(Forward);
        const bool Skim=P.Skating&&Run>325.&&(P.Ground||
            (Air<.29&&std::abs(P.Vertical)<185.));
        if(Skim)
        {
            if(!Slide)Skid=94.;
            Slide=true;Phase=.28;Skid+=D;
            if(Skid>=134.)
            {
                const V Along=Shift.XY().Unit();
                Skid-=134.;
                // The short evade lifts the capsule. Only the contact probe
                // admits a skim, so changing slope cannot erase the trail.
                Touch(FRequest{P.Foot-Shift*Sat(Skid/D),Along,EContact::Skate,0,Side,
                      .51+.49*Sat((Run-375.)/1640.)});
                Last=P.Age;
            }
        }
        else Slide=false;
        if(!P.Ground)
        {
            High=Max(High,P.Foot.Z);
            Air+=Dt;Fall=Max(Fall,-P.Vertical);
            return;
        }
        const double Depth=High-P.Foot.Z;
        High=P.Foot.Z;
        const bool Land=!Prev.Ground&&Air>.085&&Fall>=165.&&Depth>13.;
        Air=0;
        if(Land&&!Skim)
        {
            const double Power=.44+.56*Sat((Fall-165.)/430.);
            for(int I:{0,1})
            {
                const int Sign=I==0?Side:-Side;
                Touch(FRequest{P.Foot+Right*(Sign*11.)+Forward*(I?-6.:6.),
                         (Forward+Right*(.11*Sign)).Unit(),EContact::Land,0,Sign,Power,I!=0});
            }
            Last=P.Age;Phase=.06;Fall=0;
            return;
        }
        Fall=0;
        if(Skim||!Prev.Ground)return;
        if(Run<32.){if(P.Age-Last>.43)Phase=.55;return;}
        // Distance-based gait. A running footfall agrees with a half cycle
        // of the existing 0.019 rad/cm first-person sway.
        const double Step=Blend(64.,Pi/.019,Sat((Run-60.)/580.));
        const double Increment=D/Step;
        Phase+=Increment;
        if(Phase<1.||P.Age-Last<.127)return;
        Side=-Side;
        Phase=Sat(Phase-1.);
        const auto Anchor=P.Foot-Shift*Sat(Phase/Increment);
        const auto Toe=(Forward+Right*(.074*Side)).Unit();
        Touch(FRequest{Anchor+Right*(Side*10.8)+Forward*4.,Toe,EContact::Walk,0,Side,
                       .20+.46*Sat(Run/655.)});
        Last=P.Age;
    }

    // Only rising edges of the rig's real plant mask produce contacts.
    // A tripod or paired gait picks one representative heel per onset.
    template<class Sole,class Emit>
    void Paws(const Sole& S,double Age,Emit&& Touch)
    {
        const int Starts=S.Mask&~Mask;
        const bool New=S.Id!=Pet;
        Mask=S.Mask;Pet=S.Id;
        if(!Legs(Pet)||New)
        {
            PawAt=-1;Next=0;Serial=0;
            for(auto& Slot:Planted)Slot=0;
            return;
        }
        // The fastest tripod cadence is 122 ms. At 24 Hz a legitimate
        // pair can lie two ticks apart. A 125 ms debounce skipped every
        // other plant at high rates, making one side paint twice as often.
        if(!Starts||Age-PawAt<.080||(S.Speed<30.f&&std::abs(S.Pivot)<.15f))return;
        // Diagonal pairs and tripods can otherwise starve the same leg
        // indefinitely. Keep one sample per onset, prioritizing whichever
        // eligible heel has gone longest without printing.
        const int N=Legs(Pet);
        int Pick=-1;
        for(int I=0;I<N;++I)
        {
            const int J=(I+Next)%N;
            if(!(Starts&(1<<J)))continue;
            const auto& H=S.At[J];
            const V At{H.X,H.Y,H.Z};
            if(PawAt>=0&&(At-LastPaw).Squared()<13.*13.)continue;
            if(Pick<0||Planted[J]<Planted[Pick])Pick=J;
        }
        if(Pick<0)return;
        const auto& Foot=S.At[Pick];
        const V Stamp{Foot.X,Foot.Y,Foot.Z};
        Touch(FRequest{Stamp,Heading(S.Yaw[Pick]),EContact::Pet,Pet,(Pick&1)?1:-1,
                 .22+.33*Sat(S.Speed/600.)});
        if(++Serial==0){for(auto& Slot:Planted)Slot=0;Serial=1;}
        Planted[Pick]=Serial;
        LastPaw=Stamp;PawAt=Age;Next=(Pick+2)%N;
    }
};

}
