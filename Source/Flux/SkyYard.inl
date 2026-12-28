    Skyvault::FPlan SkyPlan;

    // A family language shared by the civic concourse, ground stalls and
    // skyline. All of the smaller silhouettes remain inside solid footprints
    // or well above the character's full capsule.
    void SkyCrest(FVector C,double W,int K)
    {
        const int R=SkyPlan.Region();
        if(R==0)
        {
            // Stacked paper sunshades with ribs and pendants.
            Shape(C+FVector(0,0,212),{33,33,425},Bark|Round);
            for(int S:{-1,1})
            {
                Shape(C+FVector(0,S*W*.21,362),{W,W*.48,26},S<0?Stripe:Hull,FRotator(0,0,S*15.));
                Shape(C+FVector(0,S*W*.44,293),{W,16,67},S<0?Enamel:Stripe);
                Shape(C+FVector(S*W*.36,S*W*.42,210),{55,55,119},Lamp|Round);
            }
            Shape(C+FVector(0,0,410),{77,77,79},Stripe|Round);
        }
        else if(R==1)
        {
            // Stepped capitals, a banded column and a turquoise basin.
            Shape(C+FVector(0,0,188),{W*.49,W*.49,377},Panel|Round);
            for(int J=0;J<3;++J)
                Shape(C+FVector(0,0,357+J*49.),{W*(.64+J*.128),W*(.64+J*.128),51},J==1?Stripe:Deck|Round);
            Shape(C+FVector(0,0,482),{W*.81,W*.81,7},Beacon|Round);
        }
        else if(R==2)
        {
            // Upright grafting posts, spliced pear canopies and hanging fruit.
            Shape(C+FVector(0,0,166),{93,89,338},Bark|Round);
            for(int J=-1;J<=1;++J)
            {
                const double Z=364-67.*J*J;
                Shape(C+FVector(W*.28*J,0,Z),{W*.57,W*.63,W*.44},J?Leaf:Frond,FRotator(J*24.,K*21.,0));
                if(J)Shape(C+FVector(W*.43*J,W*.19*J,Z-106),{52,47,91},J==1?Stripe:Lamp|Round);
            }
        }
        else
        {
            // A scribed vertical dial, off-axis stylus and slotted shutter.
            Shape(C+FVector(0,0,184),{92,95,361},Steel);
            Shape(C+FVector(0,0,326),{W*.75,W*.75,78},Hull|Round,FRotator(0,0,90));
            Shape(C+FVector(0,-42,326),{W*.62,W*.62,11},Stripe|Round,FRotator(0,0,90));
            Shape(C+FVector(0,-51,326),{W*.52,W*.52,17},Panel|Round,FRotator(0,0,90));
            Shape(C+FVector(0,-68,326),{W*.92,18,19},Beacon,FRotator(24.*K+13.,0,0));
        }
    }

    void SkyCounter(FVector C,double W,bool High,int K)
    {
        const int R=SkyPlan.Region();
        const double H=High?252.:99.;
        Shape(C+FVector(0,0,H*.5),{W,351,H},(R==2?Bark:Hull)|Solid);
        Shape(C+FVector(0,0,H-23.),{W+5.,363,21},Stripe);
        Shape(C+FVector(0,0,H),{W+14.,368,11},Panel);
        // At elbow height, trays, faucets, growing racks and rulers make
        // the four trades visible from either direction through the hall.
        for(int J=-2;J<=2;++J)
        {
            const int Paint=(K+J)%3==0?Stripe:Enamel;
            const double X=W*.174*J;
            const FVector P=C+FVector(X,0,H+12.);
            if(R==0)
            {
                Shape(P,{W*.135,219,16},Steel);
                Shape(P+FVector(0,-34,19),{W*.091,W*.091,31},Paint|Round);
                if(J%2)Shape(P+FVector(0,55,23),{W*.082,W*.082,37},Deck|Round);
            }
            else if(R==1)
            {
                Shape(P,{W*.143,284,17},Stripe);
                Shape(P+FVector(0,0,9),{W*.116,245,3},Enamel);
                Shape(P+FVector(0,81,13),{W*.057,61,6},Lamp);
            }
            else if(R==2)
            {
                Shape(P,{W*.16,224,19},Leaf);
                Shape(P+FVector(0,J*35.,24),{W*.111,92,41},Frond,FRotator(J*15.,0,0));
            }
            else
            {
                Shape(P,{W*.151,296,16},Paint,FRotator(0,0,J*4.));
                Shape(P+FVector(0,0,12),{W*.111,165,11},Deck);
                Shape(P+FVector(0,J*31.,21),{W*.071,13,8},Beacon);
            }
        }
        if(High)SkyCrest(C+FVector(0,0,H+5.),W*.74,K);
    }


    void SkyLantern(FVector C,int Index)
    {
        // All fittings hang above the tallest two-storey flight engagement.
        // Repeated fragments reuse the same instanced batches as the shell.
        const int Kind=SkyPlan.Region();
        if(Kind==0)
        {
            // Two dipping strings across the ceiling. Short silk tails at
            // alternate heights give the ribbons a readable silhouette.
            for(int J=-3;J<=3;++J)
            {
                const double X=J*231.,Z=9.*J*J-119.;
                Shape(C+FVector(X,0,Z),{244,12,10},Steel,FRotator(J*4.41,0,0));
                Shape(C+FVector(X,0,Z-47.),{9,9,90},Bark);
                Shape(C+FVector(X,0,Z-102.),{113,115,123},(J%2?Stripe:Hull)|Round);
                Shape(C+FVector(X,0,Z-95.),{116,117,21},Lamp|Round);
                Shape(C+FVector(X,0,Z-171.),{47,43,15},Steel|Round);
                Shape(C+FVector(X,-7,Z-207.),{27,9,58},Enamel,FRotator(J*5.,0,0));
            }
        }
        else if(Kind==1)
        {
            // A shallow masonry arch with carved keystone, nested rib and
            // thin water-coloured lining under the intrados.
            for(int J=-5;J<=5;++J)
            {
                const double A=J*.137;
                const FVector P=C+FVector(1100.*FMath::Sin(A),0,1100.*(FMath::Cos(A)-1.)-31.);
                Shape(P,{156,213,J==0?152.:107.},J==0?Stripe:Deck,FRotator(-J*7.85,0,0));
                Shape(P+FVector(0,0,-63),{157,143,19},Enamel,FRotator(-J*7.85,0,0));
                if(J%2)Shape(P+FVector(0,0,-83),{111,87,18},Lamp,FRotator(-J*7.85,0,0));
            }
        }
        else if(Kind==2)
        {
            // Split wood trellis with clusters of upside-down root baskets.
            for(int J:{-1,1})Shape(C+FVector(0,J*93.,-56),{1607,51,88},Bark);
            for(int J=-3;J<=3;++J)
            {
                const double X=J*214.,Y=(J%2?1.:-1.)*121.;
                const double Z=J%2?-202.:-93.;
                Shape(C+FVector(X,0,-28),{43,529,79},Deck,FRotator(0,J*7.,0));
                Shape(C+FVector(X,Y,Z*.5),{26,24,-Z},Bark);
                Shape(C+FVector(X,Y,Z-39),{163,144,103},Frond,FRotator(0,0,J*17.+25.));
                Shape(C+FVector(X,Y,Z-102),{78,74,91},Stripe|Round);
                Shape(C+FVector(X,Y,Z-151),{93,94,46},(J==0?Lamp:Enamel)|Round);
            }
        }
        else
        {
            // A tilted brass planetarium suspended by a central plumb rod.
            Shape(C+FVector(0,0,-134),{31,31,242},Steel|Round);
            Shape(C+FVector(0,0,-201),{206,206,114},Stripe|Round);
            Shape(C+FVector(0,0,-261),{149,149,43},Beacon|Round);
            for(int J=0;J<23;++J)
            {
                const double Q=J*360./23.,A=Q*.01745329252;
                const FVector P=C+FVector(FMath::Cos(A)*591.,FMath::Sin(A)*591.,-153.+FMath::Cos(A)*122.);
                Shape(P,{28,167,33},J%4==0?Beacon:Stripe,FRotator(0,Q,0));
                if(J%4==0)Shape(P+FVector(0,0,-58.),{99,99,67},(Index%2?Lamp:Enamel)|Round);
            }
        }
    }

    void SkyHall(FVector C,double Yaw,double W,double D,bool Main)
    {
        Frame(C,Yaw);
        const int R=SkyPlan.Region(),Style=SkyPlan.Id%6;
        const double H=Main?817.+37.*(Style%3):602.;
        const double Bay=W*.56, Mouth=246.;
        const auto Mount=[&](FVector P,double Y){return Longreach::FPort{C+Facing.RotateVector(P),Yaw+Y};};
        SkyPlan.Halls.Add({C,Yaw});
        Rects.Add({C,Facing.RotateVector({W,D,0}).GetAbs(),2});
        MapKind=1;
        auto Wall=[&](double X,double Y,double SX,double SY,double L,double U,int Tone)
        {
            Shape({X,Y,(L+U)*.5},{SX,SY,U-L},Tone|Solid);
        };
        // Broad, weatherproof nave. Lightwells terminate in luminous glass
        // above the transverse circulation routes, never in open collision.
        Shape({0,0,H+31},{2.*W+137.,2.*D+137.,62},Deck|Solid);
        Shape({0,0,H+72},{2.*W+163.,2.*D+163.,24},Stripe);
        Shape({0,0,H+103},{2.*W+106.,2.*D+106.,43},Hull);
        Shape({0,0,1.37},{2*W,2*D,.33},Panel|Distant);
        Shape({0,0,1.83},{2*W,473,.2},Deck|Distant);
        for(int S:{-1,1})
        {
            const double X=S*(W+30.),Y=S*(D+30.);
            Wall(X,0,60,2*Mouth,318,H,Hull);
            SkyPlan.Doors.Add(Mount({S*(W+61),0,0},S<0?180.:0.));
            Shape({S*(W-16),0,357},{41,532,61},Stripe);
            Shape({S*(W-37),0,357},{7,411,14},Lamp);
            Shape({0,S*212.,2.52},{2*W,12,.31},Inlay);
            Shape({S*Bay,0,2.1},{462,D*2.,.23},Deck|Distant);
            for(int J:{-1,1})
            {
                Wall(X,J*(D+60.+Mouth)*.5,60,D+60.-Mouth,0,H,Hull);
                if(Main)SkyPlan.Facades.Add(Mount({S*(W+61),J*(D*.65),0},S<0?180.:0.));
                const double U=J*Bay,A=Bay+Mouth,B=Bay-Mouth;
                Wall(U,Y,2*Mouth,60,318,H,Deck);
                Shape({U,Y,361},{615,97,77},Stripe);
                Shape({U,Y,396},{657,127,25},Beacon);
                // Two windows per long side with a jamb and waist-high sill.
                Wall(J*(A+W)*.5,Y,W-A,60,0,H,Hull);
                if(!Main||(Style+J+S+7)%3==0)
                    Wall(J*(B+518.)*.5,Y,B-518.,60,0,H,Panel);
                else
                {
                    const double T=J*(B+518.)*.5;
                    Wall(T,Y,B-518.,60,0,103,Panel);
                    Wall(T,Y,B-518.,60,302,H,Hull);
                    Wall(T,Y,52,60,103,302,Deck);
                    Shape({T,Y,98},{B-518.,91,21},Stripe);
                    Shape({T,Y,310},{B-518.,82,19},Inlay);
                }
                Shape({S*Bay+J*211.,0,2.77},{14,D*2.,.23},Inlay);
                if(Main)
                {
                    const double K=J*(Style%2?Bay*.49:Bay*1.39);
                    const double M=S*D*(Style%3==0?.46:.63);
                    const bool Tall=(S+J+5+Style)%3==0;
                    SkyCounter({K,M,0},W*.201,Tall,Style+S*J);
                    // A second, offset divider changes the sightline across
                    // long bays while retaining a clear 4.9 m cross aisle.
                    if(D>2100.)
                    {
                        const double V=J*(Style%2?Bay*1.36:Bay*.49);
                        Shape({V,S*(D-447.),104},{W*.165,189,208},Deck|Solid);
                        Shape({V,S*(D-447.),202},{W*.17,204,31},Stripe);
                    }
                }
            }
            Wall(0,Y,1036,60,0,H,Hull);
            if(Main)
            {
                const auto P=Mount({0,S*(D-3.),143},-90.*S);
                SkyPlan.Story.Add(P);
                Shape({0,S*(D-73.),62},{579,146,124},Steel|Solid);
                Shape({0,S*(D-73.),128},{588,154,17},Stripe);
            }
            // Differentiated profile of the eaves and truss bays.
            for(int J=-2;J<=2;++J)
            {
                const double U=J*W*.382,V=S*D*.56;
                Shape({U,V,H-34},{107,D*.88,71},Hull);
                Shape({U,V,H-82},{52,D*.74,29},Stripe);
                Shape({U,V,H-103},{21,D*.61,14},Lamp);
                if(Main&&(J+Style)%2==0)SkyCrest({U,V,H+124.},690.,J+S);
            }
            for(int J=-3;J<=3;++J)
            {
                const double U=J*W*.286;
                Shape({U,S*(D+74),H-25},{W*.21,47,68},R==1?Panel:Stripe);
                Shape({U,S*(D+92),H-73},{W*.17,55,22},Inlay);
            }
        }
        if(Main)for(int S:{-1,1})SkyLantern({S*Bay,0,H-66.},Style);
        MapKind=0;
    }

    void SkyAtrium(FVector C,double Yaw)
    {
        Frame(C,Yaw);
        SkyPlan.Axis={C,Facing.RotateVector({1,0,0}),Yaw};
        const int K=SkyPlan.Id%6;
        SkyPlan.Reach=1870.+74.*(K%5);
        const double W=SkyPlan.Reach;
        const bool Vertical=FMath::Abs(SkyPlan.Axis.Axis.X)>.5;
        for(int S:{-1,1})
        {
            const Highline::FSpan Deckway{SkyPlan.Axis.At(S*W,0),Vertical,985.};
            Spans.Add(Deckway);
            Frame(FVector::ZeroVector,0);
            Highline::Build(Deckway,[&](FVector P,FVector Size,FRotator Rot,Highline::EPart PartKind)
            {
                // Both inward edges have low stone copings. The standard
                // 2.1 m firing shoulder would block takeoff at the pad edge.
                const auto Here=SkyPlan.Axis.Local(P);
                const bool Inner=S*Here.X<W-400.&&FMath::Abs(Here.Y)<1551.;
                switch(PartKind)
                {
                case Highline::EPart::WalkSurface:
                    Batches.FindOrAdd(Deck|Solid|HighDeck).Emplace(Rot.Quaternion(),P,Size/100.);
                    break;
                case Highline::EPart::Guard:
                    if(Inner&&Size.Z>443.){Size.Z=432.;P.Z=216.;}
                    Shape(P,Size,Hull|Solid,Rot);
                    break;
                case Highline::EPart::LaneStripe:
                    if(Inner&&P.Z>440.)P.Z=414.;
                    Shape(P,Size,Stripe|Distant,Rot);
                    break;
                case Highline::EPart::Beam:if(!Inner)Shape(P,Size,Steel,Rot);break;
                case Highline::EPart::Lamp:if(!Inner||P.Z<420.)Shape(P,Size,Lamp|Distant,Rot);break;
                case Highline::EPart::Chevron:Shape(P,Size,Enamel,Rot);break;
                }
            });
        }
        Frame(C,Yaw);
        // Two sheltered galleries face an open central lightwell. Each
        // terrace has a seated arcade between the lower and upper levels.
        for(int S:{-1,1})
        {
            const double Y=1801.*S;
            const double H=878.+47.*((K+S+1)%3);
            Shape({0,Y,H+27.},{2*W+1280,1548,54},Deck|Solid);
            Shape({0,Y,H+66.},{2*W+1305,1573,28},Stripe);
            Shape({0,Y,H+105.},{2*W+1244,1516,52},Hull);
            Shape({0,Y,1.26},{2*W-1240,1524,.26},Panel|Distant);
            Shape({0,Y,1.67},{512,1530,.17},Deck|Distant);
            for(int T:{-1,1})
            {
                // The axis through each arcade has clear travel and
                // egress at both grades. Flanking stalls vary by city.
                Shape({T*221.,Y,1.91},{11,1528,.18},Inlay);
                for(int J:{-1,1})
                {
                    const double V=Y+J*697.;
                    Shape({T*(W+461.),V,H*.5},{121,117,H},Steel|Solid);
                    Shape({T*(W+461.),V,H-127.},{143,151,142},Stripe);
                    Shape({T*(W+461.),V,H-221.},{142,146,27},Lamp);
                    Shape({T*(W-576.),V,H*.5},{113,112,H},Deck|Solid);
                    Shape({T*(W-576.),V,H-73.},{164,161,131},Hull);
                    Shape({T*(W-576.),V,281.},{143,121,69},Stripe);
                    Shape({T*W,V,H-36.},{1107,145,64},Panel);
                    Shape({T*W,V,H-83.},{893,44,30},Beacon);
                }
                if(K%3!=1||S*T<0)SkyCounter({T*(W-1010.),Y+S*T*118.,0},486.,false,K);
                const double Bay=T*(W-925.);
                Shape({Bay,Y,H-69.},{147,1480,134},Hull);
                Shape({Bay,Y,H-152.},{41,1277,44},Stripe);
                Shape({Bay,Y,H-188.},{27,1210,31},Lamp);
                SkyCrest({T*W,Y,H+131.},705.,K+T);
                // Exterior shutters mark one-way sightline breaks above
                // the existing parapets, entirely outside walking lanes.
                if((T+S+K)%3!=0)
                {
                    Shape({T*(W+552.),S*1240.,439},{73,779,878},Panel|Solid);
                    Shape({T*(W+552.),S*1240.,656},{88,780,22},Inlay);
                }
            }
            SkyLantern({0,Y,H-108.},K+S);
            for(int J=-2;J<=2;++J)
            {
                Shape({483.*J,Y-S*764.,H-52},{375,61,92},J%2?Stripe:Enamel);
                Shape({483.*J,Y-S*767.,H-115},{359,68,27},Lamp);
            }
        }
        for(int I=0;I<4;++I)
        {
            const double X=(I%2?1.:-1.)*(I<2?W:314.);
            const double Y=(I%2?1.:-1.)*(I<2?549.:424.);
            const double Z=I<2?360.:0.;
            const double Dir=I%2?-90.:90.;
            SkyPlan.Consoles.Add({SkyPlan.Axis.At(X,Y,Z),Yaw+Dir});
            Shape({X,Y,(Z+138)*.5},{118,118,Z+138},Steel|Solid|TicketProxy);
            // Ground sockets and lip markers point out of each platform.
            Shape({X,0,Z+2.71},{362,362,.62},Steel|Round|Distant);
            Shape({X,0,Z+3.18},{307,307,.21},Panel|Round|Distant);
            for(int J=0;J<12;++J)
            {
                const double A=J*.5235987756;
                Shape({X+165.*FMath::Cos(A),165.*FMath::Sin(A),Z+3.47},{15,61,.34},
                    J%3?Inlay:Stripe,FRotator(0,J*30.,0));
            }
            const int Sign=SkyPlan.Goal(I)?1:-1;
            for(int J=-1;J<=1;++J)for(int K2:{-1,1})
                Shape({X+J*67.,37.*K2,Z+3.69},{22,94,.19},Beacon,FRotator(0,Sign*K2*38.,0));
        }
    }

    void SkyBeacon(FVector C)
    {
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-C.Y,-C.X));
        Frame(C,0);
        SkyPlan.Towers.Add({C+FVector(0,0,122),Yaw});
        Shape({0,0,59},{786,786,118},Hull|Solid);
        Shape({0,0,115},{805,805,14},Stripe);
        Shape({0,0,268},{344,344,342},Deck|Solid|Round|TicketProxy);
        for(int S:{-1,1})for(int T:{-1,1})
        {
            Shape({S*337.,T*337.,71},{132,132,142},Deck|Solid);
            Shape({S*337.,T*337.,148},{136,136,18},Lamp);
        }
    }
    void SkyStreets(int Side)
    {
        Frame(FVector::ZeroVector,90.*Side);
        for(int J=-6;J<=6;++J)
        {
            const double Y=J*1670.;
            const double H=917.+232.*((Side*13+J*J+J*4+47+SkyPlan.Id)%7);
            const double X=13364.+437.*((Side+J*J+5)%4);
            Shape({X,Y,H*.5},{2764,1712,H},Hull|Distant);
            Shape({X,Y,H+32},{2771,1702,65},Stripe|Distant);
            for(int I=0;I<3;++I)
            {
                Shape({X-1391.,Y-548.+I*545.,H*.79},{26,224,185},I==1?Deck|Distant:Lamp|Distant);
                Shape({X-1391.,Y-548.+I*545.,H*.79+109.},{129,285,53},Stripe|Distant);
            }
            SkyCrest({X-538.,Y,H+66.},1428.,J+Side);
        }
    }

    void SkyLayout()
    {
        // M/N (4x3), O/P (4x2), Q/R (3x3) civic hall. G/U reversible
        // crossing and two-storey courtyards. A/B and a/b transverse
        // arcades. Additional ridges H/T and D/V. Dots reserve footprints.
        static constexpr const char* Lots[Skyvault::Total][9]={
            {"L@qttqL-t","TG..LtYtL","....FYY@t","....CqYYL","LY-LS>Jtq","-Y-M...Ft","tYL....qq","a.@....@L","A..XFtYXX"}, // Spice Ribbon
            {"--LbLYYtY","L-@.G..@L","X---...-L","Lq-C...tF","YtP.S>JXY","D...-V-tt","X@..F.@-t","LY..qt-L-","A..FtFXL-"}, // Dumpling Steps
            {"X-qQ..qtT","t-q...X-.","Lt@...L@.","XXXXa.XLX","BU..S>JqL","....XCXXL","....LYtXt","Lq@tt-@L-","tFtY-FttL"}, // Juniper Stage
            {"L-FqqFtqq","b-@Y-qq@q",".N..tCqLq","t...qqJ-L","t...S>G..","q...qB...","LqLqt....","L@qXL.@D.","LqttqXtLX"}, // Kite Race
            {"Y-YL-XXLL","---G..@L-","L-@...A..","t-C...qLL","q-a.S>Jtt","FLO...tD.","qT....@-L","-.@------","-.YttFYqt"}, // Lantern Loom
            {"tXqR..D.Y","-tt...L@t","L@q...FYq","tt-tCLLtL","tXF-S>Jbt","FU..-LF.-","F...FFA..","@...-L@tX","LttLXtFFq"}, // Ember Arcade
            {"FYqqBL@qF","-TF-.G..L","Y.@t....L","L.LXF...-","-YCqS>J--","tYM...YtL","LY....@tq","-@....Yq-","LYYa.tYL-"}, // Mosaic Spring
            {"--tLV--tt","L@-F.X@YY","F---b-Ltt","tG...qtP.","F...S>J..","t...BLL..","L@FC.-@..","Lqq-.F---","qD.LYt--L"}, // Riven Cistern
            {"a.LYQ..qF","F@tq...--","tLT-...@q","XC.XXLLXX","Lt.tS>Jtq","LLXXU..XX","Lt@-...qL","A..-...@-","FYq-qqX--"}, // Marble Stoa
            {"qL--Yq-D.","-@G..tLqq","t-...A..q","XL...q@-q","tqXCS>Jbt","-LN..tL.L","L@...qL-t","qq...-@-q","qq...tLtq"}, // Sunken Calder
            {"t-qD.FtLL","L--C---a.","X@LX-q@qF","t-Lt-JU..","t-X-S>...","BLO......",".-....T@t",".-@L-L.--","F-tXXF.YL"}, // Chalk Cascade
            {"FqYLYtLLB","R..@YD.F.","...XqqF@.","...qqFFYL","bLYCS>J-L",".XU..tFqq","F@...F@FF","-L...-F-L","X-XXYtFLt"}, // Pearl Arcade
            {"tY-qt-Y-t","FY@Y-qYqt","-G..YL@a.","L...CqYqt","-...S>JqL","FYA..X@TL","YLXM....-","LL@.....-","LY-....qL"}, // Graft Terrace
            {"-VL-FD.L-","-.@tXL@X-","LP.-XqL-F","-..-L-ttF","-..CS>Jtq","q..tLG..q","t@A.....@","tLtFb...-","tqYY.XL--"}, // Sky Apiary
            {"a.XXtttLL","-@tYY-LXq","FqLtL@U..","LXBCXJ...","XT.tS>...","X..XXX@LX","t.@-qtQ..","X-XqFL...","LX--qF..."}, // Windfall Press
            {"tqtLqYtD.","-qqFLXqqL","tX@qCqq@L","N..XLqqbB","...LS>J..","...G..qt.","......t@L","qq@...-Xt","qLq-ttLqq"}, // Lantern Pear
            {"L@qta.Yqt","-G..A..L-","T...CF@tL","....q--qX",".-YqS>Jtt","L-O...@qL","t@....Yq-","-----LL-L","t-qD.Lqtq"}, // Root Market
            {"qD.L-FFLt","ttU..FF-L","FF...LF@t","t@...CFLb","XtqtS>Jt.","R..XYLFtL","...@FF@FF","...Yq-FYF","L--LA..t-"}, // Nectar Exchange
            {"tYa.LtYXL","LYM...@Yt","t@....YYT","YY....YL.","-YtCS>Jq.","BYG..-YLt",".@...tYtt",".Y...X@tL","qYXLLLYFt"}, // Orbit Index
            {"-Lq-Xbq-Y","--P.C.t@t","F@..YLLYF","Yt..--B-L","qt..S>.Vt","tU..LJ..t","L...--@-L","L...Yq---","-t@D.LF--"}, // Indigo Meridian
            {"q-Ft-tt-T","Y@LU..L-.","t-q...@L.","XLX...a.X","qQ..S>JtX","X...XCLXX","q...F-@-Y","qq@LtA..t","LtFXqLLtq"}, // Glass Eclipse
            {"D.-Lq--qL","-q@-FG..q","-qtt-...@","qN..q...Y","L...S>JXq","t...C-FYL","L...b-A..","qL@-.q@-L","qLttqLXtq"}, // Nebula Atlas
            {"q-tqtLtXt","L---O...-","t@q-....T","FU..FL@-.","Y...S>JC.","q...tLttL","tB@XFL@tt","L.----D.L","L.YqYt-a."}, // Sable Refractor
            {"YLq-FtFL-","tF-YqtR..","Lq@tq@...","qBtLCt...","L.D.S>U..","L.LYqJ...","FFLFFF...","Fq@tqFL@b","-qXtYqFt."}, // Zenith Folio
        };
        SkyPlan.Id=District-Skyvault::First;
        const int Flip=Random.RandRange(0,1)?1:-1;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Tile=Lots[SkyPlan.Id][Row][Col];
            const int Lot=Row*9+Col;
            const double Heading=90.*Random.RandRange(0,3);
            const FVector C(2000.*(Col-4),2000.*Flip*(Row-4),0);
            switch(Tile)
            {
            case 'M':case 'N':case 'O':case 'P':case 'Q':case 'R':
            {
                const bool Vertical=Tile=='N'||Tile=='P'||Tile=='R';
                const double X=Tile>='Q'?2000.:3000.,Y=Tile=='O'||Tile=='P'?1000.:2000.;
                SkyHall(C+FVector(Vertical?Y:X,Flip*(Vertical?X:Y),0),Vertical?90.*Flip:0.,X+717.,Y+730.,true);
                break;
            }
            case 'A':case 'a':case 'B':case 'b':
            {
                const bool Vertical=Tile=='B'||Tile=='b';
                const double L=Tile>='a'?1000.:2000.;
                SkyHall(C+FVector(Vertical?0.:L,Vertical?L*Flip:0.,0),Vertical?90.:0.,L+701.,730.,false);
                break;
            }
            case 'G':case 'U':SkyAtrium(C+FVector(2000.,2000.*Flip,0),Tile=='G'?0.:Flip*90.);break;
            case 'J':SkyBeacon(C);break;
            case 'H':case 'D':Overlook(C+FVector(Tile=='H'?2000.:1000.,0,0),0,Lot,Tile=='H');break;
            case 'T':case 'V':Overlook(C+FVector(0,Flip*(Tile=='T'?2000.:1000.),0),90,Lot,Tile=='T');break;
            case '@':Rally(C,Heading);break;
            case 'C':Vault(C,Heading);break;
            case 'L':SideRoom(C,Heading,Lot);break;
            case 'X':case 'Y':Street(C,Tile=='X'?0.:90.,true);break;
            case 'F':Battery(C,Heading);break;
            case 'q':case 't':Frame(C,Heading);SkyCounter({0,0,0},648.,Tile=='q',Lot);break;
            case '-':Frame(C,Heading);Cover(Random.RandRange(0,3));break;
            default:break;
            }
        }
        ObjectiveSites();
    }
