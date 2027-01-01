#pragma once

#include <cmath>
#include <cstdint>

// Visual information only. The attack clock, hit result, collision rig and
// target selection belong to the encounter. Never feed presentation into AI.
namespace BreakshoreReads
{
enum class ESign : uint8_t { Slash, Dart, Rush, Blast, Aid, Warden, None };
constexpr int Shapes=6,Slots=4,Shortlist=8;
static_assert(int(ESign::None)==Shapes);
constexpr double Clip(double V){return V<=0.?0.:V>=1.?1.:V;}
constexpr double Ease(double V){const double T=Clip(V);return T*T*(3.-2.*T);}
constexpr double Abs(double V){return V<0.?-V:V;}
constexpr double Minimum(double A,double B){return A<B?A:B;}
constexpr double Maximum(double A,double B){return A>B?A:B;}

// A mixed attack carries the mark of its first open lane. A closed lane
// cannot advertise an attack that won't be released. Paths and individual
// danger circles still describe every target on the ground.
template<class TVolley> constexpr ESign FirstOpen(const TVolley& Row,int Mask)
{
    using E=decltype(Row.Paths[0].Type);
    for(int I=0;I<Row.Num;++I)if(Mask&(1<<I)){
        const auto Kind=Row.Paths[I].Type;
        return Kind==E::Pool?ESign::Blast:Kind==E::Ram?ESign::Rush:ESign::Dart;
    }
    return ESign::None;
}
// Species order is tied to FluxLife::EKind by assertions in the runtime.
// Coast species use the committed attack above, including blocked lanes.
constexpr ESign Describe(int Host,int Species,bool Leader,bool Healing,bool Lunging)
{
    using E=ESign;
    if(Leader)return E::Warden;
    if(Species){
        switch(Species){
            case 1:case 8:case 9:return E::Dart;
            case 2:case 5:case 6:return E::Rush;
            case 3:case 4:case 7:return E::Blast;
            case 10:return E::Slash;
            default:return E::None;
        }
    }
    switch(Host){
        case 0:return E::Slash;
        case 1:case 3:case 9:case 15:case 17:case 19:case 20:return E::Dart;
        case 2:case 7:case 8:case 18:return E::Blast;
        case 4:return Lunging?E::Rush:E::Slash;
        case 10:return Healing?E::Aid:E::Dart;
        case 16:return E::Rush;
        default:return E::None;
    }
}

struct FRow
{
    int Opponent=-1;
    ESign Sign=ESign::None;
    double X=0.,Y=0.,Half=0.,Span=0.,Depth=0.,Progress=0.,Score=0.;
    constexpr int Segments()const{return Progress>=.76?3:Progress>=.42?2:1;}
};
struct FPlacement {double X=0.,Y=0.,Span=0.;};
struct FSort
{
    FRow Candidate[Shortlist];
    int Used=0,Seen=0;
    void Push(FRow Item)
    {
        ++Seen;
        int I=Used;
        while(I&&Candidate[I-1].Score<Item.Score){
            if(I<Shortlist)Candidate[I]=Candidate[I-1];
            --I;
        }
        if(I<Shortlist){
            Candidate[I]=Item;
            if(Used<Shortlist)++Used;
        }
    }
};
constexpr int Budget(bool Compact,bool Busy){return Compact?2:Busy?3:Slots;}
constexpr double Priority(double Remaining,double Progress,double X,double Y,double Depth,bool Boss)
{
    return (Boss?2.:0.)+1.7*(1.-Clip(Remaining/1.1))+.42*Clip(Progress)
        +.33*(1.-Clip(Depth/4790.))-.9*(X*X+Y*Y);
}
// Coordinates use fractions of the horizontal image size for both axes.
// The reserved central disk belongs to the reticle. Keep clear of another
// foe's weak spot even if its own symbol did not win a slot this frame.
constexpr bool NearOptic(double X,double Y,double Radius)
{
    return X>.102-Radius&&X<.317+Radius&&Y<.023+Radius;
}
inline bool Place(const FSort& Rank,int Index,int Side,double Aspect,
                  const FPlacement* Placed,int Count,FPlacement& Result,bool Weapon=false)
{
    const auto& A=Rank.Candidate[Index];
    const double Radius=A.Span*.5;
    const double X=A.X+(A.Half+Radius+.0035)*Side;
    double Y=A.Y;
    // The scope belongs to the view model and casts no world trace.
    // Lift beside the head only while it still reads as this actor's cue.
    // Farther down the screen try the opposite shoulder instead.
    if(Weapon&&NearOptic(X,Y,Radius)){
        const double Top=.023+Radius;
        if(Top-Y>Minimum(.076,Maximum(.033,1.82*A.Half)))return false;
        Y=Top;
    }
    if(Abs(X)+Radius>.464||Abs(Y)+Radius>.402/Aspect)return false;
    if(X*X+Y*Y<(.026+Radius*1.44)*(.026+Radius*1.44))return false;
    for(int I=0;I<Count;++I){
        const auto& P=Placed[I];
        if(Maximum(Abs(P.X-X),Abs(P.Y-Y))<.5*(A.Span+P.Span)+.007)return false;
    }
    for(int I=0;I<Rank.Used;++I){
        if(I==Index)continue;
        const auto& P=Rank.Candidate[I];
        if(Abs(P.X-X)<Radius+.68*P.Half&&Abs(P.Y-Y)<Radius+.87*P.Half)return false;
    }
    Result={X,Y,A.Span};return true;
}

// Continuity on repeat hits matters with shotguns, periodic damage and
// automatic fire. A volley reinforces one response. It cannot restart the
// recoil from zero on every pellet or accumulate an unbounded displacement.
struct FImpact
{
    static constexpr double Rise=.068,Duration=.294;
    float Started=-1.f,Peak=0.f,From=0.f;
    bool Critical=false;
    double Amount(double Now)const
    {
        const double T=Now-Started;
        if(Started<0.f||T<0.||T>=Duration)return 0.;
        if(T<Rise)return From+(Peak-From)*Ease(T/Rise);
        return Peak*(1.-Ease((T-Rise)/(Duration-Rise)));
    }
    void Catch(float Now,float Lost,float Full,bool Crit)
    {
        if(!(Lost>0.f&&Full>0.f&&Now>=0.f))return;
        const double Strength=Clip(.48+1.62*std::sqrt(Clip(Lost/Full))+(Crit?.255:0.));
        if(Started>=0.f&&Now>=Started&&Now-Started<.115f){
            Critical|=Crit;
            Peak=float(Maximum(Peak,Strength));
            return;
        }
        From=float(Amount(Now));
        Peak=float(Maximum(From,Strength));Started=Now;Critical=Crit;
    }
};

// Root armor plates only. Their children inherit the transform exactly
// once. Locked casts keep their silhouette. A tucked plate stays tucked.
template<class TJoint,class TPose> inline void Compress(const TJoint& Joint,TPose& Pose,
    const float (&Cover)[4],double Response,double Tell,double Open)
{
    if(Response<=0.||Joint.Parent>=0)return;
    double Fold=0.;
    for(int I=0;I<4;++I)if(Joint.Mask&(1<<I))Fold=Maximum(Fold,Cover[I]);
    const double K=Clip(Response)*(1.-Ease(Fold))*(1.-.71*Clip(Tell))*(1.-.5*Clip(Open));
    const double Reach=Clip((Abs(Joint.At.Z)+Abs(Joint.At.Y)+Abs(Joint.At.X))*.016);
    const double Side=Clip(Abs(Joint.At.Y)/22.)*(Joint.At.Y<0.?-1.:1.);
    Pose.X-=K*(.8+3.3*Reach);
    Pose.Y-=K*Side*(.6+1.75*Reach);
    Pose.Z-=K*Clip(Joint.At.Z/64.)*3.6;
    Pose.Pitch+=K*Reach*6.4;
    Pose.Roll+=K*Side*4.6;
}
}
