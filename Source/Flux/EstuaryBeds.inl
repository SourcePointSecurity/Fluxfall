    // Irrigation paths. Every tiled channel is capped with a slip-free
    // walkable grate. Grade changes are confined to the actual stairs.
    auto Row=[&](FVector Start,FVector D,int Runs,double Width){
        const double Yaw=D.X==0.?90.:0.;
        for(int J=0;J<Runs;++J){
            const auto C=Start+D*(1024.*J);
            Art.Group[BasinPlan::Stream].Emplace(FRotator(0,Yaw,0).Quaternion(),C,FVector(1.,Width,1.));
        }
    };
    for(int K:{-1,1}){
        Row({K*648.,-2048.,0},{0,-1,0},7,1.36);
        Row({K*2576.,-4300.,0},{0,-1,0},4,1.);
        Row({K*8490.,-8192.,0},{0,1,0},9,1.55);
        Row({K*8690.,7168.,0},{0,-1,0},3,.81);
        Row({K*4910.,3100.,0},{0,1,0},5,.72);
        Row({K*1024.,3190.,0},{0,1,0},4,1.48);
        for(int J=0;J<7;++J)Kit(BasinPlan::Drain,{K*1970.,2640.+J*960.,0},90.);
        for(int J=0;J<6;++J){
            Kit(BasinPlan::Delta,{K*1440.,-2520.-1180.*J,0},J*17.,1.16);
            Kit(BasinPlan::Delta,{K*7540.,-2980.-1100.*J,0},J*27.,1.21);
        }
        for(int J=0;J<3;++J){
            const double X=K*(2950.+J*1860.);
            Row({X,2580.,K>0?512.:1024.},{0,1,0},5,.54);
            Kit(BasinPlan::Drain,{X,5880.,K>0?512.:1024.},90.);
        }
        for(int J=0;J<5;++J){
            const double X=1740.+1040.*J;
            Kit(BasinPlan::Drain,{X*K,-8230.,0},0.);
            Kit(BasinPlan::Drain,{X*K,-9380.,0},0.);
        }
    }
    for(auto& W:P.Ward)Kit(BasinPlan::Court,W.Elite,5.,1.29);
    Kit(BasinPlan::Court,P.Arrival,0.,1.83);
    // Hanging trusses remain above all non-boss silhouettes. Independent
    // colonnades frame the entries and continue beneath the eastern walk.
    auto Arcade=[&](FVector At,double Yaw){
        Y.Frame(At,Yaw);
        Kit(BasinPlan::Gantry,At,Yaw);
        Kit(BasinPlan::Vine,At+FVector(0,0,641),Yaw);
        for(int K:{-1,1}){
            Box({0,K*524.,328.},{124,134,656},Steel|Solid|TicketProxy);
            Box({0,K*530.,52.},{171,191,104},Panel|Solid);
        }
        Box({0,0,635.},{134,1170,42},Steel|Solid|TicketProxy);
        Y.Frame(FVector::ZeroVector,0.);
    };
    Arcade({0,-2310,0},90.);
    Arcade({-2390,-90,0},0.);
    Arcade({4790,-710.,0},0.);
    Arcade({-7450,-4490.,0},90.);
    Arcade({268.,5030.,512},0.);
    Arcade({5440.,6590.,512},90.);
    for(int S:{-1,1}){
        for(int K=0;K<6;++K){
            const double YPos=2560.+1024.*K;
            Kit(BasinPlan::Rib,{S*4570.,YPos,S>0?446.:953.},0.);
            if(K%2)Kit(BasinPlan::Vine,{S*4570.,YPos,S>0?448.:954.},0.,S>0?.53:1.24);
        }
        Kit(BasinPlan::Vine,{S*4960.,2052.,S>0?473.:977.},90.);
        Kit(BasinPlan::Vine,{S*3230.,2052.,S>0?473.:977.},90.);
    }
    auto Shoulder=[&](FVector At,double Yaw){
        Y.Frame(At,Yaw);
        Kit(BasinPlan::Hedge,At,Yaw);
        Box({0,0,38},{876,206,76},Panel|TicketProxy|Solid);
        Box({0,0,16},{900,219,31},Bark|Solid);
        Y.Frame(FVector::ZeroVector,0.);
    };
    for(double K:{-1.,1.}){
        for(int J=0;J<6;++J){
            Shoulder({K*9780.,-8840.+1390.*J,0},90.);
            Shoulder({K*(1350.+J*1530.),-9700.,0},0.);
        }
        Shoulder({K*2290.,-2870.,0},90.);
        Shoulder({K*1730.,-9300.,0},0.);
        Shoulder({K*4410.,-6660.,0},90.);
        Shoulder({K*6390.,-5370.,0},0.);
        Shoulder({K*2510.,9290.,0},0.);
        Shoulder({K*4890.,9500.,0},0.);
        Shoulder({K*7070.,9300.,0},0.);
    }
    Shoulder({1640.,3660.,512},90.);
    Shoulder({6330.,7670.,512},0.);
    Shoulder({-4070.,7890.,1024},0.);
    Shoulder({-7280.,4980.,1024},90.);
    // Giant pollinator orchids extend beyond the six o'clock rim, their
    // nearest roots anchored in real ceramic planters on the playable side.
    auto Orchid=[&](FVector A,double Size,double Spin){
        Kit(BasinPlan::Elder,A,Spin,Size);
        Kit(A.Y<0?BasinPlan::Bract:A.X<0?BasinPlan::Fulgur:BasinPlan::Orange,A+FVector(0,0,772.*Size),Spin+23.,Size);
        Box(A+FVector(0,0,103.*Size),{489.*Size,489.*Size,206.*Size},Panel|Solid|TicketProxy);
        Box(A+FVector(0,0,106.*Size),{563.*Size,563.*Size,211.*Size},Hull|Solid|Round);
        Box(A+FVector(0,0,175.*Size),{571.*Size,571.*Size,38.*Size},Stripe|Round);
        Box(A+FVector(0,0,455.*Size),{280.*Size,280.*Size,575.*Size},Panel|Solid|TicketProxy);
    };
    Orchid({-8470.,-5060.,0},1.86,117.);
    Orchid({8230.,-5060.,0},1.63,12.);
    Orchid({-2620.,-9300.,0},1.35,144.);
    Orchid({7620.,9160.,0},1.94,167.);
    Orchid({-9200.,4560.,0},1.57,34.);
    Orchid({4760.,-2560.,0},1.22,245.);
    for(int I=0;I<4;++I){
        Y.Frame(FVector::ZeroVector,I*90.);
        for(int J=0;J<4;++J){
            const FVector D=Y.Facing.RotateVector({13900.+897.*((I+J)%4),-7840.+J*5310.,-2320.});
            double Scale=2.76+.72*((3*I+J*2)%5);
            Kit(BasinPlan::Elder,D,30.*J,Scale);
            Kit(I==3?BasinPlan::Bract:I==2?BasinPlan::Fulgur:I==0?BasinPlan::Orange:BasinPlan::Bloom,D+FVector(0,0,784.*Scale),I*17.+J*114.,Scale);
        }
    }
    Y.Frame(FVector::ZeroVector,0.);
    for(auto X:{-6410.,-3860.}){
        const FVector Q(X,8820.,1024.);
        Kit(BasinPlan::Fin,Q,83.);
        Box(Q+FVector(0,0,312),{176,176,624},Panel|TicketProxy|Solid);
    }
