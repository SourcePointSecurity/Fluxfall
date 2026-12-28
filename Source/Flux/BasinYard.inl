// The Hanging Estuary. A suspended nursery, two working docks and
// a walkable, sheltered freight route down on the maintenance floor.
namespace FluxArena
{
static void RaiseEstuary(FYard& Y,BasinPlan::FScenery& Art)
{
    auto& P=Art.Site;
    Y.District=0;Y.ShrineId=0;Y.Coast=true;Y.CloudFarm=true;Y.Mood=0;Y.Climate=Orbital;
    Y.Frame(FVector::ZeroVector,0.);
    auto Box=[&](FVector C,FVector D,int Kind){Y.Shape(C,D,Kind);};
    auto Kit=[&](BasinPlan::EProp Part,FVector At,double Angle=0.,double Scale=1.){
        Art.Group[Part].Emplace(FRotator(0,Angle,0).Quaternion(),At,FVector(Scale));
    };
    Box({0,0,-94},{21032,21032,188},Deck|Solid);
    // Subdued expansion seams. Gold feeder channels trace high ground.
    for(int I=-20;I<=20;++I){
        Box({I*512.,0,.17},{6,20980,.24},Panel|Distant);
        Box({0,I*512.,.56},{20980,6,.18},Panel|Distant);
    }
    Box({0,0,-3940},{136000,136000,68},Steel|Distant);
    auto Ramp=[&](FVector Low,FVector Axis,bool Upper){
        const FVector High=Low+Axis*2048.+FVector(0,0,512);
        P.Ramps.Add({Low,High});
        Highline::FSpan R;
        R.Layer=Upper?4:2;R.Center=Low;R.Axis=Axis;R.Width=448;
        Y.Spans.Add(R);
        const double Yaw=Axis.X>.5?0.:Axis.X<-.5?180.:Axis.Y>.5?90.:-90.;
        Y.Frame(Low,Yaw);
        const double Long=FMath::Sqrt(2048.*2048.+512.*512.);
        const double Pitch=14.03624346792648;
        const double Depth=Upper?64.:556.;
        Y.Shape({1024.+Depth*256./Long,0,256.-Depth*1024./Long},{Long,904,Depth},
            Deck|HighDeck|Solid,FRotator(Pitch,0,0));
        for(int K=0;K<5;++K){
            const double X=406.*K+310.;
            Art.Group[BasinPlan::Risers].Emplace(Y.Facing*FRotator(Pitch,0,0).Quaternion(),
                Low+Axis*X+FVector(0,0,X*.25+1.2),FVector(1.));
        }
        if(!Upper)Box({2110,0,224},{115,904,448},Panel|Solid|HighDeck);
        else Y.Roofs.Cover(Low+Axis*1024.+FVector(0,0,720),Axis.X==0.?FVector(452,1024,132):FVector(1024,452,132));
        for(int S:{-1,1}){
            for(int I=0;I<8;++I){
                const double X=I*256.+128.,H=.25*X;
                const double Wall=Upper?198.:H+109.;
                Box({X,S*478.,H+109.-Wall*.5},{256,62,Wall},I%2?Hull:Enamel|QuietStrip);
                Box({X,S*478.,H+109.-Wall*.5},{256,62,Wall},Hull|Solid|TicketProxy);
                Box({X,S*445.,H+67.},{58,5,16},I%2?Panel:Lamp);
                if(!(I%2))Box({X,S*478.,H+128.},{53,54,58},Panel);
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

    // Separate westbound routes to the farms, eastern service stairs,
    // and two bridge pairs. The crown can be approached from both sides.
    for(double X:{1024.,3072.,7168.})Ramp({X,0,0},{0,1,0},false);
    Ramp({0,9216,0},{0,-1,0},false);
    Ramp({9728,5632,0},{-1,0,0},false);
    for(double X:{-3072.,-7168.}){
        Ramp({X,-3072,0},{0,1,0},false);
        Ramp({X,0,512},{0,1,0},true);
    }
    for(double V:{3584.,6656.})Ramp({-512,V,512},{-1,0,0},true);
    auto Tile=[&](int I,int J,bool Upper){P.Tiles.Add({1024.*I,512.+J*1024.,Upper?1024.:512.});};
    for(int I=0;I<=7;++I)for(int J=2;J<=7;++J){
        if((I==0&&J==7)||(I==1&&J==7))continue;
        Tile(I,J,false);
    }
    for(int I=-7;I<=-3;++I){
        Tile(I,-1,false);
        for(int J=2;J<=7;++J)Tile(I,J,true);
    }
    for(int I=-6;I<=-4;++I)Tile(I,8,true);
    for(const auto& C:P.Tiles){
        const bool Crown=C.Z>900.;
        Highline::FSpan DeckSite;DeckSite.Center=C;DeckSite.Layer=Crown?3:1;
        Y.Spans.Add(DeckSite);
        const auto Mid=C-FVector(0,0,32);
        Box(Mid,{1024,1024,64},Crown?Hull|Solid|HighDeck:Deck|Solid|HighDeck);
        Y.Roofs.Cover(Mid,{512,512,32});
        for(int S:{-1,1}){
            Box(C+FVector(0,244.*S,.59),{1019,6,.48},Crown?Deck:Panel);
            Box(C+FVector(244.*S,0,1.),{4,1020,.30},Crown?Deck:Panel);
            Box(Mid+FVector(0,S*479.,-38.),{1024,62,12},Panel);
        }
        for(FVector N:{FVector(1,0,0),FVector(-1,0,0),FVector(0,1,0),FVector(0,-1,0)}){
            const auto Gate=C+N*512.;
            bool Closed=true;
            for(auto Q:P.Tiles)if((Q-C-N*1024.).Size()<.01)Closed=false;
            for(auto R:P.Ramps)if((R.Low-Gate).Size()<.01||(R.High-Gate).Size()<.01)Closed=false;
            if(!Closed)continue;
            const bool Balcony=(N.Y<-.9&&(C.X==5120.||C.X==-5120.))||(N.X>.9&&C.Y==4608.);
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
                Kit(BasinPlan::Strut,Gate,N.X>.9?0.:N.X<-.9?180.:90.);
                Box({0,0,20},{58,1024,40},Hull|Solid);
                Box({0,0,101},{53,1024,20},Panel|Solid);
                Box({0,0,115},{59,1024,9},Stripe);
                for(int J=-1;J<=1;++J)Box({0,J*427.,70},{31,31,62},Enamel);
            }
            Y.Frame(FVector::ZeroVector,0.);
        }
    }
    // Rhythmic, load-bearing columns. Sight lines run through the two
    // wide flumes at grade. The whole southeast floor is walkable below.
    auto Stud=[&](FVector At,double H,double W){
        Box(At+FVector(0,0,H*.5),{W,W,H},Panel|Solid);
        for(int I:{0,1}){
            const double Z=I?H-44.:44.;
            Box(At+FVector(0,0,Z),{W+30,W+30,88},Steel|Solid);
            Box(At+FVector(0,0,Z),{W+35,W+35,23},Stripe);
        }
    };
    for(int S:{-1,1}){
        const double H=S>0?448.:960.;
        for(double X:{2612.,4560.,6600.})for(double A:{2260.,4096.,6144.,8100.}){
            Stud({S*X,A,0},H,132.);
            if(A<7700.)Kit(BasinPlan::Grille,{S*X,A,H-96.},S>0?180.:0.);
        }
        for(double X:{670.,1500.})for(double A:{2540.,4660.,6656.})if(S>0)Stud({X,A,0},448.,101.);
        for(double X:{-7230.,-5180.,-2770.})if(S<0)Stud({X,-795,0},448.,107.);
        for(double X:{-5830.,-4360.})if(S<0)Stud({X,9000,0},960.,130.);
    }
    auto Tree=[&](FVector At,double Size,double WindAngle,bool Alive){
        const double D=231.*Size;
        Box(At+FVector(0,0,67.*Size),{D,D,134.*Size},Steel|TicketProxy|Solid);
        Box(At+FVector(0,0,270.*Size),{79.*Size,79.*Size,306.*Size},Panel|Solid|TicketProxy);
        Kit(BasinPlan::Stem,At,WindAngle,Size);
        const FVector Pivot=At+FVector(0,0,413.*Size);
        if(Alive)Art.Sails.Emplace(FRotator(0,WindAngle,0).Quaternion(),Pivot,FVector(Size));
        else Kit(At.Z>900.?BasinPlan::Lichen:At.Z>400.?BasinPlan::Pomelo:BasinPlan::Grove,Pivot,WindAngle,Size);
    };
    auto Bed=[&](FVector At,double Angle,double Size=1.){
        Y.Frame(At,Angle);
        Box({0,0,47.*Size},{389.*Size,188.*Size,94.*Size},Panel|TicketProxy|Solid);
        Box({0,0,108.*Size},{300.*Size,141.*Size,31.*Size},Panel|TicketProxy|Solid);
        Kit(BasinPlan::Fern,At,Angle,Size);
        Y.Frame(FVector::ZeroVector,0.);
    };
    auto Wall=[&](FVector At,double H,double Angle){
        Y.Frame(At,Angle);
        Box({0,0,H*.5},{146,493,H},Hull|Solid);
        Box({0,0,H-10},{168,516,22},Enamel|Solid);
        Box({0,0,H*.24},{153,501,21},Stripe);
        if(H>140.)Kit(BasinPlan::Grille,At+FVector(0,0,H*.64),Angle,1.12);
        Y.Frame(FVector::ZeroVector,0.);
    };
    auto Stock=[&](FVector At,double Yaw){
        Y.Frame(At,Yaw);
        Box({0,0,68},{263,160,136},Panel|TicketProxy|Solid);
        Kit(BasinPlan::Crate,At,Yaw);
        Y.Frame(FVector::ZeroVector,0.);
    };
    // Landing canopy with a view between the gates to all three regions.
    for(int S:{-1,1}){
        for(int T:{-1,1}){
            const auto Foot=FVector(S*1310.,T*1420.,0.);
            if(S>0&&T>0)continue;
            Tree(Foot,1.21,S*47.,true);
        }
    }
    for(auto V:{FVector(-1700,-315,0),FVector(-1700,603,0),FVector(387,832,0),FVector(387,-544,0)})
        Stud(V,667.,108.);
    // A weather vane faces the charging bays at departure.
    Kit(BasinPlan::Glass,{-586,144,666},0.,1.48);
    Kit(BasinPlan::Basket,{-1440,536,808},15.,1.04);
    for(double A:{0.,90.,180.,270.})Kit(BasinPlan::Path,FRotator(0,A,0).RotateVector({424,0,0}),A,1.);
    for(double X:{-901.,850.})for(int J=0;J<6;++J)Box({X,-1964.-206.*J,1.01},{16,119,.88},Stripe);
    for(int I=0;I<9;++I)Box({1530.+I*705.,-683,1.13},{476,33,.77},Stripe);
    // Strong landmarks in silhouette. West is a ring of scoops, north
    // a suspended honey press, south a rotor with a lit split crown.
    for(int I=0;I<3;++I){
        const FVector At=Art.Works[I];
        Box(At+FVector(0,0,105),{436,436,210},Panel|Solid|TicketProxy);
        Box(At+FVector(0,0,321),{229,229,229},Steel|Solid|TicketProxy);
        for(double X:{-1.,1.}){
            const auto Point=At+FVector(X*145.,0,0);
            Box(Point+FVector(0,0,14),{78,429,28},Enamel|Solid);
        }
        const auto& W=P.Ward[I];
        const auto Foot=W.Start+(I==2?FVector(-313,-361,0):FVector(357.,330.,0.));
        Y.Frame(Foot,I==0?90.:I==1?-90.:180.);
        Box({0,0,168},{57,182,336},Panel|Solid|TicketProxy);
        Y.Frame(FVector::ZeroVector,0.);
        for(auto G:W.Goal)Y.Sites.Add(G);
        for(int J=0;J<3;++J){
            for(int K=0;K<=J;++K){
                Box(W.Goal[J]+FVector(-121.,K*47.-23.5*J,2),{26,26,3},Stripe|Round);
                Box(W.Goal[J]+FVector(-121.,K*47.-23.5*J,4),{15,15,1},Lamp|Round);
            }
        }
        for(int J=0;J<=I;++J){
            Box(W.Start+FVector(-150.,J*79.-39.5*I,2),{64,51,1},Steel);
            Box(W.Start+FVector(-150.,J*79.-39.5*I,3),{52,33,1},Stripe);
        }
    }
    // Rainharp. Tangled flumes circle a recessed lily basin. Rear hatch
    // and broken stream rails point through the forgotten propagators.
    for(int S:{-1,1}){
        for(int J=0;J<4;++J){
            auto A=FVector(S*(3180.+J*331.),-2520.-J*1032.,0);
            Kit(BasinPlan::Iris,A,42.+J*57.,.9+.04*J);
        }
        for(double YPos:{-2480.,-4060.,-6130.,-8430.}){
            if(S<0&&YPos==-2480.)continue;
            Tree({S*3490.,YPos,0},1.31,YPos*.1,YPos==-6130.);
        }
        Bed({S*1540.,-3690.,0.},90.,1.13);
        Bed({S*1210.,-6220.,0.},0.,1.);
        Bed({S*1380.,-8300.,0.},0.,1.3);
        Kit(BasinPlan::Iris,{S*2220.,-3100.,0},S*47.);
        Kit(BasinPlan::Reed,{S*2980.,-9240.,0},S*47.);
    }
    Wall({-2210,-4820,0},253.,90.);
    Wall({2060,-5700,0},122.,0.);
    Wall({910,-7220,0},176.,90.);
    Wall({-2740,-8210,0},215.,0.);
    Wall({-1060,-4760,0},124.,0.);
    Stock({3020,-7620,0},90.);
    Stock({-2860,-6430,0},0.);
    Stock({-610,-7830,0},0.);
    // Twin nursery sheds conceal a field specimen each. Both are open
    // at either end. Strapped drums, lights and flower cages tell a story.
    auto House=[&](FVector At,double Yaw){
        Y.Frame(At,Yaw);
        for(int S:{-1,1}){
            Box({0,S*632.,202.},{1960,91,404},Panel|Solid);
            Box({0,S*632.,406.},{1980,117,31},Stripe|Solid);
            Box({0,S*586.,42.},{1953,58,84},Bark|Solid);
            for(double X:{-810.,0.,810.}){
                Box({X,S*581.,234.},{102,129,463},Steel|Solid);
                Kit(BasinPlan::Basket,At+Y.Facing.RotateVector({X,S*425.,464}),Yaw,1.);
            }
            Kit(BasinPlan::Lintel,At+Y.Facing.RotateVector({S*890.,0,0}),Yaw,1.);
            Kit(BasinPlan::Barrel,At+Y.Facing.RotateVector({S*540.,S*409.,0}),Yaw);
            Box({S*540.,S*409.,76.},{250,178,152},Steel|Solid|TicketProxy);
        }
        Box({0,0,486},{2050,1443,39},Hull|Solid);
        Box({0,0,515},{2110,1477,16},Enamel);
        Y.Frame(FVector::ZeroVector,0.);
        Kit(BasinPlan::Glass,At+FVector(0,0,525.),Yaw);
        Kit(BasinPlan::Grille,At+FRotator(0,Yaw,0).RotateVector({0,622,220}),Yaw+90.,1.5);
    };
    House({4440,-8410,0},90.);
    House({-5320,-5120,0},0.);
    for(int S:{-1,1}){
        // Back route, tall gables and repeating sky rail. No cut corners
        // around the shelter approach or drift through a solid wall.
        Tree({S*6500.,-8340.,0},1.6,117.,false);
        Tree({S*8930.,-7210.,0},1.38,89.,false);
        Tree({S*8710.,-1120.,0},1.3,-81.,false);
        for(int J=0;J<4;++J){
            auto C=FVector(S*(6110.+J*598.),-7240.+J*1240.,0);
            Bed(C,J%2?90.:0.,1.4);
            Kit(BasinPlan::Reed,C+FVector(S*311.,0,0),35.);
        }
        Stock({S*8020.,-6910.,0},0.);
        Stock({S*9210.,-3650.,0},90.);
    }
    // Freight gallery on the shaded level. Paired clues and the survey
    // roses mark two side channels without revealing the find on the map.
    for(int S:{-1,1}){
        for(int J=0;J<4;++J){
            auto A=FVector(S*3990.,3060.+1030.*J,0.);
            if(J!=2)Kit(BasinPlan::Iris,A,J*24.,.97);
            const auto B=FVector(S*2830.,7230.-1030.*J,0.);
            if(J==1||J==3)Stock(B,0.);
            if(J==0||J==2)Kit(BasinPlan::Barrel,B,90.);
            if(J==0||J==2)Box(B+FVector(0,0,76.),{178,250,152},Steel|Solid|TicketProxy);
        }
        Wall({S*5190.,3880,0},256.,90.);
        Wall({S*6020.,4700,0},245.,0.);
        Wall({S*6130.,6190,0},118.,90.);
        Stock({S*4850.,7650.,0},90.);
        Kit(BasinPlan::Ladder,{S*4640.,4096.,0},0.);
        Stock({S*6540.,7140.,0},0.);
        Bed({S*7480.,6840.,0},90.,.97);
        for(int J=0;J<6;++J){
            auto Q=FVector(S*5370.,2800.+J*988.,0.);
            for(int K:{-1,1})Box(Q+FVector(K*73.,0.,1.23),{17,841,.8},Bark|Distant);
            Box(Q+FVector(0,0,392),{62,600,24},Steel|Solid);
            Box(Q+FVector(0,0,379),{43,396,8},Lamp|QuietStrip);
        }
        Tree({S*8610.,1690,0},1.48,27.,true);
        Tree({S*8650.,8020,0},1.32,92.,false);
    }
    Stock({5890.,5040.,0},0.);
    Stock({-7170.,3380.,0},90.);
    // Honeyglass. Open promenade facing the cloud bank. Bright hanging
    // baskets trace the freight turntable and its two concealed landings.
    Tree({3810,6750,512},1.,28.,true);
    Tree({6110,4370,512},1.,74.,true);
    Tree({3050,5270,512},1.06,53.,false);
    Wall({3740,3900,512},201.,90.);
    Wall({5210,3500,512},129.,0.);
    Wall({6520,4910,512},258.,90.);
    Stock({4860,6180,512},0.);
    Stock({2760,7320,512},0.);
    Bed({3890,5760,512},90.,.95);
    Bed({5660,6120,512},0.,1.14);
    for(double X:{1940.,3200.,4430.}){
        const FVector A(X,4512.,512.);
        if(X==4430.)continue;
        Kit(BasinPlan::Iris,A,X*.1,.85);
    }
    // Sun visors point east. Broad unsupported spans have steel ribs
    // under the floor and uninterrupted passage on both walking sheets.
    for(double YPos:{3584.,6656.}){
        for(double X:{-688.,-2090.}){
            const double Z=512.+(-X-512.)*.25;
            for(int J:{-1,1}){
                Stud({X,YPos+J*508.,Z},500.,72.);
                Kit(BasinPlan::Basket,{X,YPos+J*368.,Z+446.},13.,.79);
            }
            Kit(BasinPlan::Viaduct,{X,YPos,Z},0.);
        }
    }
    // The southern pad is wind-cut. Copperwork follows a turbine to a
    // projecting observation spur while the low beds are visible below.
    Bed({-4240,3670,1024},0.,1.1);
    Bed({-3700,5220,1024},90.,.93);
    Wall({-4970,5870,1024},202.,90.);
    Wall({-6390,3970,1024},168.,0.);
    Wall({-5750,7110,1024},232.,0.);
    Wall({-3280,7350,1024},121.,90.);
    Stock({-3940,7380,1024},0.);
    Stock({-6340,5140,1024},90.);
    Tree({-6180,8460,1024},1.,30.,true);
    Tree({-4180,8420,1024},1.,60.,true);
    for(auto X:{-4000.,-5940.}){
        const auto At=FVector(X,-489.,512.);
        Kit(BasinPlan::Iris,At,30.,.83);
    }
    for(int I=0;I<6;++I){
        auto A=P.Secret[I];
        auto D=FRotator(0,I==0?90.:I==2?180.:I==3?-90.:I==5?-90.:0.,0.);
        for(int K=0;K<3;++K){
            const auto Pos=A+D.RotateVector({302.+163.*K,K%2?38.:-38.,0});
            Kit(BasinPlan::Fruit,Pos,D.Yaw+145.,.74-.12*K);
        }
    }
#include "EstuaryBeds.inl"
#include "EstuaryWest.inl"
    // Outer catwalk and mooring posts. Passable areas stop where the
    // drainage gutters turn to floating islands below the cloud line.
    for(int I=0;I<4;++I){
        Y.Frame(FVector::ZeroVector,I*90.);
        Box({10420.,0,65.},{154,21000,130},Panel|Solid);
        Box({10420.,0,137.},{174,21000,14},Stripe);
        Box({10216.,0,1.},{188,20650,1.3},Steel);
        Box({10019.,0,1.},{32,20550,1.4},Stripe);
        for(int J=-6;J<=6;++J){
            const double V=J*1560.;
            Box({10412,V,183.},{172,163,134},Panel|Solid);
            Box({10412,V,236.},{180,176,20},Enamel);
            Box({10412,V,255.},{132,132,19},Lamp);
            Kit(BasinPlan::Rope,Y.Facing.RotateVector({10412,V,256}),I*90.);
        }
        for(int J=-5;J<=5;++J){
            const auto At=Y.Facing.RotateVector({12720.+(J*J%3)*1670.,J*2640.+I*510.,J%2?550.+314.*((J*J+I)%7):-1391.});
            Kit(BasinPlan::Shelf,At,11.*J,1.24+((J*J+I)%4)*.37);
            Kit(BasinPlan::Cloud,At-FVector(0,0,1500),J*49.,2.4);
            if(J%3==0)Kit(BasinPlan::Weather,At+FVector(0,0,411),I*90.+17.*J,1.2);
            if(J%2)Kit(BasinPlan::Shoal,At+FVector(0,0,365),I*79.,1.6);
        }
        for(int J=-3;J<=3;++J){
            const FVector Foothill=Y.Facing.RotateVector({28660.,J*7200.,-5780.+J*195.});
            Kit(BasinPlan::Cloud,Foothill,J*17.,8.3);
        }
    }
    Y.Frame(FVector::ZeroVector,0.);
}
}
