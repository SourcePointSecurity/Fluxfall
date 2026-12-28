// A fixed, opt-in quest site. The stairways are walkable rigid inclines,
// including a genuine underpass circuit beneath the suspended pair.
namespace FluxArena
{
static void RaiseBeacon(FYard& Y,SignalPlan::FScenery& Art)
{
    auto& P=Art.Site;
    Y.District=0;Y.ShrineId=0;Y.Coast=true;Y.Mood=0;Y.Climate=Orbital;
    Y.Frame(FVector::ZeroVector,0.);
    auto Box=[&](FVector C,FVector D,int Kind){Y.Shape(C,D,Kind);};
    auto Mesh=[](TArray<FTransform>& Parts,FVector At,double Angle,FVector Size){
        Parts.Emplace(FRotator(0,Angle,0).Quaternion(),At,Size);
    };
    Box({0,0,-50},{21400,21400,100},Deck|Solid);
    // A continuous sea horizon under all the islets. Low headlands meet
    // the water outside the invisible map limit, including on high views.
    Box({0,0,-193},{116000,116000,58},Panel|Distant);
    Mesh(Art.Roses,P.Boss,0.,FVector(.76,.76,1.));
    // Wet paving, paired drainage runs and tide graduations.
    for(int I=-16;I<=28;++I){
        const double X=I*350.;
        Box({X,0,.13},{4,14760,.16},Panel|Distant);
        if(I<10)Box({X,0,.27},{132,220,.18},Hull|Distant);
        for(int S:{-1,1})Box({X,S*298.,.44},{282,12,.22},I%4?Panel:Stripe);
    }
    for(int J=-21;J<=21;++J)Box({2050,J*350.,.61},{15920,3,.16},Steel|Distant);
    // The glass tower is solid from its stepped plinth through the lantern.
    // The bright optical collar and rotating lens never enter playable space.
    const double Stand=P.Glass.X;
    Box({Stand,0,1114},{684,684,2228},Enamel|Round|Solid);
    for(int I=0;I<10;++I){
        const double Z=42.+I*97.;
        Box({Stand,0,Z},{760.-I*7.,760.-I*7.,88},I%3?Hull:Panel|Round);
    }
    for(int I=0;I<3;++I){
        const double W=830.-I*48.;
        Box({Stand,0,70.+140.*I},{W,W,140},Hull|Round|Solid);
    }
    Box({Stand,0,1060},{778,778,72},Steel|Round|Solid);
    Box({Stand,0,1102},{752,752,19},Stripe|Round);
    // A rear screen keeps the player's eye from seeing through the tower.
    for(int S:{-1,1}){
        Box({10130,S*558.,791},{212,700,1582},Panel|Solid);
        for(int J=0;J<4;++J)Box({10020,S*(289.+J*181.),782},{56,81,1564},Hull|Solid);
    }
    // Solar rails at each ascent. The lower set has enclosed cheeks and
    // sealed heels. The upper bridges leave a 448 cm clear passage below.
    auto Ramp=[&](FVector Low,FVector Axis,bool Upper){
        const FVector High=Low+Axis*2048.+FVector(0,0,512);
        P.Ramps.Add({Low,High});
        Highline::FSpan R;
        R.Layer=Upper?4:2;R.Center=Low;R.Axis=Axis;R.Width=448;
        Y.Spans.Add(R);
        const double Yaw=Axis.X>.5?0.:-90.;
        Y.Frame(Low,Yaw);
        const double Long=FMath::Sqrt(2048.*2048.+512.*512.);
        const double Pitch=14.03624346792648;
        const double Depth=Upper?64.:556.;
        Y.Shape({1024.+Depth*256./Long,0,256.-Depth*1024./Long},{Long,904,Depth},
            Deck|HighDeck|Solid,FRotator(Pitch,0,0));
        if(!Upper)Box({2110,0,224},{115,904,448},Panel|Solid|HighDeck);
        else Y.Roofs.Cover(Low+Axis*1024.+FVector(0,0,720),{1024,452,132});
        for(int S:{-1,1}){
            for(int I=0;I<16;++I){
                const double X=I*128.+64.,H=.25*X;
                const double Wall=Upper?198.:H+109.;
                Box({X,S*478.,H+109.-Wall*.5},{128,62,Wall},I%4?Hull:Enamel|QuietStrip);
                Box({X,S*478.,H+109.-Wall*.5},{128,62,Wall},Hull|Solid|TicketProxy);
                Box({X,S*445.,H+67.},{58,5,16},I%4?Panel:Lamp);
                if(!(I%4))Box({X,S*478.,H+128.},{53,54,58},Panel);
            }
            Y.Shape({1024,S*478.,377},{Long,72,18},Stripe,FRotator(Pitch,0,0));
            Y.Shape({1024,S*360.,257},{Long,18,1.7},Hull,FRotator(Pitch,0,0));
            for(int J=0;J<5;++J){
                // Diagonal paired inlays sit flush with the sloped walkway.
                const double X=J*407.+195.;
                Y.Shape({X,S*71.,X*.25+1.65},{166,24,1.32},J==0?Beacon:Stripe,FRotator(7.59,-S*57.78,-S*11.84));
                Y.Shape({X-57.,S*71.,(X-57.)*.25+1.45},{165,7,1.22},Panel,FRotator(7.59,-S*57.78,-S*11.84));
            }
        }
        Y.Frame(FVector::ZeroVector,0.);
    };
    for(int S:{-1,1})Ramp({0,S*2048.,0},{1,0,0},false);
    Ramp({3584,4608,0},{0,-1,0},false);
    for(int S:{-1,1})Ramp({5120,S*1024.,512},{1,0,0},true);
    // Leave the center of the first arcade open. From spawn the top
    // platform and giant moving beam are visible through the notch.
    for(int X=0;X<3;++X)for(int J=-2;J<=2;++J){
        if(X||J)P.Tiles.Add({2560.+1024.*X,J*1024.,512});
    }
    P.Tiles.Add({4608,-3072,512});
    for(int I=-1;I<=1;++I)for(int J=-1;J<=1;++J)
        P.Tiles.Add({8704.+I*1024.,J*1024.,1024});
    // The upper checkpoint is a cantilevered refuge beside the left
    // bridge, with a 21 m approach and an open diagonal into the ring.
    for(double X:{7680.,8704.})P.Tiles.Add({X,-2048,1024});
    for(const auto& C:P.Tiles){
        const bool Crown=C.Z>900.;
        Highline::FSpan DeckSite;DeckSite.Center=C;DeckSite.Layer=Crown?3:1;
        Y.Spans.Add(DeckSite);
        const auto Mid=C-FVector(0,0,32);
        Box(Mid,{1024,1024,64},Crown?Hull|Solid|HighDeck:Deck|Solid|HighDeck);
        Y.Roofs.Cover(Mid,{512,512,32});
        for(int S:{-1,1}){
            Box(C+FVector(0,244.*S,.59),{1019,4,.48},Crown?Deck:Panel);
            Box(C+FVector(244.*S,0,1.),{4,1020,.30},Crown?Deck:Panel);
            Box(Mid+FVector(0,S*479.,-38.),{1024,62,12},Panel);
        }
        for(FVector N:{FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)}){
            const auto Gate=C+N*512.;
            bool Closed=true;
            for(auto Q:P.Tiles)if((Q-C-N*1024.).Size()<.01)Closed=false;
            for(auto R:P.Ramps)if((R.Low-Gate).Size()<.01||(R.High-Gate).Size()<.01)Closed=false;
            if(!Closed)continue;
            const bool Balcony=FMath::Abs(Gate.Y)<1.&&FMath::Abs(N.X)>.9;
            Y.Frame(Gate,N.X>.9?0.:N.X<-.9?180.:90.);
            Box({0,0,-38},{74,1024,71},Enamel);
            Box({0,0,-61},{78,1024,14},Stripe);
            if(Balcony){
                // Low carved sills frame a drop for fast retreat. The gap
                // between them is an actual opening, no invisible barrier.
                for(int S:{-1,1}){
                    Box({0,S*418.,52},{59,186,104},Panel|Solid);
                    Box({0,S*418.,110},{66,189,14},Stripe);
                }
            }else{
                Box({0,0,20},{58,1024,40},Hull|Solid);
                Box({0,0,101},{53,1024,20},Panel|Solid);
                Box({0,0,115},{59,1024,9},Stripe);
                for(int J=-3;J<=3;++J)Box({0,J*157.,70},{26,26,62},Enamel);
            }
            Y.Frame(FVector::ZeroVector,0.);
        }
    }
    // Load-bearing arches below both levels, paired colonnades above.
    auto Pillar=[&](FVector At,double H){
        Box(At+FVector(0,0,H*.5),{128,128,H},Hull|Solid);
        for(int J:{0,1}){
            const double Z=J?H-52.:52.;
            Box(At+FVector(0,0,Z),{162,162,104},Panel|Solid);
            Box(At+FVector(0,0,Z),{167,167,23},Stripe);
        }
    };
    for(int S:{-1,1}){
        for(int J=0;J<3;++J){
            const double YPos=S*(512.+1024.*J);
            for(double X:{3072.,4096.,5032.})Pillar({X,YPos,0},448.);
        }
        for(double X:{7210.,8192.,9216.})for(double YPos:{508.,1458.})Pillar({X,S*YPos,0},960.);
        // Carved cloister loggia, on the visible outside edges of the lanes.
        const double Wing=2048.*S;
        for(double X:{2224.,3040.,4128.}){
            Mesh(Art.Portals,{X,Wing,512},0.,FVector(1.));
            for(int K:{-1,1})Pillar({X,Wing+K*488.,512},508.);
        }
        Box({3120,S*2451.,1036},{2032,162,62},Enamel|Solid);
        Box({3120,S*2451.,1081},{2048,182,27},Stripe);
        Box({3120,S*2451.,1110},{2032,175,44},Panel);
        for(int K=0;K<4;++K){
            const double X=2290.+K*434.;
            Mesh(Art.Flags,{X,S*2451.,1125},S>0?0.:180.,FVector(1.));
        }
        // Half-height angled retreat bays, away from the center line.
        Box({4516,S*480.,606},{438,128,188},Hull|Solid);
        Box({4516,S*480.,706},{443,140,16},Stripe);
        Box({4516,S*480.,740},{333,68,60},Enamel|Solid);
        Box({6860,S*1584.,475},{147,168,950},Panel|Solid);
        Box({6940,S*1584.,895},{320,183,128},Hull|Solid);
        Box({9840,S*920.,1158},{434,124,268},Hull|Solid);
        Box({9840,S*920.,1298},{442,136,20},Stripe);
        if(S>0)for(double X:{3072.,4096.})Mesh(Art.Portals,{X,0,0},0.,FVector(1.14,1.14,.83));
        Mesh(Art.Portals,{7240,S*1024.,0},0.,FVector(1.06,1.05,1.85));
    }
    for(double X:{7272.,8186.,9100.})Pillar({X,-2448,0},960.);
    Box({8120,-2398,1113},{661,167,178},Panel|Solid);
    Box({8120,-2398,1216},{689,189,29},Stripe|Solid);
    Mesh(Art.Tablets,{8120,-2308,1116},90.,FVector(.96));
    for(int I=0;I<3;++I){
        const FVector C=P.Goal[I];
        Box(C+FVector(0,0,1.65),{382,382,1.2},Steel|Round);
        Box(C+FVector(0,0,2.56),{364,364,.44},Stripe|Round);
        Box(C+FVector(0,0,3.14),{351,351,.44},Panel|Round);
        for(int J=0;J<=I;++J)Box(C+FVector(-114,44.*(J-I*.5),4.),{53,19,.7},Beacon);
    }
    // The breakwater garden. Shallow glints alternate with tangible raised
    // beds. Leave the 14 m central approach and all five ramp mouths clear.
    for(FVector Bed:{FVector(942,824,0),FVector(1480,-1038,0),FVector(2730,-3480,0),
        FVector(1240,-4860,0),FVector(5000,3630,0),FVector(5770,-2460,0),FVector(6560,2720,0),
        FVector(-1360,830,0),FVector(-2260,-1740,0),FVector(8380,-3260,0)}){
        Box(Bed+FVector(0,0,69),{503,503,138},Steel|Round|Solid);
        Box(Bed+FVector(0,0,108),{516,516,21},Stripe|Round);
        Mesh(Art.Planters,Bed+FVector(0,0,128),Bed.X*.43,FVector(1.));
        Y.Shape(Bed+FVector(0,0,.99),{851,633,.38},Panel|Round,FRotator(0,Bed.X*.24,0));
    }
    for(auto Cove:{FVector(1740,804,0),FVector(711,-819,0),FVector(1917,-3302,0),FVector(-990,-870,0),
        FVector(923,4820,0),FVector(4920,-4390,0),FVector(7350,3360,0),FVector(6330,-3440,0)}){
        Mesh(Art.Baths,Cove+FVector(0,0,1),Cove.Y*.05,FVector(.93,.78,1.));
        for(int S:{-1,1})Box(Cove+FVector(0,S*460.,1.27),{244,19,.68},Stripe|Distant);
    }
    for(int S:{-1,1}){
        for(double X:{932.,1532.}){
            Mesh(Art.Tablets,{X,S*1541.,125.},S*-90.,FVector(.91));
            Mesh(Art.Tablets,{X,S*2555.,125.},S*90.,FVector(.91));
        }
        Mesh(Art.Tablets,{S*510.+3584.,3060.,160.},S>0?0.:180.,FVector(.93));
        Mesh(Art.Tablets,{4516,S*410.,602.},S*-90.,FVector(.92));
    }
    // Wreck broken at the waist. Swim light across the planks but provide
    // a real walk-through and room behind the mast to inspect the locker.
    const FVector W=P.Secret[0];
    for(int S:{-1,1}){
        for(int J:{-1,1}){
            const auto C=W+FVector(S*617.,J*356.,0);
            Box(C+FVector(0,0,125),{662,149,250},Bark|Solid|TicketProxy);
        }
        Box(W+FVector(873.*S,0,135),{143,602,270},Bark|Solid|TicketProxy);
        Box(W+FVector(552.*S,0,298),{90,90,596},Steel|Solid|TicketProxy);
    }
    Box(W+FVector(0,0,2),{1790,680,3},Bark);
    for(int K=-8;K<=8;++K)Box(W+FVector(K*92.,0,4),{88,667,2},K%3?Bark:Steel);
    // Far boundary is a chain of stepped quays with a low open seaward edge.
    for(int S:{-1,1}){
        Box({2900,S*6040.,110},{15100,176,220},Panel|Solid);
        Box({2900,S*6040.,226},{15100,184,23},Enamel);
        for(int J=0;J<12;++J){
            const double X=J*1180.-4100.;
            Box({X,S*6000.,233},{223,235,466},Hull|Solid);
            Box({X,S*6000.,487},{244,246,65},Stripe);
            Box({X,S*6000.,549},{136,136,71},Lamp);
            if(J%3==1)Mesh(Art.Chimes,{X,S*6000.,565},S*90.,FVector(1.));
        }
        for(int J=0;J<5;++J){
            Mesh(Art.Cutters,{J*3040.-5980.,S*(8220.+452.*(J%2)),24.},S*12.+(J%2)*154.,FVector(.67+.06*J));
            Mesh((J+(S>0))%2?Art.Cliffs:Art.Stacks,{J*5180.-8920.,S*(13730.+(J%2)*2890.),-440.},S*24.+J*68.,FVector(3.5,3.5,2.+(J%3)*1.22));
        }
        Box({0,S*8225.,.86},{21000,4300,.42},Panel|Distant);
        Box({2900,S*6084.,510},{15100,55,580},Hull|TicketProxy|Solid);
        for(int J=0;J<64;++J){
            Y.Shape({(J%17)*1191.-9670.,S*(6280.+((J*203)%3950)),1.63},{250.+(J%4)*96.,12.,.32},
                J%12?Deck|Distant:Mist|Distant,FRotator(0,S*3.,0));
        }
        for(int I=0;I<4;++I)Mesh(I%2?Art.Stacks:Art.Cliffs,{S*15760.,I*6830.-9450.,-364.},I*35.,FVector(4.,4.,2.+I*.68));
    }
    Box({-4650,0,139},{227,12000,278},Hull|Solid);
    Box({-4710,0,538},{90,12150,520},Panel|Solid|TicketProxy);
    Box({-4650,0,292},{261,12000,31},Stripe);
    for(int J=0;J<7;++J){
        Box({-4536,J*1680.-5040.,472},{235,256,944},Enamel|Solid);
        Box({-4536,J*1680.-5040.,982},{259,274,70},Panel);
    }
    // Following the cleft tail of each brass swallow leads around the
    // planters and into the next pair of stair lanes. A dark surround
    // keeps the arrow legible even when the sun washes the white deck.
    auto Swallow=[&](FVector C,double Yaw,int Stage){
        Y.Frame(C,Yaw);
        for(int S:{-1,1}){
            const FRotator Lean(0,-S*39.,0);
            Y.Shape({0,S*28.,1.9},{96,29,.66},Steel,Lean);
            Y.Shape({0,S*28.,2.57},{88,18,.52},Stripe,Lean);
            Art.Sign[Stage].Emplace(Y.Facing*Lean.Quaternion(),C+Y.Facing.RotateVector({0,S*28.,3.26}),FVector(.82,.102,.005));
        }
        Y.Frame(FVector::ZeroVector,0.);
    };
    for(int S:{-1,1}){
        Swallow({1827,S*361.,0},S*95.,0);
        Swallow({1360,S*408.,0},S*166.,0);
        Swallow({840,S*381.,0},180.,0);
        Swallow({233,S*399.,0},S*151.,0);
        Swallow({-431,S*812.,0},S*100.,0);
        Swallow({-504,S*1434.,0},S*84.,0);
        Swallow({-341,S*2048.,0},0.,0);
        Swallow({3902,S*492.,512},S*88.,1);
        Swallow({4107,S*937.,512},S*13.,1);
        Swallow({4710,S*1024.,512},0.,1);
        Swallow({7452,S*919.,1024},S*-34.,1);
    }
    Swallow({7830,-1920,1024},45.,1);
    Swallow({8185,-1568,1024},55.,1);
    for(int I=0;I<3;++I){
        // Paired coin inlays are the quiet clue for a hidden locker.
        const FVector Clue=P.Secret[I]+(I==0?FVector(0,-641,0):I==1?FVector(0,678,0):FVector(-538,0,0));
        for(int S:{-1,1}){
            const auto C=Clue+(I<2?FVector(54.*S,0,0):FVector(0,54.*S,0));
            Box(C+FVector(0,0,2),{58,58,1.6},Steel|Round);
            Box(C+FVector(0,0,3),{48,48,1.1},Stripe|Round);
            Box(C+FVector(0,0,3.9),{19,19,.56},Lamp|Round|QuietStrip);
        }
    }
    for(auto Q:P.Goal)Y.Sites.Add(Q);
}
}
