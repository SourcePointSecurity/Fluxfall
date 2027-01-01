// This is part of the native layout survey. Resolve the last street before
// each border and the first street afterwards, including the inward offset
// of the arrival point. No UI, UE library or profile writes are involved.
struct FStreetPlan
{
    static constexpr int Mast=4;
    double Distance[Zones][Sites][5][5]{};
    int StreetPairs=0,Streets=0,Entries=0,DoorFallback=0;

    void Read(AField& F,const FState& S,int Region)
    {
        const int D=S.Site;
        FFluxNav Local=F.Nav;
        for(int Entry=0;Entry<=Mast;++Entry)
        {
            if(Entry!=Mast&&!Valid(Neighbor(D,Entry)))continue;
            FVector Start=S.Marker[Depot].Pos;
            if(Entry!=Mast)
            {
                ++Entries;
                const FVector Edge=S.Marker[Gate+Entry].Pos;
                const auto Landing=Edge+Heading(90.*Opposite(Entry))*448.;
                Start=F.Nav.Connected(Landing)?F.Nav.OnFloor(Landing):Edge;
                if(FVector::Dist(Start,Edge)<5.)++DoorFallback;
                assert(F.Nav.Connected(Start));
            }
            Local.Update(Start);
            for(int Exit=0;Exit<=Mast;++Exit)
            {
                if(Exit!=Mast&&!Valid(Neighbor(D,Exit)))continue;
                if(Exit==Mast&&Entry==Mast)continue;
                ++StreetPairs;
                const auto End=S.Marker[Exit==Mast?Depot:Gate+Exit].Pos;
                FBreadcrumbPath Path;
                if(!Path.Build(Local,Start,End,false)||Path.Legs.Num()<2)
                {
                    std::cerr<<"Missing street region "<<Region<<" site "<<D<<" entry "<<Entry<<" to "<<Exit<<std::endl;
                    std::exit(4);
                }
                for(int I=1;I<Path.Legs.Num();++I)
                    assert(FBreadcrumbPath::Straight(Local,Path.Legs[I-1],Path.Legs[I]));
                Distance[Region][D][Entry][Exit]=Path.Length*.01;
                assert(Path.Length>0.||Entry==Exit);
                ++Streets;
            }
        }
    }

    void Network()const
    {
        int Maps=0,Across=0,Doors=0,Returns=0;
        double Longest=0.,NorthSouth=0.;
        for(int R=0;R<Zones;++R)for(int A=0;A<Sites;++A)for(int B=0;B<Sites;++B)
        {
            if(A==B)continue;
            int Here=A,Entry=Mast,Changes=0,Leg=0;
            int64_t Visited=Bit(A);
            double Travel=0.;
            while(Here!=B)
            {
                const int Exit=Toward(Here,B),Next=Neighbor(Here,Exit);
                assert(Valid(Next)&&!Has(Visited,Next)&&++Leg<=Sites);
                Visited|=Bit(Next);
                assert(Entry!=Exit&&Distance[R][Here][Entry][Exit]>0.);
                Travel+=Distance[R][Here][Entry][Exit];
                if(Ferry(Here,Exit))++Changes;
                Entry=Opposite(Exit);
                assert(Neighbor(Next,Entry)==Here&&Distance[R][Next][Entry][Mast]>0.);
                if(Distance[R][Next][Entry][Entry]>0.)++Returns;
                Here=Next;
                ++Doors;
            }
            Travel+=Distance[R][B][Entry][Mast];
            const auto Trip=Itinerary(A,B);
            assert(Trip.Trail==Visited&&Trip.Legs==Leg&&Leg==Outland::Distance(A,B));
            assert(Changes==int(A/Shore!=B/Shore)&&Changes<=1);
            Longest=std::max(Longest,Travel);
            if(Changes)NorthSouth=std::max(NorthSouth,Travel);
            Across+=Changes;++Maps;
        }
        assert(Maps==Zones*Sites*(Sites-1)&&Across==Zones*Shore*Shore*2);
        assert(Entries==Zones*170&&StreetPairs==Streets);
        std::cout<<"Street audit "<<Streets<<"/"<<StreetPairs<<" connected, "<<Entries<<" arrivals, "
            <<DoorFallback<<" gate landings, "<<Maps<<" ordered journeys, "<<Across<<" with ferries, "
            <<Doors<<" frontier changes, "<<Returns<<" walk back paths, longest "<<Longest<<" m"<<std::endl;
        assert(Longest>=NorthSouth&&NorthSouth>0.);
    }

    void LinesAudit()const
    {
        int Cases=0,Legs=0,Ships=0;
        double Low=1.e9,High=0.;
        for(int L=0;L<Lines::Count;++L)
        {
            const auto Root=Lines::Site(L,0);
            for(int Raw=0;Raw<32;++Raw)for(int Held=0;Held<32;++Held)
            {
                int64_t Seen=0,Owned=0,Expected=0;
                bool Open=(Held&1)!=0;
                for(int I=0;I<Lines::Stops;++I)
                {
                    const int64_t Flag=Bit(Lines::Site(L,I));
                    if(Raw&(1<<I))Seen|=Flag;
                    if(Held&(1<<I))Owned|=Flag;
                    Open=Open&&bool(Seen&Flag);
                    if(Open)Expected|=Flag;
                }
                const auto Fixed=Lines::Normalize(Seen|(int64_t(1)<<61),Owned);
                assert(Fixed==Expected&&Fixed==Lines::Normalize(Fixed,Owned));
                assert(Lines::Normalize(-1,Owned)==0);
                assert(Lines::Delivered(L,Fixed)==bool((Held&1)&&Raw==31));
                const int Count=Pop(Expected);
                const int Stand=(Held&1)&&Count<5?Lines::Site(L,Count?Count-1:0):-1;
                assert(Lines::Resume(L,Fixed,Owned)==Stand);
                for(int I=0;I<Lines::Stops;++I)
                {
                    const int D=Lines::Site(L,I);
                    assert(Lines::CanCollect(D,Fixed,Owned)==(Stand==D));
                    for(int Way=-1;Way<4;++Way)
                    {
                        const int To=Neighbor(D,Way);
                        const bool Allowed=D==Stand&&Has(Fixed,D)&&To==Lines::Advance(D)&&Valid(To);
                        assert(Lines::CanArrive(D,To,Opposite(Way),Fixed,Owned)==Allowed);
                        assert(!Lines::CanArrive(D,To,Way,Fixed,Owned));
                    }
                }
                ++Cases;
            }
            for(int R=0;R<Zones;++R)
            {
                double Total=0.;
                int64_t Stamps=Bit(Root);
                const int64_t Secure=Bit(Root);
                int Coins=0,Gain=0;
                for(int I=1;I<Lines::Stops;++I)
                {
                    const int A=Lines::Site(L,I-1),B=Lines::Site(L,I);
                    const int Exit=Toward(A,B),Entry=Opposite(Exit);
                    // A failed leg keeps the earlier pass. Resuming after a
                    // load is safe even when no further docks are secured.
                    Stamps=Lines::Normalize(Stamps,Secure);
                    assert(Lines::Resume(L,Stamps,Secure)==A);
                    assert(Lines::CanArrive(A,B,Entry,Stamps,Secure));
                    assert(!Lines::CanArrive(A,B,-1,Stamps,Secure));
                    assert(!Lines::CanArrive(A,B,Entry,Stamps,0));
                    const auto First=Distance[R][A][Mast][Exit],Last=Distance[R][B][Entry][Mast];
                    assert(First>0.&&Last>0.);
                    Total+=First+Last;
                    Stamps|=Bit(B);
                    Coins+=Lines::Alloy(I);Gain+=Lines::XP(I);
                    assert(Stamps==Lines::Normalize(Stamps,Secure));
                    assert(!Lines::CanArrive(A,B,Entry,Stamps,Secure));
                    ++Legs;Ships+=int(Ferry(A,Exit));
                }
                assert(Lines::Finished(Stamps)==1&&Lines::Shield(Root,Stamps)>0.f);
                assert(Gain==420&&Coins==170&&!Lines::CanCollect(Root,Stamps,Secure));
                Low=std::min(Low,Total);High=std::max(High,Total);
            }
        }
        assert(Cases==10240&&Ships==Zones*5&&Legs==Zones*Lines::Count*(Lines::Stops-1));
        std::cout<<"Lantern Lines "<<Cases<<" repair cases, "<<Legs<<" complete transit legs, "<<Ships
            <<" ferry trips, whole lines "<<Low<<" to "<<High<<" m"<<std::endl;
    }
};
