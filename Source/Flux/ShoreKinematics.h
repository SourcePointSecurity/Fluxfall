#pragma once
#include <cmath>

// Shared pose solver used in the game, in the Blender authoring scene and in
// the portable kinematic study. Units are centimetres and degrees (+X gaze).
namespace ShoreRig
{
constexpr int FirstID=11,LastID=20,MaxParts=40;
constexpr bool Known(int Id){return Id>=FirstID&&Id<=LastID;}
constexpr double Rad=.01745329251994329577,Turn=6.2831853071795864769;
struct V
{
    double X=0,Y=0,Z=0;
    constexpr V operator+(V Q)const{return {X+Q.X,Y+Q.Y,Z+Q.Z};}
    constexpr V operator-(V Q)const{return {X-Q.X,Y-Q.Y,Z-Q.Z};}
    constexpr V operator*(double K)const{return {X*K,Y*K,Z*K};}
    constexpr double Dot(V A)const{return X*A.X+Y*A.Y+Z*A.Z;}
    double Size()const{return std::sqrt(Dot(*this));}
    V Normal()const{const double L=Size();return L>1.e-8?(*this)*(1./L):V{1,0,0};}
};
enum class EPart : unsigned char { Hull,Head,Eye,Jaw,Crest,Arm,Shin,Sole,Tail,Cord,Palm,Claw,Wing,Plume,Rail };
struct FBone
{
    const char* Key;
    EPart Kind;
    V At;
    int Parent,Side;
    bool Lamp;
};
struct FShape
{
    const FBone* Bone;
    int Num,Height,Long,Wide,Legs,StepX,StepY;
    int Color[3];
};
#include "ShorePetShapes.inl"
static_assert(sizeof(Forms)/sizeof(*Forms)==LastID-FirstID+1);
constexpr const FShape& Shape(int Id){return Forms[Known(Id)?Id-FirstID:0];}
constexpr double Bound(double A,double Lo,double Hi){return A<Lo?Lo:A>Hi?Hi:A;}
constexpr double Gait(int Id){return Id==11?32.:Id==13?48.:Id==15?29.:Id==17?34.:46.;}
constexpr double ClearanceZ=3.;
// Local bearing point on the pad or claw in the companion artwork.
constexpr V Tread(int Id){return {Shape(Id).Legs==6?3.8:1.61,0.,-ClearanceZ};}
constexpr V Foot(int Id,int Ix)
{
    const auto& Body=Shape(Id);
    const int Sign=Ix%2?1:-1;
    const int Pair=Ix/2;
    return {double((!Pair?1:Body.Legs==6&&Pair==1?0:-1)*Body.StepX),double(Sign*Body.StepY),0};
}
struct FPivot
{
    V At;
    double Pitch=0,Yaw=0,Roll=0;
    V Size{1,1,1};
    V Rotate(V A)const
    {
        const double Cp=std::cos(Pitch*Rad),Sp=std::sin(Pitch*Rad);
        const double Cy=std::cos(Yaw*Rad),Sy=std::sin(Yaw*Rad);
        const double Cr=std::cos(Roll*Rad),Sr=std::sin(Roll*Rad);
        const double Y=A.Y*Cr+A.Z*Sr,Z=-A.Y*Sr+A.Z*Cr;
        const double X=A.X*Cp-Z*Sp;
        return {X*Cy-Y*Sy,X*Sy+Y*Cy,A.X*Sp+Z*Cp};
    }
    V Place(V P)const{return At+Rotate({P.X*Size.X,P.Y*Size.Y,P.Z*Size.Z});}
};
struct FSample
{
    FPivot J[MaxParts];
    double Glow=1,Eyes=1;
    int Planted=0;
};
inline FPivot Strut(V A,V B)
{
    const V D=B-A;
    FPivot R;R.At=A;
    R.Yaw=std::atan2(D.Y,D.X)/Rad;
    R.Pitch=std::atan2(D.Z,std::sqrt(D.X*D.X+D.Y*D.Y))/Rad;
    R.Size.X=D.Size()*.1;
    return R;
}
template<class Pose> inline FSample Solve(const Pose& P)
{
    const int Id=P.Id;
    const auto& Body=Shape(Id);
    FSample Q;
    const double Gain=P.Reduced?.32:1.;
    const double Clock=P.Time,Beat=Clock*(2.42+.141*(Id-11))+.7*Id;
    const double Breath=std::sin(Beat);
    const double Move=P.Move,Stride=P.Stride*Turn,Dash=P.Air;
    const double Wind=Bound(P.Wind+P.ArtLoad,0.,1.);
    const double Spark=Bound(P.Strike+P.ArtPulse,0.,1.);
    const double Cheer=Bound(P.Joy+P.Call,0.,1.);
    const double Action=Gain*(Spark-.7*Wind);
    const double Blink=Bound(1.-std::abs(std::fmod(Clock+.33*Id,3.56)-1.78)*12.,0.,1.);
    const double Rest=P.Settle,Look=Bound(P.Yaw,-37.,37.);
    const int Chirality=Id%4<2?1:-1;
    Q.Eyes=.9+.4*Spark+.2*Wind-.45*Blink;
    Q.Glow=.87+(.58*Wind+1.36*Spark+.42*Cheer+(P.LinkLeft>0?.37:0))*P.Flash;
    auto& H=Q.J[0];
    H.At={2.05*Action,Gain*Move*std::sin(Stride)*1.3,
        Body.Height+Gain*(.46*Breath+Move*std::abs(std::sin(Stride))*.81+Cheer*1.27)-Rest*1.52};
    H.Yaw=Gain*((Id==20?7.:2.)*std::sin(Beat)+Move*2.14*std::sin(Stride));
    H.Pitch=Gain*((Id==14?.78:1.87)*Breath+Wind*4.25-Spark*4.5+Dash*4.55);
    H.Roll=Gain*(Move*3.*std::sin(Stride)+P.Pivot*5.6);
    if(Id==12)H.Size={1+.04*Gain*Breath,1+.04*Gain*Breath,1-.08*Gain*Breath};
    for(int J=1;J<Body.Num;J++)
    {
        auto& Bone=Q.J[J];
        const auto& Item=Body.Bone[J];
        Bone.At=Item.At;
        const int I=Item.Side;
        switch(Item.Kind)
        {
            case EPart::Head:
                Bone.Pitch=P.Pitch*.7+Gain*(1.71*Breath+Cheer*12.-Rest*9.)+Action*9.;
                Bone.Yaw=Look*.84+Gain*Chirality*std::sin(Beat*.48)*3.;
                Bone.Roll=Gain*(Cheer*std::sin(Clock*6.)*8.-Look*.10);
                Bone.At.X+=Action*3.3;
                break;
            case EPart::Eye:Bone.Size.Z=1.-.86*Blink;break;
            case EPart::Jaw:Bone.Pitch=-Gain*(1.+Breath+Cheer*5.+Wind*7.+Spark*19.);break;
            case EPart::Crest:
                Bone.Pitch=Gain*(8.*Breath+Cheer*15.-Rest*22.-Action*12.);
                Bone.Roll=I*Gain*(11.*std::sin(Beat+.35*I)+Wind*25.);
                break;
            case EPart::Arm:
            {
                const int Pair=I/2,Sign=I%2?1:-1;
                const V RestAt=Foot(Id,I);
                // A crab alternates tripods. Four-legged pets plant diagonal
                // pairs, combining a pivot sweep with their forward stride.
                const double Swing=std::sin(Stride+((Pair+I)%2)*Turn*.5);
                const double Raise=std::cos(Stride+((Pair+I)%2)*Turn*.5);
                const double Step=Gait(Id)*.155*(Move*Swing-P.Pivot*Sign*Swing);
                const double Lift=Bound((Move+std::abs(P.Pivot))*Raise,0.,1.)*4.28+Dash*3.;
                const V Hip=H.Place({RestAt.X*.78,double(Sign)*Body.Wide*.71,-1.25});
                const V Sole=RestAt+V{Step,P.Pivot*Swing*RestAt.X*.2,Lift+P.FootZ[I]+ClearanceZ};
                if(Lift<.0001)Q.Planted|=1<<I;
                const V End=Sole+V{0,0,1.23};
                const V Axis=(End-Hip).Normal();
                const V Hint=Body.Legs==6?V{RestAt.X*.021,double(Sign),.63}:V{Pair?.88:-.92,Sign*.55,.08};
                const V Bend=(Hint-Axis*Hint.Dot(Axis)).Normal();
                const double Half=(End-Hip).Size()*.5;
                const double Length=Body.Height*.505+(Body.Legs==6?3.5:.25);
                const double Delta=Length*Length-Half*Half;
                const V Knee=(Hip+End)*.5+Bend*Bound(std::sqrt(Delta>0.?Delta:0.),1.05,10.4);
                Bone=Strut(Hip,Knee);
                Q.J[J+1]=Strut(Knee,End);
                auto& Pad=Q.J[J+2];
                Pad.At=Sole;Pad.Pitch=-Lift*2.45;
                Pad.Yaw=Sign*(Body.Legs==6?42.:10.)-P.Pivot*12.;
                J+=2;
                break;
            }
            case EPart::Tail:
                Bone.Yaw=Gain*((Id==20?18.:9.)*std::sin(Beat*1.66-I*.71)+Move*5.*std::sin(Stride-I*.47))-Look*.08;
                Bone.Pitch=Gain*((Id==13?-4.:Id==16?7.:1.)+std::sin(Beat*1.12-I*.41)*3.41+Cheer*3.1+Action*3.2);
                break;
            case EPart::Cord:
            {
                const double Theta=(I/3)*Turn/8;
                const double Curl=Gain*(15.+10.*std::sin(Beat*1.3+Theta-I%3*.73)+19.*Wind-9.*Spark);
                Bone.Pitch=std::cos(Theta)*Curl+(Id==18?27.:-5.)-Move*9.;
                Bone.Roll=-std::sin(Theta)*Curl;
                break;
            }
            case EPart::Palm:
                Bone.Yaw=I*Gain*(9.*std::sin(Beat)+14.*Wind-19.*Spark);
                Bone.Pitch=Gain*((Id==17?16.:4.)+22.*Wind-23.*Spark+Move*6.*std::sin(Stride+I));
                Bone.At.X+=Action*6.;
                break;
            case EPart::Claw:
                Bone.Pitch=(std::abs(I)==1?-1.:1.)*(6.+Gain*(2.*Breath+Wind*24.-Spark*5.));
                break;
            case EPart::Wing:
            case EPart::Plume:
            {
                const bool Outer=Item.Kind==EPart::Plume;
                const double Rate=Id==16?19.:Id==20?8.2:4.3;
                const double Sweep=Id==16?28.:Id==20?20.:8.;
                Bone.Roll=I*Gain*(Sweep*std::sin(Clock*Rate-(Outer?.64:0.))+Action*13.+Rest*14.);
                Bone.Yaw=I*Gain*(8.*std::sin(Beat)-P.Pivot*6.+Rest*15.);
                break;
            }
            case EPart::Rail:
                Bone.Pitch=P.Pitch*.48-Action*6.;
                Bone.At.X+=Action*2.53;Bone.Yaw=Look*.28;
                break;
            default:break;
        }
    }
    return Q;
}
}
