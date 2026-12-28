    // The channels broaden into shallow stone-edged lily pools in the
    // west ward. Broad landing pads have a different surface language:
    // scalloped honeycomb inserts and storm-blue armoured vane covers.
    auto Terrazzo=[&](BasinPlan::EProp K,FVector C,double ZScale){
        Art.Group[K].Emplace(FRotator::ZeroRotator.Quaternion(),C,FVector(1.,1.,ZScale));
    };
    for(auto T:P.Tiles)if(T.Z>900.){
        Terrazzo(BasinPlan::Pearled,T,.60);
        if(FMath::Abs(T.X)>6500.||T.Y>7750.||T.Y<2850.)Kit(BasinPlan::Lightning,T,0.,.92);
    }else if(T.X>=0.&&T.Y>2600.)Terrazzo(BasinPlan::Comb,T,.71);
    for(int S:{-1,1}){
        for(int J=0;J<8;++J){
            for(double Lane:{1120.,3140.,7130.}){
                if((Lane>3100.&&Lane<4000.&&J%3==0)||(Lane>7100.&&J==0))continue;
                FVector A(S*Lane,-1580.-J*1024.,0.);
                Terrazzo(BasinPlan::Water,A,.64);
                if(Lane>3100.&&J%2)Kit(BasinPlan::Lily,A,J*35.,1.);
            }
        }
    }
    // A beached nursery skiff, spare boats in the dark and a working
    // catchment stack beside the old boathouse. The crew may walk right
    // around the boat; its timber legs, ribs and cargo are not pickups.
    auto Skiff=[&](FVector At,double Yaw){
        Kit(BasinPlan::Skiff,At,Yaw);
        Y.Frame(At,Yaw);
        Box({0,0,67},{580,171,134},Panel|Solid|TicketProxy);
        Y.Frame(FVector::ZeroVector,0.);
    };
    auto Station=[&](FVector At,double Yaw,BasinPlan::EProp Type){
        Kit(Type,At,Yaw);
        Y.Frame(At,Yaw);
        const bool Water=Type==BasinPlan::Pump;
        const double H=Water?423.:344.;
        Box({0,0,H*.5},{209,Water?224.:267.,H},Steel|Solid|TicketProxy);
        Y.Frame(FVector::ZeroVector,0.);
    };
    Skiff({2200,-8880.,0},0.);
    Skiff({7250.,4330.,0},90.);
    Skiff({-5770.,2630.,0},0.);
    Skiff({-6550.,-6140.,0},90.);
    for(auto V:{FVector(-3880,-3630,0),FVector(2590,-3030,0),FVector(-2370,-6560,0)})
        Station(V,V.X<0?0.:180.,BasinPlan::Pump);
    Station({3640,7560,512},-90.,BasinPlan::Press);
    Station({6850,3220,512},180.,BasinPlan::Press);
    Station({2950,4230,512},0.,BasinPlan::Press);
    Station({5360,4680,0},90.,BasinPlan::Press);
    Station({-4820,3320,1024},90.,BasinPlan::Inductor);
    Station({-7160,4430,1024},0.,BasinPlan::Inductor);
    Station({-4190,6620,1024},-90.,BasinPlan::Inductor);
    Station({-6090,3520,0},180.,BasinPlan::Inductor);
    // The raised docks have different edges. Freighters walk beneath
    // honey-lantern racks. Sky ribbons pull from Stormcrown's outer posts.
    for(auto X:{-6590.,-3240.}){
        const auto V=FVector(X,7840.,1024.);
        Kit(BasinPlan::Fin,V,0.,1.);
        Kit(BasinPlan::Kite,V+FVector(0,0,707.),X*.083,1.);
        Box(V+FVector(0,0,314),{173,173,628},Panel|Solid|TicketProxy);
    }
    for(double YPos:{2944.,3968.,4992.,6016.,7040.}){
        for(int S:{-1,1}){
            if(YPos==6016.&&S>0)continue;
            const auto A=FVector(S*7900.,YPos,0.);
            Stud(A,1370.,115.);
            if(YPos<7040.&&!(YPos==4992.&&S>0))Kit(BasinPlan::Hawser,A+FVector(0,512,1330.),0.);
            Kit(S>0?BasinPlan::Pomelo:BasinPlan::Lichen,A+FVector(0,0,1374.),YPos*.22,S>0?.88:1.26);
        }
    }
    for(int K:{-1,1}){
        for(int J=0;J<4;++J){
            const double X=K*(820.+J*914.);
            auto V=FVector(X,-10090.,0);
            Kit(BasinPlan::Wildrice,V,0.,1.);
        }
        for(double YPos:{-3000.,-4630.,-7350.,-8700.}){
            const auto V=FVector(K*3810.,YPos,0.);
            Kit(BasinPlan::Wildrice,V,90.,.95);
            Box(V+FVector(0,0,41.),{208,848,82},Panel|Solid|TicketProxy);
        }
    }
    // Salvage ropes, glazed leaf plates and a line of luminous grafts
    // mark the winding path to the underdeck botanical archive.
    for(int K:{-1,1})for(int J=0;J<4;++J){
        auto A=FVector(K*5970.,2720.+J*1300.,0.);
        Terrazzo(BasinPlan::Pearled,A,.6);
        Kit(BasinPlan::Lightning,A,12.*K,.92);
    }
