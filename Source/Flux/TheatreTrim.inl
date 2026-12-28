    // The sea cut. Living coral fans and opal spires flank the small boat.
    // Each pillar is an eroded tube that can be seen from the open dock.
    for(int I=-5;I<=5;++I){
        const double V=-4770.+I*1500.;
        const double S=I%2==0?2.9:3.6;
        Kit(T::Karst,{-13040.-S*170.,V,-323.},I*21.,S,S,S*1.21);
        Kit(T::Spire,{-12120.,V+500.,-240.},I*9.,1.6,1.7,2.4);
        Kit(T::Twig,{-11000.,V+183.,-44.},I*17.,2.,2.,2.4);
        Kit(T::Reef,{-10500.,V+183.,-155.},I*19.,1.28,1.28,1.45);
        Kit(T::Fan,{-10640.,V-217.,-86.},I*13.,1.14,1.14,1.22);
        Kit(T::Karst,{-7910.+I*1010.,-12300.,-500.},I*12.,2.4,2.4,1.8);
        Kit(T::SailShell,{-8050.+I*1020.,-11210.,-90.},I*22.,1.32,1.32,1.43);
        Kit(T::Spire,{-8370.+I*1040.,-11400.,640.},I*11.,.82,.82,.96);
        for(int J=0;J<2;++J)G.Glows.Emplace(FRotator(0,0.,0).Quaternion(),
            FVector(-10380.-J*660.,V,-46.),FVector(1.2,1.2,1.));
    }
    // Jetty planks terminate at the retaining rail; water continues to the horizon.
    Boxed({-16600,-6900,-102},{13150,27600,36},Enamel|Distant);
    Boxed({-5950,-15700,-101},{8140,11940,36},Enamel|Distant);
    for(int I=0;I<6;++I){
        const double V=-8150.+I*1270.;
        Kit(T::BeaconPost,{-9940.,V,0});
        Kit(T::Stipe,{-10140.,V+340.,-101.},I*21.);
        Kit(T::Prism,{-10230.,V+340.,-49.},I*19.);
        Kit(T::Wave,{-10620.,V,-69.});
    }
    for(int I=0;I<9;++I){
        const double X=-9500.+I*810.;
        Kit(T::Moulding,{X,-331.,62},-90.);
        Kit(T::Relief,{X,-339.,360},-90.);
        Kit(T::Grotto,{X,-1490.,1900.+I*67.},I*17.,2.02,2.02,1.5);
        Kit(T::Grotto,{X,-8520.,1750.+I*36.},I*21.,2.02,2.02,1.76);
        Kit(T::Grotto,{X,-5300.,2860.+I*21.},I*30.,2.02,3.1,1.4);
        Kit(T::Reef,{X,-9900.,-110.},I*19.);
    }
    for(int J=0;J<2;++J){
        const double Frame=J?-1.:1.;
        Kit(T::Relief,{-7850,-5120.+Frame*3340.,505.},180.,1.3,1.4,1.32);
        Kit(T::Curtain,{-7860,-5120.+Frame*3660.,1610.},180.);
        Kit(T::Lamp,{-7861,-5120.+Frame*1020.,653.},180.);
        Kit(T::Keystone,{-7861,-5120.+Frame*1960.,1220.},180.);
        Kit(T::Roll,{-4140,-5120.+Frame*2420.,1400.},90.);
        G.Banners.Emplace(FRotator(0,180,0).Quaternion(),
            FVector(-7880,-5120.+Frame*1350.,1430.),FVector(.88,.84,.79));
        G.Lanterns.Add({-8120,-5120.+Frame*950.,596.});
    }
    for(int S:{-1,1})for(int J=0;J<4;++J){
        const double V=-5120.+S*(613.+J*1040.);
        if(J)Kit(T::Pilaster,{-2740,V,0},180.);
        Kit(T::Arch,{-2748,V+S*520.,936.},180.,1.,1.08,1.);
        Kit(T::Relief,{-2720,V+S*520.,820.},180.);
        Kit(T::Moulding,{-2720,V+S*520.,41.},180.,1.,1.20,1.);
        Kit(T::Curtain,{-2751,V+S*520.,2260.},180.,1.,1.5,.97);
    }
    // Brass-edged worn velvet runner connects the ticket windows.
    Boxed({-5150,-5120,1.1},{4680,914,1.4},Bark);
    for(int S:{-1,1}){
        Boxed({-5150,-5120.+S*422.,2.1},{4680,21,.66},Stripe);
        Boxed({-5150,-5120.+S*385.,2.1},{4680,7,.66},Hull);
    }
    for(int J=0;J<11;++J){
        const double X=-7430.+432.*J;
        for(int S:{-1,1}){
            Boxed({X,-5120.+2320*S,.78},{13,3640,1.06},Steel);
            Kit(T::Pearl,{X,-5120.+S*422.,2.66},45,.31,.31,.11);
            Boxed({-5000,-5120.+S*(492.+J*342.),.27},{4630,9,.52},Panel);
        }
    }
    for(int S:{-1,1}){
        const auto Turn=S<0?90.:-90.;
        Kit(T::Curtain,{-6640.,-5120.+S*2640.,1630.},Turn,1.,1.24,.91);
        Kit(T::Rope,{-6660.,-5120.+S*2640.,1530.});
    }
    for(double V:{-3820.,-7600.}){
        G.Lanterns.Add({1110.,V,890.});
        G.Lanterns.Add({4950.,V,930.});
        G.Lanterns.Add({8030.,V,916.});
    }
    // Side shadows must not hide the wardrobe locks or the crest.
    G.Lanterns.Add({905.,-5190.,888.});
    G.Lanterns.Add({-5200.,-5250.,885.});
    for(int I=0;I<3;++I){
        const double Yaw=I==0?180.:I==1?-90.:0.;
        const auto Out=FRotator(0,Yaw,0).Quaternion();
        const auto Origin=P.Gate[I];
        for(int S:{-1,1}){
            const double Turn=Yaw+(S<0?180.:0.);
            const FVector X=Out.RotateVector({S*(I==0?165.:101.),0,0});
            Kit(T::Portal,Origin+X,Turn);
            Kit(T::Keystone,Origin+X+FVector(0,0,1024),Turn,1.45,1.45,1.45);
            for(int J:{-1,1}){
                const FVector At=Origin+X+Out.RotateVector({0,J*714.,0});
                Kit(T::Lamp,At+FVector(0,0,410),Turn);
                Kit(T::Relief,At+FVector(0,0,699),Turn,.5,.44,.44);
            }
        }
        G.Lanterns.Add(Origin+Out.RotateVector({372,0,480}));
    }
    for(int J=0;J<4;++J){
        const double ZZ=P.Landing[J].Z;
        const double Shift=J==0?-180.:J==1?-90.:0.;
        const auto Head=FRotator(0,Shift,0).Quaternion();
        const auto W=Head.RotateVector({-244.,0,0});
        Kit(T::Traction,P.Landing[J]+W+FVector(0,0,4.),Shift+180.);
        if(J!=3)Kit(T::Traction,P.Gate[J]+Head.RotateVector({465.,0,0})+FVector(0,0,4.),Shift+180.);
        Kit(T::Ribbon,P.Goal[J]+FVector(0,0,5.2),Shift,.52,.52,.57);
        Kit(T::Plate,P.Goal[J]+FVector(0,0,3.8),Shift);
        Kit(T::Radius,P.Secret[J]+FVector(0,0,2.8),Shift);
        // A scalloped inlay and a little trail of iridescent pearls
        // show a side passage without placing HUD labels over a fight.
        for(int K=0;K<4;++K){
            const FVector Here=P.Secret[J]+FRotator(0,J*66.+K*29.,0).Quaternion().RotateVector({134.+K*23.,0,3.});
            Kit(T::Pearl,Here,K*15.,.31,.31,.13);
        }
        if(J>0)Kit(T::Plate,{P.Landing[J].X,P.Landing[J].Y,ZZ+2.8},Shift);
    }

    // Paint bays frame the masks opposite the green runner and a
    // luggage rack. Slender arches stay entirely above player height.
    for(int J=0;J<4;++J){
        const double X=890.+J*988.;
        Kit(T::Arch,{X,-2673.,892.},-90.,.66,.94,.84);
        Kit(T::Moulding,{X,-2663.,539.},-90.,.44,.86,.44);
        Kit(T::Lamp,{X-337.,-2705.,901.},-90.,.72,.72,.77);
        if(J==1||J==2)Kit(T::Harp,{X,-2668.,706.},-90.,.48,.46,.56);
        Kit(T::Harp,{4690.+J*625.,-9188.,612.},90.,.41,.55,.82);
    }
    for(int K=0;K<3;++K){
        const auto At=P.Prelude[K];
        Kit(T::Plate,At+FVector(0,0,2.1),67.,.8,.8,.55);
        for(int J=0;J<=K;++J){
            const auto Mark=At+FVector(37.*J-18.5*K,-132.,5.);
            Kit(T::Pearl,Mark,0.,.28,.28,.17);
        }
    }
    // A surviving strip of green velvet and riveted seams between the
    // pressure circles. Leave the first plate and line of fire unobstructed.
    Boxed({2185.,-3715.,513.6},{2070.,594.,.46},Enamel);
    for(double H:{-1.,1.}){
        Boxed({2185.,-3715.+H*282.,514.6},{2070.,9.,.56},Stripe);
        Boxed({4200.,-4810.+H*460.,513.7},{2040.,14.,.58},Bark);
        for(int J=0;J<5;++J){
            Kit(T::Splice,{1420.+J*392.,-3715.+H*198.,514.8},H<0?0.:180.,.65,.37,.21);
            Kit(T::Seam,{5210.+418.*H,950.+J*887.,1026.6},90.,.85,.66,.29);
        }
    }
    // Real backdrop carpentry in the fly tower. Rope drums turn at
    // alternating directions as the travelling cage changes height.
    for(int I=0;I<8;++I){
        const double V=620.+I*1120.;
        for(int S:{-1,1}){
            if(S>0||I!=4)Kit(T::Pipe,{S<0?140.:9112.,V,1120.},S<0?0.:180.,.86,.89,1.19);
            Kit(T::Bridge,{V,S<0?241.:8970.,2480.},0.,1.12,1.,1.);
        }
        Kit(T::Rope,{V,9000.,1560.});
        Kit(T::Spindle,{V,9000.,1016.});
        Kit(T::Grotto,{V,1840.,3310.},I*36.,2.,3.8,1.);
        Kit(T::Grotto,{V,7060.,3480.},I*36.,2.,3.9,1.5);
    }
    for(int J=0;J<5;++J){
        const double V=1250.+1760.*J;
        Kit(T::Skylight,{4850,V,2930.},0.,3.,1.,1.);
        Kit(T::Lamp,{130.,V,2020.},0.);
        if(J!=2)Kit(T::Rope,{110.,V,1440.});
        if(J!=2){
            Kit(T::Curtain,{134.,V,2550.},0.);
            Kit(T::Mask,{141.,V,1483.},0.);
        }
    }
    // The great house. Fan vaults, a shell canopy and two curving ranks of
    // balconies converge on the proscenium. Keep the arena centre open.
    for(int S:{-1,1}){
        const double Turn=S<0?90.:-90.;
        const double Face=S<0?160.:9140.;
        for(int I=0;I<7;++I){
            const double X=-8300.+I*1220.;
            Kit(T::Nave,{X,Face,1024},Turn,1.,1.,1.6);
            Kit(T::Arch,{X+610.,Face,2530},Turn,1.,1.2,1.2);
            Kit(T::Balcony,{X,Face,1600},Turn,1.,1.18,1.);
            Kit(T::Balcony,{X,Face,2470},Turn,1.,1.18,1.);
            Kit(T::Fan,{X,Face-S*78.,1790},Turn,1.,.92,.91);
            Kit(T::Lamp,{X,Face-S*95.,1410},Turn);
            Kit(T::Vault,{X,Face-S*780.,3320.},90.,2.23,1.24,1.);
        }
        const double Side=5120.+S*2120.;
        Kit(T::Curtain,{-8700.,Side,3050.},0.,2.,2.7,2.5);
        Kit(T::Curtain,{-8870.,Side+S*1020.,2900.},0.,1.6,2.1,2.6);
        for(int J=0;J<5;++J){
            const double At=Side+J*S*257.;
            Kit(T::Chord,{-8900,At,1032.},0.,1.,1.,2.62-J*.24);
            Kit(T::Prism,{-8890.,At,1016.},0.,.85,.7,1.2);
        }
        Kit(T::Nave,{-8670.,5120.+S*1260.,1024.},0.,1.7,1.4,2.);
        Kit(T::Shell,{-8560.,5120.+S*1290.,2630.},0.,1.33,1.16,1.);
        G.Lanterns.Add({-7390.,Side,1670.});
        G.Banners.Emplace(FRotator(0,0,0).Quaternion(),
            FVector(-8390,5120.+S*1120.,2810.),FVector(1.,1.,1.47));
        for(int J=0;J<4;++J){
            double X=-2270.-J*1430.;
            Kit(T::Skylight,{X,5120.+S*1870.,3630.},-90.,1.76,1.35,.92);
        }
    }
    for(int S:{-1,1}){
        const double Outer=S<0?160.:9140.;
        const double Yaw=S<0?90.:-90.;
        for(int J=0;J<7;++J){
            const double X=-8300.+J*1220.;
            Kit(T::Moulding,{X,Outer,1060},Yaw,1.,1.47,1.);
            Kit(T::Foot,{X,Outer-S*138.,1040},Yaw,1.,1.23,1.);
            Kit(T::Harp,{X,Outer-S*128.,2460},Yaw,.95,1.1,1.11);
            Kit(T::Drapery,{X,Outer-S*74.,3290},Yaw,1.,1.12,1.);
        }
        for(int J=0;J<8;++J){
            const double X=-8050.+J*958.;
            Kit(T::Filigree,{X,5120.+S*2700.,1027.},0.,1.,.92,1.);
            Kit(T::Seam,{X,5120.+S*3620.,1027.},0.,1.,1.,1.);
        }
        for(int J=0;J<12;++J)Kit(T::Splice,{-2190.-J*526.,5120.+S*2515.,1027.},S<0?0.:180.);
    }
    for(int J=0;J<9;++J){
        Kit(T::Bridge,{-8700.+J*1000.,5120.,3870.},0.);
        Kit(T::Grotto,{-8920.+J*1040.,5060.,4200.},J*19.,2.,5.3,1.3);
        Kit(T::Grotto,{-8920.+J*1040.,8400.,4050.},J*19.,2.,3.,.92);
        Kit(T::Grotto,{-8920.+J*1040.,1110.,4160.},J*19.,2.,3.,.92);
    }
    Kit(T::Arch,{-8860.,5120.,2420.},0.,2.,2.67,1.81);
    // Return sightline from the apron. Nothing below head height on
    // this facade so either flank remains traversable.
    for(int S:{-1,1}){
        const double Row=5120.+S*2200.;
        Kit(T::Drapery,{-131.,Row,3040},180.,1.,2.9,1.66);
        for(int J=0;J<3;++J){
            const double Recess=5120.+S*(1270.+J*985.);
            Kit(T::Arch,{-137.,Recess,1950.},180.,.9,.94,.92);
            Kit(T::Harp,{-129.,Recess,1412.},180.,.71,.7,.97);
            Kit(T::Corbel,{-144.,Recess+422.,1588.},180.,.83,.84,1.41);
            Kit(T::Lamp,{-216.,Recess,1884.},180.,.82,.82,.84);
        }
    }
    Kit(T::Roll,{-140.,5120.,2360.},180.,.72,1.61,.74);
    Kit(T::Arch,{-160.,5120.,2540.},180.,1.07,1.54,1.08);
    Kit(T::Relief,{-190.,5120.,2580.},180.,.86,1.23,1.23);
    // The moon window and shell are individual keyed surfaces, not baked lamps.
    Kit(T::Pedestal,{-8930.,5120.,1026.},0.,1.,1.,1.);
    Kit(T::Dial,{4610.,-2677.,2120.},-90.,.87,.87,.87);
    Kit(T::Roundel,P.Exit+FVector(0,0,1.),0.,.166,.166,.41);
    // A different line of wear leads through each act. Catch orange
    // endgrain in the woodwork, brass caps under the fly, and guide
    // wheel marks on the service floor. The centre stays quiet.
    for(int J=0;J<6;++J){
        Kit(T::Filigree,{-9100.+J*917.,-5120,2.55},0.,.89,.63,.45);
        Kit(T::Harp,{-9590.+J*850.,-360.,820},-90.);
        Kit(T::Seam,{575.+J*1470.,-7310.,514.});
        Kit(T::Seam,{575.+J*1470.,-3710.,514.});
        if(J!=4)Kit(T::Gill,{117.,-8450.+J*845.,650.},0.);
        if(J!=4)Kit(T::Gill,{9040.,-8440.+J*845.,680.},180.);
        Kit(T::Drapery,{4290.+J*823.,-9170.,1510.},90.,.9,.79,.85);
        for(int S:{-1,1}){
            Kit(T::Splice,{535.+J*1460.,-5200.+S*487.,514.},S<0?0.:180.);
            if(J<5)Kit(T::Seam,{640.+J*1580.,5110.+S*538.,1026.});

        }
        Kit(T::Foil,{596.+J*1360.,200.,198.},90.);
        Kit(T::Foil,{609.+J*1350.,9020.,224.},-90.);
    }
    for(double A:{2080.,5080.,7130.}){
        Kit(T::Filigree,{A,5110.,1026.},0.,1.,.5,.54);
        Kit(T::Splice,{5450.,A,1026.},90.);
        Kit(T::Gill,{A,8990.,2280.},-90.,1.2,1.3,1.3);
    }
    for(int J=0;J<6;++J)Kit(T::Traction,{5450.+J*515.,521.,3.},0.,.85,.86,1.);
    G.Lanterns.Add({1870.,7080.,384.});G.Lanterns.Add({7500.,915.,507.});
    G.Lanterns.Add({5110.,5480.,2070.});
    G.Lanterns.Add({-4120.,4800.,1860.});
    // Reversible repertory carts carry a different silhouette each visit.
    for(int S:{-1,1}){
        const auto C=Cut==0?T::Fan:Cut==1?T::SailShell:T::Prism;
        Kit(C,{-8770,5120.+S*700.,1040.},0.,1.,1.,1.);
        Kit(C,{196.,-5120.+S*840.,532.},0.,.59,.73,.62);
    }
