#pragma once
#include <cmath>

// Pure local motion, centimetres. No replication, input, collision or timers.
// The runtime renderer, stress tests and Blender all sample this same model.
namespace CaravanDrive
{
constexpr float Rad=.017453292519943295f;
constexpr float Tau=6.283185307179586f;
constexpr int Capacity=18;
constexpr int Parts(int K){return K==1?17:K==2?14:K==3?14:0;}
constexpr int Emitter(int K,int Side){return (K==1?15:K==2?5:10)+Side;}
struct Vec
{
    float X=0,Y=0,Z=0;
    Vec operator+(Vec B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    Vec operator-(Vec B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    Vec operator*(float S)const{return {X*S,Y*S,Z*S};}
    float Length()const{return std::sqrt(X*X+Y*Y+Z*Z);}
};
struct Joint
{
    Vec At;
    float Pitch=0,Yaw=0,Roll=0,SX=1;
    Vec Reach(float X) const
    {
        const float A=Pitch*Rad,B=Yaw*Rad;
        const float D=X*SX;
        return At+Vec{std::cos(A)*std::cos(B),std::cos(A)*std::sin(B),std::sin(A)}*D;
    }
};
struct Input
{
    int Kind=0;
    float Age=0,Step=0,Walk=0,Bearing=0,Tell=0,Strike=0,Broken=0,Hurt=0;
};
struct Frame
{
    Joint Part[Capacity]{};
    Vec Socket[2]{};
    float Iris=0,Tools=0;
};
inline float Unit(float X){return X>1.f?1.f:X<0.f?0.f:X;}
inline float Ease(float X){X=Unit(X);return X*X*(3-2*X);}
inline float Window(float A,float B,float X){return Ease((X-A)/(B-A));}
inline Joint Shaft(Vec A,Vec B,float Nominal)
{
    const auto D=B-A;
    return {A,std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Rad,std::atan2(D.Y,D.X)/Rad,0,D.Length()/Nominal};
}
inline void Solve(Frame& F,const Input& I)
{
    const int K=I.Kind;
    if(!Parts(K))return;
    const float Walk=Unit(I.Walk),Step=I.Step,Age=I.Age;
    const float Drop=Ease(Unit(I.Broken)*3);
    const float Time=1-Unit(I.Strike);
    // Tooling snaps open, hits, springs through the neutral pose and settles.
    const float Fired=Unit(I.Strike)*Window(0,.12f,Time);
    const float Coil=Window(.01f,.78f,I.Tell)+(1-Window(0,.34f,Time));
    const float Set=(1-Drop)*Unit(Coil);
    const float Lock=Unit(Window(.49f,.94f,I.Tell)+(1-Window(0,.24f,Time)))*(1-Drop);
    const float Kick=Unit(I.Hurt);
    const float Flinch=Kick*std::sin((1-Kick)*3.14f);
    const float Breath=std::sin(Age*2.91f);
    const float Shake=std::sin(Age*13.4f)*Lock;
    const float Rise=K==1?6.f:K==2?-3.5f:-7.f;
    const float Bob=(K==2?5.2f*Breath:1.4f*Breath+Walk*2.1f*std::cos(Step*2));
    const float Wobble=K==2?5.6f*std::sin(Age*2.8f):2.3f*Walk*std::sin(Step);
    const float Z=100+Bob+Set*Rise-(K==3?7.5f:12.f)*Drop-7*Fired-6*Flinch;
    const float X=K==1?(-8*Set+7*Fired):(-3*Set-5*Fired);
    const Vec C{X,0,Z};
    F.Part[0]={C,(K==1?6.f:-3.f)*Set-8*Fired+8*Flinch-10*Drop,0,Wobble};
    // A close-fitting gimbal holds the iris inside the original 12cm seal
    // and 28cm head volumes even while the body bows and the tools travel.
    const Vec Eye{20-2*Flinch-1.61f*Fired,Wobble*.49f,164+Bob*.49f-2.38f*Drop+Set*1.26f};
    F.Part[1]={Eye,(K==1?-8.f:6.f)*Set-11*Drop+6*Flinch,0,-.33f*Wobble};
    F.Part[2]={Eye,0,0,(K==2?19.f:9.f)*Breath+39*Set-19*Fired-28*Drop};
    F.Iris=(1+.71f*Set+.47f*Lock+.22f*Shake+.8f*Flinch)*(1-.68f*Drop);
    F.Tools=(.18f+.92f*Set+.94f*Lock+.39f*Shake+2.2f*Fired)*(1-Drop);
    if(K==1)
    {
        // Paired hydraulic forefeet. Match a diagonal gait to the heading
        // without turning the sight away from the target during a strafe.
        const float Bearing=I.Bearing*Rad;
        const Vec Forward{std::cos(Bearing),std::sin(Bearing),0};
        for(int L=0;L<4;++L)
        {
            const int J=3+3*L;
            const float S=L%2?1.f:-1.f;
            const bool Fore=L<2;
            const float T=Step+((L==1||L==2)?Tau*.5f:0.f);
            const float Move=Walk*(1-Set)*(1-Drop);
            const float Reach=Fore?Set*35+Fired*17:0;
            const float Elev=Fore?48*Lock+7*Set:0;
            const float Lift=Ease(std::sin(T))*13*Move;
            const Vec Foot=Vec{(Fore?39.f:-43.f)+Reach,S*((Fore?31.f:35.f)+(Fore?7*Lock:0)),14+Elev+Lift}
                   +Forward*(-17*Move*std::cos(T));
            const Vec Hip=C+Vec{Fore?21.f:-26.f,S*(Fore?19.f:23.f),Fore?7.f:-11.f};
            const Vec Knee=Hip*.48f+Foot*.52f+
                Vec{(Fore?-2.f:1.f)+(Fore?-14.f*Set:0.f),S*(13+4*Drop),Fore?8.f*Set:3.f};
            F.Part[J]=Shaft(Hip,Knee,49);
            F.Part[J+1]=Shaft(Knee,Foot,49);
            F.Part[J+2]={Foot,0,S*(Fore?8.f:13.f)};
        }
        for(int J=0;J<2;++J)
        {
            const float S=J?1.f:-1.f;
            // Curl the two conductor horns up for the lift, then flare out.
            F.Part[15+J]={C+Vec{5,S*35,24},-4+22*Set-10*Fired-21*Drop,
                          S*(2+12*Set),S*(2+14*Set-15*Fired+26*Drop)};
            // Upper split port remains above floor during the first ground preview.
            F.Socket[J]=F.Part[5+J*3].Reach(22)+Vec{0,0,10};
        }
    }
    else if(K==2)
    {
        const float Float=std::sin(Age*(5.2f+2*Walk));
        const float Cross=Window(.15f,.76f,I.Tell)*(1-.36f*Window(.76f,.98f,I.Tell));
        const float Fold=Unit(Cross+.64f*(1-Window(0,.27f,Time)))*(1-Drop);
        for(int J=0;J<2;++J)
        {
            const float S=J?1.f:-1.f;
            const Vec JointAt=C+Vec{-4+11*Fold,S*(21+4.5f*Fold),21-5*Fold};
            auto& Root=F.Part[3+J];
            Root={JointAt,6+10*Float*(1-Fold)-(19+18*S)*Fold-24*Drop,
                  S*(71-63*Fold+21*Fired-32*Drop),S*(8*Float+19*Fold)};
            const Vec FoldAt=Root.Reach(40);
            // Offset crossed tips in depth. The lower two pennants counterturn.
            auto& Wing=F.Part[5+J];
            Wing={FoldAt,14+12*Float*(1-Fold)-Fold*(24+13*S)+19*Fired-65*Drop,
                  S*(84-151*Fold+14*Fired-55*Drop),S*(16+14*Float+8*Fold)};
            F.Socket[J]=Wing.Reach(45);
            F.Part[7+J]={Root.Reach(13),-26+6*Float-24*Fold-20*Drop,
                         S*(133-23*Set+18*Fired),S*(10+6*Float)};
            F.Part[9+J]={C+Vec{-9,S*14,-22},-56+6*Float-11*Set-9*Drop,
                         S*(125+15*Float),S*(4+9*Set)};
            F.Part[11+J]={C+Vec{-6,S*16,23},45+4*Float-9*Drop,S*(100+11*Set),S*(4*Float+24*Fired)};
        }
        F.Part[13]={C+Vec{25,0,2},0,0,std::fmod(Age*96,360.f)+123*Set-63*Fired};
    }
    else
    {
        // Fixed-depth wheels roll in their direction of travel. The suspended
        // top deck can articulate independently of the floor contacts.
        F.Part[3]={{0,0,44}};
        for(int J=0;J<4;++J)
            F.Part[4+J]={{J<2?26.f:-26.f,J%2?25.f:-25.f,23},
                         -std::fmod(Step*180.f/3.14159265f,360.f)};
        for(int J=0;J<2;++J)
        {
            const float S=J?1.f:-1.f;
            const Vec Axis=C+Vec{-7,S*51.4f,13};
            const float Angle=-34+75*Set+21*Fired-21*Drop+1.52f*Breath;
            const float Yaw=S*(9+26*Drop-6*Lock);
            const float Hit=Ease((Time-.09f)/.15f)*(1-Ease((Time-.28f)/.63f));
            F.Part[8+J]={Axis,Angle,Yaw};
            F.Part[10+J]={F.Part[8+J].Reach(24+16*Lock-13*Hit),Angle,Yaw,S*(2+47*Set+103*Hit)};
            F.Socket[J]=F.Part[10+J].Reach(35);
        }
        F.Part[12]={C+Vec{31,0,3},0,0,12*Breath+120*Set-27*Fired};
        F.Part[13]={C+Vec{-32,0,15},-14-36*Lock+17*Fired+14*Drop};
    }
}
}
