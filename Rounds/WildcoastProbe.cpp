#include "WildcoastPaths.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

int main(){
    using namespace Wildcoast;
    long long tests=0;
    for(int Id=0;Id<Count;++Id){
        assert(ValidPlan(Id));
        assert(Plan(Board[Id/Charts][Id%Charts])==Id);
        for(int Other=0;Other<Id;++Other){
            int Changes=0;
            for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
                Changes+=int(Lots[Id][Row][Col]!=Lots[Other][Row][Col]);
            assert(Changes>=6);
        }
    }
    for(int I=-256;I<1024;++I){
        assert(Valid(Plan(I))==(I>=0&&I<Count));
        for(bool Fresh:{false,true})for(int W=1;W<120;++W){
            assert(Enabled(Fresh,W,I)==(Fresh||W==I));++tests;
        }
    }
    assert(!Enabled(true,0,0)&&!Enabled(true,-1,-1));
    for(int Rate:{24,30,35,60,90,120,144,165,240})for(int Node=0;Node<Sites;Node++){
        for(double Time:{0.,.066,.243,1.14})for(bool Defend:{false,true}){
            int Damage=0,Evades=0,Alarms=0;
            FRun R;
            const double Start=Period-Shift(Node)+Time;
            double WarningAt=0;
            for(int Step=0;Step<Rate*60;++Step){
                const double At=Start+double(Step)/Rate;
                const auto E=R.Advance(Node,At,13,Defend);
                if(E==Alarm){WarningAt=At;++Alarms;}
                if(E==Drain||E==Avoid){
                    assert(At-WarningAt>=Tell-1.001/Rate);
                    assert(At-WarningAt<=Tell+1.001/Rate);
                    Damage+=int(E==Drain);Evades+=int(E==Avoid);
                }
                if(R.PaidAt(Node))assert(R.Paid()==1);
                assert(R.Advance(Node,At,13,Defend)==None);
                assert(Until(Node,At)>0&&Until(Node,At)<=Quiet+.00001);
                ++tests;
            }
            assert(Damage==(Defend?0:4)&&Evades==(Defend?4:0)&&Alarms==4);
        }
    }
    for(int First=0;First<3;++First)for(int Direction:{1,2}){
        FRun R;
        for(int I=0;I<3;++I){
            const int N=(First+I*Direction)%3;
            const double At=(I+1)*Period-Shift(N)+.6;
            assert(R.Advance(N,At,101,false)==(I<2?Arrived:Circuit));
            assert(R.Paid()==I+1);
            assert(R.Advance(N,At,101,false)==None);
        }
        assert(R.Done()&&R.Need(101)==Kills);
        assert(R.Advance(-1,54,125,false)==None&&R.Done());
        assert(R.Advance(-1,55,126,false)==None&&!R.Done()&&R.Paid()==0);
    }
    assert(Over(298.*298.,96.)&&!Over(298.1*298.1,96.));
    assert(!Over(1.,156.)&&!Over(1.,-26.)&&!Over(-.001,78.));
    std::printf("Wildcoast PASS 24 arrangements, 6 visit orders, %lld save/phase checks, 24 to 240 Hz\n",tests);
}

