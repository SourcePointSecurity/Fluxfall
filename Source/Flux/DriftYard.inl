    // Included in FYard. Local X is the long axis of the room. Positive
    // X is the direction the player is shielding against on a street plate.
    void DriftSign(FVector P,double FacingYaw,float Size,FString Text)
    {
        if(!Owner)return;
        auto* Label=Part<UTextRenderComponent>();
        Label->SetRelativeLocation(Origin+Facing.RotateVector(P));
        Label->SetRelativeRotation(Facing*FRotator(0,FacingYaw,0).Quaternion());
        Label->SetHorizontalAlignment(EHTA_Center);
        Label->SetVerticalAlignment(EVRTA_TextCenter);
        Label->SetWorldSize(Size);
        Label->SetText(FText::FromString(Text));
        Label->SetCastShadow(false);
        Label->RegisterComponent();
    }
    void DriftSquare(FVector C,double Yaw,bool Objective)
    {
        Frame(C,Yaw);
        if(Objective)
        {
            Sites.Add(C);
            Rects.Add({C,{876,876,0},3});
            for(int K:{-1,1})
            {
                Shape({-568,K*573.,143},{217,276,286},Hull|Solid);
                Shape({-568,K*573.,255},{225,285,19},Stripe);
                Shape({-568,K*573.,296},{242,299,24},Carbon);
                Shape({-456,K*573.,174},{13,197,15},Beacon);
                for(int J=0;J<3;++J)
                    Shape({-568,K*573.,314.+J*49.},{149.-31.*J,148.-30.*J,22},J==1?Lamp:Steel);
                Shape({-322,K*573.,1.52},{32,552,.35},Stripe|Detail);
            }
        }
        // No roof, path blocker or moving geometry over the pad. The
        // shelf is permanent. The screen travels entirely above its footprint.
        constexpr double X=246.;
        constexpr double B=X+342.;
        Shape({B,0,49},{90,534,98},Steel|Solid);
        Shape({B-45.,0,32},{6,507,55},Carbon);
        Shape({B-48.,0,72},{5,445,25},Panel);
        Shape({B+46.,0,38},{6,468,32},Stripe);
        DriftSign({B-51.,0,32},180.,33,TEXT("STEP FOR COVER"));
        for(int K:{-1,1})
        {
            Shape({B,K*243.,51},{99,35,102},Stripe);
            Shape({B-51.,K*243.,61},{6,24,43},Lamp);
            Shape({X+118.,K*160.,1.6},{320,13,.42},Stripe|Detail);
            Shape({X+222.,K*160.,1.92},{75,6,.37},Beacon|Detail);
            // Raised floor paint with an arrow rather than a competing
            // waypoint beam. Four meter bars drain before the drop.
            for(int J=0;J<2;++J)
                Shape({X-36.+J*68.,K*38.,2.33},{95,16,.52},Beacon|Detail,FRotator(0,-K*50.,0));
        }
        Shape({X,0,1.26},{301,301,.7},Stripe|Round);
        Shape({X,0,1.8},{269,269,.52},Carbon|Round);
        for(int J=0;J<8;++J)
        {
            const double Angle=45.*J;
            FVector At=FVector(X,0,2.14)+FRotator(0,Angle,0).Vector()*128.;
            Shape(At,{9,82,.35},Lamp|Detail,FRotator(0,Angle,0));
        }
        FDriftPlate P;
        P.Normal=Facing.RotateVector(FVector::ForwardVector);
        P.Pad=C+P.Normal*X;
        Batches.FindOrAdd(DriftScreen|Hull).Add(P.Screen(0.));
        Batches.FindOrAdd(DriftBand|Beacon).Add(P.Band(0.));
        for(int J=0;J<4;++J) Batches.FindOrAdd(DriftCell|Lamp).Add(P.Lamp(J,true));
        if(Anim)
        {
            Anim->Plates.Add(P);
            Anim->Windows.Add({P.Face()+FVector(0,0,188),P.Normal.GetAbs()*55.+P.Side().GetAbs()*278.+FVector(0,0,113),0});
        }
    }

    void DriftBeam(FVector A,FVector B,double W,int Material)
    {
        const FVector D=B-A;
        Shape((A+B)*.5,{D.Size()+2.,W,W},Material,D.Rotation());
    }

    // Each crown reads from ground level as well as above the roofs. No
    // decorative part adds a physics obstacle to the streets or spawn lanes.
    void DriftCrown(double Roof,int Style)
    {
        for(int S:{-1,1})
        {
            const double Side=S*1380.;
            if(Style==0)
            {
                // Shell terminal. Offset, leaning masts carry scalloped
                // shade wings. Hanger heights follow the mast profile.
                const FVector Apex(S*570.,S*423.,Roof+1660.);
                DriftBeam({S*250.,S*794.,Roof},Apex,129,Steel|Distant);
                Shape(Apex,{168,168,65},Beacon|Distant);
                for(int J=-3;J<=3;++J)
                {
                    double X=J*466.;
                    double Z=Roof+405.+(3-FMath::Abs(J))*137.;
                    FVector P(X,Side,Z);
                    DriftBeam(Apex,P,19,Stripe|Distant);
                    Shape({X,S*728.,Z-105.},{459,1510,49},J%2?Hull:Enamel,FRotator(0,0,S*9.));
                    Shape(P,{465,128,84},Steel|Distant);
                    Shape(P+FVector(0,S*67.,0),{412,13,31},Beacon|Distant);
                }
            }
            else if(Style==1)
            {
                // Industrial foundry with split exhaust stacks and nested
                // braces. Heat jets use the existing environmental FX pool.
                for(int J=-1;J<=1;++J)
                {
                    const double H=J?967.:1790.;
                    const FVector Root(S*805.,J*893.,Roof);
                    Shape(Root+FVector(0,0,H*.5),{530,530,H},Carbon|Round|Distant);
                    for(int K=0;K<5;++K)
                    {
                        const double Z=H-(K+1)*131.;
                        Shape(Root+FVector(0,0,Z),{603,603,103},Hull|Round|Distant);
                        Shape(Root+FVector(0,0,Z+60.),{550,550,21},Lamp|Round|Distant);
                    }
                    Shape(Root+FVector(0,0,H),{642,642,128},Steel|Round|Distant);
                    Shape(Root+FVector(0,0,H+66.),{475,475,13},Beacon|Round|Distant);
                    Shape(Root+FVector(0,0,H+147.),{101,101,153},Beacon|FireJet|Distant);
                    DriftBeam(Root+FVector(S*745.,0,0),Root+FVector(0,0,H*.6),83,Stripe|Distant);
                }
            }
            else if(Style==2)
            {
                // Organ façade. A tapering rank of resonators rises over
                // each flank and frames a tall, empty lancet in the skyline.
                for(int J=-5;J<=5;++J)
                {
                    const double H=2410.-FMath::Abs(J)*331.;
                    FVector Base(J*269.,S*760.,Roof);
                    Shape(Base+FVector(0,0,H*.5),{199,199,H},J%2?Stripe|Round:Hull|Round);
                    for(int K=0;K<3;++K)
                        Shape(Base+FVector(0,0,H-39.-K*89.),{215,215,42},K==1?Lamp|Round:Steel|Round);
                    Shape(Base+FVector(0,S*101.,H-400.),{21,14,323},Beacon|Distant);
                }
                for(int K:{-1,1})
                {
                    DriftBeam({Side,K*620.,Roof},{Side,K*620.,Roof+797.},88,Enamel|Distant);
                    DriftBeam({Side,K*620.,Roof+797.},{Side,0,Roof+1576.},87,Stripe|Distant);
                }
            }
            else
            {
                // Needle with canted, perforated display sails.
                const FVector Mast(0,S*749.,Roof);
                DriftBeam(Mast,Mast+FVector(0,0,1920),109,Steel);
                for(int J=0;J<11;++J)
                {
                    const double W=248.+(J<5?J:10-J)*203.;
                    FVector P=Mast+FVector(S*(J-4)*153.,0,211.+J*146.);
                    Shape(P,{W,84,111},J%3?Hull|Distant:Stripe|Distant,FRotator(S*11.,0,0));
                    Shape(P+FVector(0,S*47.,0),{W*.86,9,28},Beacon|Distant,FRotator(S*11.,0,0));
                }
                DriftBeam(Mast+FVector(-S*1500.,0,0),Mast+FVector(0,0,1700.),28,Enamel|Distant);
                Shape(Mast+FVector(0,0,1971.),{161,161,123},Beacon|Round|Distant);
            }
        }
    }

    void DriftCabin(int Style,double H)
    {
        if(Style==0)
        {
            // Open boarding lane under a suspended airboat. Offset luggage
            // islands offer waist cover and two short cuts into either aisle.
            DisplayKit({0,0,495});
            for(int S:{-1,1})for(int K:{-1,1})
            {
                Shape({S*693.,K*181.,H-83.},{16,16,162},Stripe|Detail);
                Shape({S*693.,K*181.,H-36.},{73,73,56},Steel|Round);
                const double X=S*703.,Y=K*827.;
                Shape({X,Y,53},{777,244,106},Hull|Solid);
                Shape({X,Y,112},{794,261,13},Enamel);
                for(int J=-2;J<=2;++J)
                {
                    Shape({X+J*143.,Y+K*79.,146},{117,58,89},J%2?Hull:Inlay,FRotator(0,0,K*8.));
                    Shape({X+J*143.,Y-K*27.,128},{116,112,20},Stripe);
                    Shape({X+J*143.,Y-K*126.,68},{87,9,8},Lumen|Detail);
                }
                Shape({S*1201.,K*451.,1.73},{612,47,.4},Stripe|Detail);
            }
            for(int S:{-1,1})for(int J=-2;J<=2;++J)
            {
                Shape({J*631.,S*1176.,H-50.},{575,45,86},Carbon|Detail);
                Shape({J*631.,S*1176.,H-98.},{560,31,13},Lamp|Detail);
            }
        }
        else if(Style==1)
        {
            // Offset anvils leave diagonal firing channels and deep corners.
            // Each robot stands above the same solid footprint as its station.
            for(int S:{-1,1})for(int K:{-1,1})
            {
                const double X=S*(S==K?975.:506.);
                const double Y=K*(S==K?612.:1012.);
                Shape({X,Y,79},{521,396,158},Steel|Solid);
                Shape({X,Y,151},{531,412,28},Stripe);
                DisplayKit({X,Y,166},S>0?180.:0.);
                for(int J=-3;J<=3;++J)
                {
                    Shape({X+J*66.,Y-K*203.,79},{49,19,74},Carbon|Detail);
                    Shape({X+J*66.,Y-K*215.,69},{27,7,49},J%2?Lamp|Detail:Beacon|Detail);
                }
                Shape({X,Y,H-84.},{581,436,135},Carbon);
                Shape({X,Y,H-161.},{481,359,19},Inlay);
                Shape({X,Y,H-181.},{209,179,22},Lamp|Detail);
                for(int J=0;J<4;++J)
                    Shape({X+J*77.-123.,Y-K*323.,1.69},{27,141,.24},Stripe|Detail,FRotator(0,-33.,0));
            }
            for(int K:{-1,1})
            {
                Shape({0,K*238.,H-66.},{3399,72,122},Steel);
                for(int J=-3;J<=3;++J)Shape({J*460.,K*238.,H-138.},{321,38,25},Enamel|Detail);
            }
        }
        else if(Style==2)
        {
            // Resonance chamber. Three acoustic bays with opposing organ ranks.
            // Both bells clear the jump path. Slotted choir stalls break up
            // lateral sight while a wide, flat centre stays open to pursuers.
            for(int S:{-1,1})
            {
                DisplayKit({S*684.,0,H-94.});
                Shape({S*684.,0,H-55.},{67,3154,82},Steel);
                for(int K:{-1,1})
                {
                    Shape({S*733.,K*887.,153},{206,617,306},Hull|Solid);
                    for(int J=-3;J<=3;++J)
                    {
                        double Length=263.+(3-FMath::Abs(J))*101.;
                        const double Y=K*887.+J*86.;
                        Shape({S*733.,Y,Length*.5},{72,72,Length},Stripe|Round|Detail);
                        Shape({S*733.,Y,Length-21.},{85,85,41},Enamel|Round|Detail);
                        Shape({S*621.,Y,188},{19,49,172},Steel|Detail);
                        Shape({S*610.,Y,244.-31.*FMath::Abs(J)},{8,23,25},Lumen|Detail);
                    }
                    DriftBeam({S*684.,K*1380.,H-328.},{S*684.,K*475.,H-74.},42,Stripe);
                }
                Shape({0,S*1284.,66},{574,315,132},Bark|Solid);
                Shape({0,S*1284.,136},{589,326,15},Inlay);
            }
            for(int J=0;J<32;++J)
            {
                const FRotator R(0,J*11.25,0);
                Shape(R.Vector()*388.+FVector(0,0,1.65),{15,78,.47},J%4?Inlay|Detail:Beacon|Detail,R);
            }
        }
        else
        {
            // Exchange. The two table clusters face in opposite directions.
            // High signal trunks split the long diagonal across the floor.
            for(int S:{-1,1})
            {
                const double X=S*466.,Y=S*738.;
                Shape({X,Y,55},{552,366,110},Steel|Solid);
                Shape({X,Y,111},{562,374,16},Stripe);
                DisplayKit({X,Y,120},S>0?0.:180.);
                Shape({X,Y,325},{21,21,29},Lamp|Round|OrbitSpark|Detail);
                for(int K=0;K<24;++K)
                {
                    FRotator R(0,15.*K,0);
                    const FVector P=FVector(X,Y,417.)+R.Vector()*289.;
                    Shape(P,{22,76,25},K%3?Hull|Detail:Lumen|Detail,R);
                }
                Shape({X,Y,H-37.},{225,225,71},Steel|Round);
                Shape({X,Y,H-99.},{130,130,72},Beacon|Round);
                const FVector Column(S*1094.,-S*740.,0);
                Shape(Column+FVector(0,0,H*.5),{235,479,H},Hull|Solid);
                for(int J=0;J<8;++J)
                {
                    Shape(Column+FVector(-S*122.,0,126.+J*51.),{21,476,36},Carbon|Detail);
                    Shape(Column+FVector(-S*136.,0,126.+J*51.),{8,127.+(J%4)*88.,13},J%3?Lumen|Detail:Stripe|Detail);
                }
                for(int J=0;J<4;++J)
                    Shape({X-179.+J*120.,Y-S*189.,63},{104,9,61},J%2?Inlay|Detail:Panel|Detail);
            }
            for(int J=-3;J<=3;++J)
                Shape({J*432.,0,H-95.},{33,2631,36},J%2?Steel:Enamel,FRotator(0,J%2?23.:-23.,0));
        }
    }
    void DriftStation(FVector Center,double Yaw,int Lot)
    {
        const int Style=District-FluxHighlineDistrictCount;
        const double H=Style==2?883.:Style==1?789.:687.;
        GalleryBlocks.Add(Galleria::EShell::Drift,Galleria::Region(District),Center,Yaw,H);
        Frame(Center,Yaw);
        Rects.Add({Center,{1744,1744,0},2});
        Shape({0,0,H+23},{3608,3608,46},Steel|Solid);
        Shape({0,0,1.04},{3422,3422,.19},Panel|Distant);
        Shape({0,0,1.36},{3438,530,.21},Style==2?Bark|Distant:Steel|Distant);
        static const TCHAR* Names[]={TEXT("GATE"),TEXT("CRUCIBLE"),TEXT("BELL HALL"),TEXT("ASTROLABE")};
        MapKind=1;
        for(int S:{-1,1})
        {
            Shape({S*1720.,0,(H+411.)*.5},{48,656,H-411.},Hull|Solid);
            Shape({S*1752.,0,477},{36,936,133},Carbon);
            DriftSign({S*1775.,0,476},S>0?0.:180.,69,FString::Printf(TEXT("%s  %02d"),Names[Style],Lot+1));
            Shape({S*1851.,0,567},{471,1248,75},Steel);
            Shape({S*2078.,0,525},{17,1171,21},Beacon);
            Shape({0,S*1720.,53},{838,48,106},Hull|Solid);
            Shape({0,S*1720.,(H+321.)*.5},{838,48,H-321.},Hull|Solid);
            Shape({0,S*1720.,106},{860,119,13},Stripe);
            Shape({0,S*1720.,330},{860,119,20},Lumen);
            for(int K:{-1,1})
            {
                Shape({S*1720.,K*1036.,H*.5},{48,1416,H},Hull|Solid);
                Shape({K*558.,S*1720.,H*.5},{278,48,H},Hull|Solid);
                Shape({K*1500.,S*1720.,H*.5},{488,48,H},Hull|Solid);
                Shape({K*976.5,S*1720.,(H+367.)*.5},{559,48,H-367.},Hull|Solid);
                Shape({K*976.,S*1720.,369},{567,103,22},Beacon);
                Shape({S*1742.,K*339.,203},{121,42,406},Stripe);
                Shape({S*1799.,K*339.,203},{17,39,256},Beacon);
                Shape({S*1704.,K*1699.,H*.5},{134,133,H+223.},Steel);
                Shape({S*1704.,K*1699.,H+114.},{145,145,36},Lamp);
                for(int J=0;J<4;++J)
                {
                    Shape({S*1756.,K*(678.+J*239.),H*.49},{66,69,H*.91},Steel);
                    Shape({S*1667.,K*(678.+J*239.),H*.49},{77,87,H*.89},Carbon);
                    Shape({S*1626.,K*(678.+J*239.),H*.58},{19,29,H*.47},J%2?Inlay|Detail:Lumen|Detail);
                    Shape({S*(953.+J*139.),K*127.,1.65},{29,193,.22},Enamel|Detail,FRotator(0,S*K*32.,0));
                }
            }
            Shape({S*1730.,0,H+72.},{185,3614,101},Hull|Distant);
            Shape({0,S*1730.,H+72.},{3614,185,101},Hull|Distant);
            Shape({S*1828.,0,H+52.},{11,3508,37},Stripe|Distant);
            Shape({0,S*1828.,H+52.},{3508,11,37},Stripe|Distant);
            Shape({0,S*247.,H-69.},{3190,38,33},Carbon|Detail);
            Shape({0,S*247.,H-91.},{111,21,15},Beacon|Shuttle|Detail);
        }
        MapKind=0;
        DriftCabin(Style,H);
        DriftCrown(H+134.,Style);
        if(!Owner)return;
        static const FLinearColor Tones[]={{.21f,.86f,.90f},{1,.33f,.1f},{.49f,.57f,1.f},{.16f,.98f,.73f}};
        for(int J:{-1,0,1})
        {
            auto* Glow=Part<UPointLightComponent>();
            Glow->SetRelativeLocation(Center+Facing.RotateVector({J*689.,J*621.,J?367.:442.}));
            Glow->SetLightColor(J?Tones[Style]:FLinearColor(.93f,.94f,1));
            Glow->SetIntensity(J?48500.f:54600.f);
            Glow->SetSourceRadius(115);
            Glow->SetAttenuationRadius(J?1477:2050);
            Glow->SetCastShadows(false);
            Glow->SetMaxDrawDistance(6410);
            Glow->RegisterComponent();
            if(J)Anim->GalleryLights.Add(Glow);
        }
    }
