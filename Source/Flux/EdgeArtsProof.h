#pragma once
#include "EdgeArtsBook.h"
#include "EdgeArtsMotion.h"
#include "EdgeArtsDiagram.h"
#include <initializer_list>
#include <cstring>

namespace EdgeArts::Audit
{
struct FTally
{
    int Codes=0,Weapons=0,Choices=0,Active=0,Guarded=0,Angles=0,PosesChecked=0,Locks=0;
};
inline constexpr bool Empty(const FPayout& X)
{
    return X.Heal==0.f&&X.Shield==0.f&&X.Dash==0.f&&X.Haste==0.f&&X.Pet==0.f&&X.Mana==0.f&&
        X.Spell==0.f&&X.Nova==0.f&&X.Medic==0.f&&X.Hero==0.f&&X.Prime==0.f&&X.Seconds==0.f&&
        X.Reload==0.f&&!X.Overflow&&!X.ReadyDash;
}
inline bool Rates(FTally& T)
{
    for(int Kind=0;Kind<EdgeLaw::Families;++Kind)for(int Branch:{0,1})
    for(bool Heavy:{true,false})for(int Hz:{15,24,30,48,60,90,120,144,240})
    {
        const int Item=Kind*EdgeLaw::Variants+4;
        const int XP=EdgeLaw::MaxXP;
        const int Code=Branch?Mask:0;
        const float Dt=1.f/float(Hz);
        FClock C;
        C.Start(Item,Code,XP,true);
        const double GuardTime=Branch?.26:.17;
        int Frames=0;
        while((Frames+1)*Dt<GuardTime-.0005)
        {
            C.Tick(Dt,Item);
            ++Frames;
        }
        const float Power=C.Intercept(Item,100.f,Heavy);
        const float Expected=100.f-(Branch?22.f:40.f)*(Heavy?.5f:1.f);
        if(std::abs(Power-Expected)>.0001f||C.Drive(Item)!=1||C.Intercept(Item,100.f,Heavy)!=100.f)return false;
        C.Start(Item,Code,XP,false);
        if(C.Swing.Live()||C.GuardTime>0.f||C.Prompt(Item,Code,false)!=EUse::Ordinary||
           C.Prompt(Item,Code,true)!=EUse::Counter)return false;
        C.Start(Item,Code,XP,true);
        if(!C.Swing.Counter()||C.Swing.Price()!=1||C.Swing.Paid||C.Drive(Item)!=1)return false;
        if(!C.Confirm(Item,true)||C.Confirm(Item,true)||C.Drive(Item)!=0||C.CounterTime!=0.f)return false;
        C.Start(Item,Code,XP,true);
        if(C.Swing.Live()||C.GuardTime>0.f||C.Intercept(Item,100.f,Heavy)!=100.f)return false;
        for(int I=0;I<Hz*3;++I)C.Tick(Dt,Item);
        if(C.Rest(Item)>0.f||C.GuardLock<=0.f)return false;
        C.Start((Item+12)%EdgeLaw::Count,Code,XP,true);
        if(C.GuardTime>0.f)return false;
        for(int I=0;I<Hz*3+1;++I)C.Tick(Dt,Item);
        C.Start(Item,Code,XP,true);
        if(C.GuardTime<=0.f)return false;
        for(int I=0;I<Frames+2;++I)C.Tick(Dt,Item);
        if(C.Intercept(Item,100.f,Heavy)!=100.f||C.Drive(Item)!=0)return false;
        ++T.Guarded;
    }
    return true;
}

inline bool Economy(FTally& T)
{
    for(int Item=0;Item<EdgeLaw::Count;++Item)
    {
        ++T.Weapons;
        for(int Code=0;Code<=Mask;++Code)
        {
            const int XP=EdgeLaw::MaxXP;
            FClock C;
            for(int I=0;I<3;++I)
            {
                C.Start(Item,Code,XP,false);
                if(C.GuardTime!=0.f||C.Swing.Live()||!C.Confirm(Item,false)||C.Confirm(Item,false)||
                   C.Drive(Item)!=I+1)return false;
            }
            const int Other=(Item+EdgeLaw::Variants)%EdgeLaw::Count;
            if(C.Drive(Other)!=0||C.Drive((Item/12)*12)!=Full)return false;
            C.Start(Item,Code,XP,false);
            if(C.Swing.Live()||!C.Confirm(Item,false)||C.Drive(Item)!=Full)return false;
            C.Start(Item,Code,XP,true);
            if(!C.Swing.Live()||C.Swing.Price()!=Full||C.Drive(Item)!=Full||
               C.Swing.Use!=EUse::Technique||C.Rest(Item)>0.f||C.Confirm(Other,false))return false;
            C.Tick(0.f,Item);
            if(!C.Swing.Live()||C.Drive(Item)!=Full||C.Swing.Paid)return false;
            C.Cancel();
            if(C.Drive(Item)!=Full||C.Rest(Item)>0.f||C.Confirm(Item,false))return false;
            C.Start(Item,Code,XP,true);
            if(!C.Swing.Live()||C.Swing.Mode()!=EdgeLaw::Family(Item)*2+int(Right(Code,Art)))return false;
            FResult R;
            R.Record(true,true,138.,-.16);
            if(!Empty(Benefits(C.Swing,R))||!C.Confirm(Item,true)||C.Confirm(Item,true)||
               C.Rest(Item)<3.f||C.Rest(Item)>7.f||C.Drive(Item)!=0||
               C.Family[EdgeLaw::Family(Item)].Cooling()!=1.f)return false;
            if(C.Swing.Length()<.6f||C.Swing.Length()>1.1f||C.Swing.Cap()<1||C.Swing.Cap()>7)return false;
            if(!Empty(Benefits(C.Swing,FResult{})))return false;
            if(C.Swing.Cap()>1)R.Record(true,false,403.,.22);
            const auto Reward=Benefits(C.Swing,R);
            if(Reward.Heal<0.f||Reward.Heal>.2f||Reward.Shield<0.f||Reward.Shield>.16f||
               Reward.Spell>2.f||Reward.Mana>24.f||Reward.Prime>.38f||Reward.Seconds>6.f||
               Reward.Pet>1.5f||Reward.Haste>3.f)return false;
            if(Right(Code,Link)?Reward.Spell<.7f:Reward.Pet<1.5f)return false;
            if(C.Swing.Wounded(50,100,false)||C.Swing.Wounded(16,100,true)||
               !C.Swing.Wounded(28,100,false)||!C.Swing.Wounded(14,100,true))return false;
            for(int N=0;N<C.Swing.Cap();++N)for(bool Boss:{false,true})
            {
                const float Power=C.Swing.Force(N,10,100,321.,true,Boss);
                if(!(Power>.35f&&Power<=(Boss?1.88f:2.35f)))return false;
            }
            C.Start(Item,Code,XP,true);
            if(C.Swing.Live()||C.GuardTime>0.f||!C.Confirm(Item,true)||
               C.Drive(Item)!=(Right(Code,Tempo)?1:2))return false;
            C.Tick(.3f,Other);
            C.Start(Other,Code,XP,true);
            if(C.Rest(Item)<=0.f||C.Swing.Live()||C.Drive(Other)>0)return false;
            C.Tick(.1f,Item);
            if(C.GuardItem!=-1||C.Swing.Item!=-1||C.Rest(Item)<=0.f)return false;
            const auto Fraction=C.Family[EdgeLaw::Family(Item)].Cooling();
            if(!(Fraction>0.f&&Fraction<1.f))return false;
            C.Start(Item,Code|Silent,XP,true);
            if(C.Swing.Live()||C.Confirm(Item,true)||C.Intercept(Item,98.f,false)!=98.f)return false;
            ++T.Active;
        }
    }
    return true;
}

inline bool Geometry(FTally& T)
{
    for(int Item=0;Item<EdgeLaw::Count;++Item)for(int Side:{0,1})for(int XP:{0,2120})
    {
        const auto Stats=EdgeLaw::Sheet(Item,108,2,4,XP,0);
        const FStroke Move{EUse::Technique,Item,Side,XP,false};
        const auto S=FShape::Make(Move,Stats);
        if(!S.Lead(138.,1.,0.,32.)||S.Lead(S.Reach+33.,1.,0.,32.)||S.Lead(100.,-1.,0.,32.)||
           S.Maximum<1||S.Maximum>7||S.Reach>1060.||S.Reach<180.)return false;
        if(Move.Mode()==9)
        {
            if(!S.Lead(325.,.93358,.35837,32.)||!S.Lead(325.,.93358,-.35837,32.))return false;
        }
        if(S.Jumps()&&(!S.InJump(S.Radius*S.Radius)||S.InJump(S.Radius*S.Radius+1.)||S.InJump(-3.)))return false;
        if(S.Pattern==EPattern::Circle&&!S.Follow(122.,32.))return false;
        const auto Plain=FShape::Make(FStroke{},Stats);
        if(Plain.Maximum!=Stats.Targets||Plain.Ability||Plain.Jumps()||Plain.Follow(40.,32.))return false;
        int Area=0;
        for(int K=0;K<=180;++K)
        {
            const double A=K*.017453292519943295;
            const double Along=std::cos(A),Across=std::sin(A);
            const bool Left=S.Lead(204.,Along,-Across,29.);
            const bool RightSide=S.Lead(204.,Along,Across,29.);
            if(Left!=RightSide)return false;
            Area+=int(Left);
            const bool Original=Along>=std::cos(Stats.Degrees*.017453292519943295);
            if(Plain.Lead(120.,Along,Across,29.)!=Original)return false;
            ++T.Angles;
        }
        if(!Area||Area>125)return false;
    }
    return true;
}

inline bool Projections()
{
    for(int Item=0;Item<EdgeLaw::Count;++Item)for(int Code:{0,1,32,33,64,65,96,97})
    for(int Skill:{0,14})
    {
        const int XP=Root(Apex);
        const FStroke Move{EUse::Technique,Item,Code,XP,false};
        const auto V=FSketch::Make(Move,EdgeLaw::Sheet(Item,72,0,1,XP,Skill));
        if(V.Y>204.||V.Target()<14.||V.Target()>=V.Y||
           V.Region(V.X,V.Target())!=FSketch::Direct||
           V.Region(V.X,V.Y)!=FSketch::None||
           V.Pulse(0.,false)!=V.Pulse(955.,false))return false;
        int Direct=0,Secondary=0;
        for(int I=0;I<=24;++I)for(int J=0;J<=20;++J)
        {
            const auto Cell=V.Region(4.+10*I,10.+10*J);
            if((I==0||J==0||I==24||J==20)&&Cell!=FSketch::None)return false;
            if(Cell==FSketch::Direct)++Direct;
            if(Cell==FSketch::Secondary)++Secondary;
        }
        const bool Relay=V.Shape.Jumps()||V.Shape.Pattern==EPattern::Circle;
        if(Direct<5||Relay!=(Secondary>0))return false;
    }
    return true;
}

inline bool Motion(FTally& T)
{
    for(int Id=0;Id<Forms;++Id)for(bool IsCounter:{false,true})
    {
        double Strength=0.;
        for(int Frame=0;Frame<=240;++Frame)
        {
            const double T0=double(Frame)/240.;
            const auto G=Gesture(Id,IsCounter,T0,.58,1.);
            const auto Quiet=Gesture(Id,IsCounter,T0,.58,0.);
            const auto M=Mark(Id,T0);
            if(std::abs(G.X)>4.||std::abs(G.Y)>5.||std::abs(G.Z)>5.||
               std::abs(G.Pitch)>14.||std::abs(G.Yaw)>12.||std::abs(G.Roll)>23.||
               std::abs(M.Side)>120.||std::abs(M.Up)>120.||std::abs(M.Depth)>120.)return false;
            if(Quiet.X||Quiet.Y||Quiet.Z||Quiet.Pitch||Quiet.Yaw||Quiet.Roll)return false;
            Strength+=std::abs(G.X)+std::abs(G.Yaw)+std::abs(G.Roll);
            ++T.PosesChecked;
        }
        if(Strength<100.)return false;
        for(double Phase:{0.,.58,1.})
        {
            const auto V=Gesture(Id,IsCounter,Phase,.58,1.);
            if(V.X||V.Y||V.Z||V.Pitch||V.Yaw||V.Roll)return false;
        }
    }
    return true;
}

inline const char* Exercise(FTally& T)
{
    T={};
    for(int Family=0;Family<EdgeLaw::Families;++Family)for(int I=0;I<Rows;++I)
    {
        if(!Known(I,Root(I))||Known(I,Root(I)-1))return "XP gate";
        for(int Side=0;Side<2;++Side)
        {
            const FNode N=Node(Family,I,Side);
            if(!N.Name[0]||!N.First[0]||!N.Second[0]||std::strlen(N.Name)>20||
               std::strlen(N.First)>59||std::strlen(N.Second)>59)return "choice text";
            const int Fitted=Select(0,I,Side,Root(I));
            if(!CanUse(Fitted,Root(I))||Right(Fitted,I)!=bool(Side)||
               Select(0,I,Side,Root(I)-1)!=0)return "choice unlock";
            ++T.Choices;
        }
    }
    for(int XP:EdgeLaw::Ranks)for(int Code=-5;Code<=380;++Code)
    {
        const int Fixed=Repair(Code,XP);
        if(!CanUse(Fixed,XP)||Repair(Fixed,XP)!=Fixed||(Fixed&Mask&~Available(XP)))return "repair";
        if(Valid(Code)&&CanUse(Code,XP)&&Fixed!=Code)return "valid route overwritten";
        if(!Valid(Code)&&Fixed!=0)return "invalid route";
        if(!Enabled(Fixed))++T.Locks;
        ++T.Codes;
    }
    if(!Rates(T))return "timed block, riposte or recovery";
    if(!Economy(T))return "spend, cost, refund, branch or family transfer";
    if(!Geometry(T))return "reach, symmetry or base strike";
    if(!Projections())return "projected hit area, edge clipping or static preview";
    if(!Motion(T))return "pose limits, reduced motion or contact";
    return nullptr;
}
}
