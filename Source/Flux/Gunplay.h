#pragma once
#include "ReceiverMotion.h"
#include "ArsenalBook.h"

// Receiver-local centimeters. Pure presentation math shared with the offline probe.
namespace Gunplay
{
bool Classic();
inline double Ramp(double A,double B,double Value)
{
    if(Value<=A)return 0.;
    if(Value>=B)return 1.;
    const double U=(Value-A)/(B-A);
    return U*U*(3.-2.*U);
}

// Dampen incidental wobble before drawing the sight into register. Preserve
// separate authored recoil, weapon offsets, slides, evasion and landing.
inline double Brace(double Aim){return Ramp(.44,.98,Aim);}
inline double Dampen(double Aim){return Ramp(.12,.66,Aim);}
struct FCorrection { double Y,Z,Yaw,Roll; };
inline FCorrection Correction(double Aim,bool Scope,double HorizontalNoise,double VerticalNoise,
                              double Drift,double RollNoise)
{
    const double S=Brace(Aim)*(1.-Aim),V=Dampen(Aim);
    return {-16.*S-HorizontalNoise*V,(Scope?2.:5.)*S-VerticalNoise*V,
            4.*S+Drift*V,-RollNoise*V};
}

// Detachable single-stack feeds only. Keep belt, drum, pump, paired and
// specialty mechanisms on their separate paths.
inline bool Detachable(int Family)
{
    switch(Arsenal::Socket(Family)){
        case 0:case 1:case 4:case 5:case 6:case 13:case 20:
        case 22:case 24:case 33:case 39:case 41:case 43:
        case 47:case 48:case 49:case 50:case 52:case 53:case 54:case 55:case 56:case 57:case 58:case 59:case 60:
    case 61:case 62:case 63:case 64:case 65:case 66:return true;
        default:return false;
    }
}
struct FFeed
{
    double X=0,Y=0,Z=0;
    double Pitch=0,Yaw=0,Roll=0;
    double SocketX=0,SocketZ=0;
};
inline FFeed Feed(int Family,double Travel,bool Removing,bool Motion=true)
{
    const bool Pistol=Arsenal::Socket(Family)==54||Family==1||Family==52||Family==54||Family==58||Family==62;
    FFeed P;
    // Pull off the latch before the wrist rolls. Pivot around the heel or
    // top of the magazine, never about the origin of the entire receiver.
    P.SocketX=Pistol?-4.4524:Family==22?-14.3:Family==13?10.:Family==24?11.:
        Family==33?10.5:(Family==43||(Family>=47&&Family<=50)||(Family>=53&&Family<Arsenal::ModelCount))?10.6:(Family==4||Family==39||Family==41)?10.7:11.2;
    P.SocketZ=Pistol?-12.437:0.;
    const double D=Travel;
    const double Free=Ramp(Pistol?.13:.25,1.,D);
    const double Arc=4.*Free*(1.-Free);
    const double Sweep=Removing?1.:-1.;
    // Courier coupling normal is ten degrees forward of vertical.
    P.X=(Pistol?3.17388565*D:0.)-(Pistol?6.8:9.8)*Free-2.4*Arc;
    P.Y=(Pistol?26.*Free:31.5)*Free+(Removing?1.4:-1.2)*Arc;
    P.Z=-(Pistol?18.:27.)*D-(Pistol?6.:5.)*Free;
    P.Pitch=-14.*Free-4.*Arc;
    P.Yaw=12.*Sweep*Arc;
    P.Roll=4.*Free-9.*Arc;
    if(Motion){
        const auto Offset=ReceiverMotion::Sweep(Family,Free,Removing);
        P.X+=Offset.X;P.Y+=Offset.Y;P.Z+=Offset.Z;
        P.Pitch+=Offset.Pitch;P.Yaw+=Offset.Yaw;P.Roll+=Offset.Roll;
    }
    return P;
}
}
