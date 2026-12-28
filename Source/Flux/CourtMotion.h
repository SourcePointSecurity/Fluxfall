#pragma once

// Centimetres. Positive local X faces the target, positive Y is the creature's right.
// Identical solver feeds Blender contact sheets, offline checks and the game.
#include <cmath>

namespace CourtMotion
{
constexpr int Slots=20;
constexpr float Radians=.017453292519943f;
constexpr float ReleaseTime=.54f;
constexpr float BrokenTime=1.15f;

struct V
{
    float X=0,Y=0,Z=0;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(float S)const{return {X*S,Y*S,Z*S};}
    float Len()const{return std::sqrt(X*X+Y*Y+Z*Z);}
};
struct Joint
{
    V At;
    float Yaw=0,Pitch=0,Roll=0,Stretch=1;
    V Place(V Point)const
    {
        const float A=Yaw*Radians,B=-Pitch*Radians,C=-Roll*Radians;
        const V R={Point.X*Stretch, Point.Y*std::cos(C)-Point.Z*std::sin(C),Point.Z*std::cos(C)+Point.Y*std::sin(C)};
        const float X=R.X*std::cos(B)+R.Z*std::sin(B);
        return At+V{X*std::cos(A)-R.Y*std::sin(A),X*std::sin(A)+R.Y*std::cos(A),R.Z*std::cos(B)-R.X*std::sin(B)};
    }
};
struct Rig
{
    Joint Part[Slots];
    V Tip[2];
};
struct Input
{
    int Kind=1;
    float Time=0,Walk=0,Phase=0,Heading=0,Tell=0,Hit=0;
    float Strike=0,Broken=0; // normalized time remaining
    bool LowMotion=false;
    float Ground[2]={};
};

inline float Sat(float V0){return V0<0?0:V0>1?1:V0;}
inline float Ease(float T){const float U=Sat(T);return U*U*(3-2*U);}
inline Joint Link(V From,V To,float Rest=40)
{
    const V D=To-From;
    return {From,std::atan2(D.Y,D.X)/Radians,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Radians,0,D.Len()/Rest};
}
inline int Count(int K){return K==2?20:K==4?18:19;}
inline const char* PartName(int K,int J)
{
    constexpr const char* Common[]={"heart","mask","back","mantle_l","mantle_r","arm","arm","wrist","wrist"};
    constexpr const char* Leg[]={"thigh","thigh","shin","shin","foot","foot"};
    constexpr const char* Tools[4][2]={{"talon","talon"},{"bow","draw"},{"wand","wand"},{"drum","beater"}};
    constexpr const char* Moth[]={"crest_l","crest_r","hind_l","hind_r","silk_l","silk_r","tassel","tassel"};
    if(J<9)return Common[J];
    if(J<11)return Tools[K-1][J-9];
    if(K==3)return Moth[J-11];
    if(J<17)return Leg[J-11];
    return K==1?"claw":K==4?"tongue":J==19?"arrow":"string";
}
inline void Solve(Rig& P,const Input& I)
{
    const int K=I.Kind;
    const float Phase=I.Phase*6.2831853f;
    const float Air=I.LowMotion?.38f:1.f;
    const float Breath=Air*std::sin(I.Time*2.37f);
    const float Beat=Air*std::sin(I.Time*7.1f);
    const float Recoil=(I.Strike>0?Ease((1-I.Strike)*8)*Ease(I.Strike*1.3f):0);
    const float Snap=(I.Strike>0?Ease((1-I.Strike)*5)*Ease(I.Strike*2.4f):0);
    const float Crumple=std::sin(Sat(I.Broken)*1.5707963f);
    const float Ready=I.Strike>0?Ease(I.Strike*1.8f):Ease(I.Tell*1.31f);
    const float Wind=I.Strike>0?Ready*(1-Ease((1-I.Strike)*4.4f)):Ready;
    const float Hurt=Air*(I.Hit*I.Hit);
    const float Wave=std::sin(Phase)*I.Walk;
    const float Sway=K==3?2.4f*Beat:Wave*2.1f;
    const float Rise=K==3?5*Breath+3*Beat:-2.6f*std::abs(Wave)+Breath;
    const float Drop=Rise-8*Crumple-2*Hurt;
    const float Crouch=K==1?-6*Wind+2*Snap:K==4?2*Wind:-1*Wind;
    const float BodyZ=110+Drop+Crouch;
    const float Pitch=-7*Crumple+2*Breath-3*I.Walk+4*Hurt;
    const float Lean=K==1?-5*Wind+10*Snap:K==2?3*Wind-4*Recoil:-4*Recoil;
    const float X=Lean-4*Hurt-7*Crumple;
    P.Part[0]={{X,Sway,BodyZ},Wave*5,Pitch,-Sway};
    P.Part[1]={{20+X*.38f,Sway,164+Drop*.82f+Crouch*.48f},-Sway,Pitch-9*Crumple+3*Recoil,Sway*1.4f};
    P.Part[2]={{X-17,Sway,BodyZ+16},Wave*5,Pitch+Beat*1.8f,Sway};
    for(int N=0;N<2;++N)
    {
        const float S=N?1.f:-1.f;
        const V Root={X-1,S*(K==4?34.f:27.f)+Sway,BodyZ+19};
        const float Swing=Wave*S;
        P.Part[3+N]={Root,Wave*4,Swing*6-9*Wind,-S*(3+5*Breath+10*Wind+3*Beat)};
        V Elbow,Hand;
        if(K==1)
        {
            Elbow={X-4+23*Snap,S*(43+20*Wind),BodyZ-18+17*Wind-6*Snap};
            Hand={31+X+36*Snap+5*Swing,S*(56+21*Wind-36*Snap),BodyZ+2+17*Wind+S*8*Snap-7*Swing};
            P.Part[9+N]={Hand,S*(17+19*Wind-45*Snap),43-37*Wind-41*Snap-10*Crumple,S*(12+51*Wind+63*Snap)};
            P.Part[17+N]={Hand,S*(22+22*Wind-39*Snap),61-8*Wind-38*Snap-10*Crumple,S*(12+51*Wind+63*Snap)};
            P.Tip[N]=P.Part[9+N].Place({65,0,8});
        }
        else if(K==2)
        {
            const float Raised=Ready*(1-.26f*Recoil);
            const V Grip={40+24*Raised+2*Swing,-42-21*Raised,BodyZ-14+32*Raised};
            if(!N)
            {
                Hand=Grip;
                Elbow={X+6+3*Raised,-56-17*Raised,BodyZ-22+13*Raised};
                P.Part[9]={Grip,-4,2+Recoil*9,-27+13*Raised};
            }
            else
            {
                Elbow={X+40-2*Wind,12-13*Raised,BodyZ-17+26*Raised};
                Hand={38-12*Wind+5*Snap,-24-29*Raised+8*Snap,BodyZ-10+28*Raised};
                P.Part[10]={Hand,3*Swing,5*Raised,30};
                const V Nock=Hand+V{0,-4,0};
                P.Part[17]=Link(Nock,P.Part[9].Place({-10,0,74}));
                P.Part[18]=Link(Nock,P.Part[9].Place({-10,0,-74}));
                P.Part[19]=Link(Nock,P.Part[9].Place({18,8,0}));
                P.Tip[0]=P.Tip[1]=P.Part[19].Place({40,0,0});
            }
        }
        else if(K==3)
        {
            Elbow={X+7,S*(37+9*Wind),BodyZ-11};
            Hand={31+20*Ready,S*(33+12*Wind+13*Snap),BodyZ-23+28*Ready+3*Beat};
            P.Part[9+N]={Hand,S*(19-17*Ready),-40+42*Ready+10*Recoil,S*(40+33*Ready)};
            P.Tip[N]=P.Part[9+N].Place({34,0,0});
            const V Wing={X-12,S*17,BodyZ+11};
            P.Part[11+N]={Wing,S*(22+7*Beat),0,-S*(10+14*Beat+21*Wind-22*Snap)};
            P.Part[13+N]={Wing+V{-3,0,-7},S*(28+4*Beat),0,S*(20-8*Beat-9*Wind+8*Snap)};
            P.Part[15+N]={{X-10,S*13,BodyZ-18},S*(12+Beat*6),6+11*Beat+22*Wind,S*(2+9*Wind)};
            P.Part[17+N]={P.Part[15+N].Place({-20,S*10,-43}),S*12,10+18*std::sin(I.Time*6-.65f)*Air,S*8};
        }
        else if(!N)
        {
            Elbow={X+18,-54,BodyZ-17+8*Wind};
            Hand={53-6*Recoil,-31-7*Wind,BodyZ-8+8*Ready+3*Swing};
            P.Part[9]={Hand,2-4*Wind,2+5*Recoil+Swing*3,0};
            P.Part[17]={P.Part[9].Place({0,0,-32}),0,10*Wave+13*std::sin(I.Time*13)*Recoil,0};
            P.Tip[0]=P.Part[9].Place({10,0,0});
        }
        else
        {
            Elbow={X+7+22*Snap,57+15*Wind-17*Snap,BodyZ-19+17*Wind};
            Hand={37+11*Wind+29*Snap,53+21*Wind-46*Snap,BodyZ-14+39*Wind+11*Snap};
            P.Part[10]={Hand,3+4*Wind-104*Snap,47+22*Wind-38*Snap,0};
            P.Tip[1]=P.Part[10].Place({36,0,0});
        }
        P.Part[5+N]=Link(Root,Elbow);
        P.Part[7+N]=Link(Elbow,Hand);
        if(K==3)continue;
        const float T=I.Phase+.5f*N;
        const float U=T-std::floor(T);
        const float SwingT=Sat((U-.47f)/.53f);
        const float Course=(.235f-U+Ease(SwingT))*I.Walk*71.f;
        const float Step=I.Walk*(1-std::cos(6.2831853f*SwingT))*(K==4?5:7);
        const float Track=K==4?24.f:18.f;
        const float Lateral=std::sin(I.Heading*Radians)*Course*.58f;
        const float TrackY=std::fmax(12.8f,Track+Lateral*S);
        const V Hip={X-4,S*Track*.76f+Sway,BodyZ-28};
        const V Foot={std::cos(I.Heading*Radians)*Course-3+S*3,TrackY*S,Step+I.Ground[N]};
        const V Knee={18+(Hip.X+Foot.X)*.5f+.44f*Step,S*(Track+2)+Lateral*.56f,45+Step*.65f+Drop*.61f};
        P.Part[11+N]=Link(Hip,Knee);
        P.Part[13+N]=Link(Knee,Foot+V{0,0,11});
        P.Part[15+N]={Foot,S*4+std::sin(I.Heading*Radians)*5*I.Walk,Step*.8f,0};
    }
}
}
