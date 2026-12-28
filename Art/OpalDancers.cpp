// A small semantic host for the actual gameplay functions from OpalCourt.cpp.
// The probe script writes OpalSelected.inl from the shipping source verbatim.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include "OpalMotion.h"
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector(double A=0,double B=0,double C=0):X(A),Y(B),Z(C){}
    FVector operator+(FVector V)const{return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V)const{return {X-V.X,Y-V.Y,Z-V.Z};}
    FVector operator*(double K)const{return {K*X,K*Y,K*Z};}
    FVector operator^(FVector V)const{return {Y*V.Z-Z*V.Y,Z*V.X-X*V.Z,X*V.Y-Y*V.X};}
    bool IsNearlyZero()const{return std::abs(X)+std::abs(Y)+std::abs(Z)<.0001;}
    double Size2D()const{return std::hypot(X,Y);}
    double Dot2D(FVector B)const{return X*B.X+Y*B.Y;}
    static double Dist2D(FVector A,FVector B){return (A-B).Size2D();}
    FVector GetSafeNormal2D()const{return Size2D()>.001?FVector(X,Y,0)*(1/Size2D()):FVector();}
    FVector GetClampedToMaxSize2D(double M)const{return Size2D()<=M?*this:GetSafeNormal2D()*M+FVector(0,0,Z);}
    static const FVector UpVector;
};
const FVector FVector::UpVector(0,0,1);
struct FRotator
{
    float Yaw;
    FRotator(float,float A,float):Yaw(A){}
    FVector RotateVector(FVector A)const
    {
        const double T=Yaw*SummitAct::Rad;
        return FVector(std::cos(T)*A.X-std::sin(T)*A.Y,std::sin(T)*A.X+std::cos(T)*A.Y,A.Z);
    }
};
struct FMath
{
    static float Max(float A,float B){return std::max(A,B);}
    template<class T>static T Min(T A,T B){return std::min(A,B);}
    static FVector ClosestPointOnSegment(FVector Here,FVector A,FVector B)
    {
        FVector Delta=B-A;
        double T=std::clamp((Here-A).Dot2D(Delta)/std::max(.0001,Delta.Dot2D(Delta)),0.,1.);
        return A+Delta*T;
    }
};
struct FLinearColor { FLinearColor(float,float,float){} };
struct FNav
{
    bool Wall=false;
    FVector OnFloor(FVector P){return P;}
};
struct FOpera { bool Boost=false; bool Hard(){return Boost;} };
struct FRig { SummitAct::FPose Pose; int Volley=0;float Echo=0; };
struct FHostile
{
    int Type=0,Pattern=0;
    float Stun=0,Wind=0,WindMax=0,Attack=0,Turn=0,HP=80,Disrupt=0,Strike=0,Dash=0,Scale=1;
    FVector Lock,Pos;
    FRig* Chorus=nullptr;
    FVector At(double H)const{return Pos+FVector(0,0,H);}
};
static void Verify(bool B,int L){if(!B){std::fprintf(stderr,"Dancer condition failed %d\n",L);std::exit(2);}}
#define EXPECT(X) Verify((X),__LINE__)
struct AField
{
    FVector P;
    FOpera Opera;
    FNav Nav;
    float Evade=0;
    int Cues[10]={},Bolts=0,Damage=0;
    AField* GetWorld(){return this;}
    FVector GetActorLocation()const{return P;}
    void Bolt(FVector A,FVector B,float Speed,float Power)
    {
        EXPECT((A-B).Size2D()>1&&Speed>=1060&&Power>=8&&Power<=11);
        ++Bolts;
    }
    void Flare(FVector,FLinearColor,float,float,int,float){}
    void TakeHit(float Pwr){EXPECT(Pwr==14||Pwr==17);++Damage;}
};
static void FluxWorldSound(AField* F,int N,FVector,float,float)
{
    EXPECT(N>=628&&N<=637);++F->Cues[N-628];
}
namespace FluxContact
{
static bool Path(AField* F,FVector,FVector){return !F->Nav.Wall;}
static bool ClearStep(FNav& N,FVector,FVector){return !N.Wall;}
static bool GroundPath(AField* F,FVector,FVector){return !F->Nav.Wall;}
static bool MeleePath(AField* F,const FHostile&,FVector){return !F->Nav.Wall;}
}
namespace OpalCourt
{
FVector Eye(const FHostile&);
#include "OpalSelected.inl"
static void Trial(int Kind,int Hard,int Mode,int Rate,int Yaw)
{
    FHostile B;AField F;FRig R;B.Chorus=&R;
    R.Pose.Target[0]={18,0,144};B.Pos={-5120,5120,1024};B.Type=Kind;B.Turn=float(Yaw);
    const FVector Axis=FRotator(0,float(Yaw),0).RotateVector({1,0,0});
    F.P=B.Pos+Axis*(Kind?1590.:396.)+FVector(0,0,92);B.Lock=F.P;
    F.Opera.Boost=Hard!=0;
    Raise(F,B);
    EXPECT(B.Wind>0&&B.WindMax==B.Wind&&F.Cues[Kind*5+1]==1);
    if(Mode==1)
    {
        Hurt(F,B,false);EXPECT(B.Wind>0);
        Hurt(F,B,true);EXPECT(B.Wind==0&&B.Stun>0&&B.Attack>=1);return;
    }
    B.Wind=0;
    if(Mode==2)F.Nav.Wall=true;
    if(Mode==3)F.Evade=.4f;
    if(Mode==4)F.P=F.P+(FVector::UpVector^Axis)*360.;
    Attack(F,B);EXPECT(B.Pattern==1);
    if(Mode==5)B.Stun=.4f;
    if(Mode==6)B.Disrupt=.4f;
    if(Mode==7&&Kind)Hurt(F,B,true);
    for(int J=0;J<Rate;++J)
    {
        Advance(F,B,1.f/Rate);
        if(B.Dash>0)Pounce(F,B,1.f/Rate);
    }
    EXPECT(B.Dash<=0&&R.Volley==0);
    EXPECT(F.Bolts==(Kind&&Mode!=2?(Mode>=5?1:3):0));
    EXPECT(F.Damage==(!Kind&&(Mode==0||Mode==7)?1:0));
    B.HP=0;Hurt(F,B,true);EXPECT(F.Cues[4+Kind*5]==1);
}
}
int main()
{
    int N=0;
    for(int Type:{0,1})for(int Hard:{0,1})for(int Mode=0;Mode<8;++Mode)
    for(int Rate:{20,30,60,91,144})for(int Yaw=-180;Yaw<180;Yaw+=12)
    {OpalCourt::Trial(Type,Hard,Mode,Rate,Yaw);++N;}
    std::printf("Opal dancers PASS / %d combat sequences\n",N);
}
