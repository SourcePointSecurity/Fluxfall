namespace Stamp
{
using namespace FoldedCourt;
static constexpr int Rates[]={15,20,30,45,60,90,120,144,240};
static int WindChecks=0,Cuts=0,Contacts=0,Rejections=0,SideTests=0;
static double Excess=0;
void Trial(AField& F,int K)
{
    F.Bots.reserve(8);
    F.Here=F.Nav.OnFloor({})+FVector(0,0,98);
    auto& B=F.Add(Fixture(K),FVector(K==1?186:1030,0,0));
    B.Court.Kind=K;
    assert(MayTell(F,B));
    Start(F,B);assert(B.Court.Casting&&B.Wind>=Wind(K));
    assert(!MayTell(F,B));
}
void Run(AField& F,FHostile& B,float Hz,float Stop)
{
    int Frames=0;
    const float Dt=1.f/Hz;
    while(B.Wind>Stop&&Frames++<400)
    {
        F.Age+=Dt;
        Step(F,B,Dt);
        const float Before=B.Wind;
        B.Wind-=Dt;
        if(B.Wind<=0)
        {
            if(B.Court.Casting)
            {
                const double Time=Frames/Hz;
                if(Stop==0&&Time>=Wind(B.Court.Kind))
                {
                    assert(Time-Wind(B.Court.Kind)<Dt+.000002);
                    Excess=std::max(Excess,Time-Wind(B.Court.Kind));
                }
                Attack(F,B);
            }
            break;
        }
        Cue(F,B,Before);
        B.PosedTell=B.Court.Tell; // UE Tip reads sockets cached at the most recent pose.
        assert(B.Court.Tell>=0&&B.Court.Tell<1.001f);
    }
    assert(Frames<400);
}
void Strikes(FFluxNav& Nav)
{
    for(int K=1;K<=4;++K)
    for(int Hz:Rates)
    for(int Action=0;Action<19;++Action)
    {
        Obstructions W;AField F{Nav,W};Trial(F,K);auto& B=F.Bots[0];
        assert(!Cut(F,B,0)&&!Cut(F,B,2));
        if(Action==1)F.Here.Y+=580;
        else if(Action==2)F.Here.Y+=133;
        else if(Action==3)F.Here.X-=620;
        else if(Action==4)F.Here.Z+=200;
        else if(Action==5)W.Add({{115,0,115},{12,512,130}});
        else if(Action==6)F.Pursuers.State=true;
        else if(Action==7)B.Stun=.42f;
        else if(Action==8)B.Disrupt=.82f;
        else if(Action==9)F.Bind=.07f;
        else if(Action==10)B.Wind=0;
        else if(Action==11)F.Convoy.QuietUntil=20;
        else if(Action==12)F.Here.Y-=133;
        else if(Action==13)F.Here.Y-=58;
        else if(Action==14){F.Dead=true;F.HP=0;}
        else if(Action==15)F.Clear=true;
        else if(Action==16){B.HP=0;Down(F,B);}
        else if(Action==17)F.Skiff.State=true;
        else if(Action==18)F.Here.Z+=58;
        if(Action==10)Step(F,B,1.f/Hz);
        Run(F,B,float(Hz),0);
        assert(!B.Court.Casting&&!F.Mark.IsVisible());
        bool Stopped=(Action>=5&&Action<=11)||(Action>=14&&Action<=17);
        if(K==2)
        {
            assert(F.ShotsSent==!Stopped&&F.Hits==0);
            if(F.ShotsSent)
            {
                assert(F.ShotB.Equals(FVector(0,0,98),.01));
                // Stationary shooter has no tracking after the mark. Estimate
                // capsule-center separation for moving/idle choices.
                const auto D=(F.ShotB-F.ShotA).GetSafeNormal();
                const auto Along=(F.Here-F.ShotA)|D;
                const double Gap0=(F.ShotA+D*std::max(0.,Along)-F.Here).Size();
                if(Action==1||Action==2||Action==4||Action==12)assert(Gap0>105.);
                if(Action==0)assert(Gap0<.01);
            }
        }
        else
        {
            const bool Danger=!Stopped&&((K==1||K==4)?Action==0||Action==2||Action==12||Action==13||Action==18:Action==2||Action==12);
            if(F.Hits!=int(Danger))std::cerr<<"Strike error K "<<K<<" action "<<Action<<" count "<<F.Hits<<" Hz "<<Hz<<std::endl;
            assert(F.Hits==int(Danger)&&F.ShotsSent==0);
        }
        const int Was=F.Hits+F.ShotsSent;
        Attack(F,B);
        assert(Was==F.Hits+F.ShotsSent&&Was<=1&&B.Court.Breaks==0);
        ++WindChecks;Contacts+=Was;
    }
    for(int K=1;K<=4;++K)
    for(int Hz:Rates)
    for(float Part:{.08f,.33f,.55f,.81f,.91f})
    {
        Obstructions W;AField F{Nav,W};Trial(F,K);auto& B=F.Bots[0];
        Run(F,B,float(Hz),(1-Part)*B.WindMax);
        assert(B.Court.Casting&&B.Wind>0);
        assert(Cut(F,B,3)&&!Cut(F,B,3));
        assert(B.Court.Breaks==1&&B.Stun>=1.14f&&!F.Mark.IsVisible());
        Attack(F,B);
        assert(!F.ShotsSent&&!F.Hits);++Cuts;
    }
    for(int K:{1,3,4})
    {
        Obstructions W;AField F{Nav,W};F.FailMarker=true;
        auto& B=F.Add(Fixture(K),{145,0,0});B.Court.Kind=K;
        Start(F,B);assert(!B.Court.Casting&&B.Wind==0&&B.Attack>0);
        Attack(F,B);assert(!F.Hits);
    }
    int Screens=0;
    for(int K:{3,4})
    for(int Hz:Rates)
    for(int Side:{0,1})
    for(bool Block:{false,true})
    {
        Obstructions W;AField F{Nav,W};Trial(F,K);auto& B=F.Bots[0];
        Run(F,B,float(Hz),1.25f/Hz);
        assert(B.Court.Casting);
        const auto R=FVector(-B.Court.Axis.Y,B.Court.Axis.X,0);
        if(K==3)F.Here+=R*(Side?Gap:-Gap);
        const FVector Muzzle=Tip(B,K==3?(Block?Side:1-Side):0);
        if(K==3||Block) W.Add({Muzzle,{3,3,3}});
        assert(FluxContact::Path(&F,B.At(115),F.Here));
        Run(F,B,float(Hz),0);
        if(F.Hits!=!Block)std::cerr<<"Screen K="<<K<<" blocked="<<Block<<" side="<<Side<<" rate="<<Hz<<std::endl;
        assert(F.Hits==!Block);++Screens;
    }
    std::cout<<"emitter occlusion checks="<<Screens<<std::endl;
    std::cout<<"attack checks="<<WindChecks<<" contacts="<<Contacts<<" breaks="<<Cuts<<" maxWindOverrunMs="<<Excess*1000<<std::endl;
}
void Wards(FFluxNav& Nav)
{
    int Detected=0,Expired=0;
    for(int Hz:Rates)
    for(int Test=0;Test<25;++Test)
    {
        Obstructions W;AField F{Nav,W};F.Bots.reserve(8);
        F.Here=FVector(0,0,98);auto& B=F.Add(19,{1010,0,0});B.Court.Kind=4;
        auto& C=F.Add(1,{1150,420,0});
        switch(Test)
        {
        case 11:C.Type=13;break;case 12:C.Type=17;break;case 13:C.Court.Kind=2;break;
        case 14:C.Caravan.Kind=2;break;case 15:C.Patrol.Kind=3;break;case 16:C.Variant=2;break;
        case 17:C.Type=28;break;case 18:C.Guard=1;break;case 19:C.Pack.Natural=false;break;
        case 20:C.Captain=2;break;case 21:C.VaultGuard=1;break;case 22:F.Squad.Panel.Ward=C.Actor;break;
        case 23:C.Pos.Y+=900;break;case 24:C.Disrupt=1;break;
        }
        Start(F,B);
        if(Test>10)
        {
            assert(!B.Court.Linked&&B.Court.Casting&&F.Mark.Visible);++Rejections;continue;
        }
        assert(B.Court.Linked&&!F.Mark.Visible);
        if(Test==9)C.HP=0;
        if(Test==10)W.Add({{1090,210,110},{300,35,115}});
        Run(F,B,float(Hz),0);
        if(Test>=9)
        {
            assert(!C.Court.GuardedBy.Get()&&!F.Hits);++Rejections;continue;
        }
        assert(B.Court.Ward>0&&C.Court.GuardedBy.Get()==B.Actor&&!F.Hits);
        ++Detected;
        if(Test==2)Down(F,B);
        if(Test==3)B.Stun=2;
        if(Test==4)W.Add({{1090,210,110},{300,35,115}});
        if(Test==5)B.HP=0;
        if(Test==6)C.Pos.Y=1100;
        if(Test==7)
        {
            for(int I=0;I<4*Hz+2;++I)Step(F,B,1.f/Hz);
            assert(!B.Court.Linked&&B.Court.Ward<=0&&!C.Court.GuardedBy.Get());++Expired;
        }
        if(Test==8)
        {
            assert(FoldedCourt::Ward(F,C,500,false)==455&&FoldedCourt::Ward(F,C,500,false)==500);continue;
        }
        const float N=FoldedCourt::Ward(F,C,100,Test==1);
        assert(N==(Test==0?65.f:100.f));
        assert(FoldedCourt::Ward(F,C,100,false)==100&&C.Court.GuardedBy.Get()==nullptr);
    }
    std::cout<<"guard links="<<Detected<<" vetoes="<<Rejections<<" expiryChecks="<<Expired<<std::endl;
}
void Admission(FFluxNav& Nav)
{
    for(int I=0;I<41;++I)
    {
        Obstructions W;
        AField F{Nav,W};F.Left=25;
        FHostile B;B.Pack.Natural=true;B.Type=0;B.Actor=&F.Bodies[0];B.Scale=1;
        int Override=-1;
        switch(I)
        {
        case 1:F.P->Wave=5;break;case 2:F.HasBoss=true;break;case 3:F.BossPending=false;break;
        case 4:F.Practice=true;break;case 5:F.Menu=true;break;case 6:F.Trek.Pending=true;break;
        case 7:F.Trek.Room=3;break;case 8:F.Vigil.Active=true;break;case 9:F.Aviary.State=true;break;
        case 10:F.Dungeon.State=true;break;case 11:F.Summit.State=true;break;case 12:F.Redoubt.State=true;break;
        case 13:F.Lantern.State=true;break;case 14:F.Opera.State=true;break;case 15:F.Estuary.State=true;break;
        case 16:F.Passage.State=true;break;case 17:F.Pursuers.State=true;break;case 18:F.Proof.Active=true;break;
        case 19:F.P->JourneyId=2;break;case 20:F.P->Valid=false;break;case 21:F.Skiff.State=true;break;
        case 22:F.Rescue.Run.State=true;break;case 23:F.Foundry.Heat.State=true;break;
        case 24:B.Variant=2;break;case 25:B.Caravan.Kind=3;break;case 26:B.Patrol.Kind=2;break;
        case 27:B.Captain=0;break;case 28:B.VaultGuard=0;break;case 29:B.Pack.Natural=false;break;
        case 30:Override=0;break;case 31:B.Chorus=true;break;case 32:F.FailBind=true;break;
        case 33:F.HP=0;break;case 34:F.Left=1;break;case 35:F.Clear=true;break;
        case 36:F.Wait=1;break;case 37:F.Left=35;break;case 38:F.Story=true;break;
        case 39:F.Bots.resize(2);F.Bots[0].Court.Kind=1;F.Bots[1].Court.Kind=2;break;
        case 40:F.P->JourneyId=0;break;
        }
        const bool Pass=I==0||I==40;
        assert(Recruit(F,B,Override)==Pass);
        assert(B.Type==0&&int(Pass)==B.Court.Kind&&F.CourtSeats.Bound==int(Pass));
        ++SideTests;
    }
    std::cout<<"admission checks="<<SideTests<<std::endl;
}
void Schedule(FFluxNav& Nav)
{
    for(int Mode=0;Mode<=1;++Mode)
    for(int Band=0;Band<2;++Band)
    {
        int Sum=0,Barren=0,N=0,Kinds[5]{};
        for(int I=0;I<80;++I)
        for(int V=Band?13:6;V<=(Band?120:12);++V)
        {
            if(V%4==0)continue;
            Obstructions W;AField F{Nav,W};F.P->CampaignSeed=757+I*481;
            F.P->JourneyId=Mode;F.Trek.Room=F.P->Wave=V;
            std::mt19937 R(F.P->CampaignSeed+V*915);
            const int Quota=FOpeningRanks::Regulars(V);
            for(int Seat=1;Seat<Quota;++Seat)
            {
                F.Left=Quota-Seat;
                if(V<=12&&Seat<=4)continue;
                if((F.Left-2)%(V<9?9:6)==0)continue; // reserve featured specialists
                if(F.Left==3||F.Left==10||(Mode&&F.Left==14))continue; // synthetic other duties
                int Pick=R()%100;
                if(Pick%9==V%9)continue;
                FHostile B;B.Actor=&F.Bodies[Seat%20];B.Pack.Natural=true;
                B.Type=/*HOST*/;
                const int Before=B.Type;
                if(!Recruit(F,B,-1))continue;
                assert(B.Type==Before&&!B.Boss()&&Valid(B.Court.Kind)&&Seat>=4&&F.Left>=2);
                ++Sum;++Kinds[B.Court.Kind];
            }
            assert(F.CourtSeats.Bound<=Seats(Mode,V));
            Barren+=F.CourtSeats.Bound==0;++N;
        }
        assert(Sum>=N&&Barren<N/18);
        std::cout<<"schedule mode="<<Mode<<" band="<<Band<<" sectors="<<N<<" zero="<<Barren<<" mean="<<double(Sum)/N<<" count="<<Kinds[1]<<","<<Kinds[2]<<","<<Kinds[3]<<","<<Kinds[4]<<std::endl;
    }
}

void Hud()
{
    int Cases=0,Passed=0;
    for(float W:{1280.f,1366.f,1720.f,2080.f})
    for(float H:{720.f,800.f,960.f})
    for(bool Tight:{false,true})
    for(bool Alert:{false,true})
    for(bool Notice:{false,true})
    for(int Hold:{0,51,99})
    for(float X:{165.f,W*.32f,W*.5f,W*.61f,W*.88f})
    for(float Y=-420;Y<550;Y+=34.f)
    {
        auto Stack=CampaignHud::Stack(Tight,Hold,Alert,Notice);
        const auto A=Caption(Stack,W,H,X,Y,Notice,Alert);++Cases;
        if(A.Y<0)continue;
        ++Passed;
        assert(A.X>HalfLabel&&A.X<W-HalfLabel&&A.Y>=112&&A.Y+LabelHeight<=H-247);
        assert(std::abs(A.X-W*.5)>=HalfLabel+105||A.Y+LabelHeight<=H*.5-105||A.Y>=H*.5+105);
        if(A.X-HalfLabel<301)assert(A.Y>=Stack.LeftFloor);
        if(Notice&&std::abs(A.X-W*.5f)<249+HalfLabel)assert(A.Y>=194);
        if(Alert&&A.X+HalfLabel>W-332)assert(A.Y+LabelHeight<=H*.5f-66||A.Y>=H*.5f+26);
    }
    assert(Passed>Cases*.25);
    std::cout<<"HUD edge table="<<Cases<<" safe="<<Passed<<std::endl;
}
void Maps()
{
    int Attempts=0,Marked=0,Upper=0,UpperOK=0,Legal=0,Hits=0,Leaks=0,Ramp=0,Blocked=0;
    int Refuge=0;
    int Clear[5]{},Tells[5]{},Catches[5]{};
    const auto Time=std::chrono::steady_clock::now();
    for(int base:{757,8012,94237})
    {
        std::set<int> Seen;
        for(int s=1;s<=162;++s)
        {
            /*PLAYSPACE*/
            std::vector<FVector> Sites{{},yard.Sites[s%5]};
            if(yard.Cistern.Present())Sites.push_back(yard.Cistern.Sites[2]);
            if(!nav.Spans.empty())
            {
                const auto& Deck=nav.Spans.front();
                if(Deck.Layer==0)
                {
                    Sites.push_back(Deck.At(0,0,360));
                    Sites.push_back(Deck.At(1050,0,310));
                }
            }
            bool OpenFloor=false;
            for(auto Pt:Sites)
            {
                auto Feet=nav.OnFloor(Pt);
                auto Here=Feet+FVector(0,0,98);
                for(int K:{1,3,4})
                for(int H=0;H<360;H+=45)
                {
                    const auto Dir=FRotator(0,H,0).Vector();
                    const double Distance=K==1?193.:730.;
                    const auto Floor=nav.OnFloor(Feet+Dir*Distance);
                    if(!nav.Walkable(Floor))continue;
                    auto F=AField{nav,W}; F.Here=Here;
                    auto& B=F.Add(Fixture(K),Floor);B.Court.Kind=K;
                    B.Turn=H+180.f;
                    B.Scale=K==3?.88f:K==4?1.07f:1.f;
                    if(!FluxContact::Path(&F,B.At(115),Here))
                    {
                        // Before the hit, step around a corner while remaining inside
                        // the projected lane or pulse. Require actual covered geometry.
                        if(K==1)continue;
                        for(double Off:{-133.,133.})
                        {
                            auto Open=nav.OnFloor(Feet+FVector(Dir.Y,-Dir.X,0)*Off);
                            auto Initial=Open+FVector(0,0,98);
                            if(!nav.Walkable(Open)||!FluxContact::Path(&F,B.At(115),Initial)||
                               !FluxContact::Path(&F,Initial,Here)||std::abs(Open.Z-Feet.Z)>50)continue;
                            F.Here=Initial;
                            Start(F,B);
                            if(!B.Court.Casting)continue;
                            const auto Rel=Here-B.Court.Origin,D=B.Court.Axis;
                            if(K==3&&!InLanes(float(Rel|D),float(Rel|FVector(-D.Y,D.X,0))))continue;
                            F.Here=Here;
                            Run(F,B,60,0);
                            assert(!F.Hits&&!F.Mark.Visible);
                            ++Refuge;break;
                        }
                        continue;
                    }
                    if(K==1&&!FluxContact::GroundPath(&F,B.Pos,Feet))continue;
                    ++Attempts;++Clear[K];
                    if(Feet.Z>50)++Upper;
                    if(std::abs(Feet.Z-B.Pos.Z)>12)++Ramp;
                    Start(F,B);
                    if(!B.Court.Casting)
                    {
                        Attack(F,B);assert(!F.Hits&&!F.Mark.Visible);
                        continue;
                    }
                    assert(F.Mark.Visible);
                    ++Marked;++Tells[K];if(Feet.Z>50)++UpperOK;
                    if(K==3)
                    {
                        const auto Hop=nav.OnFloor(Feet+FVector(Dir.Y,-Dir.X,0)*Gap);
                        if(!nav.Walkable(Hop))continue;
                        F.Here=Hop+FVector(0,0,98);
                    }
                    bool Path=FluxContact::Path(&F,B.At(115),F.Here);
                    if(!Path)++Blocked;
                    Run(F,B,60,0);
                    if(Path)++Legal;
                    if(F.Hits)++Catches[K];
                    Hits+=F.Hits;
                    if(F.Hits&&!Path)++Leaks;
                    assert(!F.Mark.Visible&&!B.Court.Casting&&F.Hits<=1);
                    OpenFloor|=Feet.Size2D()<1;
                }
            }
            assert(OpenFloor);
        }
        assert(Seen.size()==162);
    }
    std::cout<<"geometry 486 maps, attempts="<<Attempts<<" stamped="<<Marked<<" above="<<UpperOK<<"/"<<Upper<<" slopes="<<Ramp<<" hits="<<Hits<<"/"<<Legal<<" corner refuge="<<Refuge<<" obstructed="<<Blocked<<" leaks="<<Leaks<<" vertices="<<RibbonCount<<" elapsed="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-Time).count()<<std::endl;
    for(int K:{1,3,4})std::cout<<" K"<<K<<" clear="<<Clear[K]<<" tapes="<<Tells[K]<<" hits="<<Catches[K]<<std::endl;
    assert(Hits>1000&&Leaks==0&&Marked>.7*Attempts&&UpperOK>300&&Ramp>100);
}
}
int main()
{
    using namespace Stamp;
    FFluxNav N;
    Strikes(N);Wards(N);Admission(N);Schedule(N);Hud();Maps();
    for(int I=0;I<10;++I)assert(CueLog[I]>0);
    std::cout<<"FoldedCourt PASS"<<std::endl;
}
