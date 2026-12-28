#pragma once

// All offsets are relative to the same world-space floor as FYard::Layout.
// Preserve both H=715 slots when stretching the column. Foot and lantern
// crest have constant heights; the vertical spars between them telescope.
namespace HorizonKit
{
enum EUnit : int { Shoe,Gate,Finial,Hearth,Tread,Units };
constexpr int Climates=4;
// Scale around the socket, below the underside of existing roofs and the
// moving turbine sweep. At Breakwater the old full-depth shields already
// occupy that volume so the crown is deliberately omitted.
inline double FinialScale(int District)
{
    switch(District)
    {
        case 1:case 8:return .41;
        case 2:case 7:case 21:return .63;
        case 11:return 0.;
        case 13:case 17:case 18:case 20:return .53;
        case 22:return .87;
        default:return 1.;
    }
}
inline bool Present(EUnit Part,int District)
{
    return Part!=Finial||FinialScale(District)>0.;
}
struct FPlacement
{
    double X,Y,H;
    int Side;
    EUnit Kind;
    double Scale=1.;
    template<class Point>
    Point Place(const Point& P) const
    {
        double Z=P.Z;
        if(Kind==Gate)
        {
            const double T=Z<=154.?0.:Z>=584.?1.:(Z-154.)/430.;
            Z+=T*(H-715.);
        }
        else if(Kind==Finial)
            return {X-93.-(P.X-93.)*Scale,Side*(Y+52.+(P.Y-52.)*Scale),H-37.+(Z+37.)*Scale};
        return {X-P.X,Side*(Y+P.Y),Z};
    }
    bool Flip() const {return Side>0;}
};
inline FPlacement At(EUnit Unit,int District,int Side)
{
    const double H=715.+(District%3)*73.;
    switch(Unit)
    {
        case Gate:return {2370.,737.,H,Side,Unit};
        case Finial:return {2370.,737.,H,Side,Unit,FinialScale(District)};
        case Shoe:return {650.,673.,H,Side,Unit};
        case Hearth:return {(Side>0&&District>=36&&District<40)?1113.:1449.,665.,H,Side,Unit};
        default:return {0.,0.,H,Side,Tread};
    }
}
template<class Point>
bool Contains(EUnit Unit,int Climate,const Point& P)
{
    const double X=P.X<0?-P.X:P.X,Y=P.Y<0?-P.Y:P.Y;
    if(Unit==Finial)return P.X>=80.&&P.X<=149.&&P.Y>=16.&&P.Y<=376.&&P.Z>=-68.&&P.Z<=300.;
    if(P.Z< -1.)return false;
    if(Unit==Gate)return X<=118.&&Y<=105.&&P.Z<=715.;
    if(Unit==Hearth)return X<=98.&&Y<=99.&&P.Z<=103.;
    if(Unit==Tread)return P.X<=-437.&&P.X>=-1590.&&P.Y>=136.&&P.Y<=450.&&P.Z>=-.25&&P.Z<2.6;
    if(Unit!=Shoe||Climate<0||Climate>=Climates)return false;
    constexpr double HalfX[]={136.,125.,99.,85.};
    constexpr double HalfY[]={136.,125.,165.,123.};
    constexpr double Top[]={445.,287.,213.,319.};
    return X<=HalfX[Climate]&&Y<=HalfY[Climate]&&P.Z<=Top[Climate];
}
}
