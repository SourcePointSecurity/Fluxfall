// Engine-free reference checks for the same progress, timing and resource
// methods as the native field. No profiles, filesystem IO or engine calls.
#include <bit>
#include <cmath>
#include <cstdio>
#include <limits>
#include <set>
#include <string>
#include "MantleBook.h"

namespace V=VictoryMantles;
namespace A=FluxAttire;
struct State
{
    struct Actor {
        int Equipped=511,Size=45;
        float MaxHP()const{return 267.f;}
        int Magazine()const{return Size;}
    } Owner;
    Actor* P=&Owner;
    float HP=117,Shield=0,HeroCD=17,Reload=0,Swap=0;
    struct Pool { float Mana=0,MaxMana=113.f; } Magic;
    int Ammo=2;
    struct Bank {
        int Key=-1,Round=-1,Calls=0;
        void Add(int Id,int Value){Key=Id;Round=Value;++Calls;}
    } Mags;
};
struct Outfit
{
    int On=0,Advanced=0;
    int At(int I)const{return I>=A::Body||(On&(1<<I))?A::Item(I,I%A::Options(I)):-1;}
    int Experience(int Id)const{return (Advanced&(1<<((Id/A::Cuts)%14)))?270:269;}
};
static int Count=0;
#define CHECK(Expression) do{++Count;if(!(Expression)){std::printf("Failed line %d: %s\n",__LINE__,#Expression);return 1;}}while(false)
int main()
{
    constexpr int Gates[]={0,1,3,6,10,18};
    constexpr int Powers[]={0,1,2,3,4,5};
    std::set<int> Sounds;
    std::set<std::string> Names,Moves;
    for(int Id:Powers){
        const auto& Card=V::Spec(Id);
        CHECK(Names.insert(Card.Name).second&&Moves.insert(Card.Technique).second);
        if(Id){
            CHECK(Card.Expert>Card.Value&&Card.From!=Card.To);
            for(int Bank=0;Bank<3;++Bank)CHECK(Sounds.insert(V::Cue(Id,Bank)).second);
        }
        for(int N=-1;N<=A::Places;++N)CHECK(V::Coated(Id,N)==(Id&&N>=0&&N<A::Body));
    }
    CHECK(Sounds.size()==15&&*Sounds.begin()==1552&&*Sounds.rbegin()==1566&&V::Cue(0,0)==1567);
    for(int Seen=0;Seen<4096;++Seen){
        const int Bits=std::popcount(unsigned(Seen));
        int Families=0;
        for(int I=0;I<12;++I)if(Seen&(1<<I))Families|=1<<(I/4);
        CHECK(V::Marks(Seen)==Bits);
        for(int Mode=0;Mode<3;++Mode){
            for(int Bosses=0;Bosses<20;++Bosses){
                const auto Record=V::History(Bosses,Mode,89,Bits,Seen);
                const int Active=Mode==1?Families:0;
                CHECK(Record.Guardians==Active);
                int Earned=0;
                for(int Id:Powers){
                    const int Need=Id<2?0:Id==5?7:1<<(Id-2);
                    const bool Goal=Bosses>=Gates[Id]||(Need&&(Active&Need)==Need);
                    CHECK(Record.Earned(Id)==Goal&&Record.Allowed(Id)==(Goal?Id:0));
                    Earned+=int(Id&&Goal);
                }
                CHECK(Record.Count()==Earned&&!V::NewlyEarned(Record,Record));
                CHECK(!Record.Earned(-1)&&!Record.Earned(6)&&!Record.Earned(32767));
            }
        }
        CHECK(V::History(0,1,0,Bits,Seen).Count()==0);
        CHECK(V::History(0,1,33,Bits-1,Seen).Count()==0);
        CHECK(V::History(0,1,33,Bits,Seen|4096).Count()==0);
        CHECK(V::History(0,1,33,Bits,Seen,true).Count()==5);
    }
    CHECK(V::NewlyEarned(V::History(0,1,5,2,0x11),V::History(0,1,6,3,0x111))==24);
    CHECK(V::NewlyEarned(V::History(0,1,1,0,0),V::History(0,1,1,1,1,true))==0);
    CHECK(V::History(-753,1,-1,-1,-1).Count()==0);
    CHECK(V::History(0,2,5,3,273).Count()==0);
    for(int Bits=0;Bits<(1<<14);++Bits){
        for(int Training:{0,1,3,31,63,0x555,0x2aaa,0x3fff}){
            const auto Power=V::WornPower(Outfit{Bits,Training});
            const int Worn=std::popcount(unsigned(Bits));
            const int Trained=std::popcount(unsigned(Bits&Training));
            CHECK(Power.Worn==Worn&&Power.Trained==Trained);
            CHECK(Power.Rank()==(Worn<3?0:Trained>=6?2:1));
        }
    }
    for(int Id=1;Id<=5;++Id){
        const auto& Card=V::Spec(Id);
        for(int Rank=1;Rank<=2;++Rank){
            for(int Rate:{15,24,30,60,90,120,144,165,240}){
                V::FLink Link;
                CHECK(Link.Step(Id,Card.To,Rank,0)==V::EResult::Idle);
                CHECK(Link.Step(Id,Card.From,Rank,1)==V::EResult::Ready);
                for(int Tick=1;Tick<=5*Rate;++Tick){
                    const float Now=1.f+Tick/float(Rate);
                    CHECK(Link.Live(Id,Now)&&Link.FinishAt==6.f);
                    CHECK(Link.Step(Id,Card.From,Rank,Now)==V::EResult::Idle);
                }
                auto Late=Link;
                CHECK(Late.Step(Id,Card.To,Rank,6.f+1.f/Rate)==V::EResult::Idle);
                CHECK(!Late.Pending);
                auto Changed=Link;
                const int Other=Id%5+1;
                CHECK(Changed.Step(Other,V::Spec(Other).To,Rank,6)==V::EResult::Idle);
                CHECK(!Changed.Pending);
                auto Stripped=Link;
                CHECK(Stripped.Step(Id,Card.To,0,6)==V::EResult::Idle&&!Stripped.Pending);
                CHECK(Link.Step(Id,Card.To,Rank,6)==V::EResult::Spend);
                CHECK(Link.Step(Id,Card.To,Rank,6)==V::EResult::Idle);
                Link.Paid(6.f);Link.Cancel();
                for(int Tick=0;Tick<10*Rate;++Tick){
                    const int Who=Tick%5+1;
                    CHECK(Link.Step(Who,V::Spec(Who).From,Rank,6.f+Tick/float(Rate))==V::EResult::Idle);
                }
                CHECK(Link.Step(Other,V::Spec(Other).From,Rank,16)==V::EResult::Ready);
                CHECK(Link.Step(Other,V::Spec(Other).To,Rank,std::numeric_limits<float>::quiet_NaN())==V::EResult::Idle);
            }
            State F;
            CHECK(!V::Benefit(F,Id,-1)&&!V::Benefit(F,Id,3));
            F.HP=0;
            CHECK(!V::Benefit(F,Id,Rank));
            F.HP=117.f;
            CHECK(V::Benefit(F,Id,Rank));
            CHECK(std::fabs(F.HP-(117.f+(Id==1?267.f*(Rank==2?.05f:.03f):0.f)))<.0001f);
            CHECK(std::fabs(F.Shield-(Id==2?267.f*(Rank==2?.06f:.04f):0.f))<.0001f);
            CHECK(F.Magic.Mana==(Id==3?(Rank==2?9:6):0));
            CHECK(F.Ammo==(Id==4?(Rank==2?7:5):2));
            CHECK(F.HeroCD==(Id==5?(Rank==2?15.5f:16.f):17.f));
            F.Ammo=45;F.Magic.Mana=113;F.HP=267;F.Shield=93;F.HeroCD=0;
            CHECK(!V::Benefit(F,Id,Rank)&&F.Shield==93);
        }
    }
    for(int Size:{1,2,5,6,7,11,20,35,45,52,75,84,99,128,247,307,2147483647}){
        for(int Ammo:{0,Size/2,Size-1,Size,Size+int(Size<100000)}){
            for(int Rank:{1,2}){
                State F;
                F.Owner.Size=Size;F.Ammo=Ammo;F.Reload=.12f;
                CHECK(!V::Benefit(F,4,Rank)&&!F.Mags.Calls&&F.Ammo==Ammo);
                F.Reload=0;F.Swap=.2f;
                CHECK(!V::Benefit(F,4,Rank)&&!F.Mags.Calls&&F.Ammo==Ammo);
                F.Swap=0.f;
                CHECK(V::Benefit(F,4,Rank)==(Ammo<Size));
                if(Ammo>=Size){CHECK(!F.Mags.Calls&&F.Ammo==Ammo);continue;}
                const int Gain=int((Size*(Rank==2?10LL:6LL)+50)/100);
                const int Added=Gain>Size-Ammo?Size-Ammo:Gain<1?1:Gain;
                CHECK(F.Ammo==Ammo+Added&&F.Mags.Key==511&&F.Mags.Round==F.Ammo&&F.Mags.Calls==1);
            }
        }
    }
    State Player;
    Player.HP=266;Player.Magic.Mana=112;Player.HeroCD=.25f;
    CHECK(V::Benefit(Player,1,2)&&Player.HP==267.f);
    CHECK(V::Benefit(Player,3,2)&&Player.Magic.Mana==113.f);
    CHECK(V::Benefit(Player,5,2)&&Player.HeroCD==0.f);
    std::printf("Victory Mantles PASS %d checks, 4096 chart masks, 16384 body fits, 5 actions, 9 frame rates\n",Count);
    return 0;
}
