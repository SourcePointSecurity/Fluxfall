#pragma once
#include <cmath>

// The material and mesh adapter live in ArcShow.cpp. This solver has no world,
// input, RNG or gameplay ownership. Palm units in cm, world art spans 100 cm.
namespace FathomMotion
{
struct FLayer
{
    float X=0,Y=0,Z=0,Pitch=0,Yaw=0,Roll=0,Size=0,Height=0,Light=0;
};
inline float Unit(float V){return V<0?0.f:V>1?1.f:V;}
inline float Curve(float V){const float U=Unit(V);return U*U*(3.f-2.f*U);}
inline float Arc(float Turns){return std::sin(6.28318531f*Turns);}
inline float Lerp(float A,float B,float F){return A+(B-A)*F;}
inline FLayer Palm(int School,bool Orbit,float Age,float HorizontalFov,bool Focus)
{
    if(Age<=0 || Age>=.38f || School<0 || School>7)return {};
    const float Zoom=Curve((HorizontalFov-41.f)/37.f);
    const float Charge=Curve((Age-(Orbit?.024f:.008f))/(Orbit?.096f:.079f));
    const float Launch=Curve((Age-.152f)/.187f);
    const float Collapse=1-Curve((Age-(Orbit?.232f:.211f))/.137f);
    const float Peak=Curve((Age-.09f)/.073f)*(1-Curve((Age-.164f)/.082f));
    const float Field=Lerp(.59f,1,Zoom);
    const float Radius=Field*Charge*Collapse*(.86f+.071f*Peak+(Orbit?.15f*Launch:.041f*Arc(Age*6)));
    if(Radius<.035f)return {};
    if(School>=4)
    {
        // Local camera-space waves unfurl up the forearm. The lunar pair
        // winds into an inclined orbit and separates at the flick of the wrist.
        const bool Tide=School==4;
        const float B=HorizontalFov<24.f?24.f:HorizontalFov>94.f?94.f:HorizontalFov;
        const float Cone=std::tan(.00872664626f*B);
        const float Width=Cone<.72f?Cone/.72f:1.f;
        const float Drive=Age*(Focus?1.29f:1.f);
        const float Flip=Arc(Drive*3.1f);
        const float Emit=(Orbit?2.28f:3.2f)+(Focus?2.26f:1.29f)*Peak;
        const float Size=Width*Charge*Collapse*(.86f+.063f*Peak+(Orbit?.128f*Launch:.029f*Flip));
        if(School>=6)
        {
            // Green leaves open across the palm. The aperture rotates inwards
            // as the beam banks light. Both scale with the actual zoom cone.
            const bool Leaf=School==6;
            const float Spin=Orbit?(Leaf?29-210*Drive-88*Launch:74+420*Drive+91*Launch):
                Leaf?13*Flip+28*Launch:42-113*Drive;
            const float X=48+(Leaf?13:7)*Launch+(Orbit?2:0);
            const float Y=(-16.2f-1.8f*(1-Charge)+(Leaf?1.2f:-1.f)*Launch)*Width;
            const float Z=(5.8f+Flip*.52f+(Leaf?4.2f:2.1f)*Launch)*Width;
            return {X,Y,Z,Leaf?-9*Flip:7*Flip,-16*Width,Spin,Size,Size,Emit*Collapse};
        }
        const float X=(Tide?51.f:46.f)+(Orbit?9.f:20.f)*Launch;
        const float Y=Width*((Tide?-17.2f:-15.6f)-2.2f*(1-Charge)-.74f*Peak+1.6f*Launch);
        const float Z=Width*((Tide?6.9f:5.8f)+.34f*Flip+(Tide?3.41f:1.85f)*Launch);
        const float Pitch=Orbit?(Tide?14*Flip:-22+21*Flip):6*Flip;
        const float Roll=Tide?(Orbit?33-370*Drive-72*Launch:-24+41*Charge-19*Launch):
            (Orbit?16+618*Drive+146*Launch:18*Flip);
        const float Yaw=Width*(Orbit?-18+16*Arc(Drive*3.7f):-12+6*Arc(Drive*2.2f));
        return {X,Y,Z,Pitch,Yaw,Roll,Size,Size,Emit*Collapse};
    }
    constexpr float Px[]={46,53,53,51};
    constexpr float Py[]={-14.1f,-14.8f,-14.8f,-15.f};
    constexpr float Pz[]={5.6f,4.4f,4.4f,7.2f};
    constexpr float Twist[]={14,28,-17,6};
    constexpr float Rate[]={421,-515,273,-306};
    const float Drive=Focus?1.27f:1.f;
    const float X=Px[School]+(Orbit?9.f:18.f)*Launch;
    const float Y=Py[School]*Lerp(.835f,1,Zoom)-2*(1-Charge)-.9f*Peak+1.55f*Launch;
    const float Z=Pz[School]*Field+.31f*Arc(4*Age)+1.7f*Launch;
    const float T=Age*Drive;
    const float Roll=Orbit?Twist[School]+Rate[School]*(T+.159f*Launch):
        School==2?42*T:School==1?-63*T:Twist[School]*Arc(T*2.5f);
    // Negative X is the viewing side of the artifact. The halo turns on
    // an oblique axis rather than spinning the central glyph out of view.
    const float Yaw=Orbit?-21+16*Arc(3*T):-13+9*Arc(2*T);
    const float Pitch=Orbit?17*Arc(3*T+.25f):7*Arc(3*T);
    const float Power=(Orbit?2.05f:3.1f)+Peak*(Focus?2.15f:1.27f);
    return {X,Y,Z,Pitch,Yaw,Roll,Radius,Radius,Power*Collapse};
}

enum EEvent { Flash, Burst, Snare, Storm, Summon, Claw };
inline float Duration(EEvent Id)
{
    return Id==Flash?.32f:Id==Burst?.56f:Id==Summon?.78f:Id==Claw?.215f:0.f;
}
inline FLayer World(EEvent Id,bool Outer,float Age,float Remaining,float Strength,bool Focus)
{
    if(Age<0||Remaining<=0)return {};
    const float Life=Duration(Id);
    const float Birth=Curve((Age+.018f)/(Id==Flash||Id==Claw?.06f:.115f));
    const float T=Life>0?Unit(Age/Life):0;
    const float Fade=Life>0?1-Curve((T-.51f)/.49f):Curve(Remaining/.245f);
    const float U=1-(1-T)*(1-T);
    const float Rate=Focus?1.21f:1;
    const float Pulse=Arc(Age*2.1f*Rate);
    float R=1,H=1,Spin=0,Lift=0;
    switch(Id)
    {
        case Flash:
            R=(Outer?.38f:.3f)+U*(Outer?.75f:.65f);
            H=Outer?.34f+.48f*U:.36f+.34f*U;
            Spin=(Outer?-93.f:34.f)*U;
            break;
        case Burst:
            R=Outer?.37f+U: .25f+.91f*U;
            H=Outer?.5f+.65f*U: .49f+.72f*U;
            Lift=(Outer?14:41)*T;
            Spin=(Outer?-97.f:48.f)*U;
            break;
        case Snare:
            R=.68f+.026f*Pulse;H=.64f+.21f*Pulse;
            Spin=Age*113*Rate;Lift=2.7f+Pulse;
            break;
        case Storm:
            R=Outer?1.53f+.13f*Pulse:1.13f+.05f*Pulse;
            H=Outer?.58f+.29f*Pulse:.79f+.17f*Pulse;
            Spin=(Outer?-75.f:31.f)*Age*Rate;
            Lift=Outer?6.f+3*Pulse:1.f;
            break;
        case Summon:
            R=.53f+.4f*U;H=.33f+.9f*U;
            Spin=U*102;Lift=27*T;
            break;
        case Claw:
            R=.22f+.37f*U;H=.39f;
            Spin=-28+13*U;Lift=10*U;
            break;
    }
    const float Size=R*Strength*Birth*Fade;
    if(Size<.009f)return {};
    return {0,0,Lift,0,Spin,0,Size,H*Strength*Birth*Fade,(2.13f+.39f*Pulse+(Focus?.38f:0.f))*Fade};
}
}

