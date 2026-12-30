#include "OperatorShapes.h"
#include "OperatorFollow.h"
#include "PathTree.h"
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <limits>
#include <set>
#include <string>

namespace
{
namespace R=OperatorRules;
namespace S=OperatorShapes;
namespace P=SlipPaths;
using C=Crew::FCast;
using Form=R::ESkill;
constexpr int Count=48;
static_assert(Crew::Count==Count&&P::Heroes==Count);
static_assert(Crew::RankSlots==288&&Crew::ChoiceSlots==144);
static_assert(Crew::Ziva==R::First&&Crew::Myra==R::Last&&Crew::Kest==21);
static_assert(R::MaxPulses==9&&R::MaxTargets==5&&R::MaxCatches==7);
struct FCount
{
    int Builds=0,Routes=0,Levels=0,Frames=0,Shots=0,Actions=0,Tiles=0,Rank=0;
} Report;
void Cards()
{
    std::set<std::string> Tips;
    for(int H=0;H<Count;++H)
    {
        const auto& Note=OperatorCards::Note(H);
        assert(Crew::NodeValid(Note.Talent)&&*Note.Role&&*Note.Tip);
        assert(Tips.emplace(Note.Tip).second);
        const auto Z=OperatorCards::Index(H);
        assert(Z.W>=26&&Z.H>=18&&Z.X>585&&Z.X+Z.W<1252&&Z.Y+Z.H<OperatorCards::DeckClip.Y);
        assert(Z.Has(Z.Center(),Z.Middle()));
        for(int J=0;J<H;++J)
        {
            const auto A=OperatorCards::Index(J);
            assert(Z.X+Z.W<=A.X||A.X+A.W<=Z.X||Z.Y+Z.H<=A.Y||A.Y+A.H<=Z.Y);
        }
        OperatorCards::FStudy Study;
        Study.SetPilot(H);
        const int N=Study.Node;
        for(int J=0;J<6;++J)Study.StepBy(1);
        Study.Frame(.9f,1.1f,4);
        assert(Study.Hero==H&&Study.Node==N&&Study.Zoom==1);
        ++Report.Tiles;
    }
}
void Paths()
{
    std::set<std::wstring> Names;
    std::set<int> Effects;
    for(int H=0;H<Count;++H)
    {
        const auto& Deck=P::Deck[H];
        assert(*Deck.Action&&*Deck.Effect&&*Deck.Detail&&*P::Second[H].Name&&*P::Second[H].Effect);
        if(R::Valid(H))
        {
            assert(Deck.Gates[0].Event==P::EGoal::Pulse&&Deck.Gates[0].Count<=R::At(H).Pulses);
            assert(Deck.Gates[0].Count>0&&Deck.Gates[0].Count<=2);
            assert(Deck.Gates[1].Event!=P::EGoal::Pulse);
        }
        for(int Side=0;Side<2;++Side)
        {
            const auto Choice=P::Suggest(H,Side,18);
            assert(P::Legal(Choice)&&P::Other(Choice)==bool(Side)&&P::NextSide(H,18,Choice)==1-Side);
            if(R::Valid(H))
            {
                auto Entry=OperatorFollow::Spec(H,Side!=0);
                const int N=OperatorFollow::Cap(Entry.Shape);
                assert(N>0&&N<=6);
                assert(Effects.insert(int(Entry.Shape)*16+int(Entry.Bonus)).second);
                assert(Names.insert(P::ActionName(H,Choice)).second);
                ++Report.Actions;
            }
            for(int Level=0;Level<42;++Level)
            {
                const int Code=P::Suggest(H,Side,Level);
                assert(Code==P::Clean(Choice,Level)&&P::Legal(Code));
                assert(bool(P::Pick(Code,0))==(Level>=2));
                assert(bool(P::Pick(Code,1))==(Level>=8));
                assert(bool(P::Pick(Code,2))==(Level>=18));
                assert(P::Pick(Code,3)==(Level>=2?Side+1:0));
                ++Report.Levels;
            }
            for(int Gate=1;Gate<=2;++Gate)for(int Style=0;Style<=2;++Style)for(int Finish=0;Finish<=2;++Finish)
            {
                int Code=Gate+Style*3+Finish*9+P::Alternate*Side;
                assert(P::Legal(Code)&&P::Pick(Code,0)==Gate&&P::Pick(Code,3)==Side+1);
                assert(P::Write(Code,0,18,true)==0);
                P::FWindow Window;
                Window.Begin(H,Code,18,127,.1f);
                assert(Window.Alive(H,.2f)&&!Window.Alive((H+1)%Count,.2f)&&!Window.Alive(H,8.2f));
                const auto Serial=Window.Serial;
                const auto Goal=Window.GoalNow();
                assert(Goal!=P::EGoal::None&&!Window.Spend(H,.2f));
                assert(Window.Signal(H,.31f,Goal,Serial-1)==P::ESignal::Idle&&Window.Count==0);
                const int Need=P::NeedCount(H,Code);
                assert(Need>0&&Need<17);
                for(int J=0;J<Need;++J)
                    assert(Window.Signal(H,.5f,Goal,Serial)==(J+1==Need?P::ESignal::Ready:P::ESignal::Idle));
                assert(Window.Spend(H,.7f)&&!Window.Spend(H,.8f));
                if(Finish)
                {
                    const auto Last=Window.GoalNow();
                    assert(Last!=P::EGoal::None&&Window.Serial!=Serial);
                    assert(Window.Signal(H,.9f,Last,Serial)==P::ESignal::Idle);
                    assert(Window.Signal(H,1.f,Last,Window.Serial)==P::ESignal::Reward);
                    assert(Window.Signal(H,1.f,Last,Window.Serial)==P::ESignal::Idle);
                }
                assert(Window.Phase==P::EPhase::Off);
                ++Report.Routes;
            }
        }
    }
    assert(Effects.size()==52&&Names.size()==52&&Report.Routes==Count*36);
}
void Profiles()
{
    assert(!R::Valid(-1)&&!R::Valid(21)&&!R::Valid(48));
    assert(R::Grant(.1f,100,49)==0&&R::Grant(.2f,100,31)==4&&R::Grant(0,100,31)==0);
    assert(R::Sound(21,0)<0&&R::Sound(22,-1)<0&&R::Sound(47,3)<0);
    std::set<int> Cues,Classes;
    int Blocks=0,Planted=0,Swept=0,Longest=0;
    for(int H=R::First;H<=R::Last;++H)
    {
        const auto& D=R::At(H);
        assert(int(D.Form)==H-R::First&&Classes.insert(int(D.Form)).second);
        assert(R::Style(H,0)==R::EStyle::Normal&&R::Style(H,-7)==R::EStyle::Normal&&D.A!=D.B);
        Blocks+=int(R::Blocks(D.Form));
        Planted+=int(R::Planted(D.Form));
        Swept+=int(R::Swept(D.Form));
        for(int J=0;J<3;++J)assert(Cues.insert(R::Sound(H,J)).second);
        for(int Rank=0;Rank<729;++Rank)
        {
            int N=Rank,Rows[6]={};
            for(int& Value:Rows){Value=N%3;N/=3;}
            for(int Mode=0;Mode<3;++Mode)
            {
                const int Picks[]={1,2,Mode};
                const auto K=Crew::Snapshot(H,Rows,Picks,9);
                assert(K.Hero==H&&K.Mode==Mode&&K.Resource==1&&K.Stance==2);
                assert(Crew::Snapshot(H,Rows,Picks,8).Mode==0);
                assert(K.Cooldown==22-2*Rows[0]&&K.Shots==K.Pulses());
                assert(K.Targets>0&&K.Targets<=R::MaxTargets&&K.Shots>=2&&K.Shots<=R::MaxPulses);
                assert(K.Interval>=.14f&&K.Duration>.5f&&K.Duration<7.f);
                assert(K.Radius>75&&K.Range>680&&K.Range<4000);
                assert(K.Capacity<=R::MaxCatches&&bool(K.Capacity)==R::Blocks(D.Form));
                const float LevelOne=R::Damage(K,1),Fifty=R::Damage(K,50);
                assert(LevelOne>0&&Fifty>LevelOne&&std::isfinite(R::Damage(K,2147483647)));
                const float Boss=R::BossCeiling(K,60000);
                assert(Boss>0&&std::abs(Boss*K.Shots-2280.f)<.002f);
                assert(!R::Due(K,-.02f)&&!R::Due(K,std::numeric_limits<float>::quiet_NaN()));
                assert(!K.PulsesDue(D.Charge-.001f)&&K.PulsesDue(D.Charge)==1);
                assert(K.PulsesDue(K.Duration)==K.Shots&&K.PulsesDue(10000)==K.Shots);
                assert(S::Leg(K,-1)==0.&&S::Leg(K,K.Shots-1)==1.&&S::Travel(K,K.Duration)==1.);
                assert(S::Threshold(K,500)>0&&S::Threshold(K,1500)<1);
                for(int I=0;I<K.Shots;++I)
                {
                    const float At=D.Charge+K.Interval*I;
                    assert(K.PulsesDue(At-.001f)==I&&K.PulsesDue(At)==I+1);
                    assert(S::Width(K,I)>0&&std::abs(S::Wing(K,I))<2.1*K.Radius);
                    assert(std::abs(S::Travel(K,At)-S::Leg(K,I))<.0001);
                    assert(S::LastBonus(K,I,false,false)>0);
                }
                for(float Dt:{1.f/20,1.f/60,1.f/144,.77f,12.f})
                {
                    int Prior=0;
                    for(float Time=0;Time<K.Duration+2*Dt;Time+=Dt)
                    {
                        const int Now=R::Due(K,Time);
                        assert(Now>=Prior&&Now<=K.Shots);
                        Report.Shots+=Now-Prior;
                        ++Report.Frames;
                        Prior=Now;
                    }
                    assert(Prior==K.Shots);
                }
                ++Report.Builds;
                Longest=std::max(Longest,K.Shots);
            }
        }
    }
    assert(Cues.size()==78&&*Cues.begin()==1726&&*Cues.rbegin()==1803&&Longest==9);
    assert(Blocks==3&&Planted==6&&Swept==3);
}
void Ranks()
{
    for(int H=R::First;H<=R::Last;++H)for(int Mode=0;Mode<3;++Mode)
    {
        const int Choices[]={0,0,Mode};
        auto Extra=[](const C& K)
        {
            return K.Stun+K.Mark+K.Control+K.Dash+K.Regen+K.Shield+K.Mana+K.Mag+K.Lift;
        };
        for(int N=0;N<6;++N)for(int V=0;V<2;++V)
        {
            int Ranks[6]={};
            Ranks[N]=V;
            const C A=Crew::Snapshot(H,Ranks,Choices,9);
            Ranks[N]=V+1;
            const C B=Crew::Snapshot(H,Ranks,Choices,9);
            const bool Changed[]={A.Cooldown>B.Cooldown,A.Radius<B.Radius,A.Hit<B.Hit,
                A.Interval>B.Interval,A.Shots<B.Shots,Extra(A)<Extra(B)};
            for(int J=0;J<6;++J)assert(Changed[J]==(N==J));
            ++Report.Rank;
        }
    }
}
}
int main()
{
    Cards();
    Paths();
    Profiles();
    Ranks();
    std::printf("OperatorStudy PASS tiles=%d builds=%d rank_changes=%d paths=%d levels=%d actions=%d frames=%d pulses=%d\n",
        Report.Tiles,Report.Builds,Report.Rank,Report.Routes,Report.Levels,Report.Actions,Report.Frames,Report.Shots);
}
