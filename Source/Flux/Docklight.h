#pragma once
#include <algorithm>
#include <cmath>

// The base remains visible while the player is standing on the lamp.
// Retire the mechanical head behind the camera or inside the operator.
// Distances use Unreal centimetres, angles use degrees.
namespace Outland::Docklight
{
struct FPose
{
    double Lift,Turn,Rock,Intensity;
};

inline FPose Pose(double Age,double Fill,bool Secured,bool Quiet,int Slot)
{
    const double X=Secured?1.:std::clamp(Fill,0.,1.);
    const double Ease=X*X*(3.-2.*X);
    const double Idle=Quiet?0.:std::sin(1.64*Age+Slot*2.0943951023931953);
    return {181.+14.*Ease,Slot*40.+180.*Ease+Idle*7.,Idle*(6.-4.5*Ease),.34+.66*Ease};
}

inline bool Screened(double LensSquared,double BodySquared,double BoomSquared,bool Prior)
{
    const double Near=Prior?90.:74.;
    const double Body=Prior?68.:51.;
    const double Boom=Prior?57.:44.;
    return LensSquared<Near*Near||BodySquared<Body*Body||BoomSquared<Boom*Boom;
}

inline double Energy(double Distance,double Intensity,double Flash)
{
    const double Fade=std::clamp((725.-Distance)/320.,0.,1.);
    return 3820.*Intensity*Fade*Fade*(3.-2.*Fade)*std::clamp(Flash*.01,0.,1.);
}
}
