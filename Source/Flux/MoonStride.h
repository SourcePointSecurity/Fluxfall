#pragma once
#include <cmath>

// Pure local solve, cm +X nose +Y right +Z up. Same poses exported for Blender.
namespace MoonStride
{
constexpr int Count=21;
constexpr float Rad=.01745329252f,Tau=6.28318530718f;
inline float Clamp(float X,float A=0,float B=1){return X<A?A:X>B?B:X;}
inline float Ease(float X){X=Clamp(X);return X*X*(3-2*X);}
struct V
{
    float X=0,Y=0,Z=0;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(float R)const{return {X*R,Y*R,Z*R};}
};
inline float Length(V P){return std::sqrt(P.X*P.X+P.Y*P.Y+P.Z*P.Z);}
inline float Dot(V A,V B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
struct FJoint
{
    V P;
    float Pitch=0,Yaw=0,Roll=0,SZ=1;
    V At(V Q)const
    {
        const float A=Pitch*Rad,B=Yaw*Rad,C=Roll*Rad;
        const float U=Q.Y*std::cos(C)+SZ*Q.Z*std::sin(C);
        const float W=SZ*Q.Z*std::cos(C)-Q.Y*std::sin(C);
        const float T=Q.X*std::cos(A)-W*std::sin(A);
        return P+V{T*std::cos(B)-U*std::sin(B),T*std::sin(B)+U*std::cos(B),Q.X*std::sin(A)+W*std::cos(A)};
    }
};
struct FInputs
{
    int Form=0,Index=0;
    float Age=0,Stride=0,Motion=0,Wind=0,Lunge=0,Guard=0,Aim=0,Turn=0;
};
struct FDrive
{
    float Move=0,Prepare=0,Brace=0,Look=0,Lean=0;
    bool Started=false;
    void Follow(FInputs I,float Dt)
    {
        const bool Snap=Dt<=0||!Started;
        const float A=Snap?1.f:1-std::exp(-Dt*24),B=Snap?1.f:1-std::exp(-Dt*11);
        Move+=(Clamp(I.Motion)-Move)*A;
        Prepare+=(Ease(I.Wind)-Prepare)*A;
        Brace+=(Clamp(I.Guard)-Brace)*B;
        Look+=(Clamp(I.Aim,-24,26)-Look)*B;
        Lean+=(Clamp(I.Turn,-1,1)-Lean)*B;
        Started=true;
    }
};
struct FPose
{
    FJoint J[Count]{};
    V Hip[4]{},Toes[4]{},Tip,Mouth;
    bool Planted[4]{};
    float Attack=0;
};
inline FJoint Link(V A,V B)
{
    const V D=B-A;
    return {A,std::atan2(D.X,-D.Z)/Rad,0,-std::atan2(D.Y,std::sqrt(D.X*D.X+D.Z*D.Z))/Rad,Length(D)/33};
}
// Generate the paw XY requests first. UE supplies its own four floor samples
// before SetLegs. The contact portion is linear in distance, not in seconds.
inline void Shape(FPose& O,const FInputs& I,const FDrive& D)
{
    const bool Guard=I.Form==1,Hart=I.Form==2;
    const float G=Guard?D.Brace:0,T=I.Age+I.Index*.74f,M=D.Move;
    const float Cycle=Hart?248.f:Guard?199.f:221.f;
    const float P=I.Stride/(.035f*Cycle)+I.Index*.237f;
    const float Beat=std::sin(Tau*P),Float=std::sin(Tau*(P+.07f));
    const float A=D.Prepare,F=Clamp(I.Lunge/.24f);
    const float Snap=Ease(F*1.4f),Leap=std::sin(F*3.14159265f),Strike=Clamp(Snap*.73f+Leap*.45f);
    O.Attack=Strike;
    const float Rest=std::sin(T*2.95f);
    const float Base=Guard?62.f:Hart?70.f:65.f;
    const float Weight=Base+Rest*1.08f+(Hart?5.8f:Guard?2.f:3.7f)*Float*M-5.1f*A-2.8f*G;
    const float Shove=(Hart?17.f:Guard?10.f:13.f)*Strike-6.f*A;
    const float Raise=Strike*(Guard?3:9);
    const float Yaw=D.Lean*(Hart?7:5);
    O.J[0]={{-22+Shove*.64f,0,Weight-2+Raise*.32f-Beat*M*2},-4*M*Beat-5*A+4*Strike,-Yaw*.6f,2*Beat*M};
    O.J[1]={{17+Shove,0,Weight+Raise+Beat*M*1.8f},2+M*Beat*5-8*A+7*Strike-3*G,Yaw,-Yaw*.66f};
    const auto& Chest=O.J[1];
    O.J[2]={Chest.At({17,0,5}),Chest.Pitch*.7f+Rest*.95f-9*A-(Hart?16:6)*Strike+G*5,Yaw*.89f};
    O.J[3]={O.J[2].At({15,0,Hart?22.f:12.f}),D.Look*.73f-M*4*Beat+3*Rest-(Hart?16:6)*A-(Hart?24:9)*Strike+G*3,
        (1-M)*(1-A)*5*std::sin(T*2.07f)+Yaw*.7f,2.3f*std::sin(T*1.68f)};
    const auto& Skull=O.J[3];
    const float Gap=(Hart?2.f:5.f)+2*Rest+M*6+(Hart?4:25)*A+(Hart?1:11)*Leap;
    O.J[4]={Skull.At({3,0,-4}),Skull.Pitch-Gap,Skull.Yaw,Skull.Roll};
    O.Mouth=Skull.At({24,0,-3});
    for(int S=0;S<2;++S)
    {
        const float Y=S?1.f:-1.f;
        const float Flick=std::pow(Clamp(std::cos(3.8f*T+Y*1.3f)),16.f);
        O.J[5+S]={Skull.At({-3,Y*7,9}),Skull.Pitch+Y*Flick*14+M*17+19*A,Skull.Yaw+Y*(5+9*Flick),Skull.Roll+Y*((Hart?33:12)+6*G+16*Flick)};
    }
    const float Wick=std::sin(6*T+P*4);
    O.J[7]={O.J[0].At({-17,0,5}),17+Rest*5-M*23+8*Beat*M+15*A-20*Strike-(Hart?21:0),
        Wick*15-Yaw*1.4f};
    O.J[8]={O.J[7].At({Hart?-14.f:-24.f,0,0}),O.J[7].Pitch+17+9*std::sin(7*T)-12*Leap,
        O.J[7].Yaw+18*std::sin(6*T+P*4-1)};
    O.Tip=O.J[8].At({Hart?-13.f:Guard?-17.f:-29.f,0,0});
    for(int L=0;L<4;++L)
    {
        const bool Front=L<2;
        const float Side=L%2?1.f:-1.f;
        const V H=Front?Chest.At({11,Side*(Guard?16:Hart?10:13),0}):O.J[0].At({-5,Side*(Hart?11:13),0});
        O.Hip[L]=H;
        const float Offset=Guard?(L==1||L==2?.5f:0.f):Hart?(Front?.03f:.51f)+L%2*.05f:(Front?0.f:.48f)+L%2*.156f;
        const float Phase=P+Offset-std::floor(P+Offset);
        const float Duty=Guard?.254f:Hart?.172f:.218f;
        const float Air=Clamp((Phase-Duty)/(1-Duty));
        const float Swing=std::sin(Air*3.14159265f);
        const float Step=Cycle*Duty*(.5f-Clamp(Phase/Duty)+Ease(Air));
        const float Lift=(Hart?23:Guard?11:15)*Swing*(Front?1.05f:.88f)*M;
        const float PawLead=Front?32.f:-34.f;
        const float PadX=PawLead+Step*M+(Front?Strike*23.f+2*A:-3*A+Strike*6.f);
        const float PadY=Side*((Front&&Guard?17.f:Hart?11.4f:14.f)+4*G+1.8f*Swing*M);
        const float Pop=Front?(Hart?20.f:12.f)*Leap+Strike*5:0;
        O.Toes[L]={PadX,PadY,8+Lift+Pop};
        O.Planted[L]=Lift+Pop<.0001f;
        O.J[11+L*3]={{},Swing*M*17*(Air-.54f)+(Front?4*Leap:0.f),Side*3};
    }
}
inline void SetLegs(FPose& O,const float Floor[4])
{
    for(int L=0;L<4;++L)
    {
        const V H=O.Hip[L],A=O.Toes[L]+V{0,0,Floor[L]};
        const V HA=A-H;
        const float D=Length(HA);
        const V Axis=HA*(1.f/(D>.01f?D:.01f));
        const V Pole={L<2?-1.f:1.f,L%2?.08f:-.08f,0};
        const V Across=Pole-Axis*Dot(Pole,Axis);
        const float Bone=L<2?30.f:33.f;
        const float L2=Bone*Bone-D*D*.25f;
        V Knee=(H+A)*.5f+Across*(std::sqrt(L2>12?L2:12)/(Length(Across)+.00001f));
        // A gathered stride folds elbow and stifle toward one another. Reserve the
        // width of both joint caps by allowing the tucked limb sleeve to shorten.
        const float Mid=(O.Hip[L%2].X+O.Hip[2+L%2].X)*.5f;
        Knee.X=L<2?Clamp(Knee.X,Mid+8,90):Clamp(Knee.X,-90,Mid-8);
        O.J[9+L*3]=Link(H,Knee);O.J[10+L*3]=Link(Knee,A);
        O.J[11+L*3].P=A;
    }
}
}
