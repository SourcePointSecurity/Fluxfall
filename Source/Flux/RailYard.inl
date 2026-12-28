    Railhead::FPlan RailPlan;

    // A long ticket hall has two clear axial routes through its projecting
    // bays. Closed gallery walls, glazing slots and arch windows vary by plan.
    void RailCourt(FVector C,double Yaw,bool Main)
    {
        Frame(C,Yaw);
        const int Region=RailPlan.Region(), Style=RailPlan.Id%6;
        const double W=Main?3710.:2690.,D=Main?1720.:719.;
        const double H=Main?775.+38.*(Style%3):620.,Bay=Main?2160.:1550.;
        const auto Port=[&](FVector P,double Dir){return Longreach::FPort{C+Facing.RotateVector(P),Dir+Yaw};};
        RailPlan.Halls.Add({C,Yaw});
        Galleria::StationThresholds(Owner,C,Yaw,Main);
        Rects.Add({C,Facing.RotateVector({W,D,0}).GetAbs(),2});
        auto Wall=[&](double X,double Y,double DX,double DY,double A,double B,int Tint)
        {
            Shape({X,Y,(A+B)*.5},{DX,DY,B-A},Tint|Solid);
        };
        Shape({0,0,H+26},{2*W+174.,2*D+174.,52},Panel|Solid);
        Shape({0,0,H+89},{2*W+213.,2*D+226.,74},Hull);
        Shape({0,0,H+125},{2*W+231.,2*D+231.,18},Stripe);
        Shape({0,0,1.52},{2*W,2*D,.43},Steel|Distant);
        Shape({0,0,2.08},{2*W,453,.27},Panel|Distant);
        MapKind=1;
        const double Mouth=241.;
        for(int S:{-1,1})
        {
            Wall(S*(W+32),0,64,2*Mouth,315,H,Hull);
            RailPlan.Doors.Add(Port({S*(W+65),0,0},S>0?0.:180.));
            Shape({S*(W-4),0,381},{21,613,57},Lamp);
            Shape({0,S*218.,2.38},{2*W,12,.23},Inlay);
            Shape({S*Bay,0,2.78},{438,2*D,.2},Deck|Distant);
            for(int T:{-1,1})
            {
                Wall(S*(W+32.),T*(D+64.+Mouth)*.5,64,D+64.-Mouth,0,H,Hull);
                if(Main)RailPlan.Facades.Add(Port({S*(W+65),T*1050.,0},S>0?0.:180.));
                const double Y=T*(D+32);
                Wall(S*Bay,Y,2*Mouth,64,315,H,Hull);
                Shape({S*Bay,Y,424},{772,154,63},Stripe);
                Shape({S*Bay,Y,387},{519,182,20},Beacon);
                Shape({S*Bay+T*218.,0,3.03},{12,2*D,.21},Inlay);
                const double A=Bay+Mouth,B=Bay-Mouth;
                Wall(S*(A+W)*.5,Y,W-A,64,0,H,Deck);
                const double X=S*(B+625.)*.5;
                if((Style+T+S+6)%3==0||(!Main&&S<0))
                    Wall(X,Y,B-625.,64,0,H,Hull);
                else
                {
                    // Waist-high sill and a continuous sightline. Posts are
                    // solid, never a decorative mesh across an open shot.
                    Wall(X,Y,B-625.,64,0,112,Steel);
                    Wall(X,Y,B-625.,64,314,H,Hull);
                    Wall(X,Y,64,64,112,314,Panel);
                    Shape({X,Y,108},{B-625.,94,12},Stripe);
                    Shape({X,Y,322},{B-625.,104,21},Lamp);
                }
            }
            Wall(0,S*(D+32),1250,64,0,H,Hull);
            if(Main&&S<0)
            {
                Shape({0,-D+68,67},{597,144,134},Deck|Solid);
                Shape({0,-D+68,131},{612,149,18},Stripe);
                RailPlan.Story.Add(Port({0,-D+1.,144},90.));
            }
            for(int J=-2;J<=2;++J)
            {
                const double X=J*W*.38, Y=S*D*.54;
                Shape({X,Y,H-29},{109,D*.91,59},Deck);
                Shape({X,Y,H-65},{72,D*.79,18},Enamel);
                Shape({X,Y,H-78},{34,D*.72,11},J%2?Lamp:Beacon);
            }
        }
        if(Main)
        {
            // Different combinations of ticket counters, upright partitions
            // and overhead bays change the preferred path through each hall.
            for(int S:{-1,1})for(int Q=-1;Q<=1;++Q)
            {
                const double X=Q?Q*(Style%2?1191.:3106.):S*544.;
                const double Y=S*(Q==0?832.:1053.);
                const bool Tall=(Style+Q+2*S+5)%3==0;
                const double Z=Tall?288.:104.;
                const double L=Q?721.:532.;
                Shape({X,Y,Z*.5},{L,364,Z},Panel|Solid);
                Shape({X,Y,Z-21},{L+21,383,33},Stripe);
                Shape({X,Y,Z+1},{L+29,391,13},Enamel);
                if(Tall)
                {
                    for(int K=-1;K<=1;++K)
                    {
                        Shape({X+K*L*.31,Y,Z+79},{L*.25,304,168},Deck|Solid);
                        Shape({X+K*L*.31,Y,Z+162},{L*.26,319,23},Beacon);
                    }
                }
                if(Q==0)continue;
                Shape({X,Y,H-146},{768,433,230},Hull);
                Shape({X,Y,H-262},{691,381,18},Lamp);
            }
        }
        MapKind=0;

        // The roofline tells the region from outside the court.
        for(int S:{-1,1})
        for(int K=-2;K<=2;++K)
        {
            const double X=K*W*.38,Y=D*S*.63,Z=H+133.;
            const double Rise=Main?730.+85.*K*S:207.;
            if(Region==0)
            {
                // Shaded grape trellises with overhanging fronds.
                Shape({X,Y,Z+Rise*.34},{103,114,Rise*.69},Bark);
                Shape({X,Y,Z+Rise*.68},{W*.35,D*.54,61},Enamel,FRotator(0,0,S*14.));
                for(int J=-1;J<=1;++J)
                    Shape({X+J*W*.102,Y,Z+Rise*.68+84},{W*.117,D*.59,142},J?Leaf:Frond,FRotator(J*12.,0,S*14.));
            }
            else if(Region==1)
            {
                // Chassis on vertical salvage jacks.
                Shape({X,Y,Z+Rise*.5},{149,161,Rise},Steel);
                Shape({X,Y,Z+Rise},{W*.355,D*.47,274},Hull,FRotator(0,0,S*16.));
                for(int J:{-1,1})Shape({X+J*W*.102,Y+S*D*.244,Z+Rise},{201,201,174},Carbon|Round,FRotator(0,0,90));
            }
            else if(Region==2)
            {
                // Glazed reliquary towers, cap lanterns and bronze collars.
                Shape({X,Y,Z+Rise*.5},{591,591,Rise},Deck|Round);
                Shape({X,Y,Z+Rise},{659,659,96},Stripe|Round);
                Shape({X,Y,Z+Rise+118},{361,361,153},Beacon|Round);
                Shape({X,Y,Z+Rise+235},{476,476,119},Enamel|Round);
            }
            else
            {
                // Linked pairs of sun-tracking blades.
                Shape({X,Y,Z+Rise*.5},{117,127,Rise},Steel);
                const double Tilt=31.+6.*(Style%3);
                Shape({X,Y,Z+Rise},{W*.34,D*.55,72},Hull,FRotator(0,0,Tilt*S));
                Shape({X,Y-S*21.,Z+Rise+49},{W*.32,D*.52,41},Frond,FRotator(0,0,Tilt*S));
                Shape({X,Y-S*40.,Z+Rise+78},{38,D*.54,31},Lamp,FRotator(0,0,Tilt*S));
            }
        }
        if (Owner)
        {
            Accent({0,0,H*.55},FLinearColor(.8f,.51f,.36f));
            if(Main)for(int K:{-1,1})Accent({K*Bay,0,431},FLinearColor(.29f,.78f,.99f));
        }
    }
    void RailGarden(FVector C,double Yaw,bool High)
    {
        Frame(C,Yaw);
        const int Region=RailPlan.Region();
        const double H=High?243.:102.;
        if(Region==2)
        {
            // A recessed pool under an unbroken causeway. Both lips are solid
            // and the visible water is below the coping and behind cover.
            Shape({0,0,53},{1144,782,106},Deck|Solid);
            Shape({0,0,111},{1146,774,7},Leaf);
            for(int S:{-1,1})
            {
                Shape({0,S*381.,131},{1173,38,67},Stripe|Solid);
                Shape({S*566.,0,131},{42,732,67},Stripe|Solid);
                Shape({S*179.,S*53.,116},{391,11,3},Enamel,FRotator(0,S*14.,0));
            }
            if(High)
            {
                Shape({0,0,219},{298,304,236},Steel|Solid);
                Shape({0,0,332},{312,312,42},Enamel);
                Shape({0,0,421},{235,235,131},Beacon|Round);
                Shape({0,0,499},{281,281,47},Deck|Round);
            }
            return;
        }
        if(Region==1)
        {
            // Rusting sleeper cars form alternating low and full-height flanks.
            Shape({0,0,H*.5},{1376,515,H},Hull|Solid);
            Shape({0,0,H-16},{1417,534,56},Stripe);
            Shape({0,0,H+6},{1374,543,33},Panel);
            for(int S:{-1,1})
            {
                for(int I:{-1,1})Shape({S*451.,I*267.,71},{145,145,65},Steel|Round,FRotator(0,0,90));
                if(!High)continue;
                Shape({S*217.,0,276},{44,521,121},Deck|Solid);
                Shape({S*573.,0,276},{44,521,121},Deck|Solid);
                Shape({S*395.,0,348},{477,572,57},Enamel);
            }
            return;
        }
        for(int S:{-1,1})
        {
            const double X=S*273.,Y=S*281.;
            Shape({X,Y,H*.5},{837,356,H},Hull|Solid);
            Shape({X,Y,H-21},{846,367,23},Stripe);
            Shape({X,Y,H+2},{862,379,19},Panel);
            if(!Region)
            {
                for(int J=-2;J<=2;++J)
                {
                    Shape({X+J*151.,Y,H+35},{154,301,61},J%2?Leaf:Frond,FRotator(J*7.,0,S*11.));
                    if(High)Shape({X+J*151.,Y,H+84},{128,199,88},J%2?Frond:Leaf,FRotator(0,0,S*32.));
                }
            }
            else if(High)
            {
                Shape({X,Y,399},{69,76,331},Carbon|Solid);
                Shape({X,Y,584},{646,285,88},Stripe,FRotator(0,0,S*27.));
                Shape({X,Y-17.*S,629},{605,261,36},Frond,FRotator(0,0,S*27.));
                Shape({X,Y,447},{105,97,19},Beacon);
            }
        }
    }
    void RailCompass(FVector C,bool Local)
    {
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-C.Y,-C.X));
        RailPlan.Markers.Add({C+FVector(0,0,126),Yaw});
        Frame(C,0);
        Shape({0,0,63},{790,790,126},Deck|Solid);
        Shape({0,0,122},{796,796,12},Stripe);
        Shape({0,0,281},{244,244,311},Hull|Solid|Round|TicketProxy);
        for(int S:{-1,1})
        {
            Shape({S*366.,S*366.,104},{173,173,208},Hull|Solid);
            Shape({S*366.,S*366.,197},{184,184,18},Beacon);
            if(Local)
            {
                Shape({S*366.,S*366.,478},{67,67,551},Steel|Round);
                Shape({S*366.,S*366.,736},{94,94,99},Lamp|Round);
            }
        }
    }

    void RailViaduct(bool North,int Flip)
    {
        const double Heading=North?90.*Flip:0.;
        const FVector Center=North?FVector(4000,0,0):FVector(0,2000.*Flip,0);
        Frame(Center,Heading);
        RailPlan.Track={Center,Facing.RotateVector({1,0,0}),Heading};
        // Track is a visual span above every playable path. No ghost walls
        // or moving physics bodies cross spawns, jump lines or navigation.
        Shape({0,0,1247},{29900,146,119},Steel);
        Shape({0,0,1197},{29910,169,24},Hull);
        for(int S:{-1,1})
        {
            Shape({0,S*81.,1275},{29920,33,31},Stripe);
            Shape({0,S*66.,1192},{29910,24,19},Beacon);
            Shape({0,S*461.,2.91},{5120,19,.27},Enamel|Distant);
            for(int J=-11;J<=11;++J)
            {
                Shape({J*222.,S*412.,3.14},{116,23,.25},Stripe|Distant,FRotator(0,S*23.,0));
                Shape({J*576.,S*53.,1168},{205,153,58},Deck|Distant);
            }
            // The direct route stays open. A raised shelter at each shoulder
            // creates a break from ranged attacks without trapping pursuers.
            for(int K:{-1,1})
            {
                const double X=2060.*K,Y=723.*S;
                Shape({X,Y,118},{533,272,236},Deck|Solid);
                Shape({X,Y,206},{548,285,55},Stripe);
                Shape({X,Y,482},{146,167,516},Steel|Solid);
                Shape({X,Y,766},{731,513,66},Hull);
                Shape({X,Y-S*201.,727},{588,37,23},Beacon);
            }
            for(int J:{4,7})
            {
                const double X=S*J*1045.;
                Shape({X,0,574},{248,260,1148},Hull|Solid);
                Shape({X,0,1174},{421,494,175},Deck);
                Shape({X,0,286},{274,291,93},Stripe);
                for(int K:{-1,1})
                {
                    Shape({X+K*129.,0,703},{17,59,627},Beacon);
                    Shape({X+K*315.,0,1000},{551,136,97},Deck,FRotator(K*32.,0,0));
                }
            }
            const double X=S*1430.,Y=S*235.;
            RailPlan.Stations.Add({RailPlan.Track.At(X,S*712.),Heading-S*90.});
            Shape({X,S*712.,91},{148,148,182},Deck|Solid|TicketProxy);
            for(int J=0;J<20;++J)
            {
                const double A=J*.314159265;
                Shape({X+192.*FMath::Cos(A),Y+192.*FMath::Sin(A),3.27},{19,52,.31},Beacon|Distant,FRotator(0,J*18.,0));
            }
            for(int K:{-1,1})for(int J=0;J<3;++J)
                Shape({X-S*(448.+J*134.),Y+K*76.,3.48},{42,192,.34},Enamel,FRotator(0,S*K*38.,0));
        }
        // The drainage channel and its glazed inspection plates are
        // flush, outside the collision pass. Each regional motif uses a
        // separate deterministic sequence so combat and drops never see it.
        const int DistrictStyle=RailPlan.Region();
        for(int Lane:{-1,1})
        {
            const double Line=Lane*56.;
            Shape({0,Line,1.10},{4904.,36.,.12},Carbon|Distant);
            Shape({0,Line+18.*Lane,1.25},{4918.,2.6,.12},Enamel|Distant);
            for(int J=-10;J<=10;++J)
            {
                const double X=J*234.;
                const int Key=(J+10+RailPlan.Id)%5;
                Shape({X,Line,1.43},{186,23,.14},Steel|Distant);
                for(int Notch=-3;Notch<=3;++Notch)
                    Shape({X+Notch*24.,Line,1.57},{7.,19.,.10},Panel|Distant,FRotator(0,15.*Lane,0));
                if(Key==0)Shape({X+108.,Line,1.48},{18.,13.,.12},Inlay|Distant);
            }
            for(int J=-6;J<=6;++J)
            {
                const double X=J*342.;
                if(FMath::Abs(X-Lane*1430.)<394.||(Lane*J==2||Lane*J==3))continue;
                const double Y=Lane*262.;
                if(DistrictStyle==0)
                {
                    // Ceramic fronds, set into the humid garden cobbles.
                    Shape({X,Y,1.08},{204.,7.,.15},Inlay|Distant);
                    for(int J2=-2;J2<=2;++J2)for(int Branch:{-1,1})
                        Shape({X+J2*36.,Y+Branch*17.,1.39},{39.,11.,.18},Leaf|Distant,FRotator(0,Branch*36.,0));
                }
                else if(DistrictStyle==1)
                {
                    // Salt deposition, brass hinge and twin riveted covers.
                    Shape({X,Y,1.17},{208.,71.,.31},Enamel|Distant);
                    Shape({X,Y,1.43},{205.,64.,.13},Hull|Distant);
                    for(int K:{-1,1})
                    {
                        Shape({X+K*52.,Y,1.63},{92.,59.,.12},Steel|Distant);
                        for(int S:{-1,1})Shape({X+K*91.,Y+S*22.,1.75},{6.,6.,.09},Inlay|Round|Distant);
                    }
                }
                else if(DistrictStyle==2)
                {
                    // Staggered enamel tabs match the archive spines above.
                    for(int K=-3;K<=3;++K)
                    {
                        const int Code=(K+3+J+6+RailPlan.Id)%4;
                        Shape({X+K*24.,Y,1.22},{12.,27.+Code*14.,.26},Code==0?Stripe|Distant:Leaf|Distant);
                        Shape({X+K*24.,Y+Lane*51.,1.32},{16.,4.,.24},Enamel|Distant);
                    }
                }
                else
                {
                    for(int K=0;K<8;++K)
                    {
                        const double A=K*.785398163;
                        Shape({X+FMath::Cos(A)*48.,Y+FMath::Sin(A)*48.,1.22},{5.,36.,.17},Inlay|Distant,FRotator(0,K*45.,0));
                    }
                    Shape({X,Y,1.38},{145.,6.,.17},Enamel|Distant,FRotator(0,Lane*17.,0));
                    Shape({X,Y,1.61},{28.,28.,.17},Carbon|Round|Distant);
                    Shape({X,Y,1.77},{19.,19.,.13},Frond|Round|Distant);
                }
            }
        }
    }
    void RailSidings(int Side)
    {
        // Turntable shelters sit beyond the physical wall. The service
        // halls leave a 16 m by 8 m throat for the entire turning envelope.
        const int Region=RailPlan.Region();
        if(Side==0)for(int S:{-1,1})
        {
            Frame(RailPlan.Track.At(S*13150.,0),RailPlan.Track.Yaw+(S<0?180.:0.));
            Shape({0,0,872},{4870,1962,422},Deck|Distant);
            Shape({0,0,1971},{4930,2011,198},Hull|Distant);
            Shape({2370,0,1486},{120,1970,813},Panel|Distant);
            for(int K:{-1,1})
            {
                Shape({0,K*890.,1471},{4821,171,812},Carbon|Distant);
                Shape({-2418,K*876.,1461},{97,183,917},Stripe|Distant);
                for(int L=0;L<5;++L)
                {
                    const double X=-2219.+L*1016.;
                    Shape({X,K*812.,1471},{49,66,747},Lamp|Distant);
                    Shape({X,K*991.,1512},{216,123,930},Steel|Distant);
                }
            }
            Shape({-2451,0,1941},{50,1611,74},Beacon|Distant);
            Shape({-2451,0,1960},{69,843,31},Panel|Distant);
        }
        Frame(FVector::ZeroVector,90.*Side);
        for(int I=-5;I<=5;++I)
        {
            const double Y=I*1992.;
            const double H=1130.+244.*((I*I+Side*7+RailPlan.Id*3+I*5+83)%8);
            // All outlying silhouettes begin beyond the car's maximum X.
            if(Region==0)
            {
                for(int J=0;J<4;++J)
                {
                    const double X=16910.+1480.*J,Z=H*.24+396.*J;
                    Shape({X,Y,Z*.5},{1560,1995,Z},Hull|Distant);
                    Shape({X,Y,Z+22},{1565,2004,76},Stripe|Distant);
                    Shape({X-388.,Y,Z+118},{599,1907,189},J%2?Frond|Distant:Leaf|Distant);
                    Shape({X+297.,Y,Z+173},{533,1972,290},J%2?Leaf|Distant:Frond|Distant);
                }
            }
            else if(Region==1)
            {
                for(int J=0;J<3;++J)
                {
                    const double X=16680.+1176.*J,D=H+J*413.;
                    Shape({X,Y,D*.39},{520,611,D*.81},J?Carbon|Distant:Hull|Distant,FRotator(0,0,J*8.-11.));
                    Shape({X,Y,D*.73},{735,1041,394},J?Steel|Distant:Stripe|Distant,FRotator(0,0,J*8.-11.));
                }
                if(I%2)
                {
                    Shape({17600,Y,H*.58},{210,193,H*1.18},Carbon|Distant);
                    Shape({17600,Y,H*1.09},{420,2671,194},Stripe|Distant,FRotator(0,0,17));
                    Shape({17590,Y-1042,H*.99},{59,81,1017},Steel|Distant);
                    Shape({17590,Y-1042,H*.99-492.},{157,193,162},Lamp|Distant);
                }
            }
            else if(Region==2)
            {
                Shape({16821,Y,H*.49},{1722,1722,H},Deck|Round|Distant);
                for(double Level:{.37,.58,.88,.99})
                    Shape({16821,Y,H*Level},{1830,1830,113},Stripe|Round|Distant);
                Shape({16821,Y,H+256},{1089,1089,439},Hull|Round|Distant);
                Shape({16821,Y,H+443},{1132,1132,51},Beacon|Round|Distant);
                for(int K=0;K<3;++K)
                    Shape({16821,Y,H+545.+K*132.},{992.-198.*K,992.-198.*K,163},Enamel|Round|Distant);
                for(int K:{-1,1})
                    Shape({16071,Y+K*317.,H*.60},{84,172,H*.368},Lamp|Distant);
            }
            else
            {
                const double Tilt=I%2?-37.:26.;
                Shape({17641,Y,H*.49},{416,453,H},Hull|Distant);
                Shape({17641,Y,H},{887,883,652},Steel|Round|Distant);
                for(int J=-2;J<=2;++J)
                {
                    const double Roll=Tilt+J*9.;
                    Shape({17641,Y+J*341.,H+480.-J*Tilt*6.+J*J*34.},
                        {1555,469,141},Stripe|Distant,FRotator(0,0,Roll));
                }
                Shape({17641,Y,H+1043},{65,75,1235},Panel|Distant);
                Shape({17641,Y,H+1673},{141,141,97},Beacon|Distant);
            }
        }
    }

    // Small localized cues below the 3.6 m deck. These reinforce the slope
    // direction and leave all parapet silhouettes and collision intact.
    void RailBanks()
    {
        const int R=RailPlan.Region();
        for(const auto& Span:Spans)
        {
            Frame(Span.Center,Span.Vertical?90.:0.);
            const double L=Span.HalfDeck();
            for(int S:{-1,1})
            {
                if(R==2)
                {
                    Shape({0,S*713.,1.22},{L*2.+1600,177,.41},Leaf|Distant);
                    for(int K=-5;K<=5;++K)
                        Shape({K*(L+675.)*.2,S*(697.+(K%2)*43.),1.84},{L*.14,11,.22},K%3?Frond|Distant:Inlay|Distant);
                }
                if(R==1)
                {
                    Shape({0,S*614.,214},{2*L,39,139},Panel|Distant);
                    for(int K=-3;K<=3;++K)
                        Shape({K*L*.283,S*607.,216},{181,181,57},Carbon|Round|Distant,FRotator(0,0,90));
                }
                if(R==0||R==3)
                {
                    Shape({0,S*608.,201},{L*2.,23,54},R?Stripe:Enamel);
                    for(int K=-3;K<=3;++K)
                    {
                        const double X=K*L*.28;
                        Shape({X,S*594.,216},{L*.21,42,138},R?Frond:Leaf,FRotator(0,0,7.*S));
                        Shape({X,S*616.,153},{L*.24,39,18},R?Beacon:Hull);
                    }
                }
            }
        }
    }
    void RailLayout()
    {
        // M/N courts (4x2), A/B annexes (3x1), H/V long ridges,
        // D/R short ridges, J/K guideposts, @ relay and C vault.
        static constexpr const char* Tracks[Railhead::Total][9]={
            {"VLFttT|L@",".@N.D..Y-",".C..F-.RL","tL..-J..C","-t..S>.C-","CL-X-T.BL","t-L-tt..@","--H..-..Y","KL@CTL.t-"}, // Tea Stair
            {"Kt@T-Ttt-","T-tA..tRL","CLH..L-.@","LH..JtT-F","XXCLS>tT-","=........","Y@M...-Lt","TY....LD.","-LLLYX@LL"}, // Papyrus Lock
            {"N.L---|Y-","..t@-@.TT","..TV--.V-","..L.-J..L","XYF.S>..C","LLYLR-.LL","-tT@.L.@Y","-tD.-L.XK","tA..C-.t-"}, // Canopy Silo
            {"KLC@-@V-R","TYM....L.","tL.....Lt","ttTYTtLXT","LD.-S>t--","=........","LLH..JBCL","YCLttt.@F","---@-L.--"}, // Pearled Weir
            {"LtN.A..tV","R@..YFD..",".t..-@Lt.","CL..JTYtt","XCT-S>-Y-","=........","LH..Lt-T-","Y@tXCLCLt","KYLt-C-@-"}, // Glass Orchard
            {"---L--|-K","M...tt.@B","....tX.L.","Rt@H...t.",".ttJS>.LL","YYCH...L@","TTYLtL.R-","ttT@Ft..T","----C-.-L"}, // Clover Exchange
            {"-LLCH..C-","YN.RCLLV-","T...Xt@.L","@..YJLX.t","-..-S>tC-","=........","LLA..Y-TL","---tt-D.t","-C@t-@TKT"}, // Sunken Bogies
            {"C@A..@|L-","tYLTFL.CV","ttH..X.X.","RtLLTY.-.",".D.tS>.t-","X-LJtL.LF","LTM....TY","F@.....-T","tLtX-C.@K"}, // Magnet Reef
            {"-LL@--LLK","CLtV-XVF@","-CL.-T.C-","LD..-J.Tt","-tt-S>tt-","=........","-M...-A..","L....-@T-","-t@-D.LY-"}, // Brake Kilns
            {"LN.Y-t|VL","F..CLt..T","@..D.@..t","T..LCJ.tt","----S>.CT","LLTVRt.Ct","ttL..F.BL","X@t.TY..@","T--L--..K"}, // Last Coupling
            {"-L-t-CLtL","@BD.H..N.","-.-Y-t-..","R.LT-J@..",".LC-S>-..","=........","@L-t-LXYt","tTH..@tTY","KY-C-tTL-"}, // Crane Hollow
            {"LLCT--|K-","-M...@.L-","-....L.RL","-@Lttt..-","H..LS>.TR","-LJCLt.C.","-XYH...t-","tY@LX@.tT","---A...-L"}, // Oxide Fan
            {"-TLH..|BL","tXTLtt..-","@V-CD...L","L.tXC-.@t","-.N.S>.Y-","tT..XJ.RL","tL..Ft..L","LC..Y-.@K","@Ltt-t.t-"}, // Index Sound
            {"-FM...tL-","L-....LtT","@T-H..-L@","YtH..tL-L","-ttCS>tXX","=........","CA..JTLRt","XL@-ttT.t","-KCLD.t@L"}, // Lantern Pens
            {"-tLL-t|C-","Lt@--T.XK","A..--@.VL","TYtH....L","D.L-S>..-","LXC-RJ.T@","-tX-.-.LC","-CM....t-","t@.....tL"}, // Tidal Scriptorium
            {"tC---LL-@","K@LD.tTYF","BXVLTtVTY",".t.LJt.XT",".-.-S>.--","=........","LD.FM...L","@tTY....@","-L-L---C-"}, // Seal Vault
            {"-YKt-CLt-","@LN.CH..t","RL..-C@tL",".t..-CJLR","Tt..S>-X.","=........","@t-tA..t-","CH..TTLFt","LL-t-@-L-"}, // Inkwell Dock
            {"-H..-@|N.","-ttYLL...","@tLD.F...","-CttTJ...","-XttS>.C-","LH..RT.Y-","KLCL.@.T-","@tA..t.tY","--LTtL.L-"}, // Librarian's Cut
            {"@tH..YF@V","TLR-LTt-.","XL.tA..-.","D.CXJ-CLY","-tt-S>LL-","=........","T@-M...tK","Y--....Lt","-CTL-LLC@"}, // Parallax Reach
            {"CLLL-t|Tt","F-H..L.tt","TF@XCL.@L","TLH..J.-B","-TCFS>.L.","R-@YFT.R.",".t-YLL..C","LM...@.-X","L....T.K-"}, // Umbra Flight
            {"-YKN.-Vt-","R@L..-.L-",".tT..-.Vt","-Ct..J@.-","TttLS>F.-","=........","YCA..-TYL","tLC-D.T@-","L@XLX-tL-"}, // Eventide Mirror
            {"-L@--V|--","LtttT..LL","M...t..@t","....tt.YY","-L-CS>.--","FH..RJ.@C","K@LT.L.Bt","TYD.LC..t","X-T--L..-"}, // Gold Horizon
            {"-C@tLt|YL","tN.D.t.YY","L..C-L.@K","V..X-J.Vt","...tS>..-",".TYFRX..t","-t@Y.X.L-","tTCA...LC","LL-t-t.T@"}, // Zenith Laboratory
            {"LLC@T-K-L","YRFM...t@","-.Y....LV","-tTYJtXC.","tttLS>tX.","=........","-BH..LY@-","L.LtXtD.-","-.@--LC-T"}, // Quiet Aperture
        };
        RailPlan.Id=District-Railhead::First;
        const int Flip=Random.RandRange(0,1)?1:-1;
        RailViaduct(Tracks[RailPlan.Id][0][6]=='|',Flip);
        bool Bank=false;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col)
        {
            const char Tile=Tracks[RailPlan.Id][Row][Col];
            const int Lot=9*Row+Col;
            const double Heading=90.*Random.RandRange(0,3);
            const FVector C(2000.*(Col-4),2000.*Flip*(Row-4),0);
            switch(Tile)
            {
            case 'M': RailCourt(C+FVector(3000,1000.*Flip,0),Flip>0?0.:180.,true);break;
            case 'N': RailCourt(C+FVector(1000,3000.*Flip,0),Flip*90.,true);break;
            case 'A': RailCourt(C+FVector(2000,0,0),0,false);break;
            case 'B': RailCourt(C+FVector(0,2000.*Flip,0),90,false);break;
            case 'H':case 'D':
                Overlook(C+FVector(Tile=='H'?2000.:1000.,0,0),0,Lot,Tile=='H');break;
            case 'V':case 'R':
                Overlook(C+FVector(0,(Tile=='V'?2000.:1000.)*Flip,0),90,Lot,Tile=='V');break;
            case 'J':case 'K':RailCompass(C,Tile=='J');break;
            case '@':Rally(C,Heading);break;
            case 'C':if(!Bank){Vault(C,Heading);Bank=true;break;}
                Frame(C,Heading);Cover(Random.RandRange(0,3));break;
            case 'L':SideRoom(C,Heading,Lot);break;
            case 'X':case 'Y':Street(C,Tile=='X'?0.:90.,true);break;
            case 'T':case 't':RailGarden(C,Heading,Tile=='T');break;
            case 'F':Battery(C,Heading);break;
            case '-':Frame(C,Heading);Cover(2);break;
            default:break;
            }
        }
        RailBanks();
        ObjectiveSites();
    }
