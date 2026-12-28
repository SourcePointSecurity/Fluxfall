#include "TandemRun.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <vector>

using namespace TandemRun;
struct Ledger
{
    int N=0,V[3]{};
    bool IsValidIndex(int I)const{return I>=0&&I<N;}
    void SetNumZeroed(int K){while(N<K)V[N++]=0;N=K;}
    int& operator[](int I){assert(IsValidIndex(I));return V[I];}
    int operator[](int I)const{assert(IsValidIndex(I));return V[I];}
    bool Contains(int Id)const{return Id==1;}
};
struct Game
{
    int JourneyId=1,Wave=37,TrekHall=0,TrekLane=0;
    int PeakAt=0,PeakZone=-1,PeakRisk=0,PeakGun=-1,PeakCrest=0;
    Ledger PeakWins,PeakStars,Owned,GunXP;
    int Alloy=70,Level=11;
    struct Card{
        int Sector=0,Venue=-1,Risk=0,Target=-1,Prior=0,Clears=0;
        Ledger Won,Best;
    }Tandem;
    struct FItem{int Model;};
    int GunCount()const{return 3;}
    FItem Gun(int I)const{assert(I>=0&&I<3);return {I==0?1:I==1?3:4};}
    bool CanFind(int I)const{return I>=0&&I<3;}
    int Rarity(int Id)const{return Id==1?11:2;}
    int GunLevel(int)const{return 5;}
};
long long ticks=0;
static int All(int Zone,int Risk,int Seed,int Serial,int Hz,bool Slow)
{
    FRelay State;State.Begin(Zone,Risk,Seed,Serial);
    float Max=float(930.07*double(Seed+1)),HP=Max;
    const float Dt=1.f/Hz;
    for(int I=0;I<3;++I){
        assert(State.Links==I);
        const int Band=SummitDuel::Phase(HP,Max);
        assert(Band==I);
        assert(State.Step(Band,{},Dt)==EEvent::Move);
        assert(State.Step(Band,{},0)==EEvent::Quiet);
        assert(State.Step(Band,{},.3f)==EEvent::Quiet);
        assert(State.Task()==ETask::Transit);
        int G=State.Goal(),A=State.Partner(0,I),B=State.Partner(1,I);
        assert((1<<G|1<<A|1<<B)==7);
        HP-=State.Allow(HP,Max,SummitDuel::Damage(HP,Max,Max*10.f));
        assert(State.Blocked&&HP>0&&SummitDuel::Phase(HP,Max)==I);
        assert(State.Allow(HP,Max,Max)<.00002f*Max);
        for(int K=0;K<Hz*(Slow?39:4);++K){
            const FAct Wrong{(State.Target()+1)%3,-1,true};
            State.Step(Band,Wrong,Dt);
            assert(State.Links==I&&!State.Charged);
            ++ticks;
        }
        for(int K=0;K<Hz*5&&State.Links==I;++K){
            const FAct Right{State.Target(),State.Lead(),true};
            State.Step(Band,Right,Dt);
            assert(State.Fraction()>=0&&State.Fraction()<=1);
            ++ticks;
        }
        assert(State.Links==I+1&&!State.Blocked&&State.Bonus>0);
        assert(State.Gold==(Slow?0:I+1));
        assert(Count(State.Mask())==I+1);
        for(int K=0;K<8;++K){
            State.Step(Band,{State.Target(),State.Lead(),true},Dt);
            assert(State.Links==I+1);
        }
        if(I!=2)assert(State.Task()==ETask::Strike);
        HP-=State.Allow(HP,Max,SummitDuel::Damage(HP,Max,Max*10.f));
        assert(HP>=0);
    }
    assert(State.Won()&&State.Task()==ETask::Done&&HP==0);
    return State.Gold;
}

int main()
{
    int runs=0,payouts=0,broken=0;
    for(int Z=0;Z<3;++Z)for(int T=0;T<3;++T){
        int Orders=0;
        for(int S=1;S<=128;++S){
            FRelay Plan;Plan.Begin(Z,T,S,0);
            Orders|=1<<(Plan.Offset+3*(Plan.Stride-1));
            for(int Hz:{20,24,30,45,60,90,120,144,165,240})
                for(bool Late:{false,true}){
                    All(Z,T,S,S%7,Hz,Late);
                    ++runs;
                }
        }
        assert(Orders==63);
        for(int Prior=0;Prior<=12;++Prior)for(int Gold=0;Gold<=3;++Gold)
            for(int Cash:{0,180,INT_MAX-8,INT_MAX}) {
                Game P;P.Alloy=Cash;
                SummitRules::Repair(P);Repair(P);
                assert(!Book(P,Z,0,Z,true));
                P.PeakWins[Z]=Prior+4;
                assert(!Book(P,Z,T,(Z+1)%3,true));
                P.Tandem.Won[Z]=Prior;
                assert(Book(P,Z,T,Z,true)&&Enlisted(P));
                auto O=SummitRules::Read(P);
                Game Q=P;Repair(Q);
                assert(Enlisted(Q)&&Authorized(Q,O,3,Gold));
                assert(!Authorized(Q,O,3,-1)&&!Authorized(Q,O,2,Gold)&&!Authorized(Q,O,3,4));
                for(auto Attr:{&Game::Card::Sector,&Game::Card::Venue,&Game::Card::Target,
                        &Game::Card::Risk,&Game::Card::Prior,&Game::Card::Clears}){
                    Game Bad=P;Bad.Tandem.*Attr=INT_MAX;
                    assert(!Enlisted(Bad)&&!Authorized(Bad,O,3,Gold));
                    Repair(Bad);assert(!Bad.Tandem.Sector&&!Enlisted(Bad));++broken;
                }
                auto Reward=SummitRules::Offer(P,Z,T,Z,3);
                Record(P,O,Gold,Reward);
                assert(!Authorized(P,O,3,Gold));
                SummitRules::Close(P);++P.PeakWins[Z];Repair(P);
                assert(Clears(P,Z)==Prior+1&&Best(P,Z)==Stars(T,Gold));
                assert(Reward.Metal>=0&&Reward.Metal<=INT_MAX-Cash);
                assert(Reward.Grade>=(Z==1?11:10)&&Reward.Grade<=11);
                assert(Reward.Floor==(Prior>=5||(T==2&&Gold==3)?11:10));
                assert(!Authorized(P,O,3,Gold)&&!Authorized(P,O,3,-1));
                assert(Book(P,Z,T,Z,false)&&!Enlisted(P));
                assert(Authorized(P,SummitRules::Read(P),0,-1));
                ++payouts;
            }
    }
    Game Overflow;
    SummitRules::Repair(Overflow);
    Overflow.PeakWins[1]=INT_MAX;
    Repair(Overflow);
    assert(!Book(Overflow,1,2,1,true));
    std::printf("Tandem PASS | %d routes | %lld ticks | %d settlements | %d bad relays rejected\n",
                runs,ticks,payouts,broken);
}
