#pragma once

// No actor ownership or global time. Exactly one resource budget per invocation.
namespace MoonPack
{
constexpr int Hound=0,Guard=1,Hart=2;
constexpr float Announce(int Form){return Form==Guard?.32f:Form==Hart?.38f:.26f;}
constexpr float Reach=155.f;
constexpr float Shield=330.f;
constexpr float Chase=460.f;
constexpr float MinRush=500.f;
constexpr float MaxRush=1710.f;
constexpr float Recovery=2.4f;
constexpr double Score(double Distance,double Range,double Detour,bool Taken,bool Sticky,bool Pointed,
    bool Bell,bool Boss,double Radius)
{
    return Distance+Range*.23+Detour+(Taken?724.:0.)-(Sticky?180.:0.)
        -(Pointed?Radius:0.)-(Bell?Radius*(Boss?.68:2.3):0.);
}
inline bool Eligible(double Range,double Limit,double Lift,bool Visible)
{
    return Visible&&Range<=Limit&&Lift<276.;
}
struct FBudget
{
    int Form=0,Gift=0,Blocks=0,Runs=0,Follow=0;
    float Ward=0,Charge=0;
    bool Counter=false;
    void Start(int Kind,int Ability)
    {
        *this=FBudget{};
        Form=Kind<0||Kind>2?0:Kind;
        Gift=Ability<0||Ability>2?0:Ability;
    }
    int Left()const{return Form==Guard?(Gift==1?4:3)-Blocks:0;}
    bool Ready()const{return Ward<=0&&Left()>0;}
    void Tick(float Dt)
    {
        if(Dt<=0)return;
        Ward=Ward>Dt?Ward-Dt:0;
        Charge=Charge>Dt?Charge-Dt:0;
    }
    bool Block()
    {
        if(!Ready())return false;
        Ward=Gift==1?2.f:3.f;
        ++Blocks;
        Counter=Gift==2;
        return true;
    }
    bool Rush(bool Different,double D)
    {
        if(Form!=Hart||D<MinRush||D>MaxRush||Charge>(Gift==1&&Different?.8f:0.f))return false;
        ++Runs;Charge=Recovery;
        return true;
    }
    float Power(bool Dash,bool Pursuit)const
    {
        if(Form==Guard)return .72f+(Counter?.75f:0.f);
        if(Form==Hart)return .88f+(Dash?.55f:Pursuit&&Follow>0?.22f:0.f);
        return 1.f;
    }
    void Contact(bool Dash,bool Pursuit)
    {
        if(Form==Guard)Counter=false;
        if(Form==Hart&&Gift==2)
        {
            if(Dash)Follow=2;
            else if(Pursuit&&Follow>0)--Follow;
        }
    }
};
}
