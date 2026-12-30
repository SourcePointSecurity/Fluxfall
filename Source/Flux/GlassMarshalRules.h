#pragma once

// The Keep's optical surveyor. One mark is taken immediately. The second
// locks to the operator after a deliberate hold. When these coincide the
// two mirrors feed back. The one remaining blast can still be dodged.
namespace GlassMarshal
{
enum class EProgram:int {Survey,Shutter,Duplex};
constexpr int Parts=36,Plates=3,Samples=12;
constexpr int FoldCredit=1,CutCredit=2;
constexpr float Increased=1.36f,Exposure=2.67f;
constexpr double StackRadius=114.,StackRise=42.;
constexpr bool Seat(int Round,int Issued,int Total){return Round==4&&Issued>=4&&Issued+3<Total;}
constexpr bool Aligned(double Square,double Rise)
{
    return Square>=0.&&Square<=StackRadius*StackRadius&&Rise<=StackRise&&Rise>=-StackRise;
}
constexpr EProgram Program(int Lane,int Number,int Phase)
{
    if(Phase>=2)return EProgram::Duplex;
    return (Lane==2)!=(Number%2!=0)?EProgram::Shutter:EProgram::Survey;
}
constexpr float Warning(EProgram K,int Phase)
{
    if(K==EProgram::Duplex)return 2.60f;
    return (K==EProgram::Survey?2.23f:1.89f)-.13f*Phase;
}
constexpr float Second(int Phase){return Phase>=2?.84f:Phase==1?.82f:.95f;}
constexpr float Cool(int Phase){return Phase>=2?2.39f:Phase==1?2.91f:3.32f;}
constexpr float Radius(int Phase,bool Folded){return Folded?150.f:180.f+Phase*13.f;}
constexpr float Delay(bool Folded,int I){return Folded?.91f:.71f+.19f*I;}
constexpr float Weight(float Multiplier,float Output)
{
    const float Base=3100.f*Multiplier;
    const float Target=48.f*Output,Ceiling=94000.f+.39f*Base;
    const float Bound=Target>Ceiling?Ceiling:Target;
    return Bound>Base?Bound:Base;
}
struct FSurvey
{
    EProgram Program=EProgram::Survey;
    int Started=0,Phase=0,Locks=0,Folds=0,Breaks=0,Volleys=0,Shots=0;
    bool Folded=false,Cut=false;
    float Force=0;
    constexpr bool Floor()const{return Program!=EProgram::Shutter;}
    constexpr bool Lens()const{return Program!=EProgram::Survey;}
    constexpr bool ShutterOpen()const{return Lens()&&!Cut&&(Program==EProgram::Shutter||Locks==2);}
    constexpr void Begin(int Lane,int Band)
    {
        Program=GlassMarshal::Program(Lane,Started,Band);
        ++Started;Phase=Band;Force=0;Folded=Cut=false;
        Locks=Floor()?1:0;
    }
    constexpr bool Ready(float Since)const{return Floor()&&Locks==1&&Since>=Second(Phase);}
    constexpr bool Capture(bool Valid,bool Close)
    {
        if(!Floor()||Locks!=1)return false;
        Locks=2;Folded=Valid&&Close;
        if(Folded)++Folds;
        return Folded;
    }
    constexpr bool Impact(float Fraction,bool Critical,bool Primed)
    {
        if(!ShutterOpen()||!(Fraction>0.f))return false;
        Force+=Fraction*(Primed?1.72f:1.f);
        if(!Critical&&Force<.046f)return false;
        Cut=true;++Breaks;
        return true;
    }
    constexpr int Credit()const{return (Folded?FoldCredit:0)|(Cut?CutCredit:0);}
};
static_assert(Program(1,0,0)==EProgram::Survey&&Program(2,0,0)==EProgram::Shutter);
static_assert(Program(1,1,0)==EProgram::Shutter&&Program(2,1,1)==EProgram::Survey);
static_assert(Program(1,2,2)==EProgram::Duplex&&Program(2,3,2)==EProgram::Duplex);
static_assert(Warning(EProgram::Duplex,2)-Second(2)>1.5f);
}

