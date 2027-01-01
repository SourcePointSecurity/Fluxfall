#pragma once
#include "EdgeArtsRules.h"

namespace EdgeArts
{
// Hand offsets in camera space (cm and degrees). Blend into the authored
// family strike on both sides of contact. Never move the camera, timing
// marker or strike socket at impact. Evaluate this on the blade trail too.
struct FAccent
{
    double X=0.,Y=0.,Z=0.,Pitch=0.,Yaw=0.,Roll=0.;
    constexpr FAccent operator*(double W)const{return {X*W,Y*W,Z*W,Pitch*W,Yaw*W,Roll*W};}
    constexpr FAccent operator+(const FAccent& V)const
    {return {X+V.X,Y+V.Y,Z+V.Z,Pitch+V.Pitch,Yaw+V.Yaw,Roll+V.Roll};}
};
struct FCurve{FAccent Draw,Return;};
inline constexpr FCurve Poses[Forms]={
    {{-1,4,2,2,9,-18},{2,-4,-2,-4,-8,14}},
    {{-3,-1,2,4,-1,13},{2,1,1,1,3,-8}},
    {{-1,1,4,13,4,-3},{1,0,-4,-10,-1,6}},
    {{-2,-2,3,11,-6,6},{2,3,-2,-5,4,-5}},
    {{-1,4,-2,-2,8,-19},{1,-3,3,8,-7,14}},
    {{-2,-2,0,6,-5,17},{1,4,1,3,8,-15}},
    {{-1,5,0,1,11,-18},{1,-5,-1,-3,-11,20}},
    {{-2,2,4,10,5,-7},{2,-1,-3,-7,-4,12}},
    {{-3,0,1,2,1,-6},{3,0,1,0,0,4}},
    {{-1,-3,2,2,-8,16},{2,3,1,1,8,-14}},
    {{-2,3,2,3,11,8},{-2,-4,-1,2,-9,-13}},
    {{-1,-3,-2,-4,-7,14},{-3,2,2,5,5,-17}},
    {{-3,-2,-1,-3,-5,-13},{3,2,1,3,5,14}},
    {{-1,3,-3,-7,7,-16},{2,-3,4,9,-8,17}},
    {{-2,0,4,12,0,-7},{2,0,-3,-9,0,4}},
    {{-2,4,1,6,9,12},{1,-4,2,4,-9,-16}},
    {{-2,4,-1,-5,8,-16},{2,-4,2,3,-7,11}},
    {{1,-4,2,4,-10,19},{-1,4,3,6,9,-17}},
    {{-1,-2,3,11,-7,6},{2,3,-2,-8,5,-8}},
    {{-1,2,4,13,4,15},{-1,-2,-3,-8,-6,-11}},
    {{-3,-2,1,3,-4,-12},{3,2,1,-1,4,7}},
    {{-2,1,-1,-6,3,13},{-2,2,3,8,4,-14}},
    {{1,-3,-2,-4,-7,17},{-3,4,2,5,10,-15}},
    {{-1,2,4,12,8,-9},{2,0,-2,-8,-5,10}},
    {{-1,5,1,2,11,-19},{2,-5,2,5,-10,18}},
    {{-2,2,-3,-7,5,17},{2,-3,4,6,-6,-15}},
    {{-2,-3,1,5,-8,12},{3,4,0,-2,7,-8}},
    {{-3,1,4,11,2,-10},{2,-2,-4,-8,-4,12}},
    {{-3,0,2,3,2,19},{3,1,-2,-4,-1,-16}},
    {{-2,2,0,1,3,-14},{3,0,3,6,-2,17}},
    {{1,5,2,4,12,-12},{-1,-5,-3,-6,-11,16}},
    {{-2,2,4,13,4,15},{2,-3,-3,-8,-2,-9}},
    {{-1,4,-2,-4,9,18},{2,-2,3,7,-5,-19}},
    {{-2,-3,1,4,-6,-21},{2,4,-2,-3,9,20}},
    {{-1,-4,1,2,-9,17},{3,3,1,5,8,-13}},
    {{-3,4,3,5,9,-15},{2,-4,1,1,-9,13}},
    {{-3,1,-2,-4,3,-8},{3,-2,1,5,-4,12}},
    {{-2,2,3,5,4,8},{3,-2,-2,-5,-3,-10}},
    {{-2,2,0,-1,5,11},{-3,-1,3,6,-4,-13}},
    {{-2,4,-3,-8,7,-16},{2,-3,4,9,-6,17}},
    {{-1,0,4,11,1,-9},{2,1,-2,-6,-1,12}},
    {{-1,-4,-1,-3,-8,15},{1,4,2,5,8,-19}},
    {{-3,1,4,13,3,6},{2,0,-4,-9,-2,-10}},
    {{-2,4,4,12,8,13},{1,-1,-3,-8,-4,-12}},
    {{-2,2,0,1,4,-13},{3,-1,1,2,-2,12}},
    {{-3,-2,3,8,-3,16},{2,3,-2,-7,4,-15}},
    {{-3,-1,1,2,-1,9},{3,-1,2,3,2,-6}},
    {{-2,4,2,5,9,-17},{2,-3,3,5,-8,20}},
    {{-3,0,-2,-6,1,10},{3,0,3,8,0,-8}},
    {{-3,2,3,7,5,12},{2,-2,-3,-6,-3,-12}},
    {{-2,4,-2,-4,9,19},{1,-4,1,4,-8,-15}},
    {{-1,3,3,6,7,-14},{-2,-3,1,2,-7,18}},
    {{-3,1,2,5,2,-7},{3,-2,-2,-4,-3,11}},
    {{-2,3,-2,-6,8,17},{1,-3,4,10,-8,-15}},
    {{-1,-4,-1,-2,-8,20},{2,4,3,8,9,-14}},
    {{-2,2,3,7,5,-18},{1,-3,-2,-4,-7,19}},
    {{-1,3,-3,-7,6,-13},{3,-3,3,8,-7,15}},
    {{-2,-2,-4,-9,-5,14},{2,3,2,4,6,-17}},
    {{-2,4,-3,-7,9,-18},{2,-4,2,4,-10,16}},
    {{-3,-3,4,12,-6,11},{2,4,-2,-5,9,-16}}
};
inline constexpr double Ease(double X)
{
    return X<=0.?0.:X>=1.?1.:X*X*(3.-2.*X);
}
inline constexpr double Pulse(double T,double Start,double Peak,double End)
{
    return T<Peak?Ease((T-Start)/(Peak-Start)):Ease((End-T)/(End-Peak));
}
inline constexpr FAccent Gesture(int Mode,bool Counter,double Phase,double Contact,double Motion)
{
    if(!Form(Mode)||!(Phase>0.&&Phase<1.&&Contact>.45&&Contact<.7&&Motion>0.))return {};
    const auto& Move=Poses[Mode];
    const double Weight=Motion>1.?1.:Motion;
    const double Lead=Pulse(Phase,.015,Contact*(Counter?.37:.55),Contact);
    const double Rest=Pulse(Phase,Contact,Contact+(1.-Contact)*.42,.985);
    FAccent Pose=Move.Draw*Lead+Move.Return*Rest;
    if(Counter)
    {
        const double Catch=Pulse(Phase,.025,.196,Contact);
        Pose=Pose*.69+FAccent{1.,-1.,1.2,2.2,-3.,9.}*Catch;
    }
    return Pose*Weight;
}

struct FPathLine
{
    // Local right, up and forward offset at an accepted impact, in cm.
    double Side=0.,Up=0.,Depth=0.;
};
inline FPathLine Mark(int Mode,double T)
{
    const double D=2.*T-1.,U=1.-D*D,A=6.283185307179586*T;
    switch(Mode)
    {
    case 0:return {83.*D,24.*U+12.*D,32.*U};
    case 1:return {18.*D,42.*D,43.*D};
    case 2:return {113.*std::cos(A),-66.+7.*std::sin(3.*A),113.*std::sin(A)};
    case 3:return {18.*std::sin(2.*A),83.*D,9.*U};
    case 4:return {61.*D,34.*std::sin(A*2.5)+12.*D,18.*U};
    case 5:return {53.*std::cos(A),50.*std::sin(A),21.*D};
    case 6:return {116.*std::cos(A),28.*std::sin(2.*A),103.*std::sin(A)};
    case 7:return {43.*D,76.*D,23.*U};
    case 8:return {8.*std::sin(A),8.*std::cos(A),110.*D};
    case 9:return {60.*D,38.*std::abs(D)-19.,42.*std::abs(D)};
    case 10:return {80.*std::cos(A*.75),64.*std::sin(A*.75),38.*D};
    case 11:return {58.*std::sin(A),51.*std::cos(A)+24.*T,29.*U};
    case 12:return {34.*std::sin(A),34.*std::cos(A),71.*D};
    case 13:return {68.*D,64.*U-26.,35.*D};
    case 14:return {6.*std::sin(A*2.),78.*D,78.*D};
    case 15:return {74.*std::sin(A),76.*std::cos(A),12.*std::sin(A*2.)};
    case 16:return {52.*std::cos(A),16.*std::sin(A),101.*D};
    case 17:return {108.*std::cos(A),36.*std::sin(A),100.*std::sin(A)};
    case 18:return {24.*std::sin(4.*A),105.*D,14.*std::sin(3.*A)};
    case 19:return {(29.+50.*T)*std::cos(2.*A),96.*D,(29.+50.*T)*std::sin(2.*A)};
    case 20:return {96.*D,28.*std::cos(A*2.),40.*U};
    case 21:return {64.*std::cos(A),61.*std::sin(A),22.*std::cos(6.*A)};
    case 22:return {104.*D,29.*std::sin(3.*A)*U,49.*U};
    case 23:return {86.*std::cos(A),16.*std::sin(4.*A)-50.,78.*std::sin(A)};
    case 24:return {110.*D,64.*U-29.+8.*std::cos(A*4.),29.*U};
    case 25:return {95.*D,37.*std::sin(A*2.)*U,81.*std::abs(D)};
    case 26:return {48.*std::sin(2.*A),73.*std::sin(A),17.*U};
    case 27:return {61.*D,73.*D,58.*std::sin(A)};
    case 28:return {39.*std::cos(2.*A)*T,39.*std::sin(2.*A)*T,69.*D};
    case 29:return {11.*std::cos(3.*A),11.*std::sin(3.*A),111.*D};
    case 30:return {104.*std::sin(A),57.*std::cos(A),58.*std::sin(A*2.)};
    case 31:return {65.*D,86.*U-54.,113.*D};
    case 32:return {84.*D,29.*std::sin(A),49.*std::cos(A)};
    case 33:return {84.*std::cos(A),36.*std::sin(A*2.),81.*std::sin(A)};
    case 34:return {86.*D,54.*D+11.*std::sin(A*4.),18.*U};
    case 35:return {89.*std::sin(A),39.*std::cos(A),89.*std::sin(2.*A)};
    case 36:return {71.*D,43.*std::cos(2.*A),68.*U};
    case 37:return {88.*D,39.*U+6.*std::sin(A),66.*std::cos(2.*A)};
    case 38:return {38.*std::sin(A),51.*D,46.*std::cos(A)};
    case 39:return {61.*D,42.*std::sin(3.*A),61.*U};
    case 40:return {31.*std::sin(A),80.*std::cos(A),43.*std::sin(3.*A)};
    case 41:return {97.*std::sin(A),24.*std::sin(3.*A),97.*std::cos(A)};
    case 42:return {26.*std::sin(A*2.5),32.*D,103.*D};
    case 43:return {22.*U*std::sin(A*2.),111.*D,19.*U*std::cos(A*2.)};
    case 44:return {39.*std::cos(A),71.*std::sin(A),22.*std::sin(2.*A)};
    case 45:return {(38.+17.*std::cos(4.*A))*std::cos(A),55.*std::sin(A),25.*D};
    case 46:return {5.*std::sin(A*3.),11.*std::cos(A*2.),117.*D};
    case 47:return {46.*std::sin(A),46.*std::cos(A),71.*std::cos(4.*A)};
    case 48:return {14.*std::sin(A*2.),-22.*U,86.*D};
    case 49:return {9.*std::sin(A),-24.*std::sin(2.*A),110.*D};
    case 50:return {113.*D,-23.*U,35.*std::cos(A)};
    case 51:return {89.*D,22.*std::sin(3.*A),94.*U};
    case 52:return {17.*std::cos(A),41.*D,92.*U};
    case 53:return {65.*std::sin(A),26.*std::sin(2.*A),87.*U};
    case 54:return {84.*std::cos(A),36.*D,84.*std::sin(A)};
    case 55:return {81.*std::sin(A)*U,46.*std::cos(2.*A),81.*std::cos(A)*U};
    case 56:return {96.*D,28.*std::sin(4.*A),42.*U};
    case 57:return {64.*D,31.*std::abs(std::sin(2.*A)),91.*D};
    case 58:return {109.*D,53.*U-27.,61.*U};
    case 59:return {99.*std::sin(A),37.*std::sin(2.*A),69.*U};
    default:return {};
    }
}
}
