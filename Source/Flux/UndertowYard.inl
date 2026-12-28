    Undertow::FPlan Basin;

    // Three legible channels. Only the two outer valve stands obstruct
    // movement. The entire marked rectangle stays open in either direction.
    void PressureRun(FVector C,double Yaw,double Half)
    {
        Frame(C,Yaw);
        Basin.Runs.Add({C,Facing.RotateVector({1,0,0}),Half});
        Shape({0,0,1.96},{Half*2.,360,.18},Carbon|Distant);
        Shape({0,0,2.12},{Half*2.-8.,305,.12},Steel|Distant);
        for(int S:{-1,1})
        {
            Shape({0,S*156.,2.29},{Half*2.-12.,6,.12},Enamel|Distant);
            Shape({0,S*169.,2.31},{Half*2.-12.,8,.14},Stripe|Distant);
            const double X=-Half+78.;
            Shape({X,S*(Half>1200.?323.:490.),63},{102,102,126},Steel|Solid|TicketProxy);
            Shape({X,S*(Half>1200.?323.:490.),4},{130,130,8},Carbon);
            Shape({X,S*(Half>1200.?323.:490.),9},{102,102,3},Hull);
            for(int I=0;I<3;++I)
                Shape({Half-87.-34.*I,S*125.,2.44},{15,46,.14},Enamel|Detail);
        }
        const int N=Half>1200.?15:6;
        for(int I=0;I<N;++I)
        {
            const double X=Half*(2.*(I+.5)/N-1.);
            for(int S:{-1,1})
            {
                Shape({X,S*75.,2.38},{208,4,.10},Panel|Distant,FRotator(0,S*12,0));
                Shape({X+29.,S*53.,2.61},{34,113,.14},Hull|Distant,FRotator(0,26*S,0));
                Shape({X+29.,S*53.,2.81},{16,105,.12},Enamel|Distant,FRotator(0,26*S,0));
            }
        }
    }

    // The plinth carries a load-bearing core shared by the four kinetic objects.
    void Stand(FVector Center,double Yaw,int Side)
    {
        Frame(Center,Yaw);
        const double Y=Side*893.;
        Shape({0,Y,64},{674,674,128},Carbon|Round|Solid);
        Shape({0,Y,124},{680,680,22},Hull|Round);
        Shape({0,Y,76},{683,683,13},Beacon|Round);
        Shape({0,Y,136},{589,589,9},Steel|Round);
        Shape({0,Y,245},{226,226,210},Steel|Solid|Round|TicketProxy);
        for(int I=0;I<18;++I)
        {
            const double A=I*20.;
            const FVector D=FRotator(0,A,0).RotateVector({1,0,0});
            Shape(D*335.+FVector(0,Y,46.),{15,46,26},Inlay|Detail,FRotator(0,A,0));
            Shape(D*305.+FVector(0,Y,136.),{25,9,4},Enamel|Detail,FRotator(0,A,0));
        }
        Basin.Stand=Center+Facing.RotateVector({0,Y,140.5});
        Basin.Yaw=Yaw-Side*90.;
        if (Owner)
        {
            const FLinearColor Lamps[]={{.13f,.77f,1.f},{1.f,.72f,.25f},{.21f,.91f,.61f},{1.f,.34f,.082f}};
            Accent({0,Y*.43,452},Lamps[Basin.Theme()]);
            Accent({0,Y*1.54,668},FLinearColor(.72f,.74f,.89f));
        }
    }

    // Lateral machinery changes combat angles without moving a door, the
    // accessible spine, the far circulation gallery or the cache sockets.
    void Cells(int Type,int Mode,double H,bool Main)
    {
        for(int S:{-1,1})
        for(int K:{-1,1})
        {
            const double X=1040.*S,Y=785.*K;
            const bool Low=(Mode?K==S:K!=S)!=Main;
            const double Height=Low?113.:214.+Random.RandRange(0,5)*29.;
            if(Type==0)
            {
                // Pressure manifolds and viewing instruments.
                const double L=Low?556.:386.;
                Shape({X,Y,Height*.5},{L,331,Height},Steel|Solid);
                Shape({X,Y,Height-24},{L+7,343,37},Hull);
                for(int B:{-1,1})
                {
                    Shape({X+B*L*.27,Y,Height+9},{L*.37,132,32},Carbon|Round);
                    Shape({X+B*L*.27,Y-K*166.,Height*.51},{79,79,19},Carbon|Round,FRotator(0,0,90));
                    Shape({X+B*L*.27,Y-K*176.,Height*.51},{58,58,6},Lumen|Round|Detail,FRotator(0,0,90));
                }
                if(!Low)
                {
                    Shape({X,Y,(Height+H)*.5},{163,163,H-Height},Inlay|Round|Solid);
                    for(int J=0;J<4;++J)
                        Shape({X,Y,H-123.-J*77.},{212,212,31},J%2?Lamp:Carbon,FRotator(0,9,0));
                }
            }
            else if(Type==1)
            {
                // Broken rank of pipe organs. A narrow shooting gap remains
                // above each low keyboard and between the taller resonators.
                const double HH=Low?111.:441.;
                Shape({X,Y,HH*.5},{376,530,HH},Hull|Solid);
                Shape({X,Y,HH-27.},{387,545,28},Inlay);
                for(int J=-2;J<=2;++J)
                {
                    const double Tone=HH*(.61+.068*(J+2));
                    Shape({X-S*185.,Y+J*93.,Tone*.5},{67,67,Tone},J%2?Enamel:Stripe|Round);
                    Shape({X-S*185.,Y+J*93.,Tone},{70,70,14},Lumen|Round);
                }
                if(!Low)Shape({X,Y,H-160.},{80,386,310},Panel|Distant,FRotator(0,S*15,0));
            }
            else if(Type==2)
            {
                // Wet beds, coral caps and long pearl strands above the canopy.
                const double Size=Low?451.:524.;
                Shape({X,Y,48},{Size,Size,96},Deck|Solid|Round);
                Shape({X,Y,97},{Size+10,Size+10,26},Inlay|Round);
                Shape({X,Y,106},{Size-41,Size-41,17},Leaf|Round);
                for(int J=0;J<5;++J)
                {
                    const FRotator Rot(0,72.*J,0);
                    const FVector P=FVector(X,Y,120)+Rot.RotateVector({153,0,0});
                    Shape(P,{124,35,12},Frond|Detail,FRotator(14,Rot.Yaw,0));
                    Shape(P+FVector(0,0,14),{22,22,26},Lumen|Round|Detail);
                }
                if(!Low)
                {
                    Shape({X,Y,319},{122,122,433},Bark|Round|Solid);
                    Shape({X,Y,506},{522,522,72},Frond|Round);
                    Shape({X,Y,472},{448,448,18},Beacon|Round);
                    Shape({X,Y,560},{367,367,52},Leaf|Round);
                    for(int J=-2;J<=2;++J)
                    {
                        const double Strand=83.+34.*((J+3)%3);
                        Shape({X+J*76.,Y-K*140.,466.-Strand*.5},{8,8,Strand},Inlay|Detail);
                        Shape({X+J*76.,Y-K*140.,466.-Strand},{19,19,29},Lumen|Detail);
                    }
                }
            }
            else
            {
                // Breakers with a staggered hot bore and flywheels.
                const double Core=Low?113.:310.;
                Shape({X,Y,Core*.5},{510,316,Core},Carbon|Solid);
                Shape({X,Y,Core},{521,324,22},Steel);
                for(int J=-1;J<=1;++J)
                {
                    Shape({X+J*137.,Y-K*164.,Core*.5},{112,19,Core*.72},Hull);
                    for(int B:{-1,1})
                        Shape({X+J*137.+B*23.,Y-K*175.,Core*.5},{19,5,Core*.49},Beacon|Detail);
                }
                if(!Low)
                {
                    Shape({X,Y,428},{333,333,255},Deck|Round|Solid);
                    Shape({X,Y,551},{353,353,50},Stripe|Round);
                    Shape({X,Y,582},{330,330,16},Lumen|Round);
                    Shape({X,Y,H-68},{492,492,126},Steel|Round);
                }
            }
            // Numbered bays share a second-height workbench and an upper rail.
            const double Lateral=K*(Main?990.:796.);
            const double Edge=2330.*S,Tall=Main?95.:174.;
            Shape({Edge,Lateral,Tall*.5},{406,541,Tall},Panel|Solid);
            Shape({Edge,Lateral,Tall},{423,551,19},Inlay);
            for(int I=-1;I<=1;++I)
            {
                Shape({Edge-175*S,Lateral+I*146.,Tall+14.},{81,105,16},Steel|Detail);
                Shape({Edge-175*S,Lateral+I*146.,Tall+23.},{47,61,4},Lumen|Detail);
            }
        }
    }

    // Keep the decorative vertical ribs and glazing behind a continuous
    // shell. Roof overhangs every edge. All cutouts below are functional.
    void TideHall(FVector Center,double Yaw,bool Main)
    {
        Frame(Center,Yaw);
        const int T=Basin.Theme();
        const int Variant=Basin.Id%2;
        const int Face=T==1?Enamel:T==2?Panel:Hull;
        const double H=(Main?1036.:768.)+T*43.;
        GalleryBlocks.Add(Galleria::EShell::Tide,Galleria::Region(District),Center,Yaw,H);
        Rects.Add({Center,Facing.RotateVector({2780,1780,0}).GetAbs(),2});
        MapKind=1;
        Shape({0,0,H+28},{5650,3650,56},Steel|Solid);
        Shape({0,0,1.13},{5480,3500,.32},Panel|Distant);
        Shape({0,0,1.42},{5466,1042,.19},Deck|Distant);
        for(int S:{-1,1})
        {
            // End gates open 5.0 m wide. The portal mesh projects outward.
            Shape({2750.*S,0,(H+331.)*.5},{60,500,H-331.},Face|Solid);
            Shape({S*2787.,0,365},{23,711,63},Carbon);
            Shape({S*2804.,0,367},{12,684,21},Lumen);
            Shape({S*2705.,0,408},{36,621,53},Inlay);
            Shape({S*2684.,0,408},{12,596,15},Beacon);
            if(Main)Basin.Doors.Add({Center+Facing.RotateVector({2779.5*S,0,0}),Yaw+(S>0?0.:180.)});
            // Long walls have a low sill, a real firing slot and two full exits each.
            Shape({0,S*1750.,55},{800,60,110},Steel|Solid);
            Shape({0,S*1750.,(H+274.)*.5},{800,60,H-274.},Face|Solid);
            Shape({0,S*1749.,106},{818,86,15},Inlay);
            Shape({0,S*1749.,280},{818,86,15},Inlay);
            Shape({0,S*1702.,288},{784,12,12},Lumen|Detail);
            // A long lamp marks the firing bay opened by full pressure.
            // The shorter lamp marks its inverse. Both bays have a
            // permanent sill and lintel.
            const bool Pressure=S==(Variant?-1:1);
            const int Motion=Pressure?BlindA:BlindB;
            Shape({0,S*1750.,192},{819,25,178},Steel|Distant|Motion);
            for(int J=-3;J<=3;++J)
            {
                Shape({J*110.,S*1750.,191},{49,35,124},Stripe|Distant|Motion,FRotator(J>0?-18:18,0,0));
                Shape({J*110.,S*1750.,123},{67,43,11},Lamp|Distant|Motion);
            }
            for(int D:{-1,1})
            {
                Shape({0,S*1750.+D*36.,337},{801,20,70},Carbon);
                Shape({0,S*1750.+D*49.,337},{Pressure?694.:438.,11,21},Pressure?Beacon:Lamp);
            }
            Shape({0,S*1501.,1.67},{4706,175,.18},Deck|Distant);
            Shape({0,S*1598.,1.89},{4611,11,.12},Stripe|Distant);
            for(int K:{-1,1})
            {
                Shape({S*2750.,K*1015.,H*.5},{60,1530,H},Face|Solid);
                Shape({K*925.,S*1750.,H*.5},{1050,60,H},Face|Solid);
                Shape({K*2336.,S*1750.,H*.5},{772,60,H},Face|Solid);
                Shape({K*1700.,S*1750.,(H+316.)*.5},{500,60,H-316.},Face|Solid);
                Shape({K*1700.,S*1745.,337},{534,104,41},Inlay);
                Shape({K*1700.,S*1745.,324},{424,119,11},Lumen);
                for(int J:{-1,1})
                {
                    Shape({K*1700.+J*272.,S*1749.,162},{51,93,324},Steel);
                    Shape({K*1700.+J*272.,S*1697.,163},{17,12,289},Beacon|Detail);
                    Shape({K*1700.+J*272.,S*1802.,208},{19,16,168},Stripe);
                }
                Shape({K*1700.,S*1809.,430},{673,71,97},Carbon);
                for(int J=0;J<2+(K>0);++J)
                    Shape({K*1700.-81+J*77.,S*1848.,428},{43,9,54},Beacon);
                Shape({S*2731.,K*591.,H*.5},{106,128,H},Steel);
                Shape({S*2669.,K*591.,H*.5},{21,32,H*.87},Stripe);
                Shape({S*2636.,K*1588.,H*.5},{141,155,H},Steel|Solid);
                Shape({S*2636.,K*1505.,H*.62},{58,15,156},Lumen);
                Shape({S*2790.,K*1449.,H*.5},{57,169,H},Deck);
                Shape({S*2829.,K*1449.,H*.45},{26,32,H*.72},Inlay);
                Shape({S*2829.,K*1449.,H*.84},{26,46,73},Beacon);
                // Waterline courses cover the contiguous outer seam.
                Shape({S*2778.,K*1011.,86},{38,1516,172},Carbon);
                Shape({S*2799.,K*1011.,162},{19,1516,16},Stripe);
                Shape({K*925.,S*1783.,76},{1038,22,152},Steel);
                Shape({K*2305.,S*1783.,76},{700,22,152},Steel);
                Shape({K*921.,S*1708.,392},{996,27,97},Inlay);
                Shape({K*921.,S*1692.,392},{847,12,36},Hull);
                Shape({K*2248.,S*1709.,H*.51},{192,28,H*.80},Deck);
                Shape({K*2248.,S*1681.,H*.66},{141,33,104},Stripe);
            }
        }
        MapKind=0;
        Cells(T,Variant,H,Main);
        if(Main)Stand(Center,Yaw,Variant?-1:1);
        Frame(Center,Yaw);
        // A raised ceiling, paired transfer bridges and corbels delineate
        // the long central route. No decorative member hangs into a doorway.
        for(int J=-3;J<=3;++J)
        {
            const double X=J*822.;
            Shape({X,0,H-74},{111,3450,147},Carbon|Distant);
            Shape({X,0,H-157},{147,3415,29},Inlay|Distant);
            for(int K:{-1,1})
            {
                Shape({X,K*1450.,H-258},{97,464,75},Steel,FRotator(0,0,-K*42));
                Shape({X,K*623.,H-177},{72,725,13},J%2?Lamp:Beacon);
                Shape({X,K*1699.,H*.77},{148,74,H*.46},Panel|Distant);
                Shape({X,K*1653.,H*.75},{79,20,H*.31},Inlay);
                if(J%2)
                {
                    Shape({X+124,K*971.,H-208},{12,12,391},Steel);
                    Shape({X+124,K*971.,H-408},{126,248,48},Hull);
                    Shape({X+124,K*971.,H-440},{86,182,21},Lamp);
                }
            }
        }
        for(int K:{-1,1})
        {
            Shape({0,K*372.,H-214},{5430,80,109},Steel);
            Shape({0,K*372.,H-275},{5412,42,15},Beacon);
            Shape({0,K*1032.,H-35},{5429,394,46},Panel);
            Shape({0,K*1753.,H+49},{5643,155,102},Hull);
            Shape({0,K*1837.,H+61},{5643,19,22},Stripe);
            Shape({K*2793.,0,H+46},{151,3409,119},Hull);
            Shape({K*2873.,0,H+41},{16,2071,47},Lumen);
            if (Owner)
            {
                Accent({K*1494.,193.,H*.46},K>0?FLinearColor(.42f,.78f,1.f):FLinearColor(1.f,.69f,.43f));
            }
        }
        if(!Main)
        {
            // An equipment cross-gallery forms a low, protected shortcut.
            for(int S:{-1,1})
            {
                Shape({0,S*929.,62},{783,382,124},Steel|Solid);
                Shape({0,S*929.,116},{802,393,43},Hull);
                for(int I=-1;I<=1;++I)
                {
                    Shape({I*246.,S*929.,146},{199,180,34},Inlay);
                    Shape({I*246.,S*818.,169},{139,31,112},Deck,FRotator(-18*S,0,0));
                    Shape({I*246.,S*798.,169},{112,14,78},Lumen|Detail);
                }
            }
        }
        Skyline(Center,Yaw,H+49.,Main);
        PressureRun(Center,Yaw,2380.);
    }
    // Rooftops act as navigation silhouettes. The same family appears in
    // abbreviated form over the far hall and on the smaller street pylons.
    void Skyline(FVector Center,double Yaw,double Z,bool Main)
    {
        Frame(Center+FVector(0,0,Z),Yaw);
        const int T=Basin.Theme();
        const double Gain=Main?1.:.67;
        for(int S:{-1,1})
        {
            const double X=S*(Main?1850.:1486.);
            Shape({X,0,71},{1310,1756,142},Deck|Distant);
            Shape({X,0,146},{1230,1700,51},Inlay|Distant);
            if(T==0)
            {
                // Sunken bathyspheres. Ribs sit outside the stepped dome.
                for(int J=0;J<6;++J)
                {
                    const double D=1160.-J*J*29.;
                    Shape({X,0,175.+J*123.*Gain},{D,D,142.*Gain},J==1?Beacon|Round|Distant:Hull|Round|Distant);
                }
                Shape({X,0,227.+640.*Gain},{381,381,118},Steel|Round|Distant);
                Shape({X,0,252.+820.*Gain},{44,44,368.*Gain},Enamel|Distant);
                Shape({X,0,261.+999.*Gain},{66,66,38},Lamp|Distant);
                for(int J=0;J<8;++J)
                {
                    const FRotator R(0,J*45.,0);
                    const FVector D=R.RotateVector({1,0,0});
                    Shape(FVector(X,0,149.+256*Gain)+D*504.,{113,83,620.*Gain},Steel|Distant,FRotator(19,R.Yaw,0));
                    Shape(FVector(X,0,159.+250*Gain)+D*578.,{25,31,459.*Gain},Stripe|Distant,FRotator(19,R.Yaw,0));
                }
            }
            else if(T==1)
            {
                // Bronze fork and graded salt pipes.
                for(int K=-3;K<=3;++K)
                {
                    const double HH=Gain*(522.+K*K*118.);
                    Shape({X,K*203.,145.+HH*.5},{168,108,HH},Enamel|Distant);
                    Shape({X+85*S,K*203.,139.+HH*.5},{31,41,HH*.8},Stripe|Distant);
                    Shape({X,K*203.,155.+HH},{161,129,44},Beacon|Distant);
                    Shape({X,K*203.,209.+HH},{147,119,68},Inlay|Distant);
                }
                Shape({X,0,191.+Gain*987.},{98,1389,78},Hull|Distant);
                Shape({X,0,296.+Gain*991.},{427,427,135},Lamp|Round|Distant,FRotator(90,0,0));
                Shape({X,0,296.+Gain*991.},{302,302,176},Panel|Round|Distant,FRotator(90,0,0));
            }
            else if(T==2)
            {
                for(int K=-1;K<=1;++K)
                {
                    const double HH=Gain*(K==0?1294.:K==S?864.:611.);
                    const double U=X-K*217.;
                    Shape({U,K*617.,HH*.5+97.},{217,216,HH},Bark|Round|Distant);
                    for(int I=0;I<6;++I)
                    {
                        const double Theta=I*60.+K*12.;
                        const FVector D=FRotator(0,Theta,0).RotateVector({1,0,0});
                        Shape(FVector(U,K*617.,HH+91)+D*218.,{621,296,117},K?Leaf|Distant:Frond|Distant,FRotator(20,Theta,0));
                        Shape(FVector(U,K*617.,HH+122)+D*445.,{181,89,19},Lumen|Distant,FRotator(20,Theta,0));
                    }
                    Shape({U,K*617.,HH+218.},{279,279,218},Inlay|Round|Distant);
                }
            }
            else
            {
                for(int K:{-1,1})
                {
                    const double HH=Gain*(K==S?1560.:1007.);
                    Shape({X,K*401.,145.+HH*.5},{519,519,HH},Carbon|Round|Distant);
                    for(int I=0;I<4;++I)
                    {
                        Shape({X,K*401.,130.+HH*(.33+I*.20)},{568,568,72},Hull|Round|Distant);
                        Shape({X,K*401.,168.+HH*(.33+I*.20)},{561,561,24},Beacon|Round|Distant);
                    }
                    Shape({X,K*401.,144.+HH},{693,693,114},Steel|Round|Distant);
                    Shape({X,K*401.,202.+HH},{671,671,47},Lamp|Round|Distant);
                }
                Shape({X,0,241.+436.*Gain},{160,912,192},Inlay|Distant);
            }
        }
    }

    // Low collision proxy, readable hero profile overhead. Keep everything
    // below head level inside its proxy even on the narrow flanking street.
    void Monument(FVector C,int Heading,int ParcelIndex)
    {
        Frame(C,Heading);
        const int T=Basin.Theme();
        const double H=Random.RandRange(763,1128)+(ParcelIndex%3)*113.;
        Shape({0,0,147},{552,536,294},Deck|Solid);
        Shape({0,0,279},{576,552,61},Inlay);
        Shape({0,0,232},{572,550,21},Stripe);
        Shape({0,0,H*.5},{316,312,H},T==2?Bark|Solid:Carbon|Solid);
        for(int S:{-1,1})
        {
            Shape({S*282.,0,120},{15,343,93},Hull);
            for(int I=-2;I<=2;++I)Shape({S*296.,I*58.,125},{17,18,57},I==0?Beacon:Steel|Detail);
        }
        if(T==0)
        {
            // Brass porthole facing the alley with a recessed glass face.
            Shape({0,0,H},{839,839,354},Panel|Round,FRotator(90,0,0));
            Shape({0,0,H},{762,762,383},Stripe|Round,FRotator(90,0,0));
            Shape({0,0,H},{571,571,421},Beacon|Round,FRotator(90,0,0));
            Shape({0,0,H},{494,494,442},Hull|Round,FRotator(90,0,0));
            for(int J=0;J<12;++J)
            {
                const double A=J*UE_DOUBLE_PI/6.;
                Shape({0,339.*FMath::Cos(A),H+339.*FMath::Sin(A)},{401,26,26},Enamel|Detail);
            }
        }
        else if(T==1)
        {
            for(int S:{-1,1})
            {
                Shape({S*103.,0,H+209},{91,426,975},Hull|Distant,FRotator(-S*26,0,0));
                Shape({S*107.,0,H+209},{78,457,967},Stripe|Distant,FRotator(-S*26,0,0));
                Shape({S*167.,0,H+56},{77,471,108},Lumen);
            }
            Shape({0,0,H+584},{253,253,253},Lamp|Round);
        }
        else if(T==2)
        {
            for(int J=0;J<7;++J)
            {
                const FRotator R(0,J*360./7,0);
                const FVector D=R.RotateVector({1,0,0});
                Shape(FVector(0,0,H)+D*196.,{506,213,61},Frond|Distant,FRotator(32,R.Yaw,0));
                Shape(FVector(0,0,H+102.)+D*391.,{98,51,37},Beacon);
                Shape(FVector(0,0,H-219.)+D*210.,{43,191,454},Leaf|Distant,FRotator(-17,R.Yaw,0));
            }
        }
        else
        {
            Shape({0,0,H},{569,569,218},Inlay|Round);
            for(int I=-2;I<=2;++I)
            {
                const double Z=H+208.-I*I*32.;
                Shape({I*102.,0,Z},{77,77,509},Hull|Round|Distant);
                Shape({I*102.,0,Z+238},{89,89,27},Beacon|Round);
            }
            Shape({0,0,H-274},{594,594,119},Enamel|Round|Distant);
        }
    }

    // A maintenance island can break one verge into a firing pocket.
    // Keep the road and the 3+ m sidewalk on its other side continuous.
    void ServiceStreet(FVector C,double Yaw)
    {
        Street(C,Yaw,false);
        if(Random.FRand()>.62f)return;
        const int S=Random.RandRange(0,1)?1:-1;
        const double Span=Random.RandRange(293,446);
        const double Tall=Random.FRand()<.38f?231.:111.;
        const double Offset=Random.RandRange(-391,391);
        const double Verge=Random.RandRange(525,646);
        Frame(C+Facing.RotateVector({Offset,S*Verge,0}),Yaw+(S>0?0.:180.));
        Shape({0,0,Tall*.5},{Span,181,Tall},Steel|Solid);
        Shape({0,0,Tall-39.},{Span+9.,193,43},Hull);
        Shape({0,0,Tall-11.},{Span+2.,184,12},Inlay);
        Shape({0,0,19},{Span+15.,205,34},Carbon);
        for(int K:{-1,1})
        {
            Shape({K*(Span*.5-24.),0,Tall*.5},{19,197,Tall},Enamel|Detail);
            Shape({K*96.,-97.,Tall-39.},{36,7,13},Beacon|Detail);
            Shape({K*63.,0,Tall+4.},{91,91,15},Panel|Round|Detail);
            Shape({K*63.,0,Tall+14.},{69,69,6},Stripe|Round|Detail);
            for(int J=0;J<4;++J)
                Shape({K*(15.+24.*J),-93.,Tall*.43},{11,13,Tall*.22},Deck|Detail);
        }
    }

    void UndertowLayout()
    {
        // D and H span two columns. A and B take 3 x 2 lots, Q and R take 2 x 3.
        static constexpr const char* Docks[8][9]={
            {"T-XXTTv-X","U@-D.-U@v","TXH.V-H.T","LvXXvTA..","B..-S>...","...-XX-YT","H.-LH.vVv","U@-vvD.@I","XX-L--XXT"},
            {"H.-TvT-H.","-v@UvU@v-","TLvD.-TvL","XR.CvIQ.X","-..-S>..-","T..IvC..X","Lv--D.v-L","-v@TvT@v-","H.-CVC-H."},
            {"H.-XTX-H.","L@TA..T@L","--V...X--","vD.LvTv-C","T-C-S>-CT","C-vTvLD.v","--XB..X--","L@T...T@L","H.-XTX-H."},
            {"H.TXvXUvT","C@XIv@Q.L","v-D.TL..T","T-D.-v..V","-UX-S>-CT","TR.v-D.-X","L..C-D.-T","X..@CXX@C","TTv-XvH.L"},
            {"GvH.GTvH.","-@-XA..@G","UD.-...CG","TG--v-H.G","XR.-S>-CL","G..T-D.vT","L..GH.vXG","TvG@T-L@U","G-VXXGvGT"},
            {"G-TGXH.GT","-@B..v-@X","TG...D.GL","GCH.-T-XG","-VL-S>-Q.","D.v-YvG..","GXXG-Gv..","-@LTD.@vG","G-TH.vG-X"},
            {"H.vTCvH.T","X@-vUX-@L","TLH.D.-vX","IR.vYvUTL","-..IS>-H.","T..XD.T@T","LXv-TA..X","-@UL-...-","XXXXTVXIv"},
            {"TvXCvH.LI","X@Q.vV-@X","X-..D.YCU","T-..vH.-L","-IC-S>-IT","UTY-vD.vU","H.vXB..vL","-@Xv...@C","TvH.v-ITX"}
        };
        Basin.Id=District-Undertow::First;
        const int Flip=Random.FRand()<.5f?-1:1;
        PressureRun({1870.,0,0},0,884.);
        for(int Row=0;Row<9;++Row)
        for(int Col=0;Col<9;++Col)
        {
            const char Code=Docks[Basin.Id][Row][Col];
            const FVector C((Col-4)*2000.,(Row-4)*2000.*Flip,0);
            const int Lot=Col+9*Row;
            const int Heading=90*Random.RandRange(0,3);
            switch(Code)
            {
            case 'A':case 'B':case 'Q':case 'R':
            {
                const bool Tall=Code=='Q'||Code=='R';
                const FVector Mid=C+(Tall?FVector(1000,2000*Flip,0):FVector(2000,1000*Flip,0));
                const double Yaw=Tall?(Mid.Y<0.?-90.:90.):(Mid.X<0.?180.:0.);
                TideHall(Mid,Yaw,Code=='A'||Code=='Q');
                break;
            }
            case 'H': Hall(C+FVector(1000,0,0),0,Lot);break;
            case 'D': Overlook(C+FVector(1000,0,0),0,Lot,false);break;
            case '@': Rally(C,Heading);break;
            case 'T': Monument(C,Heading,Lot);break;
            case 'U': Battery(C,Heading);break;
            case 'G': Grove(C,Heading);break;
            case 'I': Infrastructure(C,Heading,'I');break;
            case 'L': SideRoom(C,Heading,Lot);break;
            case 'V': Vault(C,Heading);break;
            case 'X':case 'Y': Street(C,Code=='X'?0.:90.,true);break;
            case '-':case 'v': ServiceStreet(C,Code=='-'?0.:90.);break;
            case 'C':
            {
                const int Kind=Random.RandRange(0,3);
                Frame(C+FVector(Random.RandRange(-137,137),Random.RandRange(-137,137),0),Heading);
                Cover(Kind);
                break;
            }
            default: break;
            }
        }
        ObjectiveSites();
    }
