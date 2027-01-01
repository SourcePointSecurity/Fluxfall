    // Called after all physical lots have been placed. This pass consumes no
    // random values and appends no cover, spawn, objective or cache records.
    void BreakshoreRelays(const TArray<FVector>& Detours)
    {
        Crosswinds.District=District;
        if(Breakshore::Present(District))return;
        auto Free=[&](const FVector& P){
            if(Highline::Reserved(Spans,P,421.))return false;
            for(const auto& R:Rects)
                if(FMath::Abs(P.X-R.Center.X)<R.Half.X+421.&&
                   FMath::Abs(P.Y-R.Center.Y)<R.Half.Y+421.)return false;
            for(const auto& Place:Sites)if(FVector::DistSquared2D(P,Place)<990.*990.)return false;
            for(const auto& Place:Detours)if(FVector::DistSquared2D(P,Place)<731.*731.)return false;
            for(const auto& Place:Cistern.Sites)if(FVector::DistSquared2D(P,Place)<900.*900.)return false;
            if(Weatherworks.Ready())for(const auto& Lake:Weatherworks.Lake)
                if(FVector::DistSquared2D(P,Lake)<1030.*1030.)return false;
            if(Junction.Active())for(const auto& Pad:Junction.Pads)
                if(FVector::DistSquared2D(P,Pad)<835.*835.)return false;
            if(Belfries.Active())for(const auto& Bell:Belfries.Bells)
                if(FVector::DistSquared2D(P,Bell)<845.*845.)return false;
            for(int K=0;K<Crosswinds.Num;++K)
                if(FVector::DistSquared2D(P,Crosswinds.Pad[K])<1765.*1765.)return false;
            return true;
        };
        for(int Arm=0;Arm<Breakshore::Pads;++Arm){
            const double Base=90.*Arm+double(District*19%90);
            // A gallery can fill an entire quadrant on a Skyvault map.
            // Preserve its clearance and continue the search around the rim.
            for(int N=0;N<768;++N){
                const double Arc=Base+(N<144?double(((N*37+District*7)%83)-41):N*137.507764);
                const double Distance=N<144?2240.+double((N*839+Arm*337+District*29)%5060):
                    1760.+double((N*3079+Arm*997+District*29)%6740);
                const FVector P=FRotator(0,Arc,0).Vector()*Distance;
                if(!Free(P))continue;
                Crosswinds.Add(P,Arc);break;
            }
        }
    }

    void BreakshorePalette(FLinearColor* Palette)const
    {
        // Distinct distant silhouettes and palettes. The floor is always
        // darker and less saturated than a held gun, a relay or a warning.
        struct FTile {uint32 Face,Floor,Trim,Band,Light;};
        static constexpr FTile Tiles[]={
            {0x388688,0xd6ad79,0xffedc4,0xf57c42,0x3fe7e0},
            {0xa36946,0x523941,0xf9d291,0xfdc849,0xff8b32},
            {0x92bfbf,0x3b5968,0xf1ffea,0x4bb69d,0x77d9f6},
            {0x7d5486,0x392f55,0xf1dda2,0xe974b2,0xdc8bff},
            {0x477783,0x30505b,0xffdfb7,0xf2a437,0x72f7bc},
            {0xc36149,0x604646,0xffedc3,0x358897,0xff9e55},
            {0x455482,0x28344e,0xd8d6d0,0xecac70,0xb597ff},
            {0x738aa9,0x334959,0xeaf5ee,0xbb7095,0x7be3ff},
            {0x7a9562,0x686548,0xfacb85,0x9c466b,0x58f1c8},
            {0x646c90,0x343c4e,0xffefc7,0x5cb7ca,0xe59aff}
        };
        static_assert(UE_ARRAY_COUNT(Tiles)==Breakshore::Regions);
        auto Dye=[](uint32 N){return FLinearColor::FromSRGBColor({uint8(N>>16),uint8(N>>8),uint8(N)});};
        const auto& T=Tiles[Breakshore::Region(District)];
        Palette[Hull]=Dye(T.Face);Palette[Deck]=Dye(T.Floor);
        Palette[Panel]=Palette[Hull]*.58f;Palette[Steel]=Palette[Deck]*.68f;
        Palette[Enamel]=Dye(T.Trim);Palette[Stripe]=Dye(T.Band);
        Palette[Inlay]=Palette[Enamel]*.52f;Palette[Beacon]=Dye(T.Light)*2.1f;
        Palette[Lumen]=Palette[Beacon]*.69f;Palette[Lamp]=Palette[Enamel]*1.57f;
    }

    void BreakshoreMast(FVector Site,double Yaw,int Lot)
    {
        const int Region=Breakshore::Region(District);
        const double H=1110.+(Lot%4)*86.;
        Frame(Site,Yaw);
        Shape({0,0,123},{524,524,246},Panel|Solid);
        Shape({0,0,242},{562,562,26},Enamel);
        Shape({0,0,H*.5},{166,166,H},Steel|Solid);
        for(int S:{-1,1}){
            Shape({0,82.*S,H*.5},{82,12,H*.55},Stripe);
            Shape({0,91.*S,H*.61},{23,8,H*.31},Beacon);
            Shape({547.*S,-526.*S,63},{390,193,126},Hull|Solid);
            Shape({547.*S,-526.*S,127},{418,214,14},Enamel);
        }
        // Open work lies above the combat volume. Only the plinth, mast and
        // flanking parapets can block a shot. Every base has four exits.
        if(Region==0){ // Triangular storm sails and flying colours.
            Shape({0,0,H},{101,1534,71},Stripe);
            for(int S:{-1,1})for(int J=0;J<7;++J){
                const double D=636.-76.*J;
                Shape({54.*FMath::Sin(J*.43),S*(104.+D*.5),H-83.-68.*J},
                    {38,D,72},J==4?Stripe|Distant:Enamel|Distant);
            }
            for(int J=0;J<3;++J)Shape({0,137,H+134.-J*48.},{14,288,50},Stripe|Distant|Pennant);
        }else if(Region==1){ // A bank of flues, luminous at the rim.
            Shape({0,0,H*.54},{364,1234,108},Hull);
            for(int J=-2;J<=2;++J){
                const double Rise=H*.64-FMath::Abs(J)*128.;
                Shape({0,231.*J,H*.54+Rise*.5},{182,182,Rise},Steel|Round);
                Shape({0,231.*J,H*.54+Rise},{226,226,58},Stripe|Round);
                Shape({0,231.*J,H*.54+Rise+31.},{191,191,16},Beacon|Round);
            }
        }else if(Region==2||Region==7){ // Ice fans or frost-laden espalier.
            for(int Branch=0;Branch<3;++Branch)for(int S:{-1,1}){
                const double Alt=H-412.+Branch*185.,Spread=530.-Branch*84.;
                Shape({0,S*Spread*.55,Alt},{69,Spread,92},Steel,FRotator(0,0,-S*23.));
                if(Region==2){
                    Shape({0,S*Spread,Alt+127.},{128,113,549},Enamel|Distant,FRotator(0,0,S*17.));
                    Shape({0,S*Spread,Alt+132.},{141,126,67},Beacon|Distant,FRotator(0,0,S*17.));
                }else{
                    Shape({0,S*Spread,Alt+116.},{359,359,135},Hull|Round);
                    Shape({0,S*Spread,Alt+177.},{376,376,36},Enamel|Round);
                    for(int J:{-1,1})Shape({J*97.,S*Spread,Alt+14.},{49,49,110},Lamp|Round);
                }
            }
        }else if(Region==3||Region==8){ // Pipe organ or weaving spindles.
            for(int J=0;J<9;++J){
                const double Z=478.+J*81.,D=Region==3?847.-J*48.:690.+138.*FMath::Cos(J*.71);
                if(Region==3){
                    const double L=221.+99.*FMath::Abs(J-4);
                    Shape({0,(J-4)*145.,588.+L*.5},{107,107,L},Enamel|Round);
                    Shape({0,(J-4)*145.,598.+L},{119,119,32},Beacon|Round);
                }else{
                    Shape({0,0,Z},{152,D,58},J%2?Enamel:Stripe,FRotator(0,18.*J,0));
                    Shape({0,0,Z+29.},{158,D+18.,9},Lumen,FRotator(0,18.*J,0));
                }
            }
            if(Region==3)Shape({0,0,564},{229,1466,124},Hull);
        }else if(Region==4){ // Dock crane, cable and suspended lantern.
            Shape({0,0,H},{142,1652,117},Stripe);
            Shape({0,-568,H-116.},{329,299,228},Panel);
            Shape({0,369,H+154.},{34,915,43},Steel,FRotator(0,0,19.));
            Shape({0,717,H-219.},{27,27,431},Steel);
            Shape({0,717,H-448.},{168,168,106},Lamp|Round);
        }else if(Region==5||Region==6){ // Layered eaves or a lantern dome.
            for(int J=0;J<4;++J){
                const double W=1138.-J*189.,Z=H-497.+J*151.;
                const int Flag=Region==6?Round:0;
                Shape({0,0,Z},{W,W,84},Hull|Flag);
                Shape({0,0,Z+53.},{W+24.,W+24.,22},Enamel|Flag);
                Shape({0,0,Z+98.},{W-232.,W-232.,69},J==2?(Lumen|Flag):(Stripe|Flag));
            }
        }else{ // Transmission tower with a turning tripole.
            for(int J=0;J<3;++J)
                Shape({-152,0,H},{39,60,1199},Enamel|Distant|RotorBlade,FRotator(0,0,J*120.));
            Shape({-135,0,H},{257,204,204},Stripe);
            Shape({-274,0,H},{32,137,143},Beacon);
            for(int J=0;J<4;++J)Shape({0,0,465.+J*103.},{182,786.-J*111.,39},Hull);
        }
        Shape({0,0,H+51.},{92,92,128},Lamp|Round|Distant);
    }

    void BreakshorePavilion(FVector Site,double Yaw,int Lot)
    {
        const int Style=(Lot+Breakshore::Region(District))%3;
        const double H=529.+75.*Style;
        Frame(Site,Yaw);
        Shape({0,0,H},{1556,1522,46},Hull|Solid);
        Shape({0,0,H+39.},{1631,1578,32},Enamel);
        for(int S:{-1,1}){
            Shape({0,S*761.,H-32.},{1533,68,39},Stripe);
            Shape({0,S*421.,H-27.},{1333,41,13},Lamp);
            for(int K:{-1,1}){
                Shape({K*597.,S*604.,H*.5},{154,152,H},Steel|Solid);
                Shape({K*597.,S*604.,95},{182,178,190},Panel|Solid);
                Shape({K*597.,S*604.,H-103.},{201,207,123},Stripe);
                Shape({K*597.,S*525.,H*.57},{39,15,146},Lumen);
            }
            if(Style==1)Shape({0,S*361.,H+143.},{1577,826,47},Panel,FRotator(0,0,S*13.));
            if(Style==2)Shape({S*538.,S*565.,H+191.},{144,144,336},Stripe|Round);
        }
        if(!Style)for(int J=0;J<5;++J){
            const double R=1092.-J*159.;
            Shape({0,0,H+75.+J*53.},{R,R,51},J==3?Lumen|Round:Panel|Round);
        }
    }

    void BreakshoreBank(FVector Site,double Heading,int Water,int Lot)
    {
        Frame(Site,Heading);
        Crosswinds.Channel(Site,Heading);
        for(int S:{-1,1}){
            if(Water==Breakshore::Strand){
                // A broken wet-sand rim beneath the shells and wind rows.
                for(int N=0;N<17;++N){
                    const double U=-956.+N*117.;
                    const double V=Breakshore::Bank(Water,U,Crosswinds.Channels.Num()-1);
                    const double Width=104.+21.*FMath::Sin(N*.89+Lot);
                    Shape({U,S*(V+18.),.89},{208.,Width,.33},Panel|Round|Detail,
                        FRotator(0,S*14.*FMath::Cos(N*.85+Lot),0));
                }
            }else if(Water==Breakshore::Offshore){
                // Slatted outriggers and striped flotation drums. The buoy
                // marker and the white wake are animated by the tide clock.
                for(int J=0;J<12;++J){
                    Shape({-916.+J*166.5,S*914.,.63},{157.,169.,1.13},J%3?Hull:Panel);
                    if(!(J%3))Shape({-916.+J*166.5,S*964.,1.4},{78.,21.,.6},Enamel);
                }
                // Seat the bottom drum just through the deck. Its upper
                // lip stays at 34.5 cm where the white stripe starts.
                Shape({0,S*853.,17.},{76.,76.,35.},Stripe|Round);
                for(int J=1;J<3;++J)
                    Shape({0,S*853.,22.+J*25.},{76.-J*10.,76.-J*10.,25.},(J==1?Enamel:Stripe)|Round);
                Shape({0,S*853.,111.},{13,13,84},Steel|Round);
                Shape({0,S*853.,148.},{36,36,18},Enamel|Round);
            }else{
                // Willow brush on shallow banks and stepping planks along
                // one side. The current arrows always point down-channel.
#if defined(WITH_ENGINE) && WITH_ENGINE
                const bool ClassicBrush=FParse::Param(FCommandLine::Get(),TEXT("ClassicBanks"));
#else
                constexpr bool ClassicBrush=false;
#endif
                for(int J=0;J<11;++J){
                    Shape({-910.+J*182.,S*744.,1.17},{161.,328.,1.7},J%4?Panel:Hull);
                    if(ClassicBrush&&(J+Lot)%3==0)for(int N=0;N<4;++N){
                        const double D=54.+N*27.;
                        Shape({-920.+J*182.+N*16.,S*(570.+N*9.),D*.48},{7.,8.,D},Leaf|Detail,
                            FRotator(-17.+7.*N,0,S*16.));
                    }
                }
            }
        }
    }

    void BreakshoreHorizon(int Water,int Region)
    {
        // The old invisible perimeter still blocks escape. A mooring line
        // suspended between lit buoys makes the playable limit legible.
        for(int Side=0;Side<4;++Side){
            const FRotator Turn(0,90.*Side,0);
            Frame(FVector::ZeroVector,90.*Side);
            for(int J=-8;J<8;++J){
                const double V=(J+.5)*1306.;
                Shape({10480,V,48},{13,1306,11},Enamel|Distant);
                Shape({10480,V-653.,44},{74,74,88},Stripe|Round|Distant);
                Shape({10480,V-653.,113},{34,34,58},Beacon|Round|Distant);
                Shape({10480,V-653.,76},{79,79,21},Panel|Round|Distant);
            }
            for(int K=0;K<3;++K){
                const double L=12745.+K*5727.+297.*((K+Side+Region)%4);
                const double Offset=(K==0?6811.:K==1?-9612.:13272.)+Side*557.;
                // Islands, palms and the low mooring collars are built as
                // batched scenery in LagoonKit without layout RNG draws.
                Frame(Turn.RotateVector({L,Offset,0}),90.*Side+13.*K);
                if(Water==Breakshore::Offshore){
                    // Remote rig on caissons, a helideck and a lattice crane.
                    const double D=1695.+K*264.;
                    for(int X:{-1,1})for(int Y:{-1,1}){
                        Shape({X*794.,Y*1340.,D*.5-125.},{277,277,D+250.},Steel|Round|Distant);
                        Shape({X*794.,Y*1340.,D*.66},{289,289,367},Stripe|Round|Distant);
                    }
                    Shape({0,0,D},{2101,3199,147},Hull|Distant);
                    Shape({0,0,D+133.},{2150,3272,89},Stripe|Distant);
                    Shape({0,877.,D+688.},{999,1202,1120},Panel|Distant);
                    for(int J=0;J<5;++J)Shape({0,877.,D+358.+176.*J},{1023,1227,44},Enamel|Distant);
                    Shape({0,-891.,D+1247.},{118,118,2262},Steel|Distant);
                    Shape({0,-1516.,D+2117.},{154,3047,162},Stripe|Distant,FRotator(0,0,-8.));
                    Shape({0,-891.,D+2415.},{143,143,174},Beacon|Distant);
                    // Diagonal stays and section rings run down into the
                    // Blender caissons. Stays are out beyond the playable edge.
                    for(int N:{-1,1}){
                        Shape({N*794.,0.,D*.53},{77,2761.,81},Stripe|Distant,FRotator(0,0,18.*N));
                        Shape({0.,N*1340.,D*.42},{1790.,91,88},Steel|Distant,FRotator(-22.*N,0,0));
                        for(int E:{-1,1}){
                            Shape({N*794.,E*1340.,262.},{309,309,161},Stripe|Round|Distant);
                            Shape({N*794.,E*1340.,311.},{313,313,32},Enamel|Round|Distant);
                        }
                    }
                    Shape({0,-2316.,D+1402.},{27,27,1280},Steel|Round|Distant);
                    Shape({0,-2316.,D+740.},{448,405,343},Hull|Distant);
                    Shape({0,-2316.,D+747.},{469,421,92},Enamel|Distant);
                }
            }
        }
    }

    void BreakshoreLayout()
    {
        const auto& Plan=Breakshore::Atlas[District-Breakshore::First];
        Crosswinds.District=District;
        const int Region=Breakshore::Region(District);
        const int Water=Breakshore::Coast(District);
        const double Mirror=Random.RandRange(0,1)?1.:-1.;
        for(int Row=0;Row<9;++Row)for(int Col=0;Col<9;++Col){
            const char C=Plan.Lots[Row][Col];
            if(C=='S'||C=='f'||C=='b'||C=='p')continue;
            const FVector Site((Col-4)*Parcel,(Row-4)*Parcel*Mirror,0.);
            const int Lot=9*Row+Col;
            const double Yaw=90.*Random.RandRange(0,3);
            if(C=='F'){Overlook(Site+FVector(1000,0,0),0,Lot,false);continue;}
            if(C=='B'){Overlook(Site+FVector(0,Mirror*1000.,0),90,Lot,false);continue;}
            if(C=='P'){Hall(Site+FVector(1000,0,0),0,Lot);continue;}
            if(C=='@'){Rally(Site,Yaw);continue;}
            if(C=='>'||C=='R'||C=='-'||C=='|'){
                if(Water&&C!='R'&&(Water==Breakshore::Offshore||Row==4||Col==8||
                    (Water==Breakshore::Delta&&(Col==7||Row==3||Row==5))||Lot%5==0)){
                    // Direct the first current out to sea. Give adjoining arms
                    // opposite bearings so following one never requires turning
                    // back against the next one.
                    const bool Vertical=Row!=4&&(Col==8||C=='|');
                    const double TideYaw=Vertical?(Site.Y<0.?-90.:90.):(Site.X<0.?180.:0.);
                    BreakshoreBank(Site,TideYaw,Water,Lot);
                    if(C!='>')continue;
                }
                const double Axis=C=='|'?90.:0.;
                if(!Water||C!='>')Street(Site,Axis,false);
                Frame(Site,Axis);
                for(int S:{-1,1}){
                    Shape({0,S*431.,1.7},{1998,24,.42},Enamel|Distant);
                    for(int N=0;N<4;++N)
                        Shape({-750.+N*500.,S*459.,1.8},{294,18,.35},N==Region%4?Lumen:Stripe);
                    if(C=='>'){
                        Shape({0,S*754.,287},{153,148,574},Steel|Solid);
                        Shape({0,S*754.,531},{209,219,81},Enamel);
                        for(int J=0;J<3;++J)
                            Shape({-99,S*754.,282.+86.*J},{51,146,39},J==1?Stripe:Beacon);
                        Shape({0,S*603.,634},{197,512,69},Hull,FRotator(0,0,S*24.));
                    }
                    if(C=='R'){
                        Shape({S*671.,S*679.,85},{277,223,170},Steel|Solid);
                        Shape({S*671.,S*679.,166},{301,259,26},Enamel);
                        Shape({S*671.,S*679.,227},{128,128,111},Lumen|Round);
                    }
                }
                if(C=='R')Crosswinds.Add(Site,Yaw);
                continue;
            }
            Surface(Site,Yaw);
            if(C=='M')BreakshoreMast(Site,Yaw,Lot);
            else if(C=='A')BreakshorePavilion(Site,Yaw,Lot);
            else if(C=='Q')Vault(Site,Yaw);
            else if(C=='T')Transit(Site,Yaw);
            else if(C=='H'||C=='V'){
                const double Axis=(C=='V'?90.:0.)+(Yaw>=180.?180.:0.);
                if((Lot+Region)%4==0)SideRoom(Site,Axis,Lot);
                else Building(Site,Axis,Lot);
            }
            else if(C=='o')Grove(Site,Yaw);
            else if(C=='D')Market(Site,Yaw);
            else RainBreak(Site,Yaw,(Lot+Region)%2!=0);
        }
        // The open end of the inlet reads from either high approach.
        if(Water)BreakshoreHorizon(Water,Region);
        else for(int Side=0;Side<4;++Side)for(int S:{-1,1}){
            const double H=1998.+(Side*3+10+Region+S)%7*171.;
            const FRotator Angle(0,90.*Side,0);
            Frame(Angle.RotateVector({11781.,S*4216.,0}),90.*Side);
            Shape({0,0,H*.5},{576,722,H},Steel|Distant);
            for(int J=0;J<4;++J){
                const double W=936.-J*153.;
                Shape({0,0,H+176.*J},{W,W,126},Panel|Distant);
                Shape({0,0,H+68.+176.*J},{W+32.,W+32.,17},J==1?Beacon|Distant:Stripe|Distant);
            }
            Shape({0,0,H+734.},{123,137,396},Enamel|Distant);
        }
        ObjectiveSites();
    }
