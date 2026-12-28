#pragma once
// Shared by the visual and the native placement census. Gate on an exact
// footprint and reject other props rather than decorating by proximity.
namespace Cartouche
{
enum class ESeat { Skip, Shield, Foot };
struct FSeat
{
    ESeat Kind=ESeat::Skip;
    double X=1,Y=1,Z=1;
};
inline bool Same(double A,double B){return A>=B-.01&&A<=B+.01;}
inline FSeat Seat(bool ExpeditionSummit,double X,double Y,double Z,double Width,double Depth,double Height)
{
    if(!Same(Z,.5*Height)||X<(ExpeditionSummit?-3200.:-1000.)||X>9150.||Y< -4500.||Y>4500.)return {};
    const double Base=ExpeditionSummit?382.:318.;
    if(Same(Width,Base)&&Same(Depth,Base)&&Same(Height,ExpeditionSummit?140.:88.))
        return {ESeat::Foot,1,1,1};
    if(Same(Depth,ExpeditionSummit?172.:153.)&&Width>=400.&&Width<=1400.&&Height>=108.-.01&&Height<=280.)
        return {ESeat::Shield,Width/800.,Depth/160.,Height/160.};
    return {};
}
}
