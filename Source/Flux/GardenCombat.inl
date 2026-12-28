// Included once in ArcCombat.cpp. All elemental hits use Strike, which owns
// combo, XP, tome, Vanguard and Practice accounting. No component deals damage.
namespace GardenView
{
    static FVector Body(const FHostile& B,int K)
    {
        return Wildhunt::Sample(B,K).Center;
    }
    static bool Near(AField& F,const FHostile& B,const FVector& Center,double Range,FVector& Target)
    {
        if(!IsValid(B.Actor)||B.HP<=0)return false;
        const double R=Range+FMath::Min(65.,24.*B.Scale);
        for(int K=0;K<Wildhunt::SampleCount(B);++K)
        {
            const FVector P=Body(B,K);
            if(FVector::DistSquared(P,Center)<=R*R&&ArcFlight::Open(F,Center,P)){Target=P;return true;}
        }
        return false;
    }
    static void Model(const ArcFlight::FHandle& Handle,FVector At,FRotator R,FVector Scale,bool Visible)
    {
        if(auto* M=Handle.Get())
        {
            if(Visible)M->SetWorldTransform(FTransform(R,At,Scale));
            if(M->IsVisible()!=Visible)M->SetVisibility(Visible);
        }
    }
}

bool FArcCombat::Sow(AField& F,const FFluxSpellStats& S,FPlant& Where)const
{
    const FVector Eye=F.Eye->GetComponentLocation();
    const FRotator Heading(0.,F.GetControlRotation().Yaw,0.);
    const FVector D=Heading.Vector(),Side=FVector::UpVector^D;
    const int N=FMath::Clamp(S.Count,1,GlassGarden::MaxPods);
    FVector Target;
    const bool Ground=ArcFlight::Ground(F,Eye,F.GetControlRotation().Vector(),Target);
    const double Want=Ground?FMath::Clamp((Target-Eye)|D,170.,double(S.Reach)):double(S.Reach)*.7;
    Where.Facing=Heading.Yaw;
    // Try a full line at the selected point, then a compressed one close in.
    // Each root must be seen from here, on its own floor with room to open.
    for(int Try=0;Try<2;++Try)
    {
        const double Pitch=Try?.68:1.;
        const double Middle=FMath::Max(165.,Want*(Try?.51:1.));
        for(int J=0;J<N;++J)
        {
            const double Delta=GlassGarden::Spread(N,J)*Pitch;
            const double X=S.Mode==1?GlassGarden::Furrow(N,J,S.Reach,Middle,Try!=0):Middle;
            if(X>S.Reach+.01)continue;
            const FVector Path=Eye+D*X+Side*(S.Mode==1?0.:Delta);
            const double Z=Ground&&Try==0?FMath::Clamp(Target.Z+154.,Eye.Z-390.,Eye.Z+390.):Eye.Z;
            const FVector High(Path.X,Path.Y,Z);
            FHitResult Floor;
            if(!ArcFlight::Trace(F,High,High-FVector(0,0,596),Floor)||Floor.bStartPenetrating||Floor.ImpactNormal.Z<.73)continue;
            const FVector P=Floor.ImpactPoint+FVector(0,0,1.5);
            if(!ArcFlight::Open(F,Eye,P+FVector(0,0,42))||!ArcFlight::Open(F,P,P+FVector(0,0,182)))continue;
            bool Free=true;
            for(int A=0;A<4;++A)
            {
                const FVector Offset=FRotator(0,A*90.,0).Vector()*35.;
                if(!ArcFlight::Open(F,P+FVector(0,0,72),P+Offset+FVector(0,0,72))){Free=false;break;}
            }
            if(Free)Where.Spot[Where.N++]=P;
        }
        if(Where.N>0)return true;
    }
    return false;
}
void FArcCombat::Plant(AField& F,const FSpell& Spell,const FPlant& Where)
{
    Prune();
    Thorns=Spell;RootTime=0;RootYaw=Where.Facing;NextCue=0;
    for(int I=0;I<Where.N;++I)
    {
        FBud& Bud=Buds.AddDefaulted_GetRef();
        Bud.Point=Where.Spot[I];
        Bud.OpenAt=GlassGarden::Opening(I,Where.N);
        Bud.Vine=ArcFlight::Part(F,TEXT("garden_stem"),Bud.Point);
        Bud.Flower=ArcFlight::Part(F,TEXT("garden_crown"),Bud.Point);
        GardenView::Model(Bud.Vine,Bud.Point,FRotator::ZeroRotator,FVector(.1,.1,.01),true);
        if(Bud.Flower.IsValid())Bud.Flower->SetVisibility(false);
        F.Flare(Bud.Point,ArcFlight::Tint(6),55,.23f,2,1.5f,true);
    }
}
int FArcCombat::ActiveRoots() const
{
    int N=0;
    for(const FBud& B:Buds)N+=B.PulseAt<0&&B.WitherAt<0&&!B.Caught;
    return N;
}

bool FArcCombat::RootStop(AField& F,FVector Start,FVector End,bool Strict,FVector& Stop,int& Id)const
{
    if(!Thorns||Buds.IsEmpty()||F.Dead||F.Clear||F.HP<=0)return false;
    const FVector V=End-Start;
    const double Length=V.Size();
    if(Length<.001)return false;
    const FVector D=V/Length;
    const double Radius=GlassGarden::Canopy(Thorns->Stats.Mode==2);
    double Best=Length+1.;
    for(int I=0;I<Buds.Num();++I)
    {
        const FBud& B=Buds[I];
        if(!B.Ready||B.Caught||B.WitherAt>=0||B.PulseAt>=0)continue;
        const FVector Center=B.Point+FVector(0,0,105);
        const FVector Delta=Center-Start;
        const double Along=Delta|D;
        const double Hit=GlassGarden::Cross(Along,(Delta-D*Along).SizeSquared(),Length,Radius,Strict);
        if(Hit<0||Hit>=Best)continue;
        const FVector P=Start+D*Hit;
        if(!ArcFlight::Open(F,Center,P))continue;
        Best=Hit;Id=I;Stop=P;
    }
    return Best<=Length;
}

void FArcCombat::RootBlock(AField& F,int Id,FVector Stop)
{
    if(!Thorns||!Buds.IsValidIndex(Id))return;
    FBud& B=Buds[Id];
    if(!B.Ready||B.Caught||B.WitherAt>=0||B.PulseAt>=0)return;
    B.Caught=true;
    ++Intercepts;
    const FVector Center=B.Point+FVector(0,0,105);
    F.TraceLight(Center,Stop,3,1.45f,.10f);
    F.Flare(Stop,ArcFlight::Tint(6),81,.17f,1,1.62f);
    if(Thorns->Stats.Mode==2)
    {
        const float Limit=F.P->MaxHP();
        F.Shield=ArcFlight::ShieldGrant(F.Shield,.04f*Limit,Limit);
    }
    if(RootTime>=NextCue){FluxSoundAtGain(F.GetWorld(),413,.53f);NextCue=RootTime+.09f;}
}

void FArcCombat::PulseBush(AField& F,FBud& Bud,bool Echo)
{
    if(!Thorns||F.HP<=0||F.Dead||F.Clear)return;
    const FSpell Branch=Thorns;
    const auto& S=Branch->Stats;
    const FVector Center=Bud.Point+FVector(0,0,77);
    ++Bursts;
    if(!Echo)
    {
        Bud.Ready=false;
        Bud.PulseAt=RootTime;
    }
    else Bud.Resown=true;
    if(S.Mode!=1||Echo)Bud.WitherAt=RootTime;
    if(RootTime>=NextCue)
    {
        FluxSoundAtGain(F.GetWorld(),414,Echo?.43f:.64f);
        NextCue=RootTime+.075f;
    }
    F.Flare(Bud.Point+FVector(0,0,5),ArcFlight::Tint(6),S.Radius*.64f,.28f,2,2.47f,true);
    F.Motes.Emit(F,AetherFX::ECue::Thorn,Center);
    F.Flare(Center,ArcFlight::Tint(6),105,.18f,1,2.1f);
    for(int J=0;J<8;++J)
    {
        const FVector D=FRotator(13.+(J%3)*12.,RootYaw+45.*J+RootTime*28.,0).Vector();
        const FVector To=Center+D*(S.Radius*(J%2?.37:.76));
        FHitResult Hit;
        const bool Wall=ArcFlight::Trace(F,Center,To,Hit);
        F.TraceLight(Center,Wall?FVector(Hit.ImpactPoint):To,J%2?1:3,J%2?1.1f:1.65f,.12f);
    }
    // Strike can remove or replace an array element. Keep the original actors.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<24>> Victims;
    for(const auto& B:F.Bots)
    {
        FVector P;
        if(GardenView::Near(F,B,Center,S.Radius,P))Victims.Add(B.Actor);
    }
    for(const auto& Target:Victims)
    {
        if(F.Dead||F.Clear||F.HP<=0)break;
        const int Id=ArcFlight::Find(F,Target);
        if(Id!=INDEX_NONE)Strike(F,Id,Branch,S.Damage*(Echo?.5f:1.f),Echo);
    }
}

void FArcCombat::Grow(AField& F,float Dt)
{
    if(!Thorns)return;
    const float End=Thorns->Stats.Duration;
    const double Range=GlassGarden::Bite(Thorns->Stats.Radius);
    RootTime+=Dt;
    bool Done=true;
    for(int I=0;I<Buds.Num();++I)
    {
        FBud& B=Buds[I];
        if(B.WitherAt<0&&B.PulseAt<0)
        {
            B.Ready=RootTime>=B.OpenAt;
            bool Trip=B.Caught;
            if(!Trip&&RootTime<End&&B.Ready)
            {
                const FVector Pivot=B.Point+FVector(0,0,92);
                for(const auto& Foe:F.Bots)
                {
                    FVector At;
                    if(GardenView::Near(F,Foe,Pivot,Range,At)){Trip=true;break;}
                }
            }
            if(Trip)PulseBush(F,B,false);
            else if(RootTime>=End){B.WitherAt=RootTime;B.Ready=false;}
        }
        if(B.PulseAt>=0&&!B.Resown&&B.WitherAt<0&&RootTime>=B.PulseAt+GlassGarden::EchoDelay)
            PulseBush(F,B,true);
        const double T=FMath::Clamp(double(RootTime/B.OpenAt),0.,1.);
        const double L=B.WitherAt<0?1.:1.-FMath::Clamp(double((RootTime-B.WitherAt)/GlassGarden::Exhale),0.,1.);
        const double Rise=T*T*(3.-2.*T),Arc=FMath::Sin(3.14159265*T);
        const double Peak=Rise*L*(1.+.17*Arc);
        const double Swing=FMath::Sin(RootTime*4.+I*1.71);
        const double Twist=RootYaw+I*31.+(1.-T)*84.+8.*Swing;
        const double Flair=B.PulseAt<0?1.:1.48-.41*L;
        B.Height=float(Peak);
        const double Stretch=FMath::Max(.01,Peak);
        const double Wide=FMath::Max(.01,L*(.76+.24*Rise));
        GardenView::Model(B.Vine,B.Point,FRotator(0,Twist,0),FVector(Wide,Wide,Stretch),L>.01);
        GardenView::Model(B.Flower,B.Point+FVector(0,0,88.*Peak),
            FRotator(Swing*5.,Twist+RootTime*(B.Caught?310.:57.),3.*Swing),
            FVector(Flair*L*(.42+.58*T)),L>.01&&T>.19);
        if(L>.01)Done=false;
    }
    if(Done)Prune();
}

void FArcCombat::Prune()
{
    for(auto& B:Buds)
    {
        ArcFlight::Release(B.Vine);
        ArcFlight::Release(B.Flower);
    }
    Buds.Reset();Thorns.Reset();
}

bool FArcCombat::LensAuto() const{return Sun&&Sun->Stats.Mode==1;}
void FArcCombat::LensInput(bool Down,bool Clean){SunHeld=Down;SunClean=Clean;}
void FArcCombat::PauseGarden()
{
    SunClean=SunHeld=false;
    Shutter.Interrupt();
    for(auto& M:Facet)if(M.IsValid())M->SetVisibility(false);
}
void FArcCombat::CloseLens()
{
    Sun.Reset();Shutter={};SunHeld=SunClean=false;
    for(auto& M:Facet)ArcFlight::Release(M);
}
void FArcCombat::EndGarden(){Prune();CloseLens();}

void FArcCombat::Beam(AField& F,float Fraction)
{
    if(!Sun||Fraction<=0||!F.Eye||F.Dead||F.Clear||F.HP<=0)return;
    const FSpell Shot=Sun;
    const auto& S=Shot->Stats;
    const FVector Eye=F.Eye->GetComponentLocation(),Dir=F.GetControlRotation().Vector();
    const FVector Limit=Eye+Dir*S.Reach;
    FHitResult Wall;
    const bool Clip=ArcFlight::Trace(F,Eye,Limit,Wall);
    const double Stop=Clip?FMath::Max(0.,double(Wall.Distance)-.2):double(S.Reach);
    struct FRay
    {
        TWeakObjectPtr<AActor> Who;
        double Along=0;
        FVector Spot{};
    };
    TArray<FRay,TInlineAllocator<24>> Line;
    for(const auto& B:F.Bots)
    {
        if(!IsValid(B.Actor)||B.HP<=0)continue;
        FRay Pick;
        Pick.Along=Stop;
        for(int J=0;J<Wildhunt::SampleCount(B);++J)
        {
            const FVector P=GardenView::Body(B,J);
            const double Body=double(Wildhunt::Sample(B,J).Radius);
            const double Cross=ArcFlight::Contact(P-Eye,Dir,Body+S.Radius);
            if(Cross<0||Cross>=Pick.Along||((P-Eye)|Dir)<=0.||!ArcFlight::Open(F,Eye,P))continue;
            Pick.Along=Cross;Pick.Who=B.Actor;Pick.Spot=P;
        }
        if(Pick.Who.IsValid())Line.Add(Pick);
    }
    Line.Sort([](const FRay& A,const FRay& B){return A.Along<B.Along;});
    const bool Bloom=S.Mode==2&&Line.Num()>0;
    const FVector Finish=Bloom?Line[0].Spot:Eye+Dir*Stop;
    const FVector Hand=Eye+F.GetControlRotation().RotateVector(FVector(57.,13.,-13.));
    // A nearby wall can be below the optical axis. Do not place a beam on
    // the other side of it merely because the player sees over it.
    const bool Clean=ArcFlight::Open(F,Eye,Hand)&&ArcFlight::Open(F,Hand,Finish);
    if(Stop>8.)
    {
        const FVector Start=Clean?Hand:Eye+Dir*FMath::Min(5.,Stop);
        F.TraceLight(Start,Finish,0,1.6f+Fraction*1.95f,.096f);
        F.TraceLight(Start,Finish,3,.7f+Fraction,.12f);
        F.Flare(Finish,ArcFlight::Tint(7),150*Fraction,.18f,1,2.45f);
    }
    ++Beams;
    FluxSoundAtGain(F.GetWorld(),417,.71f);
    const int Count=Bloom?1:FMath::Min(Line.Num(),3);
    for(int J=0;J<Count;++J)
    {
        const int Id=ArcFlight::Find(F,Line[J].Who);
        if(Id==INDEX_NONE||F.Dead||F.Clear)continue;
        F.Flare(Line[J].Spot,ArcFlight::Tint(7),72+Fraction*42,.24f,1,1.55f);
        Strike(F,Id,Shot,S.Damage*Fraction);
    }
    if(Bloom&&!F.Clear&&!F.Dead)
    {
        const float Radius=GlassGarden::Bloom(S.Radius);
        F.Motes.Emit(F,AetherFX::ECue::Sun,Finish);
    F.Flare(Finish,ArcFlight::Tint(7),Radius*.48f,.25f,2,2.3f);
        TArray<TWeakObjectPtr<AActor>,TInlineAllocator<24>> Wave;
        for(const auto& B:F.Bots)
        {
            FVector Point;
            if(B.Actor!=Line[0].Who.Get()&&GardenView::Near(F,B,Finish,Radius,Point))
                Wave.Add(B.Actor);
        }
        for(const auto& Target:Wave)
        {
            if(F.Dead||F.Clear)break;
            const int Id=ArcFlight::Find(F,Target);
            if(Id!=INDEX_NONE)Strike(F,Id,Shot,S.Damage*Fraction*.6f);
        }
    }
}

void FArcCombat::FocusLight(AField& F,float Dt)
{
    if(!Sun||!F.Eye||F.HP<=0||F.Dead||F.Clear){CloseLens();return;}
    const auto& S=Sun->Stats;
    const bool Valid=SunClean&&F.Reload<=0&&F.Swap<=0&&!F.Menu;
    const auto Event=Shutter.Step(Dt,S.Interval,S.Mode==1,SunHeld,Valid);
    SunClean=false;
    if(Event.Armed)
    {
        ++SunAwards;
        FluxSoundAtGain(F.GetWorld(),416,.45f);
    }
    if(Event.Strength>0)Beam(F,Event.Strength);
    if(!Shutter.Alive()){CloseLens();return;}
    // Three apertures at the edge of the view follow both zoom stages.
    // The thin ticks are cosmetic. The center of the lens is always empty.
    const double Scale=FMath::Tan(FMath::DegreesToRadians(double(F.Eye->FieldOfView)*.5));
    const FRotator View=F.Eye->GetComponentRotation();
    const FVector Eye=F.Eye->GetComponentLocation();
    const bool Visible=Valid&&Shutter.Held&&F.Aim>.41f;
    const double Power=Shutter.Charge;
    LensAngle+=Dt*float((24.+37.*Power)*(F.Tune[6]>.01f?1.:0.));
    for(int J=0;J<3;++J)
    {
        // Centered on the sight axis. Keep at least 28% of the half-width clear.
        const double Spin=LensAngle+J*120.;
        const double Rad=FMath::DegreesToRadians(Spin);
        const double Radius=Scale*(31.-5.*Power);
        const FVector At=Eye+View.RotateVector(FVector(79.,FMath::Cos(Rad)*Radius,FMath::Sin(Rad)*Radius));
        const double K=Scale*(.37+.22*Power);
        const bool Shown=Visible&&ArcFlight::Open(F,Eye,At);
        GardenView::Model(Facet[J],At,(View.Quaternion()*FRotator(0.,0.,-Spin).Quaternion()).Rotator(),FVector(K),Shown);
    }
}
