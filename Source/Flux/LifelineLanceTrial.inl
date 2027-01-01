    else if(T.Phase==117)
    {
        const int32 Index=Find(F,R.LanceWitness);
        if(Index<0||Elapsed>12.f){End(false,TEXT("lift standby timeout or target lost"));return;}
        PC.SetControlRotation((Wildhunt::Aim(F.Bots[Index])-F.Eye->GetComponentLocation()).Rotation());
        const auto& Boat=R.Tender;
        const auto Here=Floor(F);
        if(FVector::DistSquared2D(Boat.Feet,T.PreviousHull)>28.1*28.1||
            FVector::DistSquared2D(Here,R.Site[Pad])>8.*8.||!Close(F,Boat.Feet,R.Site[Pad],Board))
        {End(false,TEXT("tender must stay in ring without jumping or pushing pilot"));return;}
        T.PreviousHull=Boat.Feet;
        if(!T.Overlap&&Boat.LowProfile)
        {
            if(!Need(Boat.Skiff.Deck.IsValid()&&Boat.Skiff.FloorMark.IsValid()&&
                !Boat.Skiff.Deck->IsVisible()&&Boat.Skiff.FloorMark->IsVisible()&&Boat.Arrived&&
                FVector::DistSquared2D(Here,Boat.Feet)<160.*160.,
                TEXT("overlap switches to flat tender marker")))return;
            T.Overlap=true;
        }
        if(Elapsed>.45f&&(!R.Aboard||!R.Contested||R.Manifest.Hold>0))
        {End(false,TEXT("lift must stay contested while the strike charges"));return;}
        if(!T.Standby&&R.LanceTip.Soon()&&R.LanceTip.Delay<=1.92f)
        {
            const double Gap=FVector::Dist2D(Here,Boat.Feet);
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial berth gap=%.1f sliding=%d low=%d arrived=%d recoveries=%d"),
                Gap,int32(Boat.Sliding),int32(Boat.LowProfile),int32(Boat.Arrived),Boat.Recoveries);
            if(!Need(T.Overlap&&!Boat.LowProfile&&Boat.Arrived&&!Boat.Sliding&&Gap>=211.&&
                Boat.Skiff.Deck.IsValid()&&Boat.Skiff.FloorMark.IsValid()&&
                Boat.Skiff.Deck->IsVisible()&&!Boat.Skiff.FloorMark->IsVisible()&&!Boat.Recoveries,
                TEXT("reachable tender berth restores the full rig without winching")))return;
            T.Berthed=true;
            if(!Need(!R.LanceTip.Visible()&&R.StrikeCD>0&&R.Manifest.OrderCharge==1&&
                R.Support==T.Paid&&R.Intruder==R.LanceWitness,
                TEXT("wait for both lift cooldown and second radio charge")))return;
            T.Standby=true;Photo(TEXT("18-Standby"));
        }
        if(!T.Prepared&&R.LanceTip.Visible())
        {
            const auto Lane=(F.Bots[Index].Pos-Here).GetSafeNormal2D();
            const auto Side=FVector::CrossProduct(FVector::UpVector,Lane);
            const auto GuardGap=R.Team[1].Feet-Here;
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial berth side=%.1f enemy=%.1f crew=%.1f"),
                GuardGap|Side,FVector::Dist2D(R.Team[1].Feet,F.Bots[Index].Pos),
                FVector::Dist2D(R.Team[1].Feet,Boat.Feet));
            if(!Need(T.Berthed&&R.Team[1].Up()&&FMath::Abs(GuardGap|Side)>108.&&
                FVector::DistSquared2D(R.Team[1].Feet,F.Bots[Index].Pos)>150.*150.&&
                !Boat.LowProfile&&Boat.Arrived,TEXT("breacher flanks the intruder outside the shot lane")))return;
            if(!Need(T.Standby&&!R.LanceTip.Soon()&&R.StrikeCD<=0&&R.Manifest.OrderCharge==2&&
                R.Support==T.Paid&&R.Intruder==R.LanceWitness&&R.Pulse==0,
                TEXT("ready hint takes over without spending")))return;
            T.Prepared=true;Photo(TEXT("19-Lances"));
        }
        if(Elapsed>8.4f&&T.Prepared&&R.LanceTip.Visible())
        {
            if(!Need(!Photos||T.Photos==2,TEXT("both lance cue captures requested")))return;
            Go(118);
        }
    }
    else if(T.Phase==118)
    {
        auto Cross=[&](float When){return Elapsed>=When&&Elapsed-Dt<When;};
        const bool Aim=Elapsed>.08f&&Elapsed<1.1f;
        const bool Tilt=Elapsed>.55f&&Elapsed<.98f;
        Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
        Axis(EKeys::Gamepad_RightX,Tilt?-.86f:0.f);
        Axis(EKeys::Gamepad_RightY,Tilt?-.5f:0.f);
        if(Cross(.22f))Button(EKeys::Gamepad_Special_Left,true);
        if(Cross(1.03f))Button(EKeys::Gamepad_Special_Left,false);
        if(!T.StickSeen&&R.Choosing&&R.OnPad&&R.Selection==ECall::Barrage)
        {
            if(!Need(!F.Menu&&!F.Settings&&R.Support==T.Paid&&R.Manifest.OrderCharge==2,
                TEXT("lift Xbox sector settles before payment")))return;
            T.StickSeen=true;
        }
        if(Elapsed<1.23f)return;
        const int32 Index=Find(F,R.LanceWitness);
        if(!Need(Index>=0&&T.StickSeen&&!R.Choosing&&!F.Settings&&!F.Menu&&R.Pulse==3&&
            R.Manifest.OrderCharge==0&&R.Support==T.Paid+1&&R.StrikeCD>0&&
            FVector::Dist2D(R.Strike,F.Bots[Index].Pos)<105.&&Close(F,R.Strike,R.Site[Pad],Block)&&
            !R.LanceTip.Visible()&&!R.LanceTip.Soon(),
            TEXT("lift Xbox release spends two charges on the indicated intruder")))return;
        Go(119);
    }
    else if(T.Phase==119)
    {
        if(!T.Impact&&R.WitnessPulses==1&&R.Barrage<=.405f)
        {
            if(!Need(R.Pulse==2&&R.Barrage>.26f&&R.Contested&&R.Aboard&&R.Tender.Arrived&&
                !R.Tender.LowProfile&&R.Support==T.Paid+1,TEXT("launch frame shows first verified strike")))return;
            Photo(TEXT("20-Launch"));T.Impact=true;
        }
        if(Elapsed<=2.50f)return;
        if(!Need(T.Impact&&(!Photos||T.Photos==3),TEXT("standby ready and launch captured in order")))return;
        if(!Need(R.Pulse==0&&R.Support==T.Paid+1&&R.Manifest.OrderCharge==0&&R.WitnessPulses==3&&
            R.Contested&&R.Manifest.Hold==0&&R.StrikeCD>0&&R.LanceTip.Left==0&&F.Test&&
            !F.P->LifelineFreight&&!F.P->LifelineLosses,TEXT("three lift pulses landed once each before payout")))return;
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial berth PASS overlap=1 cleared=1 docked=1 launch=1"));
        UE_LOG(LogTemp,Display,TEXT("LifelineTrial lance PASS wave=%d preview=1 ready=1 stick=1 spent=2 pulses=3 hits=%d writes=0"),
            R.Wave,R.WitnessPulses);
        End(true,TEXT("ok"));
    }
