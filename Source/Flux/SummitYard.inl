// All deterministic cover uses the same solid batches as the campaign and
// is visible to both stock navigation and the stacked surface verification.
namespace FluxArena
{
static void RaiseSanctum(FYard& Y,int Override,SummitPlan::FAssembly& Art)
{
    const int Z=Override%3;
    const bool Ascending=SummitPlan::Live(Override);
    const auto Court=SummitPlan::Center(Z);
    Y.ShrineId=Z;
    // A plain climate host. Never select a district's machines, spawns or deck here.
    Y.District=0;
    Y.Climate=Z==0?Orbital:Z==1?Foundry:Ward;
    Y.Mood=Z==1?1:0;
    Y.Frame(FVector::ZeroVector,0);
    Y.Shape({0,0,-50},{21400,21400,100},Deck|Solid);
    for(int I=-17;I<=17;++I)
    {
        Y.Shape({600.*I,0,.09},{6,21000,.06},Panel|Distant);
        Y.Shape({0,600.*I,.1},{21000,6,.06},Panel|Distant);
    }
    // The bosses' 24 m radius is kept free right up to airborne clearance.
    // Three bands indicate distance, with breaks that point at escape routes.
    for(int I=0;I<64;++I)
    {
        const double A=I*6.283185307179586/64.;
        const FVector R(FMath::Cos(A),FMath::Sin(A),0.);
        const FRotator Rot(0,I*5.625,0);
        for(int J=0;J<3;++J)
        {
            const double Radius=905.+730.*J;
            const int Tone=(I%8==0?Stripe:(I+J)%4==0?Hull:Panel);
            Y.Shape(Court+R*Radius+FVector(0,0,.36+J*.11),
                {double(I%8?13:61),Radius*.086,.15},Tone|Distant,Rot);
        }
        if(I%2==0)
            Y.Shape(Court+R*2515.+FVector(0,0,.86),{double(I%8?64:128),14,.12},Enamel|Distant,Rot);
    }

    // The paired firing galleries are paths in both directions. Changing the
    // visual index locally avoids dressing the ramps with an old district crown.
    int DeckIndex=0;
    auto Ridge=[&](FVector At,int Yaw,bool Long)
    {
        Y.District=FluxDriftDistrictCount;
        Y.Overlook(At,Yaw,DeckIndex++,Long);
        Y.District=0;
        Y.Frame(FVector::ZeroVector,0);
    };
    auto Post=[&](FVector P,double Bearing,double Magnitude=1.)
    {
        Y.Frame(P,0);
        // The opaque plinth is exactly 382 x 382. Crown decoration begins above the shoulder.
        Y.Shape({0,0,70},{382,382,140},Steel|Solid);
        Y.Shape({0,0,143},{385,385,9},Stripe|Distant);
        Y.Shape({0,0,82},{388,388,20},Hull|Distant);
        Y.Shape({0,0,53},{398,398,8},Carbon);
        Y.Shape({0,0,664},{291,291,1040},Carbon|Solid|Round);
        Y.Shape({0,0,1168},{296,296,32},Steel|Round);
        Art.Buttress.Emplace(FRotator(0,Bearing,0).Quaternion(),P+FVector(0,0,147),FVector(1.42,1.42,1.28));
        Y.Shape({0,0,1230},{365,365,108},Hull|Round);
        Y.Shape({0,0,1304},{377,377,40},Stripe|Round|Distant);
        Y.Shape({0,0,1329},{336,336,13},Beacon|Round|Distant|QuietStrip);
        Y.Shape({0,0,1360.+Magnitude*244.},{205,205,Magnitude*490.},Steel|Round);
        Y.Shape({0,0,1360.+Magnitude*490.},{255,255,44},Enamel|Round);
    };
    auto Bench=[&](FVector P,double Yaw,double H,double Width)
    {
        Y.Frame(P,Yaw);
        const int PaintId=Z==1?Steel:Hull;
        Y.Shape({0,0,H*.5},{Width,172,H},PaintId|Solid);
        Y.Shape({0,0,13},{Width+4,181,26},Carbon);
        Y.Shape({0,0,H-9},{Width+7,178,19},Enamel);
        for(int S:{-1,1})
        {
            Y.Shape({0,S*86.5,H*.43},{Width*.81,4,H*.41},Panel|Distant);
            Y.Shape({0,S*89.,H*.6},{Width*.72,2,6},Stripe);
            for(int J:{-1,1})
                Y.Shape({J*(Width*.5-26),S*88.,H*.5},{24,7,H*.73},Carbon|Detail);
        }
    };
    // Shaded refuge with a window slit on each side, open ends, loot in the centre.
    auto Lodging=[&](FVector At,int Yaw)
    {
        Y.Frame(At,Yaw);
        Y.Rects.Add({At,Y.Facing.RotateVector(FVector(1060,748,0)).GetAbs(),2});
        Y.MapKind=1;
        for(int S:{-1,1})
        {
            for(int T:{-1,1})
            {
                Y.Shape({S*749.,T*735.,293.},{649,100,586},Hull|Solid);
                Y.Shape({S*1036.,T*488.,293.},{94,408,586},Steel|Solid);
                Y.Shape({S*1086.,T*494.,327.},{8,43,406},Stripe|Distant);
                Y.Shape({S*1086.,T*304.,247.},{12,31,143},Beacon|QuietStrip);
                Y.Shape({S*1015.,T*525.,109.},{164,461,218},Panel|Solid);
            }
            Y.Shape({S*1036.,0,497.},{94,594,178},Carbon|Solid);
            Y.Shape({0,S*735.,49.},{868,102,98},Steel|Solid);
            Y.Shape({0,S*735.,429.},{868,102,314},Hull|Solid);
            Y.Shape({0,S*735.,94.},{851,115,12},Stripe);
            Y.Shape({0,S*735.,289.},{851,117,17},Carbon);
            Y.Shape({0,S*615.,561.},{1548,21,15},Lamp|QuietStrip);
            Art.Screen.Emplace((Y.Facing*FRotator(0,S>0?-90.:90.,0).Quaternion()),
                At+Y.Facing.RotateVector(FVector(0,S*682.,303.)),FVector(1.));
        }
        Y.Shape({0,0,618.},{2260,1640,68},Carbon|Solid);
        Y.Shape({0,0,678.},{2170,1550,52},Enamel);
        Y.Shape({0,0,719.},{2120,1500,30},Steel|Distant);
        Y.MapKind=0;
        Art.Dish.Emplace(FRotator(0,Yaw,0).Quaternion(),At+FVector(0,0,734.),FVector(1.33));
    };
    auto Overhead=[&](FVector P,double Bearing,FVector Size)
    {
        Art.Canopy.Emplace(FRotator(0,Bearing,0).Quaternion(),P,Size);
    };
    // Gate and campaign relay branches. Keep all four timed flanks outside
    // the landing zone, clear of ramps, and safely separated from the seals.
    Y.Sites.Add({-1240,-268,0});
    for(int J:{-1,1})for(int S:{-1,1})
    {
        const FVector P(J*5180.,S*2880.,0);
        Y.Sites.Add(P);
        Y.Rects.Add({P,{424,424,0},3});
    }

    // Both campaign sides have different playable paths. The phase changes
    // keep the boss and seal spaces fixed, including when a sector is retried.
    const double Flip=Y.Random.RandRange(0,1)?-1.:1.;
    for(int S:{-1,1})
    {
        for(int X:{-1,1})
        {
            const double R=Y.Random.FRandRange(-170.f,170.f);
            Lodging({X*7330.+R,S*7350.,0},Z==1?90:0);
        }
        Lodging({-1460.+Y.Random.FRandRange(-370.f,370.f),S*7540.,0},Z==0?0:90);
        Lodging({-7640.,S*1860.+Y.Random.FRandRange(-140.f,140.f),0},0);
        Bench({S*520.+60.,S*960.,0},0,114.,484.);
        Bench({-1570.,S*1720.,0},90,230.,622.);
        Bench({-4350.+Y.Random.FRandRange(-310.f,310.f),S*4930.,0},0,S*Flip>0?241.:114.,775.);
        Bench({-6500.,S*4390.,0},90,172.,544.);
        Bench({Y.Random.FRandRange(2300.f,3520.f),S*7710.,0},0,188.,897.);
        Bench({-4200.,S*7550.,0},90,242.,1070.);
        Bench({8460.,S*4480.,0},90,246.,795.);
        Bench({6240.,S*1840.,0},90,S*Flip>0?233.:129.,576.);
        Bench({Y.Random.FRandRange(2930.f,3510.f),S*2830.,0},0,S*Flip<0?222.:124.,698.);
    }
    for(int K=0;K<4;++K)
    {
        Y.Frame(FVector::ZeroVector,K*90.);
        for(int I=-4;I<=4;++I)
        {
            const double H=Y.Random.FRandRange(1380.f,2510.f);
            Y.Shape({10720.,I*2320.,H*.5},{376,431,H},Steel|Distant);
            Y.Shape({10620.,I*2320.,H-12.},{511,487,193},Hull|Distant);
            Y.Shape({10448.,I*2320.,H-116.},{127,321,30},Beacon|QuietStrip|Distant);
            const double D=I*2320.+1160.;
            if(I<4)
            {
                Y.Shape({10820.,D,400.},{380,2160,800},Carbon|Distant);
                const auto Q=FRotator(0,K*90.+180.,0);
                Art.Outer.Emplace(Q.Quaternion(),Y.Facing.RotateVector({10604.,D,790.}),FVector(1.94,2.,H/942.));
            }
        }
    }

    if(Z==0)
    {
        // Salt Cathedral. A sequence of shell vaults rises over the nave.
        // Side choirs are reachable from both ends of each cloister walk.
        for(int S:{-1,1})
        {
            Ridge({2990,S*4900.,0},0,Ascending||S*Flip<0);
            for(int K=0;K<4;++K)
            {
                const double X=K*2090.+60.;
                const double R=K==1||K==2?1.75:1.;
                Post({X,S*3780.,0},S>0?-90.:90.,R);
                if(S>0)Overhead({X,0,1210},0.,{1.8,7.56,3.8*R});
            }
            for(int K=0;K<2;++K)Post({1560.+K*3900.,S*6060.,0},S>0?-90.:90.);
            Bench({735.,S*2410.,0},90,182.,581.);
        }
        if(!Ascending)Ridge({-3580.,0,0},90,false);
        Post({8200.,-1550.,0},180.,1.7);
        Post({8200.,1550.,0},180.,1.7);
        Overhead({8200.,0,1180.},0.,{3.,3.1,5.5});
        Art.Hub={7930.,0.,1680.};
    }
    else if(Z==1)
    {
        // Hollow Dynamo. Twin electrode banks flank a falling, concentric
        // busway. The reverse slope is open to a ground-level attack line.
        Ridge({-3180.,0,0},90,true);
        Ridge({8190.,0,0},90,true);
        for(int S:{-1,1})
        {
            const double Turn=S>0?-90.:90.;
            if(!Ascending||S*Flip>0)Ridge({3110.,S*6080.,0},0,false);
            else
            {
                Bench({2450.,S*5990.,0},90,185.,404.);
                Bench({3930.,S*5850.,0},90,278.,622.);
            }
            Post({-720.,S*3920.,0},0.,1.9);
            Post({3020.,S*3950.,0},Turn,2.2);
            Post({6400.,S*3570.,0},180.,2.);
            Post({6380.,S*1000.,0},180.,1.);
            if(S>0)Overhead({3020.,0.,1290.},0.,{2.7,7.9,4.1});
            Overhead({1140.,S*3935.,1280.},90.,{2.,3.74,2.1});
            Overhead({4700.,S*3760.,1280.},90.-S*6.452,{2.,3.3814,1.72});
            Bench({4480.,S*4420.,0},90,158.,740.);
            Bench({1750.,S*4280.,0},0,110.,792.);
            Bench({60.,S*2380.,0},90,266.,836.);
        }
        Overhead({6380.,0.,1320.},0.,{2.8,2.,3.2});
        Art.Hub={6160.,0.,1720.};
    }
    else
    {
        // Celestial Loom. The common observatory surrounds an asymmetric,
        // open-air spindle. A broken staircase of staggered firing galleries
        // leads up either side, leaving one wide ground-level return.
        Ridge({-3980.,0,0},90,false);
        for(int S:{-1,1})
        {
            Ridge({S*Flip>0?1660.:4440.,S*4780.,0},0,Ascending&&S*Flip>0);
            const double T=S>0?-90.:90.;
            Post({-550.,S*3050.,0},T,1.4);
            Post({3560.,S*3730.,0},T,1.6);
            Post({7180.,S*2630.,0},180.,1.4);
            if(S>0)Overhead({-550.,0,1260.},0.,{1.9,6.1,2.4});
            if(S>0)Overhead({3560.,0,1320.},0.,{2.2,7.46,4.3});
            if(S>0)Overhead({7180.,0,1320.},0.,{2.4,5.26,3.2});
            Bench({500.,S*5820.,0},0,178.,625.);
            Bench({5260.,S*6110.,0},90,112.,588.);
            Bench({410.,S*2330.,0},0,226.,535.);
        }
        if(!Ascending)Ridge({8350.,0.,0},90,false);
        Art.Hub={6910.,0.,1930.};
    }
    // Distinct skylines behind the retaining wall. These are instanced trim,
    // with no pawn blocking, cast shadows, physics or tick allocation.
    if(Z==0)
    {
        // Scalloped bone arches framing the sea. Pairs of broken capillaries
        // converge on the nave, leaving the lower inside edge view open.
        for(int S:{-1,1})for(int K=0;K<3;++K)
        {
            const double X=K*2090.+60.;
            const double Crest=K==1||K==2?2070.:1750.;
            for(int I=0;I<2;++I)
            {
                const double Next=K==2?1750.:2070.;
                const double Depth=I==0?432.:369.;
                Y.Frame({X,S*(3780.+I*42.),0.},-90.);
                const auto P0=[&](double A){return FVector(0.,2090.*A,Crest+(Next-Crest)*A+FMath::Sin(A*3.14159265)*Depth);};
                for(int J=0;J<12;++J)
                {
                    const auto A=P0(J/12.),B=P0((J+1)/12.);
                    const auto Delta=B-A;
                    const auto Tilt=FMath::RadiansToDegrees(FMath::Atan2(-Delta.Z,Delta.Y));
                    Y.Shape((A+B)*.5,{I==0?64.:28.,FMath::Sqrt(Delta.Y*Delta.Y+Delta.Z*Delta.Z)+8.,I==0?106.:39.},
                        (I==0?Hull:Stripe)|Distant,FRotator(0,0,Tilt));
                }
                Y.Shape({0,0,Crest-190.},{60,81,432.},Hull|Distant);
            }
        }
        for(int S:{-1,1})for(int I=-3;I<=3;++I)
        {
            Y.Frame({I*3180.,S*16400.,0},0.);
            const double H=3700.+S*237.*I;
            Y.Shape({0,0,H*.5},{1530,1450,H},Hull|Round|Distant);
            for(int K=0;K<5;++K)
            {
                Y.Shape({0,0,H+K*184.},{1660.-K*286.,1660.-K*286.,185.},(K==2?Stripe:Enamel)|Round|Distant);
            }
        }
    }
    else if(Z==1)
    {
        // Vertical battery. The farther banks continue above the exhaust
        // galleries so even a floor view places the player low in the shaft.
        for(int Side=0;Side<4;++Side)
        {
            Y.Frame(FVector::ZeroVector,Side*90.);
            for(int I=-3;I<=3;++I)
            {
                const double H=4340.+(I%2)*1440.+(Side%2)*910.;
                const double Shift=I*3580.;
                Y.Shape({14380.,Shift,H*.5},{2860,2860,H},Carbon|Distant|Round);
                for(int J=0;J<9;++J)
                {
                    Y.Shape({14380.,Shift,H-J*305.},{3086,3086,183},(J%2?Steel:Hull)|Round|Distant);
                    Y.Shape({14380.,Shift,H-J*305.-94.},{3042,3042,34},(J==4?Lamp|QuietStrip:Stripe)|Round|Distant);
                }
                Y.Shape({12840.,Shift,H*.5},{234,208,H+240},Steel|Distant);
                Y.Shape({12698.,Shift,H*.5},{57,83,H+188},Stripe|Distant);
            }
            for(int I=0;I<2;++I)
                Y.Shape({11960.,0,2860.+I*1520.},{387,25200,300},Steel|Distant);
        }
    }
    else
    {
        // A spherical plotting surface stands behind the flying boss.
        // Great circles use continuous tangents around Z. Star chart orbits
        // retain an empty angular band above the first read of the gate.
        for(int K=0;K<5;++K)
        {
            const double R=11000.-K*1090.;
            const double Zed=2740.+K*1220.;
            for(int I=0;I<48;++I)
            {
                const double Theta=(I+.5)*6.283185307/48.;
                Y.Frame({R*FMath::Cos(Theta),R*FMath::Sin(Theta),Zed},(I+.5)*7.5);
                Y.Shape({0,0,0},{60,R*.13137,53},(K%2?Stripe:Steel)|Distant);
                if(I%2==0)Y.Shape({0,0,-99},{54,46,177},Enamel|Distant);
                if(I%6==0)Y.Shape({0,0,-222},{163,163,159},(K%2?Beacon|QuietStrip:Stripe)|Distant|Round);
            }
        }
        for(int I=0;I<150;++I)
        {
            const double Theta=I*2.399963;
            const double R=11800.+I%7*1140.;
            const double Zed=2560.+(I*2491)%8800;
            const double Size=I%9==1?57.:23.;
            Y.Frame({R*FMath::Cos(Theta),R*FMath::Sin(Theta),Zed},I*137.);
            Y.Shape({0,0,0},{Size,Size,Size},(I%3?Enamel:Beacon|QuietStrip)|Distant);
        }
    }
    Y.Frame(FVector::ZeroVector,0);
    // A pair of suspended trunnions carry the dial and the four loose
    // fabric panels. Everything lives well above the tallest enemy.
    Y.Frame(Art.Hub,0);
    Y.Shape({0,0,710},{92,2574,96},Steel|Distant);
    Y.Shape({-48,0,743},{8,2484,13},Stripe|Distant);
    for(int J:{-1,1})
    {
        const FVector BaseColumn(Z==0?8200.:Z==1?6380.:7180.,J*(Z==0?1550.:Z==1?1000.:2630.),1286.);
        const FVector Top=Art.Hub+FVector(0.,J*1170.,710.);
        const FVector Tail=BaseColumn-Top;
        Y.Frame((BaseColumn+Top)*.5,0);
        const double Length=FMath::Sqrt(Tail.X*Tail.X+Tail.Y*Tail.Y+Tail.Z*Tail.Z);
        const FRotator Angle(FMath::RadiansToDegrees(FMath::Atan2(Tail.Z,FMath::Sqrt(Tail.X*Tail.X+Tail.Y*Tail.Y))),
            FMath::RadiansToDegrees(FMath::Atan2(Tail.Y,Tail.X)),0.);
        Y.Shape({0,0,0},{Length+22.,69.,71.},Steel|Distant,Angle);
        Y.Frame(Art.Hub,0);
        for(double T:{755.,1035.})
        {
            Y.Shape({-155.,J*T,695.},{346,52,56},Carbon|Distant);
            Y.Shape({-312.,J*T,675.},{61,79,50},Stripe|Distant);
        }
        Y.Shape({0.,J*427.,548.},{66,74,248},Carbon|Distant);
        Y.Shape({0.,J*1210.,0.},{44,102,1380},Steel|Distant);
        Y.Shape({-7.,J*1210.,-657.},{104,156,46},Enamel|Distant);
        Y.Shape({-8.,J*1210.,-609.},{120,188,32},Beacon|Distant|QuietStrip);
    }
    Y.Frame(FVector::ZeroVector,0);
    // No ground obstruction from the central motif, or from the ring markers.
    // Optional route data is maintained independently of the expedition seals.
}
}
