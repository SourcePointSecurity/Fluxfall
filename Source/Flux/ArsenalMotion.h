#pragma once
#include "ArsenalCycle.h"

// Receiver-local mechanism transforms in cm and degrees. The native study
// writes these same lever, collar, mover, finger and dial samples for Blender.
namespace Arsenal
{
struct FForm
{
    int Cut,Teeth,Twist,Lift,Stroke;
    float Hub,AxleX,AxleY,DialZ;
};
inline constexpr FForm Forms[]={
#include "ArsenalForms.inl"
};
static_assert(sizeof(Forms)/sizeof(*Forms)==Models);
constexpr const FForm& Shape(int Model){return Forms[Design(Model).Index];}
constexpr float Stroke(int M,float Period)
{
    const float Limit=.001f*Shape(M).Stroke;
    const float Pulse=Period>Limit?Limit:Period;
    return Pulse<.055f?.055f:Pulse;
}
struct FDrive
{
    float Age=1.f,Period=.19f,Angle=0.f,Start=0.f,Twist=0.f;
    bool JustFired=false;
    void Fire(int M,float Delay,bool Charged)
    {
        const auto& Form=Shape(M);
        Period=Stroke(M,Delay);Age=0;JustFired=true;
        Start=Angle;
        const float Sense=Form.Twist<0?-1.f:1.f;
        Twist=(Charged?2.f:1.f)*Sense*360.f/Form.Teeth;
        Angle=Start+Twist;
        while(Angle>360.f)Angle-=360.f;
        while(Angle<-360.f)Angle+=360.f;
    }
    void Advance(float Dt)
    {
        Age=JustFired?.18f*Period:Unit(Age+Dt);
        JustFired=false;
    }
    AfterstormFrame::FParts Solve(int Model,const AfterstormFrame::FFireState& Input,float Reload)const
    {
        using AfterstormFrame::Ramp;
        const auto& R=Design(Model);
        const auto& Form=Shape(Model);
        const float T=Unit(Age/Period);
        const float Strike=Ramp(0,.18f,T)*(1.f-Ramp(.24f,1.f,T));
        const float Rack=Ramp(.647f,.786f,Reload)*(1.f-Ramp(.816f,.96f,Reload));
        const float Kick=Strike>Rack?Strike:Rack;
        const float Gate=Ramp(.08f,.21f,Reload)*(1.f-Ramp(.61f,.89f,Reload));
        const float Bounce=std::sin(3.14159265f*T);
        const float Wave=Bounce*std::cos(7.42f*T);
        const float Active=(1.f-Gate)*Unit(Input.Energy);
        const float Sign=Form.Twist<0?-1.f:1.f;
        const float Step=Start+Twist*Ramp(.037f,.876f,T);
        float Roll=0.f,Out=0.f,Slide=0.f,Bias=0.f;
        switch(R.Motion)
        {
        case EMotion::Lyre:Roll=Step+23*Wave;Out=.94f*Kick;Bias=.185f*Bounce;break;
        case EMotion::Gong:Roll=Sign*64.f*Kick;Out=.89f*Bounce;Bias=-.17f*Wave;break;
        case EMotion::Crook:Roll=Step+Active*36;Out=.58f*Kick;Bias=.29f*Wave;Slide=-.158f*Kick;break;
        case EMotion::Piston:Roll=Sign*18.f*Kick;Out=.49f*Kick;Slide=-.169f*Kick;break;
        case EMotion::Wreath:Roll=Step+54*Active;Out=.59f*Kick+.24f*Active;Bias=.1f*Bounce;break;
        case EMotion::Talon:Roll=Step-41*Wave;Out=.88f*Kick;Bias=.164f*Wave;Slide=.145f*Kick;break;
        case EMotion::Cage:Roll=Step+Sign*47*Bounce;Out=.64f*Bounce;Slide=-.139f*Kick;break;
        case EMotion::Palm:Roll=Step+Sign*33*Active;Out=.76f*Kick;Bias=.229f*Bounce;break;
        case EMotion::Fin:Roll=Sign*(61*Bounce+Active*35);Out=.66f*Kick;Bias=.33f*Wave;break;
        case EMotion::Iris:Roll=Step+90*Active;Out=.64f*Kick+.27f*Active;Slide=.124f*Wave;break;
        case EMotion::Spire:Roll=Step+102*Sign*Wave;Out=.81f*Kick;Slide=-.163f*Kick;break;
        case EMotion::Globe:Roll=Step+Sign*(93*Bounce+71*Active);Out=.69f*Kick;Bias=.225f*Wave;break;
        }
        AfterstormFrame::FParts P;
        const float Travel=R.Port==53?2.74f:R.Port==54?1.33f:R.Port==55?4.83f:3.78f;
        P.Slide.X=-Travel*(.91f+Form.Lift*.0029f)*Kick;
        P.Body[0]={Slide,0,0,0,0,Roll+Sign*Gate*(11+Form.Cut),0,0,Form.Hub};
        for(int N=0;N<2;++N){
            const float Side=N?1.f:-1.f;
            const float Wing=Unit(Out+Side*Bias+Gate*.747f);
            P.Body[N+1]={0,0,0,0,Side*Form.Lift*Wing,0,Form.AxleX,Form.AxleY*Side,Form.DialZ};
        }
        const float Meter=Sign*(208.f*Active+13.6f*Kick-39.f*Gate);
        P.Body[4]={-.08f*Kick,0,0,0,0,Meter,0,0,Form.DialZ};
        P.Pulse=1-Ramp(.019f,.123f,Age);
        return P;
    }
};
constexpr AfterstormFrame::FPath ReloadPose(int Model)
{
    const auto& R=Design(Model);
    const auto& F=Shape(Model);
    const float Side=F.Twist/52.f;
    return {float(60+R.House+F.Teeth*.66f),-5.f+2.f*Side,-16.f+2.8f*Side,7.41f+.053f*F.Lift};
}
}
