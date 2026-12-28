
namespace RaceLab
{
using namespace Sliprace;
void Maps()
{
    int Total=0,Chosen=0,Elevated=0,Open=0,Probe=0,Near=0,Down=0,Deep=0;
    std::set<int> Rise,Done;
    double Milliseconds=0,Longest=0;
    std::ofstream Out("Lanes.csv");
    Out<<"seed,wave,district,choice,x,y,z,dirX,dirY,length,rise,checks\n";
    for(int base:{757,8012,94237,315,22377,613,31113,9632})
    {
        std::set<int> Seen;
        for(int s=1;s<=162;++s)
        {
            /*PLAYSPACE*/
            ++Total;
            const auto T=std::chrono::steady_clock::now();
            auto Stops=yard.SurveyStops();
            for(auto P:yard.Sites)Stops.Add(P);
            for(auto P:yard.Cistern.Sites)Stops.Add(P);
            if(yard.Cistern.Aerie()){Stops.Add(yard.Cistern.Air.Launch);Stops.Add(yard.Cistern.Air.Land);}
            if(yard.SkyPlan.Present())for(int i=0;i<4;++i)Stops.Add(yard.SkyPlan.Pad(i));
            int Scans=0;
            auto Reserve=[&](FVector P){
                for(auto S:Stops)if((P-S).SizeSquared()<338.*338.)return true;
                return false;
            };
            FTrack Route;
            const unsigned Key=unsigned(base)^unsigned(s)*0x7af26b69u;
            for(int I=0;I<FTrack::End;++I)
            {
                if(!Route.Candidate(nav,Key,I))continue;
                bool Valid=Route.Test(nav,Reserve,[&](const FTrack& A,FVector B){
                    if(yard.RailPlan.Present())
                        for(int x=-240;x<A.Length+71;x+=127)
                            if(std::abs(yard.RailPlan.Track.Local(A.Point(x)).Y)<640)return false;
                    for(auto P:Stops)if(A.Near(P,94.))return false;
                    ++Scans;
                    if(!W.Empty(A.Grate+FVector(0,0,162),B+FVector(0,0,93),0))return false;
                    return A.Free(nav,[&](FVector From,FVector To){
                        for(int J=-6;J<=6;++J)
                            if(!W.Empty(From+A.Across*(43.*J),To+A.Across*(43.*J),24,128))return false;
                        return true;
                    });
                });
                if(Valid){Route.Site=I;break;}
            }
            const double Elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-T).count()*1.e3;
            Milliseconds+=Elapsed;Longest=std::max(Longest,Elapsed);
            Probe+=Scans;Deep=std::max(Deep,Scans);
            if(Route.Site>=0)
            {
                ++Chosen;Done.insert(yard.District);
                if(Route.Site<16){++Elevated;Rise.insert(yard.District);}
                else if(Route.Site<416)++Open;
                else ++Near;
                assert(nav.Connected(Route.Grate));
                if(Route.Rise>100)++Down;
            }
            Out<<base<<","<<s<<","<<yard.District<<","<<Route.Site<<","<<Route.Grate.X<<","<<Route.Grate.Y<<","<<Route.Grate.Z<<","<<Route.Along.X<<","<<Route.Along.Y<<","<<Route.Length<<","<<Route.Rise<<","<<Scans<<"\n";
        }
        assert(Seen.size()==162);
    }
    assert(Chosen==Total&&Done.size()==162&&Down>0&&Open>0);
    std::cout<<"certified "<<Chosen<<"/"<<Total<<", decks="<<Elevated<<" incl "<<Down<<" ramps, street="<<Open<<" runway="<<Near<<" plans="<<Done.size()<<" above="<<Rise.size()<<" checks="<<Probe<<" max="<<Deep<<" mean ms="<<Milliseconds/Total<<" peak="<<Longest<<std::endl;
}
}



namespace RaceLab
{
constexpr int Rates[]={15,20,30,45,60,90,120,144,240};
void Tickets()
{
    int First=0,Right=0;
    for(int S=1;S<=128;++S)
    {
        const int Seed=S*127823;
        for(int W=1;W<2000;W+=4)
        {
            int Tickets=0;
            for(int K=0;K<4;++K)if(Offered(Seed,W+K))
            {
                assert(W>1&&K<3);
                ++Tickets;
                if(!K)++First;
                if(Side(Seed,W+K))++Right;
            }
            assert(Tickets==int(W>1));
        }
    }
    std::cout<<"eligible chapters=63872, first="<<First<<" right="<<Right<<std::endl;
}
void Crossings()
{
    int Finishes=0,Gold=0,Silver=0,Zero=0;
    for(int Hz:Rates)for(double Len:{1010.,1140.,1275.,1658.,2530.})
    for(int Style=0;Style<8;++Style)for(bool Rise:{false,true})
    for(bool GapRight:{false,true})for(double Rate:{183.,345.,660.,1060.})
    for(double Start:{-72.,0.,87.})for(double Reaction:{.07,.16,.27})
    {
        FRun Match;Match.Place(Len,GapRight);
        const double Dt=1./Hz;
        FSiteSample P{Start,0,0,true,true};
        int Reward=0;
        bool Air=false;double Flight=0;
        double V=0;
        for(int J=0;J<Hz*17&&Match.Stage!=EStage::Done&&Match.Stage!=EStage::Cool;++J)
        {
            if(Match.Running())
            {
                P.Focus=false;
                const double ToImpact=(Match.Front()-P.X)*Pace(Match.Beat)/(Len-103.);
                const double Cue=.70-Reaction;
                if(ToImpact<=Cue&&ToImpact>0&&!Air&&Match.Beat!=1&&(Style&(1<<Match.Beat)))
                    {Flight=0;Air=true;}
                if(Air)
                {
                    Flight+=Dt;
                    P.Z=std::max(0.,(Rise?530.:480.)*Flight-.5*(Rise?588.:980.)*Flight*Flight);
                    if(P.Z==0)Air=false;
                }
                if(Match.Beat==1&&Match.Time>.30+Reaction&&!Match.Judged)
                {
                    const double Want=(GapRight?1.:-1.)*(Style&2?Hole:-Hole);
                    const double Goal=std::clamp((Want-P.Y)*4.,-Rate,Rate);
                    V+=std::clamp(Goal-V,-1200.*Dt,1200.*Dt);
                    P.Y+=V*Dt;
                }
            }
            auto Cue=Match.Advance(Dt,P);
            Reward+=Cue==EEvent::Bank;
            if(Cue==EEvent::Abort){std::cerr<<"unwanted abort "<<Hz<<" t="<<Match.Time<<" X="<<P.X<<" Y="<<P.Y<<" Z="<<P.Z<<std::endl;assert(false);}
        }
        if(Match.Bits!=Style)std::cerr<<"miss "<<Hz<<" L="<<Len<<" want="<<Style<<" actual="<<Match.Bits<<" Rate="<<Rate<<" X="<<Start<<" response="<<Reaction<<std::endl;
        assert(Match.Bits==Style&&Reward==int(Match.Count()>=2));
        ++Finishes;
        if(Match.Count()==3)++Gold;else if(Reward)++Silver;else ++Zero;
        for(int I=0;I<8;++I)assert(Match.Advance(Dt,P)!=EEvent::Bank);
    }
    std::cout<<"finite movement replays="<<Finishes<<" perfect="<<Gold<<" bank="<<Silver<<" no award="<<Zero<<std::endl;
}
void Recovery()
{
    int Bursts=0,Abort=0,Rearm=0;
    for(int Hz:Rates)for(double Len:{1010.,1275.,1658.,2530.})
    for(int Attack=0;Attack<12;++Attack)
    {
        FRun Match;Match.Place(Len,true);
        double Dt=1./Hz;FSiteSample P{};
        for(int J=0;J<Hz;++J){P.Focus=J%3>0;assert(Match.Advance(Dt,P)==EEvent::None);}
        P.Focus=true;P.Surface=false;
        for(int J=0;J<Hz;++J)assert(Match.Advance(Dt,P)==EEvent::None);
        P.Surface=true;
        for(int K=0;K<Hz&&!Match.Running();++K)Match.Advance(Dt,P);
        assert(Match.Running());
        P.Focus=false;
        if(Attack<5)
        {
            if(!Attack)P.Y+=800;
            if(Attack==1)P.X+=800;
            if(Attack==2)P.Surface=false;
            if(Attack==3)P.Y=360;
            if(Attack==4)Dt=.8;
            int J=0;
            while(Match.Running()&&J++<Hz)Match.Advance(Dt,P);
            assert(Match.Stage==EStage::Cool&&Match.Count()==0);
            for(int I=0;I<Hz*4;++I)Match.Advance(Dt,P);
            assert(Match.Stage==EStage::Rest&&Match.Bits==0);++Abort;
        }
        else
        {
            P.Z=85;
            for(int J=0;J<Hz*8&&!Match.Judged;++J)Match.Advance(Dt,P);
            assert(Match.Count()==1);
            Match.Suspend();Match.Suspend();
            assert(Match.Stage==EStage::Rest&&Match.Beat==1&&Match.Bits==1);
            P.Focus=true;P.Z=0;
            for(int J=0;J<Hz&&!Match.Running();++J)Match.Advance(Dt,P);
            assert(Match.Running()&&Match.Time==0&&Match.Beat==1);
            P.Focus=false;P.Y=145;
            int Bank=0;
            bool Used=false;
            for(int J=0;J<Hz*9&&Match.Running();++J)
            {
                if(Match.Beat==2)
                {
                    double T=(Match.Front()-P.X)*Pace(2)/(Len-103.);
                    if(!Used&&T<.38&&Attack>=6){Match.Dash();Used=true;}
                    if(Used&&Attack>=7)P.X+=(Attack==7?910.:2180.)*Dt;
                }
                Bank+=Match.Advance(Dt,P)==EEvent::Bank;
            }
            assert(!Match.Running()&&Bank==1);
            assert(Match.Count()==(Attack>=7?3:2));
            if(Attack>=7)++Bursts;
            ++Rearm;
        }
    }
    std::cout<<"timed dashes="<<Bursts<<" interruptions="<<Abort<<" resumed="<<Rearm<<std::endl;
}
}
int main(){RaceLab::Tickets();RaceLab::Crossings();RaceLab::Recovery();RaceLab::Maps();}
