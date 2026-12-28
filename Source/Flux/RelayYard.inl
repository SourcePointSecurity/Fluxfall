// Relayfall architecture. Every collision surface is axis-aligned, and
    // rolling stock never participates in navigation, cover traces or physics.
    RelayTransit::FLine Service;
    void LineBar(FVector A,FVector B,double Width,double Height,int32 FinishId)
    {
        const FVector D=B-A;
        Shape((A+B)*.5,{D.Size()+2.,Width,Height},FinishId,D.Rotation());
    }

    void LineHall(FVector Center,bool Vertical,int32 Variant)
    {
        Frame(Center,Vertical?90.:0.);
        const int Id=Service.Id;
        const double H=Id==1?693.:Id==2?546.:602.;
        GalleryBlocks.Add(Galleria::EShell::Line,Galleria::Region(District),Center,Vertical?90.:0.,H);
        Rects.Add({Center,Facing.RotateVector({1720,784,0}).GetAbs(),2});
        MapKind=1;
        // Four direct exits plus four flanking doors. An unobstructed central
        // cross makes this hall a shortcut even when two firefights overlap.
        Shape({0,0,.92},{3376,1521,.36},Panel|Distant);
        Shape({0,0,1.24},{3235,396,.19},Deck|Distant);
        Shape({0,0,H+19},{3480,1598,38},Steel|Solid);
        Shape({0,0,H+51},{3500,1618,29},Hull);
        for(int S:{-1,1})
        {
            Shape({S*1682.,0,H-112},{54,536,224},Carbon|Solid);
            Shape({S*1721.,0,H-209},{22,484,14},Lumen|Detail);
            Shape({0,S*759.,H-107},{3199,50,214},Hull|Solid);
            Shape({0,S*795.,H-150},{3488,42,66},Inlay);
            for(int K:{-1,1})
            {
                Shape({S*1682.,K*511.,H*.5},{54,465,H},Hull|Solid);
                Shape({S*1712.,K*337.,185},{12,24,340},Stripe|Detail);
                Shape({S*1339.,K*759.,H*.5},{683,50,H},Steel|Solid);
                Shape({S*1339.,K*793.,191},{594,31,59},Stripe);
                Shape({S*480.,K*759.,H*.5},{437,50,H},Deck|Solid);
                Shape({S*480.,K*789.,H*.41},{349,29,154},Carbon|Detail);
                Shape({S*480.,K*809.,H*.41},{331,13,124},Inlay|Detail);
                Shape({S*846.,K*792.,H-199},{275,30,17},Lumen|Detail);
                const double X=S*(K==S?1036.:618.),Y=K*464.;
                if(Id==0)
                {
                    // Breezeway stockrooms. A tall stack faces waist-high freight.
                    const double Lift=(S==K)!=(Variant==0)?324.:114.;
                    Shape({X,Y,Lift*.5},{617,327,Lift},Hull|Solid);
                    for(int J:{-1,1})
                    {
                        Shape({X+J*224.,Y,Lift*.5},{41,337,Lift+14},Carbon);
                        Shape({X+J*224.,Y,Lift+9.},{23,226,8},Stripe|Detail);
                    }
                    for(int J=-3;J<=3;J++)Shape({X+J*43.,Y-K*167.,Lift*.5},{14,13,Lift*.82},Steel|Detail);
                }
                if(Id==1)
                {
                    // Back-to-back departure seats and narrow timetable columns.
                    Shape({X,Y,54},{619,204,108},Steel|Solid);
                    Shape({X,Y+K*72.,112},{621,48,103},Enamel|Solid);
                    for(int J=-2;J<=2;++J)
                    {
                        Shape({X+J*118.,Y,114},{110,135,16},Inlay);
                        Shape({X+J*118.,Y+K*63.,156},{110,65,91},Hull,FRotator(0,0,12*K));
                    }
                    Shape({X,Y,H-108},{581,26,197},Carbon);
                    for(int J=0;J<3;++J)
                        Shape({X-71.+J*27.,Y-K*18.,H-59.-J*44},{381.-J*48,6,12},Lumen|Detail);
                }
                if(Id==2)
                {
                    // Winches under a timber roof. The reels are hard cover.
                    Shape({X,Y,104},{346,335,208},Carbon|Solid);
                    Shape({X,Y,148},{257,257,330},Bark|Round,FRotator(0,0,90));
                    for(int J:{-1,1})
                        Shape({X,Y+J*156.,148},{288,288,28},Hull|Round,FRotator(0,0,90));
                    for(int J=-2;J<=2;++J)
                        Shape({X,Y+J*48.,148},{266,266,25},Stripe|Round|Detail,FRotator(0,0,90));
                }
                if(Id==3)
                {
                    // Slotted power banks with exposed ceramic insulators.
                    Shape({X,Y,168},{412,264,336},Steel|Solid);
                    for(int J=-2;J<=2;++J)
                    {
                        Shape({X+J*71.,Y-K*135.,173},{41,16,271},Hull);
                        Shape({X+J*71.,Y,375},{48,48,104},Enamel|Round|Detail);
                        Shape({X+J*71.,Y,424},{57,57,14},Lumen|Round|Detail);
                    }
                }
            }
            Shape({0,S*187.,1.61},{3021,9,.18},Stripe|Distant);
        }
        for(int J=-3;J<=3;++J)
        {
            Shape({J*463.,0,H-22},{48,1510,44},Id==2?Bark:Carbon);
            Shape({J*463.,0,H-52},{31,721,16},Lumen|Detail);
            Shape({J*463.,0,H+96},{118,1592,92},Id==3?Enamel:Carbon);
        }
        if(Owner)
        {
            auto* Wash=Part<UPointLightComponent>();
            Wash->SetRelativeLocation(Center+FVector(0,0,H*.58));
            Wash->SetIntensity(35200.f);
            Wash->SetSpecularScale(.23f);Wash->SetSourceRadius(118.f);
            Wash->SetAttenuationRadius(1470.f);Wash->SetMaxDrawDistance(5200.f);
            Wash->SetCastShadows(false);Wash->SetLightColor(Id==2?FLinearColor(1,.78f,.51f):FLinearColor(.72f,.86f,1));
            Wash->RegisterComponent();
        }
        MapKind=0;
    }

    void LineStop(int Index)
    {
        const FVector Center=RelayTransit::FLine::Station(Index);
        const int Id=Service.Id;
        Frame(Center,Index?180.:0.);
        const double H=Id==0?1180.:Id==1?1060.:Id==2?1390.:2120.;
        const double ApronLength=Id==1?2750.:839.;
        Shape({0,0,1.15},{1744,ApronLength*2,.34},Deck|Distant);
        Shape({0,0,1.53},{858,858,.31},Panel|Distant);
        Shape({0,0,1.89},{717,717,.31},Steel|Distant,FRotator(0,45,0));
        // Solid plinths encompass every physical kiosk. The centre stays open to all sides.
        for(int S:{-1,1})
        {
            Shape({665,S*547.,148},{180,130,296},Steel|Solid|TicketProxy);
            // Visible plinth under the ticket machine and its dedicated trace proxy.
            Shape({665,S*546.,5},{211,162,10},Carbon);
            Shape({0,S*712.,1.66},{1037,17,.22},Stripe|Distant);
            for(int K:{-1,1})
            {
                const double X=K*719.,Y=S*748.;
                Shape({K*563.,Y,656},{311,27,21},Carbon);
                Shape({K*411.,Y,652},{24,31,38},Lumen|Detail);
                Shape({X,Y,H*.42},{121,146,H*.84},Steel|Solid);
                Shape({X,Y,78},{161,177,156},Hull);
                Shape({X,Y,143},{171,183,23},Stripe);
                Shape({X-K*66.,Y,336},{13,49,282},Lumen|Detail);
                Shape({X,Y,H*.76},{171,202,98},Inlay);
                LineBar({X,Y,H*.58},{K*366.,Y,H*.78},56,78,Hull);
                for(int J=0;J<3;++J)
                    Shape({S*(462.+J*72),K*57.,2.13},{18,131,.22},Enamel|Distant,FRotator(0,35*K*S,0));
            }
        }
        // Match the bent chevrons on the apron to the live shelter perimeter.
        // The first relay sits farther back, clear of these approach marks.
        for(int D:{-1,1})
        {
            Shape({-1180.,D*277.,1.89},{565,11,.19},Inlay|Distant);
            for(int J=0;J<3;++J)
                Shape({-1300.+129*J,D*66.,2.05},{24,155,.17},J==2?Lumen|Distant:Enamel|Distant,FRotator(0,D*31.,0));
        }
        // A timetable above the landing, never in the player's shot line.
        Shape({699,0,390},{58,1242,125},Carbon);
        Shape({669,0,325},{16,980,9},Lumen);
        Shape({697,0,466},{75,1310,33},Hull);
        for(int S:{-1,1})
        {
            Shape({695,S*451.,277},{39,37,166},Steel);
            Shape({695,S*451.,204},{69,47,19},Inlay);
        }
        if(Id==0)
        {
            // Magnet gantry. A split platform leaves an unobstructed view of the bogies.
            for(int S:{-1,1})
            {
                Shape({0,S*748.,H-157},{1650,116,138},Hull);
                for(int K:{-1,1})
                {
                    Shape({K*703.,S*748.,1311},{86,122,944},Steel);
                    Shape({K*705.,S*748.,1541},{95,127,119},Stripe);
                    LineBar({K*702.,S*748.,1490},{K*416.,S*748.,1780},88,71,Steel);
                }
                Shape({0,S*748.,1784},{1631,144,129},Inlay);
                Shape({0,S*748.,1717},{709,74,11},Lumen|Detail);
                Shape({S*489.,0,H-96},{336,1790,108},Deck);
                Shape({S*657.,0,H-33},{12,1800,23},Stripe);
            }
        }
        if(Id==1)
        {
            // Open barrel vaults over the live line. Cool infill and narrow
            // specular strips alternate with open panes, without translucent overdraw.
            for(int J=-4;J<=4;++J)
            {
                const double Y=J*668.;
                for(int S:{-1,1})
                {
                    if(FMath::Abs(J)>=2)
                        Shape({S*794.,Y,414},{89,101,828},Hull|Solid);
                    Shape({S*794.,Y,1102},{72,98,891},Steel);
                    Shape({S*717.,Y,781},{168,95,77},Inlay);
                }
                for(int K=0;K<10;K++)
                {
                    auto Rib=[&](double A)
                    {
                        return FVector(797.*FMath::Cos(A),Y,1530.+632.*FMath::Sin(A));
                    };
                    const FVector A=Rib(K*UE_DOUBLE_PI/10.),B=Rib((K+1)*UE_DOUBLE_PI/10.);
                    LineBar(A,B,74,44,Steel);
                    if(J<4 && (K==0||K==9||K==4||K==5))
                    {
                        LineBar(A+FVector(0,334,21),B+FVector(0,334,21),616,21,K==4?Enamel:Panel);
                        LineBar(A+FVector(0,191,35),B+FVector(0,191,35),27,9,Hull);
                    }
                }
            }
            for(int S:{-1,1})
            {
                Shape({S*787.,0,914},{138,5578,149},Inlay);
                Shape({S*765.,0,1538},{78,5591,86},Hull);
                Shape({S*704.,0,1478},{24,5410,13},Lumen|Distant);
                // Edge panes flank the open centre truss. Short diagonal
                // reflected strips give each end a distinct window silhouette.
                for(int K:{-1,1})for(int J=0;J<2;++J)
                {
                    const double Y=K*(1654.+J*668.);
                    Shape({S*787.,Y,1220},{21,565,441},Panel|Distant);
                    for(int Side:{-1,1})
                    {
                        Shape({S*787.+Side*13.,Y,1220},{7,32,428},Hull|Distant,FRotator(0,0,18));
                        Shape({S*787.+Side*14.,Y-83.,1220},{8,11,428},Enamel|Distant,FRotator(0,0,18));
                    }
                }
                Shape({S*527.,0,853},{433,5460,103},Deck);
                Shape({S*680.,0,756},{39,5330,19},Lumen|Detail);
                for(int K:{-1,1})
                {
                    // Four sheltered but open connector walks to the paired halls.
                    Shape({K*660.,S*2010.,541},{1348,731,49},Steel|Solid);
                    Shape({K*670.,S*2010.,501},{948,29,16},Lumen|Detail);
                }
            }
            Shape({0,0,2154},{164,5596,94},Hull);
        }
        if(Id==2)
        {
            // Paired mooring horns and semaphores, below the airship's swept volume.
            for(int S:{-1,1})
            {
                Shape({S*719.,0,1130},{125,1811,108},Hull);
                Shape({S*719.,0,1189},{111,1750,21},Stripe);
                for(int J=-3;J<=3;++J)
                {
                    Shape({S*719.,J*230.,1220},{71,24,76},Carbon);
                    Shape({S*719.,J*230.,1262},{67,37,16},Lumen);
                }
                for(int K:{-1,1})
                    LineBar({S*719.,K*748.,879.},{S*383.,K*984.,1245.},68,96,Inlay);
            }
        }
        if(Id==3)
        {
            // A frame changes in height along the grade. Four tension braces and cable saddles.
            for(int S:{-1,1})
            {
                const double Z=H+.17*S*748.*Service.Sign*(Index?-1.:1.)+3.;
                Shape({0,S*748.,Z-170},{1624,161,142},Inlay);
                for(int K:{-1,1})
                {
                    Shape({K*715.,S*748.,H*.744},{116,109,676},Hull);
                    LineBar({K*716.,S*748.,1260.},{K*265.,S*748.,Z-187.},93,83,Steel);
                    Shape({K*715.,S*748.,Z-247},{288,288,96},Stripe|Round,FRotator(0,0,90));
                }
            }
        }
    }

    void Guideway()
    {
        if(Service.Id==2)return;
        Frame(FVector::ZeroVector,0);
        // The sampler also drives the train. A 3.2 m chord at normal speed
        // puts the inside edge less than 10 cm from its ideal arc.
        constexpr int CountBars=136;
        const double Stride=Service.Length()/CountBars;
        for(int J=0;J<CountBars;J++)
        {
            const double S=Stride*J,E=S+Stride;
            const FVector A=Service.Point(S),B=Service.Point(E);
            const FVector NA=Service.Right(S),NB=Service.Right(E);
            for(int K:{-1,1})
            {
                const FVector Offset(0,0,19.);
                const FVector P=A+NA*(K*130.)-Offset,Q=B+NB*(K*130.)-Offset;
                LineBar(P,Q,44,38,Steel|Distant);
                LineBar(P-FVector(0,0,43.),Q-FVector(0,0,43.),57,54,Service.Id==3?Stripe|Distant:Hull|Distant);
            }
            if(J%2==0)
            {
                LineBar(A-NA*228.-FVector(0,0,95.),A+NA*228.-FVector(0,0,95.),74,63,Carbon|Distant);
                if(J%6==0)
                    LineBar(A-NA*110.-FVector(0,0,130.),A+NA*110.-FVector(0,0,130.),44,11,Lumen|Distant);
            }
            if(Service.Id==3)LineBar(A-FVector(0,0,54),B-FVector(0,0,54),26,26,Carbon|Distant);
            if(Service.Id==0&&J%2==0)
            {
                // Elevated catenary with drop links, well outside the turning envelope.
                for(int K:{-1,1})
                {
                    const FVector P=A+NA*(K*508.);
                    const FVector Q=Service.Point(E+Stride)+Service.Right(E+Stride)*(K*508.);
                    LineBar(P+FVector(0,0,658.),Q+FVector(0,0,658.),14,18,Steel|Distant);
                    if(J%8==0)
                    {
                        LineBar(P-FVector(0,0,92.),P+FVector(0,0,659.),22,26,Stripe|Distant);
                        LineBar(P-FVector(0,0,92.),A-FVector(0,0,91.),53,42,Carbon|Distant);
                    }
                }
            }
        }
    }

    void Pylon(FVector C)
    {
        Frame(C,0);
        if(Service.Id==3)
        {
            const double Y=C.Y*Service.Sign;
            const double H=2120.+.17*Y+.0000055*Y*Y;
            for(int K:{-1,1})
            {
                Shape({K*683.,0,(H-148.)*.5},{207,276,H-148.},Steel|Solid);
                Shape({K*683.,0,203},{334,378,405},Hull|Solid);
                for(int J=1;J<6;++J)
                    Shape({K*683.,0,J*(H-250.)/6.},{226,285,48},Stripe);
                LineBar({K*683.,0,H*.59},{K*208.,0,H-153.},122,148,Inlay);
                Shape({K*683.,0,H-113.},{303,317,146},Hull);
            }
            Shape({0,0,H-155.},{1730,133,91},Carbon);
            Shape({0,0,H-210.},{1062,95,18},Lumen|Distant);
            return;
        }
        // Shipyard davit or a low freight tractor, depending on the line.
        if(Service.Id==2)
        {
            Shape({0,0,146},{536,615,292},Deck|Solid);
            Shape({0,0,711},{182,202,1422},Hull|Solid);
            Shape({0,0,1398},{688,671,152},Steel);
            LineBar({0,-125.,1375.},{0,723.,1880.},131,135,Inlay);
            Shape({0,713,1512},{19,19,683},Carbon);
            Shape({0,713,1157},{103,105,89},Stripe);
            for(int J=0;J<6;++J)
                Shape({0,0,577.+J*98.},{224,238,28},Stripe);
            return;
        }
        for(int K:{-1,1})
        {
            Shape({K*526.,0,208},{186,266,416},Inlay|Solid);
            Shape({K*526.,0,308},{195,278,58},Enamel);
            Shape({K*526.,0,585},{139,161,401},Carbon|Solid);
        }
        Shape({0,0,766},{1508,254,182},Hull);
        Shape({0,0,655},{816,116,42},Lumen|Distant);
    }

    void RelayLayout()
    {
        // Two-character warehouses and elevated piers own their second lot.
        // The real time route stays aligned with the eastbound camera on every seed.
        static constexpr const char* Lots[4][9]={
            {"B-HhV-HhB","-@CYvYI@-","Hh-XZZ-Hh","C-Z--XT-B","U-N-S>P-U","I-Z--XT-G","Hh-ZX-HhI","-@RYvYB@-","B-HhG-HhB"},
            {"-HhVHhGB-","T-@G+G@-T","L-vHh-v-B","Hh.-v-.Hh","X-N-S>P-X","Hh.-v-.Hh","B-v-Hhv-L","T-@G+G@-T","-BGHhGHh-"},
            {"L--THh-CL","-@B-v-V@-","Dd-XvX-Dd","-IL---vI-","G-N-S>P-G","-Iv---LI-","Dd-XvX-Dd","-@B-v-B@-","HhG-ULGHh"},
            {"HhT--HhTB","G-X-v-X-V","-@U-T-U@-","L-Hh-v-GX","T-N-S>P-T","XT-v-Hh-L","-@U-T-U@-","G-X-v-X-G","BTHh-v-Hh"}
        };
        Service.Id=District-FluxDriftDistrictCount;
        Service.Sign=Random.FRand()<.5f?-1:1;
        const int Id=Service.Id;
        for(int J=0;J<9;++J)
        for(int I=0;I<9;++I)
        {
            const char Rule=Lots[Id][J][I];
            const FVector C((I-4)*2000.,(J-4)*2000.*Service.Sign,0);
            const int Heading=90*Random.RandRange(0,3);
            switch(Rule)
            {
            case 'P': LineStop(0);break;
            case 'N': LineStop(1);break;
            case 'H': LineHall(C+FVector(1000,0,0),false,Random.RandRange(0,1));break;
            case 'D':
            {
                const FVector Pier=C+FVector(1000,0,0);
                Overlook(Pier,0,J*9+I,false);
                Frame(Pier,0);
                // Diagonal bracing follows the existing guard edges.
                for(int K:{-1,1})
                {
                    Shape({0,K*562.,439},{977,79,39},Inlay);
                    for(int L:{-1,1})
                    {
                        Shape({L*507.,K*560.,478},{70,70,239},Steel|Solid);
                        Shape({L*507.,K*560.,607},{79,79,35},Lumen|Distant);
                    }
                }
                break;
            }
            case '@': Rally(C,Heading);break;
            case 'B': Battery(C+FVector(Random.RandRange(-128,128),Random.RandRange(-128,128),0),Heading);break;
            case 'G': if(Id==2||Id==3)Grove(C,Heading);else Battery(C,Heading);break;
            case 'V': Vault(C,Heading);break;
            case 'L': SideRoom(C,Heading,J*9+I);break;
            case 'I': Infrastructure(C,Heading,'I');break;
            case 'R': Infrastructure(C,Heading,'R');break;
            case 'U': Pylon(C);break;
            case 'T': Transit(C,Heading);break;
            case '+': Square(C);break;
            case 'Y': case 'X': Street(C,Rule=='Y'?90:0,true);break;
            case 'v': case '-': case '>': Street(C,Rule=='v'?90:0,false);break;
            case 'Z': case 'C':
            {
                for(int K:{-1,1})
                {
                    const FVector At=C+FVector(K*296.,K*434.,0);
                    Frame(At,Heading);
                    if(Rule=='C') Cover(Random.RandRange(0,3));
                    else
                    {
                        const int Layers=Random.RandRange(1,3);
                        const double H=174.*Layers;
                        Shape({0,0,H*.5},{617,301,H},Hull|Solid);
                        for(int L=0;L<Layers;++L)
                        {
                            Shape({0,0,158.+L*174},{627,317,39},Steel);
                            for(int S:{-1,1})for(int A:{-1,1})
                                Shape({S*231.,A*153.,67.+L*174},{55,23,121},Stripe|Detail);
                        }
                    }
                }
                break;
            }
            default:break;
            }
        }
        ObjectiveSites();
    }
