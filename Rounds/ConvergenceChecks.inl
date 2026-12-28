// This file is compiled only by VerifyConvergence.py, after the production
// deck, controls, two procedural pose solvers and ThunderRun.cpp.
namespace RelayProof
{
using namespace Exercise;

int LiveWave(int Base,int K,unsigned& Seed)
{
    for(Seed=757;Seed<1024;++Seed)for(int W=Base;W<Base+3;++W)
        if(Converges(Seed,W,4,1)&&Scheduled(Seed,W,4)==K)return W;
    assert(false);return -1;
}
AField Spawn(FFluxNav& Nav,const Obstructions& World,int K,int Base=17,FVector Feet={})
{
    unsigned Seed;
    int W=LiveWave(Base,K,Seed);
    auto F=Make(Nav,World,K,Feet,W,1);
    F.Local.Wave=F.Trek.Room=W;
    F.Seed=F.Local.CampaignSeed=Seed;
    F.Local.Level=int(W*1.55+.5);
    F.HP=F.Local.MaxHP();
    F.Left=FOpeningRanks::Regulars(W)/2;
    return F;
}

void Rehearse(FFluxNav& Nav,const Obstructions& World)
{
    int Cases=0,DoubleBreak=0,Claims=0,Hits=0;
    double EyeMin=10.,WarnMin=10.,Drift=0.;
    for(int K:{1,2})for(int Hz:{20,24,30,36,45,60,72,90,120,144,165,240})for(int Role=0;Role<19;++Role)
    {
        auto F=Spawn(Nav,World,K);F.P=&F.Local;
        auto Hull=std::make_unique<Obstructions>(World);F.Scene.Hull=Hull.get();
        const float Dt=1.f/Hz;
        const int Wave=F.P->Wave,Left=F.Left;
        FRun R;
        assert(Roll(F,R,Dt)&&R.Convergence&&R.Stormfront&&R.Kind==K&&R.Original==K);
        auto& B=F.Bots.Last();auto& S=B.Pursuit;
        const float Max=Life(K,Wave)*StormScale(Wave)*RelayLife;
        assert(B.Max==Max&&B.HP==Max&&S.Convergence);
        B.HP*=.43f; // Exercise the normal enrage at any frame rate.
        const float Remain=B.HP;
        F.Bind=-.0002f;
        F.OutputCab.Applied.Flash=Role%2?0:100;
        F.Tune[6]=Role%3?0:1;
        bool Locked=false,Released=false,Sealed=false,Observed=false;
        int EyeFrames=0,WarnFrames=0;
        for(int Frame=0;Frame<Hz*12;++Frame)
        {
            const bool Uncouple=Role==2||Role==3;
            F.Bind-=Dt;F.SinceHit+=Dt;
            assert(R.Stop(F,Dt)&&R.Active()&&F.Bots.Num()==1&&R.Original==K&&F.Left==Left);
            if(!R.Changes)
            {
                if(S.Mapped)
                {
                    assert(S.Tell&&R.Front.Mask&&!R.Front.Echo&&!S.Fused);
                    assert(!R.Cut(F,B,0)&&!R.Cut(F,B,3-S.Side));
                    assert(R.Cut(F,B,S.Side)&&!R.Cut(F,B,0));
                    assert(R.Grounds==0&&S.Breaks==1&&!R.Front.Mask);
                }
                if(S.Relay>0)assert(!S.Tell&&!R.Cycle.Crossing&&!R.Front.Mask);
            }
            else if(S.Relay>0)
            {
                assert(S.Kind==3-K&&B.Type==12+S.Kind&&!S.Tell&&!B.Wind);
                if(CanEarth(S))
                {
                    assert(!R.Cut(F,B,2)&&!R.Cut(F,B,1)&&!R.Cut(F,B,-1));
                    ++EyeFrames;
                    if(Uncouple&&(Role==2||S.Relay<=Dt+.000005f))
                    {
                        assert(R.Cut(F,B,0)&&!R.Cut(F,B,0));
                        assert(S.Grounded&&S.Broken>0&&R.Grounds==1&&S.Breaks==1);
                        assert(S.Quick==(Role==2)&&std::abs(EyeBoost(S)*1.35-(Role==2?2.:1.35))<.001);
                        Sealed=true;
                    }
                }
            }
            else
            {
                assert(R.Changes==1&&R.Kind==3-K&&S.Kind==R.Kind&&B.Type==12+S.Kind);
                assert(R.Grounds==int(Uncouple)&&Sealed==Uncouple);
                assert(B.HP==Remain&&B.Max==Max&&!S.Relay&&!S.Quick&&EyeBoost(S)==1.f);
                assert(Thunder::Sample(B,0).Critical&&FVector::Dist2D(B.Pos,Thunder::Sample(B,0).Center)<200.);
                assert(S.Fused!=Uncouple);
                if(!Observed) {Observed=true;assert(!S.Tell&&!B.Wind&&!B.Exposure&&!S.Broken);}
                if(S.Mapped)
                {
                    assert(S.Charging&&R.Front.Mask&&(bool(R.Front.Echo)!=Uncouple));
                    if(!Locked&&Role==6)
                    {
                        FVector Cover=B.Pos*.5;Cover.Z=128;
                        Hull->Add({Cover,{145,145,159}});
                    }
                    Locked=true;
                    ++WarnFrames;
                    if(Role==7)F.Squad.Orb.Used=true;
                    if(Role==8)F.SinceHit=0;
                    if(Role==9)F.Loc.Z=610;
                    if(Role==10)F.Zones.Add({});
                    if(Role==11||Role==12||Role==13)
                    {
                        F.Bolts.Reset();
                        F.Bolts.Add({false,F.Loc+FVector(320,0,0),FVector(Role==12?880:-880,0,0),10.f,Role==13?.03f:2.f});
                    }
                    if(Role==14&&S.Tell>.94f)
                    {
                        assert(R.Cut(F,B,S.Side)&&!R.Front.Mask&&!R.Front.Echo&&S.Breaks==2);
                        ++DoubleBreak;Released=true;break;
                    }
                    double A=0,C=0;
                    if(Role==1){A=S.Kind==1?104.:285.;C=A;}
                    if(Role==4){A=S.Kind==1?145.:194.;C=S.Kind==1?28.:194.;}
                    if(Role==5){A=S.Kind==1?320.:411.;}
                    if(Role>=15){A=Role==15?605.:Role==16?405.:Role==17?560.:106.;C=Role==16?405.:Role==18?106.:0.;}
                    const double Frac=std::clamp((WarnFrames*double(Dt)-.36)/1.25,0.,1.);
                    F.Loc=R.Front.Local({A*Frac,C*Frac})+FVector(0,0,Role==9?610.:94.);
                }
            }
            R.Tick(F,B,Dt);
            if(R.Bursts)
            {
                assert(Locked&&R.Bursts==1&&R.BeatCount==1&&!R.Front.Mask&&!R.Front.Echo&&!S.Tell);
                assert(S.Relay>0&&!S.Grounded&&S.Breaks==1);
                Released=true;
                break;
            }
        }
        const bool Expected=(Role==0||Role==4||Role==5||Role==12||Role==13||((Role==2||Role==3)&&K==1)||(Role==18&&K==1));
        if(F.Blows!=int(Expected))std::cerr<<" K="<<K<<" hz="<<Hz<<" role="<<Role<<" hits="<<F.Blows<<std::endl;
        assert(Observed&&Released&&Locked&&F.Blows==int(Expected)&&F.Loss<=F.P->MaxHP()*.1851);
        if(Role==0)
        {
            EyeMin=std::min(EyeMin,EyeFrames*double(Dt));
            WarnMin=std::min(WarnMin,WarnFrames*double(Dt));
            Drift=std::max(Drift,std::abs(WarnFrames*double(Dt)-2.62*(1.-StormLatch))*Hz);
        }
        if(Role==17)F.P->PursuitWave=Wave;
        if(Role==18)F.HP=0;
        if(Role==16)F.P->Locked=true;
        B.HP=0;R.Down(F,0);
        assert(F.Claims==int(Role<16)&&F.Bots.IsEmpty()&&R.Victory==(Role!=18)&&R.Kind==K&&R.Convergence);
        assert(!R.Stop(F,Dt)&&F.Left==Left&&R.State==3);
        Hits+=Expected;Claims+=F.Claims;++Cases;
    }
    std::cout<<"duet responses "<<Cases<<" contacts "<<Hits<<" awards "<<Claims<<" double breaks "<<DoubleBreak
             <<" aperture min_s "<<EyeMin<<" dual min_s "<<WarnMin<<" max timing deviation_frames "<<Drift<<std::endl;
    assert(EyeMin>=1.64&&WarnMin>=1.92&&Drift<1.01);
}

void Fallback(FFluxNav& Nav,const Obstructions& World)
{
    for(int K:{1,2})for(int Mode=0;Mode<10;++Mode)
    {
        auto F=Spawn(Nav,World,K);F.P=&F.Local;
        FRun R;
        if(Mode==0){DenySecond=true;}
        if(Mode==1){F.Scene.Shut=true;}
        if(Mode==2){F.Scene.Failed=true;}
        if(Mode==3){F.Local.Signed=false;}
        if(Mode==4){F.Summit.Used=true;}
        if(Mode==5){F.Scene.Shut=true;for(int i=0;R.Attempts<6&&i<120;i++)R.Stop(F,.05f);F.Scene.Shut=false;}
        if(Mode==6){F.Bots.Add({});F.Bots.Last().Caravan.Kind=1;for(int i=0;i<190;i++)R.Stop(F,.05f);}
        if(Mode==7){DenyProjection=true;}
        const bool Run=Roll(F,R);
        if(Mode==0||Mode==5)
        {
            assert(Run&&R.Stormfront&&!R.Convergence&&R.Kind==K);
            auto& B=F.Bots.Last();
            assert(!B.Pursuit.Convergence&&!B.Pursuit.Relay&&B.Max==Life(K,F.Local.Wave)*StormScale(F.Local.Wave));
            B.HP=0;R.Down(F,0);assert(F.Claims==1&&R.Kind==K&&R.Victory&&!R.Grounds);
        }
        else if(Mode>=7)
        {
            assert(Run&&R.Convergence);
            for(int i=0;i<160;++i)
            {
                auto& B=F.Bots.Last();
                if(Mode==8&&B.Pursuit.Tell)B.Disrupt=.5f;
                if(Mode==9&&B.Pursuit.Mapped)F.Trek.Pending=true;
                if(!R.Stop(F,.05f))break;
                R.Tick(F,B,.05f);
                assert(!R.Changes&&!F.Blows&&!R.Bursts);
            }
            assert((Mode!=9)==R.Active()&&!F.Claims);
        }
        else assert(!Run&&!F.Claims&&!R.Victory);
        DenySecond=DenyProjection=false;
    }
    std::cout<<"closed room / missing form / binding / unsigned / venue / restricted footprint / caravan / suppressed projection / disruption / mode change PASS\n";
}
void Sticks(FFluxNav&,const Obstructions&);
void Curve(FFluxNav&,const Obstructions&);
void Battles(FFluxNav& Nav,const Obstructions& World)
{
    assert(FConvergenceTickets{}.RunTest("")&&FConvergenceGeometry{}.RunTest(""));
    FurnacebackVisual::Full=true;
    Rehearse(Nav,World);
    Fallback(Nav,World);
    Sticks(Nav,World);
    FurnacebackVisual::Full=false;
    Curve(Nav,World);
}
static int Mapped=0,Suppressed=0,Fused=0,Stair=0,Bridge=0,Slopes=0,Roof=0,MaxTriangles=0;
static int Sites=0,Active=0,Secondary=0,Skipped=0,Waves=0;
static std::ofstream Log("DuetTerrain.csv");
void Terrain(FYard& Yard,FFluxNav& Nav,const Obstructions& World)
{
    int Attempts=0,OK=0;
    auto Try=[&](FVector At,int Key)
    {
        const auto C=Nav.OnFloor(At);
        if(!Nav.Walkable(C))return;
        for(int K:{1,2})for(int Angle:{0,45,100,155,240,310})
        {
            auto F=Spawn(Nav,World,K,17,C);F.P=&F.Local;
            FHostile B{};
            B.Pursuit.Kind=K;B.Type=K+12;B.Pursuit.Fused=true;B.Turn=float(Angle);
            B.Pos=C-FRotator(0,Angle,0).Vector()*620.;B.Lock=C;
            FFront M;
            bool Shown=Detail::Latch(F,B,M);
            if(Shown)
            {
                ++Mapped;Fused+=M.Echo!=0;
                int Faces=0;
                for(bool Echo:{false,true})M.Sketch(K,[&](FVector A,FVector B,double W)
                {
                    int N=std::ceil(FVector::Dist2D(A,B)/42.);
                    assert(N>0&&W>0&&W<=9.);
                    Faces+=4*N;
                    for(bool Ink:{true,false})
                    {
                        assert(FFront::Ribbon(Nav,A,B,W,Ink,[](FVector P){assert(!P.ContainsNaN());}));
                        const auto D=(B-A).GetSafeNormal2D();
                        for(double Side:{-.5,.5})
                        {
                            auto Offset=FVector(-D.Y,D.X,0)*(Side*(W+(Ink?6.8:0.)));
                            auto E=Nav.OnFloor(A+Offset);
                            for(int I=1;I<=N;++I)
                            {
                                auto V=Nav.OnFloor(A+(B-A)*(double(I)/N)+Offset);
                                auto Mid=(V+E)*.5;
                                assert(std::abs(V.Z-E.Z)<28.&&std::abs(Mid.Z-Nav.OnFloor(Mid).Z)<6.);
                                E=V;
                            }
                        }
                    }
                },Echo);
                MaxTriangles=std::max(MaxTriangles,Faces);
                if(Key>1)Slopes++;if(Key==1)Roof++;
            }
            else ++Suppressed;
            if(Key>1)Stair++;if(Key==1)Bridge++;
            ++Attempts;OK+=Shown;
        }
    };
    Try({},0);
    int Visits=0;
    for(auto& Span:Nav.Spans)
    {
        if(++Visits>8)break;
        if(Span.Layer==0)
        {
            Try(Span.At(0,0,360),1);
            Try(Span.At(-Span.Outer()+521,0,190),2);
            Try(Span.At(Span.Outer()-824,341,260),3);
            Try(Span.At(0,414,360),5);
        }
        else if(Span.Layer==2||Span.Layer==4)Try(Span.Center+Span.Axis*889.,4);
        else if(Span.Layer==1){Try(Span.Center+FVector(0,0,512),1);Try(Span.Center+FVector(400,0,512),7);}
    }
    std::vector<FVector> Rooms;
    for(auto& Q:Yard.Rects)if(Q.Kind==2)Rooms.push_back(Q.Center);
    int Count=0;
    for(int K:{1,2})for(int V:{0,60,120,180,240,300})
    for(auto Pt:{FVector(),Yard.Sites[2],Yard.Sites[4],Rooms[0]})
    {
        FRun R;auto F=Spawn(Nav,World,K,17,Nav.OnFloor(Pt));
        F.P=&F.Local;F.Look=FRotator(0,V,0);
        bool Ready=Roll(F,R);
        if(Ready)
        {
            assert(FSite::Room(Nav,R.Beacon,R.Convergence?Rayvolt:K));
            if(R.Convergence){++Count;++Active;}
            else ++Secondary;
        }
        else {assert(F.Bots.IsEmpty()&&R.State==4);++Skipped;}
        ++Sites;
    }
    Waves+=Count!=0;
    Log<<Yard.District<<','<<Attempts<<','<<OK<<','<<Count<<'\n';
}
void Summary()
{
    std::cout<<"mapped "<<Mapped<<" paired "<<Fused<<" declined "<<Suppressed<<" slopes "<<Slopes<<"/"<<Stair
      <<" upper "<<Roof<<"/"<<Bridge<<" peak_faces "<<MaxTriangles<<" valid in "<<Waves<<" districts; rolls "<<Sites
      <<" active "<<Active<<" ordinary "<<Secondary<<" site_deferred "<<Skipped<<std::endl;
    assert(Fused&&Slopes&&Roof&&MaxTriangles<1400&&Waves==162);
}

// Paired input models. A firearm hits only on a sampled contact. A direct
// critical can interrupt a lit side once, or discharge an open center.
// No generic critical hit outside those opportunities receives objective credit.
void Curve(FFluxNav& Nav,const Obstructions& World)
{
    std::ofstream Table("DuetBalance.csv");
    Table<<"kind,wave,gear,gun,weight,hz,life,time,win,changes,grounds,breaks,bursts,loss,shots,hits,crits\n";
    int N=0;
    auto Start=std::chrono::steady_clock::now();
    for(int Base:{17,37,77,137})for(int K:{1,2})for(int Gear:{0,1,2,3,4,5})
    for(int Id:{0,2,3})for(int Weight:{0,1,2,3})for(int Hz:{30,60,120})for(int Sample=0;Sample<12;++Sample)
    {
        if(Id&&Gear!=1&&Gear!=3)continue;
        auto F=Spawn(Nav,World,K,Base);F.P=&F.Local;
        const int W=F.P->Wave,L=F.P->Level;
        FRun R;
        const float Dt=1.f/Hz;
        assert(Roll(F,R,Dt)&&R.Convergence);
        auto& B=F.Bots.Last();auto& S=B.Pursuit;
        if(Weight!=1)B.Max=B.HP=Life(K,W)*StormScale(W)*(Weight==0?1.48f:Weight==2?1.9f:2.25f);
        const int Rank=Gear<3||Gear==5?0:Gear==3?2:4;
        const int Grade=Gear==0?0:Gear==5?1:Gear<=2?3:Gear==3?6:9;
        const double Up=Rank?1.18*(1+.04*Rank)*(1.+.03*Rank)*(Gear==3?1.12:1.18):1.;
        Weapon Gun{Id,L,Gear==5?8:Gear?12:7,Grade,Gear&&Gear!=5?W:W/2,Observed[0]};
        const double Aim=Gear==5?.54:Gear==0?.52:Gear==1?.62:Gear==4?.93:.84;
        const double Crit=Gear==5?.11:Gear==0?.095:Gear==1?.16:Gear==4?.64:.43;
        const double React=Gear==5?.82:Gear==0?.78:Gear==1?.59:Gear==4?.2:.31;
        unsigned Key=113*W+K*27+Gear*15+Sample+Id*955;
        auto Rand=[&](){Key=Scramble(Key+27);return (Key%100000)*.00001;};
        double Next=React+.05+Rand()*.34,Now=0;
        int Clip=Gun.Mag(),Shots=0,Hits=0,Crits=0;
        bool Magic=Gear==4;
        for(int Frame=0;Frame<90*Hz;++Frame)
        {
            Now=Frame*double(Dt);
            Marker(F,Dt);
            R.Tick(F,B,Dt);
            if(F.Loss>=F.P->MaxHP())break;
            const bool Learner=Gear==5;
            const bool Move=!Learner||(Scramble(unsigned(R.Cycle.Index*667+Sample*25+W))%100)<63;
            if(S.Mapped&&Gear&&Move&&S.Tell*B.WindMax>=React+.55)
            {
                const double D=S.Kind==Rayvolt?(S.Fused?291.:195.):S.Fused?111.:0.;
                // Stay close to the start by alternating the direction of travel.
                FVector Want=R.Front.Local({D,D});
                for(double X:{D,-D})for(double Y:{D,-D})
                {
                    auto V=R.Front.Local({X,Y});
                    if(V.Size2D()<Want.Size2D())Want=V;
                }
                const auto Delta=Want-F.Loc;
                F.Loc+=Delta.GetSafeNormal2D()*std::min(Delta.Size2D(),(Learner?324.:Gear==1?375.:515.)*Dt);
            }
            if(Now<Next)continue;
            if(Magic)
            {
                B.HP-=130.*1.20*(1.+.044*(L-1))*(1.+.06*std::sqrt(5.))*1.15;
                Magic=false;
            }
            ++Shots;
            Next+=Gun.Delay()*(Rank?1.12:1.);
            if(!--Clip){Next+=Gun.Reload();Clip=Gun.Mag();}
            if(Rand()>.91)Next+=Gear>=2?.09:.18;
            if(Rand()>=Aim)continue;
            ++Hits;
            bool Critical=Rand()<Crit;
            Crits+=Critical;
            if(Critical&&Gear&&(!Learner||R.Cycle.Index%2==0))
            {
                if(CanEarth(S)&&S.Relay<EyeTime-React*.75)R.Cut(F,B,0);
                else if(S.Tell&&S.Tell*B.WindMax>React)R.Cut(F,B,S.Side);
            }
            const double Range=FVector::Dist2D(B.Pos,F.Loc);
            const double Sign=1.+((Id==0||(Id==2&&Range>1600))?.17:0.)+((Id==0||Id==2)&&Critical?.12:0.);
            const double Extra=.10*Rank+((Gear==4&&B.HP<B.Max*.5)?.40:0.);
            B.HP-=Gun.Damage(Critical,Range)*Up*(1.+Extra/Sign)*(S.Broken?1.35:1.)*(Critical?EyeBoost(S):1.f);
            if(B.HP<=0)break;
        }
        Table<<K<<','<<W<<','<<Gear<<','<<Id<<','<<Weight<<','<<Hz<<','<<B.Max<<','<<Now<<','<<(B.HP<=0)
             <<','<<R.Changes<<','<<R.Grounds<<','<<S.Breaks<<','<<R.Bursts<<','<<F.Loss/F.P->MaxHP()
             <<','<<Shots<<','<<Hits<<','<<Crits<<'\n';
        assert(Now<89.95&&R.Grounds<=R.Changes+1);
        ++N;
    }
    std::cout<<"paired cohorts "<<N<<" simulation seconds "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-Start).count()<<std::endl;
}

// Reacquire the second body using the normal right stick shaping, angular
// rates, ADS gain and smoothing. No magnetic pull, no OS input or dispersion.
// Reaction starts at the silhouette change. The actual eye solver supplies
// the target radius and position each frame, including the broken pose.
void Sticks(FFluxNav& Nav,const Obstructions& World)
{
    int Cases=0,Quick=0,Ground=0;
    double Worst=0.;
    std::ofstream File("DuetSticks.csv");
    File<<"start,distance,side,hz,react,radial,seconds,boltCanShoot,quick\n";
    for(int K:{1,2})for(int Dist:{580,950,1480,1820,2740,3200})for(int Side:{1,2})
    for(int Hz:{20,24,30,45,60,90,120,144,240})for(double Reaction:{.22,.42,.68})for(bool Radial:{false,true})
    {
        auto F=Spawn(Nav,World,K);F.P=&F.Local;
        const float Dt=1.f/Hz;
        FRun R;
        assert(Roll(F,R,Dt));
        auto& B=F.Bots.Last();auto& S=B.Pursuit;
        B.Pos=B.Prev=FVector(Dist,0,0);B.Turn=180;
        S.Arrival=0;R.Cycle.Age=1.36f;
        R.Cycle.Start(S,K==1?2:3,R.Wave);
        S.Side=Side;S.Tell=.65f;S.Charging=true;
        Thunder::Pose(F,B,Dt,0);
        auto Angle=[](FVector A){return FluxPad::FPair{std::atan2(A.Y,A.X)*180/UE_DOUBLE_PI,std::atan2(A.Z,A.Size2D())*180/UE_DOUBLE_PI};};
        const FVector Eye=F.Loc+FVector(0,0,68);
        auto Aim=Angle(Thunder::Sample(B,Side).Center-Eye);
        assert(R.Cut(F,B,Side)&&R.Grounds==0);
        FluxPad::FConfig C;C.V[FluxPad::Mode]=Radial?1.f:0.f;
        FluxPad::FPair End{};
        bool Hit=false;
        double Elapsed=0;
        for(int Step=0;Step<Hz*3;++Step)
        {
            Elapsed+=Dt;
            R.Tick(F,B,Dt);
            if(!R.Changes)continue;
            if(S.Relay<=0)break;
            auto Target=Thunder::Sample(B,0);
            auto To=Target.Center-Eye;
            auto Look=Angle(To);
            auto Turn=[&](double Error,double Rate)
            {
                const double E=std::remainder(Error,360.);
                if(std::abs(E)<.12||EyeTime-S.Relay<Reaction)return 0.;
                const double Width=std::max(3.,Rate*std::max(.036,double(Dt)*2.0))*.6;
                return std::copysign(.35+.65*std::min(1.,std::abs(E)/Width),E);
            };
            const FluxPad::FPair Raw{Turn(Look.X-Aim.X,225.),Turn(Look.Y-Aim.Y,165.)};
            const auto Filtered=Radial?FluxPad::Radial(Raw,.13,1.,0):FluxPad::ClassicPair(Raw,.13,true);
            auto M=FocusPad::Turn(End,Filtered,Dt,Radial);End=M.End;
            Aim.X+=225*Dt*M.Mean.X*FluxPad::SightMultiplier(C,1.);
            Aim.Y+=165*Dt*M.Mean.Y*FluxPad::SightMultiplier(C,1.);
            const double Gap=std::hypot(std::remainder(Aim.X-Look.X,360.),Aim.Y-Look.Y);
            // Frame buffer and cold barrel: no trigger before player intent.
            if(EyeTime-S.Relay<Reaction+Dt||Elapsed<1.12*LongNightWait+Dt)continue;
            if(Gap<.82*std::atan2(Target.Radius,To.Size())*180/UE_DOUBLE_PI)
            {
                Hit=R.Cut(F,B,0);break;
            }
        }
        ++Cases;Quick+=S.Quick;Ground+=Hit;
        Worst=std::max(Worst,Elapsed);
        File<<K<<','<<Dist<<','<<Side<<','<<Hz<<','<<Reaction<<','<<Radial<<','<<Elapsed<<','<<Hit<<','<<S.Quick<<'\n';
    }
    std::cout<<"right-stick reacquisition "<<Ground<<"/"<<Cases<<" early "<<Quick<<" slowest_s "<<Worst
             <<" Long Night ready_s "<<LongNightWait*1.12<<" MK12 dry reload_s "<<LongNightReload*.725<<std::endl;
    assert(Ground>=.98*Cases&&Quick>=.9*Cases);
}
}

namespace RelayProof
{
void Gallery(FFluxNav& Nav,const Obstructions& World,int K,int District)
{
    using namespace Exercise;
    FurnacebackVisual::Full=true;
    for(int Hz:{20,30,60,120,240})
    {
        auto F=Spawn(Nav,World,K);
        F.P=&F.Local;
        assert(F.Seed==(K==1?757:759)&&F.Local.Wave==(K==1?18:19));
        const float Dt=1.f/Hz;
        FRun R;
        assert(Roll(F,R,Dt)&&R.Convergence&&R.Original==K);
        auto& B=F.Bots.Last();auto& S=B.Pursuit;
        bool Fused=false,Eye=false,Single=false;
        int Stops=0;
        for(int Step=0;Step<Hz*20;++Step)
        {
            Marker(F,Dt);
            if(S.Mapped&&!R.Changes&&K==2&&S.Tell>.37f)
            {
                auto Advance=(R.Front.Axis+FVector(-R.Front.Axis.Y,R.Front.Axis.X,0)).GetSafeNormal2D();
                if(F.Loc.Size2D()<312.)F.Loc+=Advance*(480.*Dt);
                assert(Nav.Walkable(Nav.OnFloor(F.Loc)));
            }
            if(S.Mapped&&R.Changes==1&&S.Tell>=.54f)
            {
                ++Stops;
                auto Target=Thunder::Sample(B,S.Side).Center;
                assert(FluxContact::Path(&F,F.Loc+FVector(0,0,68),Target));
                assert(S.Fused&&R.Front.Echo&&S.InDanger);
                assert(R.Cut(F,B,S.Side));
                Fused=true;
            }
            if(CanEarth(S)&&R.Changes==2&&S.Relay<EyeTime-.39)
            {
                auto Target=Thunder::Sample(B,0).Center;
                assert(FluxContact::Path(&F,F.Loc+FVector(0,0,68),Target));
                assert(R.Cut(F,B,0)&&S.Quick&&R.Grounds==1&&R.Changes==2);
                Eye=true;
            }
            if(S.Mapped&&R.Changes==2)
            {
                assert(R.Front.Mask&&!R.Front.Echo&&S.Grounded);
                Single=true;break;
            }
            assert(R.Stop(F,Dt));R.Tick(F,B,Dt);
        }
        assert(Fused&&Eye&&Single&&R.Bursts==1&&!F.Blows&&Stops==1);
        if(Hz==60)std::cout<<"trial district "<<District<<" seed "<<F.Seed<<" wave "<<F.Local.Wave<<" player shift cm "<<F.Loc.Size2D()
             <<" opening XYZ "<<R.Beacon.X<<","<<R.Beacon.Y<<","<<R.Beacon.Z<<std::endl;
    }
    FurnacebackVisual::Full=false;
}
}
