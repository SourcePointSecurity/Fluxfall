    // Inside Outland::Display::FPage. The watch sits below the order card.
    // Flying pet captions start at x=301 or y=216. A failed save keeps its
    // own row, even in the middle of a wave.
    bool ShortWatch()const
    {
        return F.OutputCab.Applied.Compact||F.SaveFail;
    }
    Markers::FRect WatchBounds()const
    {
        return {27.f,155.f,297.f,ShortWatch()?189.f:211.f};
    }
    FLinearColor WaveInk()const
    {
        return S.Swarm.Clear()?Jade:S.Swarm.Fighting()?Red:Amber;
    }
    bool ValveVisible()const
    {
        return S.Swarm.Fighting()&&S.Swarm.ValveReady;
    }
    FString WaveTitle()const
    {
        const auto& Raid=S.Swarm;
        return FString::Printf(TEXT("Wave %d / %d    %s"),Raid.Wave,Raid.Total,
            Raid.Clear()?TEXT("Cleared"):Raid.Name());
    }
    const TCHAR* WaveAdvice()const
    {
        const auto& Raid=S.Swarm;
        if(Raid.Clear())return Raid.Wave==Raid.Total?
            TEXT("Find cover. The guardian is next."):TEXT("Regroup before the next wave.");
        if(Raid.Warning())return TEXT("Face the approach and find cover.");
        if(ValveVisible())return TEXT("Enter the cyan ring for shield and dodge.");
        return TEXT("Move freely. Defeat the whole wave.");
    }
    void WaveWatch()const
    {
        const auto& Raid=S.Swarm;
        const FLinearColor Ink=WaveInk();
        const bool Short=ShortWatch(),Live=Raid.Fighting(),Rest=Raid.Clear();
        const auto R=WatchBounds();
        const float Mid=(R.T+R.B)*.5f-1.f;
        const float DialX=Short?48.f:54.f;
        const float WordX=Short?69.f:82.f;
        const float Radius=Short?10.f:15.f;

        // Completed waves stay lit. The separate strip below shows the
        // actual time left or live contacts, never an estimated arrival.
        const int32 Count=FMath::Max(1,Raid.Total);
        const float Slot=306.f/Count;
        for(int32 I=0;I<Count;++I)
        {
            const bool Current=I==Raid.Wave-1;
            Box(44+I*Slot,139,Slot-4,4,I<Raid.Wave-1?Jade:Current?Ink:Track);
        }
        Box(R.L,R.T,R.R-R.L,R.B-R.T,Base);
        Box(R.L,R.T,4,R.B-R.T,Ink);
        Box(194,R.T+4,1,R.B-R.T-11,Track);
        if(Rest)
        {
            Glyph(ESign::Done,DialX,Mid,Radius*.8f,Jade,3.f);
        }
        else
        {
            // Ingress uses the lane center. Once the wave has landed, the
            // arrow follows the nearest survivor, including behind the player.
            const FVector To=(Live?Raid.Contact:Raid.Approach)-F.GetActorLocation();
            const double Yaw=To.SizeSquared2D()>1.?To.Rotation().Yaw:90.*Raid.Side;
            const double Turn=FRotator::NormalizeAxis(Yaw-F.GetControlRotation().Yaw);
            for(int32 Sign:{-1,1})
            {
                Line(DialX+Sign*Radius,Mid,DialX+Sign*(Radius+3.f),Mid,2.f,Dim);
                Line(DialX,Mid+Sign*Radius,DialX,Mid+Sign*(Radius+3.f),2.f,Dim);
            }
            Arrow(DialX,Mid,Turn,Radius*.8f,White);
        }
        const FString Lane=Live?DistanceTo(Raid.Contact):FString(DirectionName(Raid.Side))+TEXT(" lane");
        const FString Phase=Rest?(Raid.Wave==Raid.Total?TEXT("GUARDIAN"):TEXT("NEXT WAVE")):
            Live?TEXT("NEAREST"):TEXT("INCOMING");
        if(Short)
        {
            Text(Rest?Phase:Live?FString(TEXT("Nearest  "))+Lane:Lane,WordX,Mid-9,16,
                White,false,188-WordX);
        }
        else
        {
            Text(Phase,WordX,R.T+6,14,Ink,false,188-WordX);
            Text(Rest?FString(TEXT("Recovery")):Lane,WordX,R.T+25,17,White,false,188-WordX);
        }
        // Ceil in tenths so the final fraction of a second never reads 0.0.
        const int32 Ticks=FMath::Max(1,FMath::CeilToInt(Raid.Countdown*10.f));
        const FString Value=Live?FString::Printf(TEXT("%d left"),Raid.Alive):
            FString::Printf(TEXT("%d.%d s"),Ticks/10,Ticks%10);
        Text(Value,245,Mid-(Short?11.f:15.f),Short?19.f:26.f,White,true,89);
        const float Left=Live?float(Raid.Alive)/FMath::Max(1,Raid.Initial):
            Raid.Countdown/FMath::Max(.01f,Raid.Delay);
        Bar(R.L+4,R.B-3,R.R-R.L-4,3,Left,Ink);
    }
