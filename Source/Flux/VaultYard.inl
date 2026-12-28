// Three approaches, three machines, three final chambers. The entire shell
// respects the four outer spawn lines. There is no collision on a moving part.
namespace FluxArena
{
static void RaiseVault(FYard& Y,int Id,VaultPlan::FSetting& Art)
{
    struct FPattern
    {
        FVector Start,Bridge,End,Secret,Left,Right,Engine;
        int Vertical;
        bool Long;
        int ChestFacing;
    };
    static const FPattern Rooms[]={
        // Spire. Split stairs, an easterly switchback and the open crown.
        {{2280,-960,0},{3950,-3130,360},{6220,1430,0},{6100,-4920,0},{3320,1850,0},{7490,-1310,0},{4010,260,0},0,false,90},
        {{1660,1490,0},{6070,300,360},{6910,-2080,0},{2810,4740,0},{3220,-2250,0},{2870,2770,0},{4140,0,0},1,true,-90},
        {{1600,-3100,0},{3200,4600,360},{6300,0,0},{6490,5430,0},{2660,-1570,0},{4270,1620,0},{6730,-3140,0},0,true,-90},
        // Bore. Furnace shoulders, an enclosed central rack, then twin extraction spurs.
        {{1710,1540,0},{3090,3370,360},{6740,-1770,0},{2860,-4930,0},{3940,105,0},{6780,1670,0},{4110,-1810,0},0,true,90},
        {{2140,-820,0},{4160,310,360},{6980,2120,0},{6450,-4460,0},{2960,2390,0},{6270,-1780,0},{4200,-3540,0},1,false,90},
        {{1300,-2620,0},{7190,0,360},{2430,2740,0},{1680,5390,0},{2300,1410,0},{4340,-1320,0},{4120,-3330,0},1,true,-90},
        // Locks. A thin pier opens onto a warehouse, then three parallel caissons.
        {{1410,-1490,0},{3100,860,360},{6180,-2130,0},{4960,4100,0},{3940,-1760,0},{7300,1840,0},{6700,630,0},0,false,-90},
        {{1800,1900,0},{3850,-2250,360},{7100,0,0},{2050,-4320,0},{3170,400,0},{6230,-1550,0},{6160,2380,0},1,false,90},
        {{1650,2930,0},{3200,-4350,360},{6300,0,0},{1260,5550,0},{2140,-1310,0},{4600,890,0},{6120,2930,0},0,true,-90}
    };
    const auto& H=Rooms[Id];
    auto& P=Art.Plan;
    P.Dungeon=Id/3;
    P.Room=Id%3;
    const int D=P.Dungeon;
    P.Goal[0]=H.Start;P.Goal[1]=H.Bridge;P.Goal[2]=H.End;
    P.Chest=H.Secret;Art.ChestYaw=H.ChestFacing;
    P.Guard[0]=H.Left;P.Guard[1]=H.Right;
    P.Exit={8780,0,0};
    Art.Machine=H.Engine;

    // Reset any deck climate selected by the parent campaign. Below-ground
    // is conveyed by descending ring courses and gallery height, never by
    // falsifying nav floor height.
    Y.District=0;Y.ShrineId=D;Y.VaultTheme=D;
    Y.Climate=D==0?Orbital:D==1?Foundry:Orbital;
    Y.Mood=D==1?1:0;
    Y.Frame(FVector::ZeroVector,0);
    Y.Shape({0,0,-50.},{21400,21400,100},Deck|Solid);
    const double Pitch=D==0?512.:D==1?624.:312.;
    for(int I=-34;I<=34;++I)
    {
        if(FMath::Abs(I*Pitch)>10496.)continue;
        Y.Shape({I*Pitch,0,.12},{D==2?13.:4.,21000,.08},Panel|Distant);
        if(D!=2||I%4==0)Y.Shape({0,I*Pitch,.23},{21000,5,.08},Panel|Distant);
    }
    for(int S:{-1,1})for(int K=0;K<17;++K)
    {
        const double X=K*517.+91.;
        Y.Shape({X,S*281.,.34},{503,16,.08},Panel|Distant);
        Y.Shape({X,S*281.,.46},{169,5,.07},Stripe|Distant);
    }

    // The arena center has its own floor trade mark. Low-contrast solid
    // inlays use straight courses to stay distinct from attack radii.
    if(P.Room==2)
    {
        const FVector Hub(3200,0,0);
        const int Parts=D==0?16:D==1?8:4;
        for(int I=0;I<Parts;++I)
        {
            Y.Frame(Hub,(360.*I)/Parts+(D==2?45.:0.));
            if(D==0)
            {
                const double Tip=I%2?1090.:1650.;
                Y.Shape({Tip*.5+118.,0,.82},{Tip-236.,29,.15},Panel|Distant);
                for(int S:{-1,1})
                {
                    Y.Shape({Tip*.76,S*65.,.85},{Tip*.48,16,.13},Panel|Distant,FRotator(0,S*(I%2?-14.:-9.),0));
                    Y.Shape({Tip*.53,S*123.,.88},{83,20,.13},Stripe|Distant,FRotator(0,45.*S,0));
                }
                Y.Shape({Tip+80.,0,1.},{84,84,.13},Panel|Distant,FRotator(0,45,0));
            }
            else if(D==1)
            {
                for(int J=0;J<6;++J)
                {
                    const double At=412.+J*227.;
                    Y.Shape({At,0,.78},{76,.65*At,.14},Panel|Distant);
                    Y.Shape({At+12,0,.98},{44,.4*At,.14},Deck|Distant);
                }
                Y.Shape({1760,0,.92},{176,1392,.21},Panel|Distant);
                for(int J:{-1,1})Y.Shape({1761,J*527.,1.05},{123,75,.1},Stripe|Distant);
            }
            else
            {
                Y.Shape({920,0,.8},{1310,64,.16},Panel|Distant);
                for(int S:{-1,1})
                {
                    Y.Shape({920,S*83.,.8},{1291,23,.16},Panel|Distant);
                    for(int J=0;J<4;++J)
                        Y.Shape({455.+J*311.,S*(226.+J*83.),.8},{169,43,.16},Panel|Distant,FRotator(0,48.*S,0));
                    Y.Shape({1610,S*229.,.89},{669,62,.17},Panel|Distant,FRotator(0,52.*S,0));
                }
            }
        }
        Y.Frame(FVector::ZeroVector,0);
    }
    auto Pillar=[&](double X,double A,double Height=960.)
    {
        Y.Frame({X,A,0},0.);
        Y.Shape({0,0,44},{318,318,88},Steel|Solid);
        Y.Shape({0,0,96},{321,321,16},Stripe|Distant);
        Y.Shape({0,0,104.+Height*.5},{218,218,Height},Carbon|Round|Solid);
        Y.Shape({0,0,Height+104.},{332,332,104},Hull|Round);
        Y.Shape({0,0,Height+163.},{340,340,24},Stripe|Round|Distant);
        Art.Stacks.Emplace(FRotator(0,90.,0).Quaternion(),FVector(X,A,100),FVector(1.,1.,Height/780.));
    };
    auto Beam=[&](double X,double A,double B,double Top)
    {
        Y.Frame({X,(A+B)*.5,Top},0);
        Y.Shape({0,0,0},{129,B-A+161.,82},Steel|Distant);
        Y.Shape({0,0,-44},{73,B-A,10},Stripe|Distant);
        Art.Branches.Emplace(FRotator(0,0.,0).Quaternion(),Y.Origin,FVector(1.45,(B-A)/1000.,1.63));
    };
    auto Shield=[&](double X,double A,double L,int Yaw,double Ht)
    {
        Y.Frame({X,A,0},Yaw);
        Y.Shape({0,0,Ht*.5},{L,153,Ht},Hull|Solid);
        Y.Shape({0,0,Ht-9},{L+5,161,21},Steel);
        Y.Shape({0,0,15},{L+8,164,32},Carbon);
        for(int S:{-1,1})
        {
            Y.Shape({0,S*77.,Ht*.68},{L*.88,5,12},Stripe|Distant);
            Y.Shape({0,S*77.,Ht*.47},{L*.79,4,Ht*.21},Panel|Detail);
        }
    };
    auto Stair=[&](FVector At,int Vertical,bool Long)
    {
        At.Z=0;
        Y.District=FluxDriftDistrictCount;
        Y.Overlook(At,Vertical*90,Id,Long);
        Y.District=0;
        Y.Frame(FVector::ZeroVector,0);
    };
    auto Wall=[&](double X,double A,double L,int Yaw,double Top)
    {
        Y.Frame({X,A,0},Yaw);
        Y.MapKind=1;
        Y.Shape({0,0,Top*.5},{L,120,Top},Steel|Solid);
        Y.MapKind=0;
        Y.Shape({0,0,Top-18.},{L+21.,142,42},Hull);
        const int Bays=FMath::Max(1,int(L/713.));
        for(int J=0;J<Bays;++J)
        {
            const double U=(J+.5)*L/Bays-.5*L;
            for(int S:{-1,1})
            {
                Y.Shape({U,S*61.,Top*.37},{L/Bays-24.,4,Top*.44},Hull|Distant);
                Y.Shape({U,S*66.,Top*.61},{L/Bays-32.,7,13},Stripe|Distant);
            }
        }
    };
    auto Door=[&](double X,bool IsEntrance)
    {
        // Door leaves slide along these beams, above the reachable opening.
        Y.Frame({X,0,0},0);
        for(int S:{-1,1})
        {
            Y.Shape({0,S*513.,426.},{185,242,852},Hull|Solid);
            Y.Shape({0,S*417.,149.},{224,67,298},Steel|Solid);
            Y.Shape({0,S*394.,457.},{184,21,722},Stripe);
            Y.Shape({0,S*391.,266.},{190,24,107},Beacon|QuietStrip);
            Y.Shape({0,S*530.,827.},{292,297,136},Carbon);
        }
        Y.Shape({0,0,706.},{182,820,304},Carbon|Solid);
        Art.Headers.Emplace(FRotator(0,IsEntrance?0.:180.,0).Quaternion(),FVector(X+(IsEntrance?92.:-92.),0,0),FVector(1.));
    };
    Door(-610,true);
    Door(9130,false);
    Stair(H.Bridge,H.Vertical,H.Long);
    // The chest rests on a permanently open apron, framed on three sides.
    Y.Frame(P.Chest,Art.ChestYaw);
    Y.Shape({-374,0,199},{100,1090,398},Steel|Solid);
    for(int S:{-1,1})
    {
        Y.Shape({-120,S*516.,195.},{456,84,390},Hull|Solid);
        Y.Shape({-93,S*517.,302.},{497,97,29},Stripe);
        Y.Shape({-115,S*479.,165.},{267,13,14},Beacon|QuietStrip);
    }
    Y.Shape({-104,0,431.},{650,1180,74},Carbon|Solid);
    Y.Shape({-106,0,482.},{619,1137,37},Hull);
    Art.Carvings.Emplace(Y.Facing,P.Chest+Y.Facing.RotateVector({-322.,0,145}),FVector(1.));
    // An opaque, continuous machine pedestal and visible solid shaft.
    Y.Frame(H.Engine,0);
    Y.Shape({0,0,71},{502,502,142},Steel|Round|Solid);
    Y.Shape({0,0,149},{534,534,17},Stripe|Round);
    Y.Shape({0,0,529},{320,320,762},Carbon|Solid|Round);
    Y.Shape({0,0,929},{431,431,70},Hull|Round);
    Y.Shape({0,0,969},{436,436,12},Beacon|QuietStrip|Round);
    // Main circulation. Commitments, safe pockets and exposed reward lanes
    // deliberately change from chamber to chamber within a single run.
    switch(Id)
    {
        case 0:
            for(double X:{1320.,5160.,7750.})
            {
                Pillar(X,-1940.);Pillar(X,2640.);
                Beam(X,-1940.,2640.,1100.);
            }
            Wall(3610.,-1760.,1980.,0,640.);
            Shield(1760.,1540.,920,90,222.);
            Shield(4970.,1340.,820,90,116.);
            Shield(7290.,-3090.,740,0,246.);
            Stair({3930.,4130.,0},0,false);
            break;
        case 1:
            for(double X:{1940.,4420.,7790.})
            {
                Pillar(X,-3540.,1280.);Pillar(X,3610.,1280.);
                Beam(X,-3540.,3610.,1410.);
            }
            Wall(1980.,-2050.,1190,90,720.);
            Wall(4890.,2360.,1410,90,565.);
            Shield(4510.,-1890.,890,0,220.);
            Shield(7720.,1180.,930,90,168.);
            Stair({-2580.,250.,0},1,true);
            break;
        case 2:
            for(double X:{-180.,5600.})
            {
                Pillar(X,-3810.,1430.);Pillar(X,3470.,1430.);
                Beam(X,-3810.,3470.,1540.);
            }
            Stair({2610.,-4780.,0},0,false);
            Shield(3090.,-2900.,710,0,212.);
            Shield(4930.,2500.,834,0,121.);
            Shield(6640.,1650.,1270,90,244.);
            break;
        case 3:
            for(double X:{1040.,5200.,7400.})
            {
                Pillar(X,-3510.,820.);Pillar(X,2230.,820.);
                Beam(X,-3510.,2230.,938.);
            }
            Wall(3290.,2040.,2020.,0,692.);
            Wall(3970.,-3100.,2380.,0,650.);
            Shield(5910.,-610.,1370.,0,123.);
            Shield(1210.,-2110.,860.,0,240.);
            Shield(2510.,-1520.,1020.,90,108.);
            break;
        case 4:
            for(double A:{-4700.,-2050.,2780.})
            {
                Pillar(1690.,A,1030.);Pillar(7940.,A,1030.);
            }
            for(double X:{1690.,7940.})Beam(X,-4700.,2780.,1140.);
            Stair({1260.,3810.,0},0,false);
            Wall(5900.,1510.,1320.,90,470.);
            Wall(2750.,-2610.,1230.,90,684.);
            Shield(4840.,-2580.,893.,0,176.);
            Shield(1480.,1550.,602.,90,239.);
            break;
        case 5:
            for(double X:{-670.,5710.})
            {
                Pillar(X,-3760.,905.);Pillar(X,3710.,905.);
                Beam(X,-3760.,3710.,1020.);
            }
            Stair({-1350.,0,0},1,true);
            Shield(6020.,100.,1020.,90,212.);
            Shield(2990.,-3040.,830.,0,116.);
            Shield(3540.,3310.,1230.,0,263.);
            break;
        case 6:
            Pillar(1230.,-2640.);Pillar(1230.,2400.);Beam(1230.,-2640.,2400.,1100.);
            Pillar(6640.,-3740.);Pillar(6640.,3120.);Beam(6640.,-3740.,3120.,1100.);
            Wall(5430.,-1430.,1460.,90,524.);
            Shield(3200.,-730.,1080.,0,173.);
            Shield(4760.,2440.,720.,0,108.);
            Stair({3340.,-3670.,0},0,false);
            break;
        case 7:
            Pillar(1320.,-2710.);Pillar(1320.,3260.);Beam(1320.,-2710.,3260.,1080.);
            Pillar(7610.,-3420.);Pillar(7610.,3650.);Beam(7610.,-3420.,3650.,1080.);
            Stair({5240.,2130.,0},1,false);
            Wall(2430.,-1880.,1150.,90,609.);
            Shield(6490.,-390.,721.,90,242.);
            Shield(2140.,960.,990.,0,117.);
            Shield(3640.,3160.,770.,90,205.);
            break;
        default:
            for(double X:{180.,4920.})
            {
                Pillar(X,-3090.,1220.);Pillar(X,3720.,1220.);
                Beam(X,-3090.,3720.,1330.);
            }
            Stair({4120.,4900.,0},0,false);
            Shield(3100.,-2990.,826.,0,115.);
            Shield(3070.,3080.,710.,0,198.);
            Shield(6530.,-1610.,1290.,90,247.);
            break;
    }

    for(int S:{-1,1})
    {
        // The broad chancel is never fenced off. Give every outer spawn
        // a route through the perimeter, including rooms with a long back wall.
        Wall(8950.,S*1730.,1860.,90,840.);
        Wall(-610.,S*1760.,2180.,90,660.);
        Shield(504.,S*744.,484.,0,110.);
        Wall(-5040.,S*4610.,4460.,0,580.);
        for(int J=0;J<4;++J)
        {
            const double X=-7040.+4260.*J+Y.Random.FRandRange(-140.f,140.f);
            const double A=S*(6640.+Y.Random.FRandRange(-126.f,126.f));
            Wall(X,A,2550+180.*(J%2),0,D==1?1210.:763.);
            Art.Murals.Emplace(FRotator(0,-90.*S,0).Quaternion(),FVector(X,A-S*60.,69.),FVector(2.44,2.62,1.36));
            Y.Frame({X,A,0},0);
            Y.Shape({0.,S*33.,D==1?1235.:787.},{2894.,584.,54.},Hull|Distant);
            Y.Shape({0.,-S*260.,D==1?1210.:763.},{2695.,23.,27.},Stripe|Distant);
            if(D==1)
            {
                for(int I=-1;I<2;++I)
                    Y.Shape({I*653.,0,1600.},{463,463,720.},Steel|Round|Distant);
            }
        }
        for(int J=0;J<3;++J)
            Shield(-7240.,S*(780.+J*2220.),842.+Y.Random.FRandRange(0.f,240.f),90,143.+J*57.);
        Pillar(-3340.,S*3980.,1370.);
        Shield(-3940.,S*1870.,814.,90,S<0?119.:252.);
    }
    Beam(-3340.,-3980.,3980.,1490.);
    Y.Frame(FVector::ZeroVector,0);
    // Door-forward floor signature. The three angular motifs never pretend
    // to be a safe path line. The live, numbered target is rendered separately.
    for(int Slot=0;Slot<3;++Slot)
    {
        const FVector At=P.Goal[Slot];
        Y.Frame(At,0);
        for(int N=0;N<12;++N)
        {
            const double A=N*6.283185307/12.;
            Y.Shape({257.*FMath::Cos(A),257.*FMath::Sin(A),1.9},{N%3==0?54.:17.,64.,.19},Enamel|Distant,FRotator(0,N*30.,0));
        }
    }
    // All three expeditions teach the final sightlines in the approach:
    // gold verticals, suspended cable trays or the long blue pier edges.
    for(int Side=0;Side<4;++Side)
    {
        Y.Frame(FVector::ZeroVector,Side*90.);
        for(int N=-4;N<=4;++N)
        {
            const double Shift=N*2230.;
            const double Height=D==0?2540.+(N%2)*385.:D==1?3240.:1370.+(N%2)*281.;
            Y.Shape({10960.,Shift,Height*.5},{802,298,Height},Steel|Distant);
            if(D==0)
            {
                Y.Shape({10675.,Shift,Height*.5},{246,389,Height+130.},Hull|Distant);
                Y.Shape({10540.,Shift,Height*.5},{24,138,Height-173.},Stripe|Distant);
                Y.Shape({10670.,Shift,Height},{416,461,178},Enamel|Distant);
                if(N<4)
                {
                    Y.Shape({10870.,Shift+1115.,931.},{252,2220,1300},Panel|Distant);
                    for(int K=-3;K<=3;++K)
                    {
                        const double L=Shift+1115.+K*248.;
                        Y.Shape({10720.,L,1437.},{71,183,1790},Hull|Distant,FRotator(0,0,Side%2?27.:-27.));
                        Y.Shape({10668.,L,1197.},{65,33,990},Enamel|Distant,FRotator(0,0,Side%2?27.:-27.));
                    }
                }
            }
            else if(D==1)
            {
                // Close the unlit service cavity behind every rib. The rear
                // wall also meets the four corners under the shaft roof.
                if(N==0)Y.Shape({11014.,0,1720.},{757,22360,3440},Steel|Distant);
                Y.Shape({10930.,Shift,1720.},{640,1620,3440},Carbon|Distant);
                for(int K=0;K<7;++K)
                    Y.Shape({10570.,Shift,530.+K*391.},{78,1648,108},K%2?Hull|Distant:Stripe|Distant);
            }
            else
            {
                Y.Shape({10705.,Shift,Height+38.},{566,490,98},Stripe|Distant);
                Y.Shape({10712.,Shift,Height+119.},{236,236,89},Lamp|QuietStrip|Distant);
                Y.Shape({13500.,Shift,234.},{5330,2322,103},Hull|Distant);
                for(int K=0;K<4;++K)
                    Y.Shape({11350.+K*1140.,Shift,298.},{48,2220,18},Enamel|Distant);
            }
        }
    }
    if(D==1)
    {
        // The rock roof remains high above all special attacks. Don't place
        // lower detail over the protected 24 m boss circle.
        Y.Frame(FVector::ZeroVector,0);
        Y.Shape({0,0,3630.},{22500.,22500.,510.},Carbon|Distant);
        for(int I=-6;I<=6;++I)
        {
            const double X=I*1660.;
            Y.Shape({X,0,2650.},{254,21760,312},Steel|Distant);
            Y.Shape({X,0,2482.},{267,21880,41},Hull|Distant);
            for(int S:{-1,1})
            {
                Y.Shape({X,S*6510.,2380.},{165,7260,127},Carbon|Distant);
                Y.Shape({X,S*6410.,2294.},{96,5890,53},Stripe|Distant);
                for(int J=0;J<3;++J)Y.Shape({X,S*(4510.+J*1710.),2260.},{117,765,22},Lamp|QuietStrip|Distant);
            }
        }
        for(int I=-4;I<=4;++I)
        {
            Y.Shape({0.,I*2280.,3120.},{21760,476,507},Hull|Distant);
            for(int K:{-1,1})
                Y.Shape({0.,I*2280.+K*316.,2880.},{257,257,21800},Steel|Round|Distant,FRotator(90,0,0));
        }
    }
    if(D==0)
    {
        const FVector Core=H.Engine+FVector(0,0,4080.);
        for(int J=0;J<5;++J)
        {
            const double R=2710.+J*1006.;
            for(int I=0;I<32;++I)
            {
                const double T=I*6.283185307/32.;
                Y.Frame(Core+FVector(R*FMath::Cos(T),R*FMath::Sin(T),-J*463.),I*11.25);
                Y.Shape({0,0,0},{175,R*.198,95},J%2?Hull|Distant:Enamel|Distant);
                Y.Shape({0,0,-49},{121,R*.198,9},Stripe|Distant);
                if(I%4==0&&J<4)Y.Shape({508,0,-233},{1150,119,101},Steel|Distant,FRotator(-24.7,0,0));
            }
        }
    }
    if(D==2)
    {
        for(int S:{-1,1})
        {
            Y.Frame(FVector::ZeroVector,0.);
            for(double X:{-7040.,-2780.,1480.,5740.})
            {
                const double Height=1840.+(S<0?322.:0.);
                Y.Shape({X,S*6780.,Height*.5+364.},{202,146,Height-710},Hull|Distant);
                Y.Shape({X,S*4700.,Height},{162,5770,150},Steel|Distant);
                Y.Shape({X,S*4500.,Height+68.},{188,5010,47},Stripe|Distant);
                const double Brace=S<0?-21.8:17.3;
                Y.Shape({X,S*4995.,Height*.5+361.},{124,S<0?3900.:3774.,101},Stripe|Distant,FRotator(0,0,Brace));
                for(int T:{-1,1})Y.Shape({X,S*2060.+T*123.,Height-298.},{21,21,496},Carbon|Distant);
                Y.Shape({X,S*2060.,Height-578.},{295,362,90},Hull|Distant);
            }
            for(int J=0;J<4;++J)
            {
                // Continuous water runnels stay flush with collision.
                const double L=S*(3360.+J*343.);
                Y.Shape({0,L,.42},{20200,292,.26},Hull|Distant);
                Y.Shape({0,L,.58},{20200,241,.14},Panel|Distant);
                for(int W=0;W<28;++W)
                    Y.Shape({W*716.-9770.,L+S*88.,.74},{180.+26.*(W%6),7,.12},Enamel|Distant);
            }
        }
    }
    // Carved panels repeat the door's trade on each approach. The first
    // one frames the entry, later panels mark the two main branch returns.
    for(int S:{-1,1})
    {
        Art.Ornaments.Emplace(FRotator(0,0,0).Quaternion(),FVector(-547.,S*1530.,203.),FVector(1.));
        Art.Ornaments.Emplace(FRotator(0,180.,0).Quaternion(),FVector(8887.,S*1580.,263.),FVector(1.));
    }
    Y.Frame(FVector::ZeroVector,0);
}
}
