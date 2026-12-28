#pragma once
#include "CoreMinimal.h"

// Heights in world centimetres. Original solid spans and stacked chambers
// are distinct layouts. A chamber has one physical floor per layer at XY.
namespace Highline
{
constexpr double Rise=360., Lip=560., End=1760., Lane=520.;
constexpr double Run=End-Lip, Grade=Rise/Run;
constexpr int Slices=10;

struct FSpan
{
    FVector Center=FVector::ZeroVector;
    bool Vertical=false;
    double Stretch=0.; // Extra flat length on each side of the centre.
    int Layer=0; // 1 raised slab, 2 full-depth ramp, 3 crown, 4 suspended ascent
    FVector Axis=FVector::ZeroVector;
    double Width=0.;
    double Along(FVector P) const {return (P.X-Center.X)*Axis.X+(P.Y-Center.Y)*Axis.Y;}
    double Across(FVector P) const {return (P.X-Center.X)*Axis.Y-(P.Y-Center.Y)*Axis.X;}
    double HalfDeck() const { return Lip+Stretch; }
    double Outer() const { return End+Stretch; }
    FVector Local(FVector P) const
    {
        const FVector D=P-Center;
        return Vertical?FVector(D.Y,-D.X,D.Z):D;
    }
    FVector At(double X,double Y,double Z) const
    {
        return Center+(Vertical?FVector(-Y,X,Z):FVector(X,Y,Z));
    }
    bool Contains(FVector P,double Margin=0.) const
    {
        if(Layer==1||Layer==3)return FMath::Max(FMath::Abs(P.X-Center.X),FMath::Abs(P.Y-Center.Y))<=512.01+Margin;
        if(Layer==2||Layer==4)return FMath::Abs(Along(P)-1024.)<=1024.01+Margin&&FMath::Abs(Across(P))<=Width+.01+Margin;
        const FVector D=Local(P);
        return FMath::Abs(D.X)<=Outer()+Margin && FMath::Abs(D.Y)<=Lane+Margin;
    }
};

inline double Profile(double X,double Stretch=0.)
{
    return FMath::Max(0.,FMath::Min(Rise,(End+Stretch-FMath::Abs(X))*Grade));
}
inline double Floor(const TArray<FSpan>& Spans,FVector P)
{
    for (const FSpan& S:Spans)
        if (S.Contains(P))
        {
            if(S.Layer==3)return P.Z>=896.?1024.:0.;
            if(S.Layer==4){
                const double Height=512.+FMath::Clamp(S.Along(P)*.25,0.,512.);
                return P.Z>=Height-128.?Height:0.;
            }
            if(S.Layer==1)return P.Z>=384.?512.:0.;
            if(S.Layer==2)return FMath::Clamp(S.Along(P)*.25,0.,512.);
            return Profile(S.Local(P).X,S.Stretch);
        }
    return 0.;
}
inline FVector Feet(const TArray<FSpan>& Spans,FVector P)
{
    P.Z=Floor(Spans,P);
    return P;
}
inline bool Reserved(const TArray<FSpan>& Spans,FVector P,double Margin=160.)
{
    for (const FSpan& S:Spans) if (S.Contains(P,Margin)) return true;
    return false;
}
inline bool LegalRise(FVector A,FVector B)
{
    // Disallow crossing the sealed side even if a single large step skips a cell.
    const double Limit=Grade*FMath::Sqrt(FVector::DistSquared2D(A,B))+1.;
    return FMath::Abs(A.Z-B.Z)<=Limit;
}
inline FVector GroundGoal(const TArray<FSpan>& Spans,FVector Target)
{
    // A jump can leave the capsule standing on the parapet. Ordinary 2D
    // nearest-cell selection could then send melee attackers underneath it.
    for(const FSpan& S:Spans)
    {
        if(S.Layer)continue;
        const auto L=S.Local(Target);
        const double Offset=FMath::Abs(L.Y);
        if (Offset<410. || Offset>650. || FMath::Abs(L.X)>S.Outer()) continue;
        if (Target.Z>Profile(L.X,S.Stretch)+45. && Profile(L.X,S.Stretch)>20.)
            return S.At(L.X,L.Y<0.?-370.:370.,Target.Z);
    }
    return Target;
}
template<class FOpen>
bool GroundPath(const TArray<FSpan>& Spans,FVector A,FVector B,FOpen Open)
{
    // Subdivide only when a span is near the segment. A straight ray from
    // foot to foot cuts through the convex transition at the deck lip.
    const double Span=FMath::Sqrt(FVector::DistSquared2D(A,B));
    bool Near=false;
    for (const FSpan& S:Spans)
        if (S.Contains(A,Span+12.)) { Near=true; break; }
    if(Near&&Spans.Num()&&Spans[0].Layer)
    {
        // Walk forward on the originating sheet. Interpolating Z from one
        // endpoint to the other would go straight through a mezzanine.
        FVector Last=Feet(Spans,A);
        const int Segments=1+int(Span/32.);
        for(int I=1;I<=Segments;++I)
        {
            FVector P=A+(B-A)*(double(I)/Segments);
            P.Z=Last.Z;
            P=Feet(Spans,P);
            if(!LegalRise(Last,P)||!Open(Last+FVector(0,0,61),P+FVector(0,0,61)))return false;
            Last=P;
        }
        return FMath::Abs(Last.Z-Floor(Spans,B))<22.;
    }
    A.Z=B.Z=61.;
    if (!Near) return Open(A,B);
    const int Steps=1+int(Span/32.);
    FVector Last=Feet(Spans,A);
    for (int J=1; J<=Steps; ++J)
    {
        const FVector Next=Feet(Spans,A+(B-A)*(double(J)/Steps));
        if (!LegalRise(Last,Next) || !Open(Last+FVector(0,0,61),Next+FVector(0,0,61))) return false;
        Last=Next;
    }
    return true;
}

// Only WalkSurface is omitted from navigation. Guard blocks have vertical
// sides and world-floor foundations, so existing planar cover marking works.
enum class EPart { WalkSurface, Guard, Beam, LaneStripe, Lamp, Chevron };
template<class FEmit>
void Build(const FSpan& Span,FEmit Emit)
{
    const double Half=Span.HalfDeck();
    const double Yaw=Span.Vertical?90.:0.;
    const auto Box=[&](double X,double Y,double Z,FVector Size,EPart Part,double Pitch=0.,double Turn=0.)
    {
        Emit(Span.At(X,Y,Z),Size,FRotator(Pitch,Yaw+Turn,0),Part);
    };
    // The thick deck and buried ramp heels seal all space down to z=0.
    // Offsetting along the face normal makes the upper face (not the
    // transformed box centre) meet both mathematical endpoints exactly.
    Box(0,0,Rise*.5,{2.*Half,2.*Lane+32.,Rise},EPart::WalkSurface);
    const double Length=FMath::Sqrt(Run*Run+Rise*Rise);
    const double Sin=Rise/Length,Cos=Run/Length;
    const double Angle=FMath::RadiansToDegrees(FMath::Atan2(Rise,Run));
    constexpr double Depth=420.;
    for (int EndSign:{-1,1})
    {
        const double Mid=EndSign*(Half+Run*.5);
        Box(Mid-EndSign*Sin*Depth*.5,0,Rise*.5-Cos*Depth*.5,
            {Length,2.*Lane+32.,Depth},EPart::WalkSurface,-EndSign*Angle);
        for (int Side:{-1,1})
        {
            const double Edge=Side*(Lane+40.);
            // Top of the sloping side parapet stays 65–101 cm above grade.
            // No walkable underside and no single step over the side.
            for (int J=0; J<Slices; ++J)
            {
                const double X=EndSign*(Half+(J+.5)*Run/Slices);
                const double H=Profile(X,Span.Stretch)+65.+Rise/(2.*Slices);
                Box(X,Edge,H*.5,{Run/Slices,80,H},EPart::Guard);
                Box(X,Edge,H-15.,{Run/Slices-3.,84,13},EPart::LaneStripe);
                if (J%3==0) Box(X,Side*(Lane-3.),H-39.,{69,8,11},EPart::Lamp);
            }
            // One protected firing shoulder and an open one per side.
            const bool High=EndSign==Side;
            const double Height=Rise+(High?210.:71.);
            Box(EndSign*Half*.5,Edge,Height*.5,{Half,80,Height},EPart::Guard);
            Box(EndSign*Half*.5,Edge,Height-17.,{Half-4.,89,15},EPart::LaneStripe);
            if (High)
            {
                for (int J=0; J<3; J++)
                    Box(EndSign*(87.+J*75.),Edge,Height-65.,{41,91,46},EPart::Lamp);
                Box(EndSign*Half*.5,Edge,Height+7.,{Half+9.,104,16},EPart::Beam);
            }
            Box(Mid+EndSign*Sin*.8,Side*422.,Rise*.5+Cos*.8,
                {Length-10.,12.,.8},EPart::LaneStripe,-EndSign*Angle);
            if (EndSign>0) Box(0,Side*422.,Rise+.8,{2.*Half-5.,12.,.8},EPart::LaneStripe);
            // Flat cues outside the ascent remain visible from the approach.
            for (int J=0; J<2; ++J)
                Box(EndSign*(Span.Outer()+50.+J*78.),Side*83.,1.6,{24,179,.4},EPart::Chevron,0.,-EndSign*Side*24.);
        }
    }
}
}
