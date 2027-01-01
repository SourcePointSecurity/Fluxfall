    // The capture and movement budget already ran. Use the live chapter
    // commander and a real guard for the paired support rehearsal. The
    // operator orders enter through Command, and both paid calls go through
    // LT, View and stick input just like the opening Xbox wheel exercise.
    else if(T.Phase==241&&Elapsed>.14f&&R.PairedCalls()&&R.Patrol.Grade)
    {
        Position(R.Site[Pad]);
        R.Command(F,ECall::Rally);
        R.Manifest.OrderCharge=3;R.Radio=R.SupportCD=R.StrikeCD=0;
        R.NextPair=8.f;F.Evade=7.f;
        for(auto& Peer:R.Team)
        {
            Peer.HP=Peer.Max;Peer.Bleed=Peer.Help=0;Peer.Supporting=false;
            Peer.Grace=7.f;Peer.Skill=7.f;Peer.Patched=false;
        }
        T.Paid=R.Support;
        Go(242);
    }
    else if(T.Phase==242||T.Phase==243)
    {
        const bool Kit=T.Phase==242;
        auto Cross=[&](float At){return Elapsed>=At&&Elapsed-Dt<At;};
        const bool Aim=Elapsed>.08f&&Elapsed<1.1f;
        const bool Stick=Elapsed>.55f&&Elapsed<.98f;
        Axis(EKeys::Gamepad_LeftTriggerAxis,Aim?1.f:0.f);
        Axis(EKeys::Gamepad_RightX,Stick?(Kit?.86f:-.86f):0.f);
        Axis(EKeys::Gamepad_RightY,Stick?-.5f:0.f);
        if(Cross(.22f))Button(EKeys::Gamepad_Special_Left,true);
        if(Cross(1.03f))Button(EKeys::Gamepad_Special_Left,false);
        const auto Here=Floor(F);
        auto& Medic=R.Team[0];
        auto& Breacher=R.Team[1];
        auto& Scout=R.Team[2];
        if(Cross(.74f))
        {
            if(!Need(R.Choosing&&R.OnPad&&R.Selection==(Kit?ECall::Shelters:ECall::Barrage),
                Kit?TEXT("Xbox paired kit preview"):TEXT("Xbox paired lance preview")))return;
            if(Kit)
            {
                Medic.Feet=Here+FVector(37,0,0);
                Breacher.Feet=Here+FVector(-48,0,0);
                Breacher.HP=0;Breacher.Bleed=2.f;Breacher.Help=0;
                R.Command(F,ECall::Cover);
                if(!Need(R.KitPatient(F)<0,TEXT("team guard cannot claim personal triage")))return;
                R.Command(F,ECall::Cover,0);
                if(!Need(R.KitPatient(F)==1,TEXT("ordered medic sees fallen breacher")))return;
            }
            else
            {
                const int32 Commander=Find(F,R.Ward);
                if(!Need(Commander>=0,TEXT("paired support retains live commander")))return;
                // Find a short visible lane within the current district. Use
                // real geometry and retain the original bodies and hit points.
                auto Shift=[](FHostile& B,FVector At)
                {
                    B.Pos=B.Prev=At;B.Actor->SetActorLocation(B.At(85));
                    B.Cloaked=false;B.Wind=B.Stun=B.Disrupt=B.Marked=0;B.Attack=4.f;
                };
                R.Recall();
                Scout.Feet=Here;Breacher.Feet=Here;
                Scout.Supporting=Breacher.Supporting=false;
                Scout.Skill=Breacher.Skill=4.f;
                int32 Seen=INDEX_NONE;
                FVector Flank=Here;
                for(int32 Step=0;Step<24;++Step)
                {
                    const auto Heading=FRotator(0,15.*Step,0);
                    const auto At=F.Nav.OnFloor(Here+Heading.Vector()*630.);
                    const auto Side=F.Nav.OnFloor(At+Heading.RotateVector(FVector(0,265,0)));
                    if(!F.Nav.Connected(At)||!F.Nav.Connected(Side)||
                        !Close(F,Here,At,720.)||!Close(F,At,Side,310.))continue;
                    auto& Chief=F.Bots[Commander];
                    Shift(Chief,At);
                    PC.SetControlRotation((Wildhunt::Aim(Chief)-F.Eye->GetComponentLocation()).Rotation());
                    RadioPoint(F,Seen);
                    if(Seen==Commander&&LifelineOps::Clear(F,Scout.Eye(),Wildhunt::Aim(Chief)))
                    {Flank=Side;break;}
                    Seen=INDEX_NONE;
                }
                if(!Need(Seen==Commander,TEXT("Warden in scout and player sight")))return;
                R.ArmInterception(F,true);
                for(auto& Linker:R.Patrol.Linkers)
                {
                    const int32 Linked=Find(F,Linker.Source);
                    if(Linked<0)continue;
                    Shift(F.Bots[Linked],Flank);break;
                }
                R.Patrol.Clock=0;R.Links(F,.01f);
                R.Command(F,ECall::Mark);
                if(!Need(!R.ScoutReady(F,Commander),TEXT("team focus cannot claim personal guidance")))return;
                R.Command(F,ECall::Mark,2);
                if(!Need(R.ScoutReady(F,Commander)&&R.BreachReady(F,Commander,F.Bots[Commander].Pos),
                    TEXT("scout and breacher ready at linked commander")))return;
                Breacher.Supporting=true;
                if(!Need(!R.BreachReady(F,Commander,F.Bots[Commander].Pos),TEXT("aid overrides paired disruption")))return;
                Breacher.Supporting=false;
            }
            if(FParse::Param(Args,TEXT("FluxAssistShots")))Photo(Kit?TEXT("16-Triage"):TEXT("17-Guidance"));
        }
        if(Elapsed<1.19f)return;
        if(Kit)
        {
            if(!Need(!R.Choosing&&R.Support==T.Paid+1&&R.Manifest.OrderCharge==2&&R.SupportCD>0&&
                Breacher.Down()&&Breacher.Patched&&Breacher.Help>=.95f&&Breacher.Bleed>7.f&&R.KitPatient(F)<0,
                TEXT("paired field kit stabilizes once without auto revive")))return;
            R.Aid(F,0,1,.84f);
            if(!Need(Breacher.Up(),TEXT("medic finishes paired rescue at contact")))return;
            Go(243);
        }
        else
        {
            const int32 Id=Find(F,R.Ward);
            if(!Need(Id>=0&&!R.Choosing&&R.Support==T.Paid+2&&!R.Manifest.OrderCharge&&R.StrikeCD>0&&
                R.Pulse==3&&R.Volley.Following&&R.Volley.Target==R.Ward,
                TEXT("three paid pulses bound to scout focus")))return;
            const float BeforeHP=F.Bots[Id].HP;
            const auto Origin=R.Volley.Origin;
            const auto Shift=FMath::Lerp(Origin,Here,.2);
            F.Bots[Id].Pos=F.Bots[Id].Prev=Shift;
            F.Bots[Id].Actor->SetActorLocation(F.Bots[Id].At(85));
            R.StrikeStep(F,.045f);
            if(!Need(FVector::Dist2D(R.Strike,Origin)>70.&&R.Strike.Equals(Shift,1.)&&R.Volley.Following,
                TEXT("moving strike follows the original actor")))return;
            R.StrikeStep(F,1.2f);
            const int32 Hit=Find(F,R.Ward);
            if(!Need(Hit>=0&&F.Bots[Hit].HP<BeforeHP&&F.Bots[Hit].Disrupt>=Paired::BreakTime&&
                !R.Volley.Following&&R.Pulse==2,TEXT("first impact disrupts linked Warden")))return;
            F.Bots[Hit].Disrupt=0;
            R.StrikeStep(F,.49f);R.StrikeStep(F,.49f);
            const int32 Remaining=Find(F,R.Ward);
            if(!Need(Remaining>=0&&R.Strike.Equals(Shift,1.)&&R.Pulse==0&&F.Bots[Remaining].Disrupt<=0&&
                R.Support==T.Paid+2,TEXT("later impacts stay fixed without another disruption")))return;
            R.Command(F,ECall::Barrage);
            if(!Need(!R.Volley.Following&&R.Pulse==0&&R.Support==T.Paid+2,
                TEXT("cooldown cannot start another guided strike")))return;
            UE_LOG(LogTemp,Display,TEXT("LifelineTrial paired PASS wave=%d calls=2 spent=3 stabilize=1 pulses=3 disrupt=1"),
                R.Wave);
            Go(244);
        }
    }
