#include "LifelinePrivate.h"
#include "Field.h"
#include "AudioFX.h"
#include "FarSound.h"
#include "Hero.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

namespace LifelineOps
{
bool IndividualOrders()
{
#if !UE_BUILD_SHIPPING
    static const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicLifelineOrders"));
    return !Classic;
#else
    return true;
#endif
}
FVector RadioPoint(const AField& F,int32& Found)
{
    const auto Start=F.Eye->GetComponentLocation();
    const auto Look=F.GetControlRotation().Vector();
    Found=INDEX_NONE;
    double Score=-1.;
    for(int32 K=0;K<F.Bots.Num();++K)
    {
        const auto& B=F.Bots[K];
        if(B.HP<=0||B.Cloaked)continue;
        const auto Hit=Wildhunt::Aim(B);
        const auto Gap=Hit-Start;
        const double Projection=Gap|Look;
        if(Projection<0.||Projection>5400.)continue;
        const double Error=(Gap-Look*Projection).Size()/FMath::Clamp(Projection*.085,85.,225.);
        const double Grade=1.-Error-.000018*Projection;
        if(Error>1.||Grade<=Score||!Clear(F,Start,Hit))continue;
        Found=K;Score=Grade;
    }
    if(Found>=0)return F.Bots[Found].Pos;
    FHitResult Result;
    const auto End=Start+Look*1850.;
    const bool Blocked=F.GetWorld()->LineTraceSingleByChannel(Result,Start,End,ECC_Visibility,
        FCollisionQueryParams(NAME_None,false,&F));
    const FVector Move=Blocked?Result.ImpactPoint-Look*65.-Start:End-Start;
    const FVector Here=Floor(F);
    for(int32 Step=10;Step>0;--Step)
    {
        const auto Spot=F.Nav.OnFloor(Start+Move*(Step*.1));
        if(F.Nav.Connected(Spot)&&Clear(F,Start,Spot+FVector(0,0,83)))return Spot;
    }
    return Here;
}

void FRun::Command(AField& F,ECall Call,int32 To)
{
    if(!Manifest.Running()||Recovery>0||F.Dead||F.Clear)return;
    int32 Selected=INDEX_NONE;
    const FVector Place=RadioPoint(F,Selected);
    const int32 Price=Cost(Call);
    const int32 Who=IndividualOrders()?RecipientFor(Call,To):INDEX_NONE;
    if(Who>=0)
    {
        auto& A=Team[Who];
        const TCHAR* Name=Crew::Name(A.Hero);
        if(!A.Up())
        {
            FluxSoundAtGain(F.GetWorld(),FarSound::Unavailable,.33f);
            Say(FString::Printf(TEXT("%s    /    Cannot respond"),Name),1.7f);
            return;
        }
        // Keep the team order intact, including its timer. This ally will
        // rejoin it when the individual task ends or its target disappears.
        A.ReleaseOrder();
        auto& JobNow=A.Personal;
        const TCHAR* Answer=TEXT("Following you");
        if(Call==ECall::Mark&&Selected>=0)
        {
            auto& Enemy=F.Bots[Selected];
            JobNow.Action=EOrder::Focus;JobNow.Left=12.f;JobNow.Target=Enemy.Actor;
            Enemy.Marked=FMath::Max(6.f,Enemy.Marked);
            F.Flare(Wildhunt::Aim(Enemy),Tint(Who)*2.f,104,.34f,1,1.25f);
            Answer=Patrol.Feeds(Enemy.Actor)?TEXT("Cutting link"):Patrol.Rushing(Enemy.Actor)?
                TEXT("Stopping rush"):TEXT("Focusing target");
        }
        else if(Call==ECall::Post||Call==ECall::Mark)
        {
            JobNow.Action=EOrder::Post;JobNow.Left=Call==ECall::Post?25.f:9.f;
            JobNow.Point=F.Nav.Connected(Place)?Place:Floor(F);
            F.Flare(JobNow.Point+FVector(0,0,8),Tint(Who)*2.f,145,.72f,1,1.2f,true);
            Answer=TEXT("Holding position");
        }
        else if(Call==ECall::Cover)
        {
            JobNow.Action=EOrder::Cover;JobNow.Left=21.f;Answer=TEXT("Covering you");
        }
        else JobNow.Left=Order==EOrder::Rally?0.f:FMath::Max(0.f,OrderTime);
        Say(FString::Printf(TEXT("%s    /    %s"),Name,Answer));
        FluxSoundAtGain(F.GetWorld(),FarSound::Wheel(int(Call)),.49f);
        return;
    }
    if(!Price)Recall();
    const bool StrikeCall=Call==ECall::Barrage;
    if(Price)
    {
        const float Delay=StrikeCall?StrikeCD:SupportCD;
        if(Delay>0)
        {
            FluxSoundAtGain(F.GetWorld(),FarSound::Unavailable,.33f);
            Say(FString::Printf(TEXT("Support recharging   /   %.1f s"),Delay),1.6f);
            return;
        }
        if(!Manifest.Spend(Price))
        {
            FluxSoundAtGain(F.GetWorld(),FarSound::Unavailable,.33f);
            Say(FString::Printf(TEXT("Need %d radio %s    /    Finish a job"),Price,
                Price==1?TEXT("charge"):TEXT("charges")));
            return;
        }
        ++Support;
    }
    switch(Call)
    {
    case ECall::Mark:
        if(Selected>=0)
        {
            auto& B=F.Bots[Selected];
            Mark=B.Actor;MarkTime=12.f;Order=EOrder::Focus;OrderTime=12.f;
            B.Marked=FMath::Max(6.f,B.Marked);
            F.Flare(Wildhunt::Aim(B),FLinearColor(2.1f,.7f,.15f),104,.34f,1,1.25f);
            Say(Patrol.Feeds(B.Actor)?TEXT("Link cut    /    Focus on guard"):Patrol.Rushing(B.Actor)?
                TEXT("Rush stopped    /    Focus fire"):TEXT("Focus fire    /    Marked for 12 s"));
            for(auto& A:Team)A.Think=0;
        }
        else
        {
            MarkTime=9.f;Mark.Reset();
            Post=Place;Order=EOrder::Post;OrderTime=9.f;
            Say(TEXT("Move to ping    /    Regroup in 9 s"));
        }
        break;
    case ECall::Post:
        Post=Place;
        if(!F.Nav.Connected(Post))Post=Floor(F);
        Order=EOrder::Post;OrderTime=25.f;Mark.Reset();MarkTime=0;
        Say(TEXT("Hold this ground    /    25 seconds"));
        break;
    case ECall::Shelters:
    {
        const FVector At=Floor(F);
        SupportCD=Cooldown(Call,Rank);
        F.HP=FMath::Min(F.P->MaxHP(),F.HP+.27f*F.P->MaxHP());
        F.Shield=FMath::Max(F.Shield,.31f*F.P->MaxHP());
        F.FillMag();
        for(int32 K=0;K<Wing;++K)
        {
            auto& A=Team[K];
            if(!A.Up()||!Close(F,A.Feet,At,Paired::Radius(Wave)))continue;
            A.HP=FMath::Min(A.Max,A.HP+A.Max*.55f);A.Ammo=Magazine(K);
            A.Reload=0;A.Grace=FMath::Max(A.Grace,1.4f);
            F.TraceLight(At+FVector(0,0,80),A.Eye(),1,3,.38f);
        }
        F.Flare(At+FVector(0,0,13),FLinearColor(.19f,1.67f,.82f),585,.74f,1,1.52f,true);
        F.Burst(At+FVector(0,0,49),15,true);
        if(!PatchAlly(F))Say(TEXT("Field kit    /    Health, shield and magazines"));
        break;
    }
    case ECall::Rally:
        Order=EOrder::Rally;OrderTime=0;Mark.Reset();MarkTime=0;
        Say(TEXT("Rally    /    Follow in formation"));
        break;
    case ECall::Barrage:
        Strike=Place;StrikeCD=Cooldown(Call,Rank);Barrage=1.15f;Pulse=3;
        if(Aboard)LanceTip.Used();
        if(!DirectStrike(F,Selected))
        {
            F.Flare(Strike+FVector(0,0,11),FLinearColor(.22f,1.2f,2.3f),595,1.2f,1,1.16f,true);
            Say(TEXT("Sky lances    /    Three pulses inbound"));
        }
        break;
    case ECall::Cover:
        Order=EOrder::Cover;OrderTime=21.f;Mark.Reset();MarkTime=0;
        Say(TEXT("Close guard    /    Screen nearby threats"));
        break;
    }
    if(Order==EOrder::Post)
        F.Flare(Post+FVector(0,0,8),FLinearColor(.25f,1.46f,1.52f),145,.72f,1,1.2f,true);
    FluxSoundAtGain(F.GetWorld(),FarSound::Wheel(int(Call)),Price?.58f:.49f);
}
void FRun::StrikeStep(AField& F,float Dt)
{
    SupportCD=FMath::Max(0.f,SupportCD-Dt);
    StrikeCD=FMath::Max(0.f,StrikeCD-Dt);
    if(Manifest.OrderCharge<Manifest.Capacity())
    {
        Radio+=Dt;
        if(Radio>=Road::RadioPeriod(Wave)){Manifest.Power();Radio=0;}
    }
    else Radio=0;
    if(Pulse<=0)return;
    if(Volley.Following)FollowStrike(F,Dt);
    Barrage-=Dt;
    if(Barrage>0)return;
    --Pulse;Barrage=.48f;
    const FVector Center=Strike+FVector(0,0,81);
    const FVector Offset=FRotator(0,120*Pulse,0).Vector()*124.;
    F.TraceLight(Center+Offset+FVector(0,0,1050),Center,1,9,.235f);
    const float Radius=Road::Veteran(Wave)>=9?735.f:595.f;
    F.Flare(Center,FLinearColor(.25f,1.17f,2.2f),Radius*.77f,.44f,1,1.35f);
    F.Burst(Center,14,true);
    FluxWorldSound(F.GetWorld(),FarSound::LanceBurst,Center,.76f,7600.f);
    // Damage can swap-remove and can recursively trigger another takedown.
    // Resolve the original actor handles again before applying every pulse.
    TArray<TWeakObjectPtr<AActor>,TInlineAllocator<20>> Victims;
    for(const auto& B:F.Bots)
    {
        if(FVector::DistSquared2D(B.Pos,Strike)<Radius*Radius&&
            FMath::Abs(B.Pos.Z-Strike.Z)<233.&&Clear(F,Center,Wildhunt::Aim(B)))
            Victims.Add(B.Actor);
    }
    for(const auto& Actor:Victims)
    {
        const int32 Id=Find(F,Actor);
        if(Id<0)continue;
        const float Power=CombatScale(Wave)*(Rank>=5?100.f:78.f);
        if(Volley.Following)BreachStrike(F,Id);
#if !UE_BUILD_SHIPPING
        const float Health=F.Bots[Id].HP;
#endif
        F.Damage(Id,Power);
#if !UE_BUILD_SHIPPING
        // Count only actual HP loss on the designated lift target, between
        // these two instructions. Crew fire cannot satisfy the rehearsal.
        if(LanceWitness.IsValid()&&LanceWitness==Actor&&F.Bots.IsValidIndex(Id)&&
            F.Bots[Id].Actor==Actor.Get()&&F.Bots[Id].HP<Health)++WitnessPulses;
#endif
    }
    if(Volley.Following)Volley=FSpotterVolley{};
}
bool FRun::Input(AField& F,APlayerController& PC,float Dt)
{
    if(!F.Ready||!Manifest.Running()||F.Wait>0||F.Clear||F.Dead||F.Quick.Active||F.Settings||F.Dossier.Active)
    {
        Armed=Choosing=false;
        return false;
    }
    auto Tap=[&](FKey Key){return PC.WasInputKeyJustPressed(Key);};
    auto Held=[&](FKey Key){return PC.IsInputKeyDown(Key);};
    auto Axis=[&](FKey Key){return PC.GetInputAnalogKeyState(Key);};
    if(F.Chart)
    {
        Armed=Choosing=false;
        if(Tap(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Gamepad_RightShoulder)||Tap(EKeys::Tab))
        {
            Preview=Preview?0:Road::Stage(Wave);
            FluxSoundAtGain(F.GetWorld(),FarSound::RoutePage,.42f);
        }
        else if(Preview&&(Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)))Preview=0;
        else if(Tap(EKeys::M)||Tap(EKeys::Gamepad_Special_Right))
        {
            Preview=0;F.Chart=F.Menu=false;F.Quick.Fence(F,PC);
            FluxSound(F.GetWorld(),13);
        }
        else if(Preview)
        {
            if(Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter))Preview=Road::Stage(Wave);
            else if(Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Right))Preview=Road::Browse(Preview,1);
            else if(Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Left))Preview=Road::Browse(Preview,-1);
            else if(Tap(EKeys::Gamepad_DPad_Down)||Tap(EKeys::Down))Preview=Road::Browse(Preview,10);
            else if(Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Up))Preview=Road::Browse(Preview,-10);
        }
        else if(Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::Gamepad_FaceButton_Right)||
           Tap(EKeys::Escape))
        {
            F.Chart=F.Menu=false;
            F.Quick.Fence(F,PC);
            FluxSound(F.GetWorld(),13);
        }
        else if(Tender.Leg.Moving()&&!Tender.Leg.Chosen&&(Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::C)))
        {
            Tender.Order(F,*this);
        }
        else if(CanDetour()&&(Tap(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::T)))
        {
            Optional=!Optional;
            F.Guideway.Tick(F,0,true);
            FluxSoundAtGain(F.GetWorld(),FarSound::TrackPrism,.51f);
        }
        return true;
    }
    if(F.Menu){Armed=Choosing=false;return false;}
    if(Recovery>0)
    {
        // A downed operator cannot fire, open another activity, use potions
        // or manually heal. Enemies and rescuers keep their ordinary clock.
        F.ConsumeMovementInputVector();F.GetCharacterMovement()->StopMovementImmediately();
        Armed=Choosing=false;
        F.Firing=false;F.Evade=.5f;F.HP=0;
        TickArena(F.GetWorld(),Dt);
        F.Simulate(Dt);
        if(Recovery<=0)F.Quick.Fence(F,PC);
        return true;
    }
    const bool Interrupted=!F.Rejoin.Foreground||F.Rejoin.BlockPad;
    if(!Armed&&F.PadLink.PreviewGuard&&Tap(EKeys::Gamepad_Special_Left)&&!Tap(EKeys::Y))return true;
    if(!Armed&&Interrupted)return false;
    const bool Chord=!F.PadFeel.BlockLeft&&(Axis(EKeys::Gamepad_LeftTriggerAxis)>.35f||Held(EKeys::Gamepad_LeftTrigger));
    if(!Armed&&!Tap(EKeys::Y)&&!(Chord&&Tap(EKeys::Gamepad_Special_Left)))return false;
    // View and the D-pad share the left thumb. An RB tap cycles the same
    // four recipients while the other hand keeps the radio chord down.
    const bool NextBumper=(Armed?OnPad:!Tap(EKeys::Y))&&Tap(EKeys::Gamepad_RightShoulder);
    const bool NextRole=IndividualOrders()&&(NextBumper||Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Down));
    const bool PriorRole=IndividualOrders()&&(Tap(EKeys::Up)||Tap(EKeys::Gamepad_DPad_Up));
    const bool NextKey=Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Right)||Tap(EKeys::MouseScrollDown);
    const bool PrevKey=Tap(EKeys::Left)||Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::MouseScrollUp);
    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
    int32 Direct=INDEX_NONE;
    for(int32 K=0;K<CallCount;++K)if(Tap(Digits[K]))Direct=K;
    const bool Early=NextRole||PriorRole||NextKey||PrevKey||Direct>=0;
    // A device cut can synthesize a neutral View release. LensBlocked
    // carries the cancellation even when the fire trigger is neutral.
    // Reuse the ordinary cancel path, including the held-melee fence.
    const bool PadGesture=Armed?OnPad:!Tap(EKeys::Y);
    const bool Cancel=Interrupted||(PadGesture&&(F.Rejoin.LensBlocked||F.PadLink.PreviewGuard))||
        Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton);
    if(!Armed)
    {
        OnPad=!Tap(EKeys::Y);
        Armed=true;ChoiceAge=0;Selection=ECall::Mark;Recipient=INDEX_NONE;Stick=FVector2D::ZeroVector;
        Engaged=FMath::Abs(Axis(EKeys::Gamepad_RightX))>.38f||FMath::Abs(Axis(EKeys::Gamepad_RightY))>.38f;
        // Settings checks HoldsView() before using View. The initial press
        // can now share this frame with aim, recoil, travel and a trigger.
        if(!Early&&!Cancel)return false;
    }
    const bool Still=Held(OnPad?EKeys::Gamepad_Special_Left:EKeys::Y);
    ChoiceAge+=Dt;
    // A directional press during the initial hold belongs to the radio.
    // Letting it through for one tick could open the chart or cast a spell.
    // A key arriving on the same tick as release is still part of this
    // radio gesture. Never forward a late RB or number key to spellcasting.
    if(!Choosing&&(Early||(ChoiceAge>=HoldForRadio&&Still))&&!Cancel)
    {
        if(!F.GetCharacterMovement()->IsMovingOnGround()||F.Slip.Traveling()||F.Mobility.Launch||F.Mobility.Airborne)
        {
            Armed=false;Command(F,ECall::Mark);return true;
        }
        Choosing=true;F.ConsumeMovementInputVector();F.GetCharacterMovement()->StopMovementImmediately();
        F.Firing=false;F.StopJumping();F.PadFeel.Sprinting=false;F.Arts.Grip.Cancel();
        F.LineOps.Cancel();F.Vector.Cancel();F.Kiln.Cancel();F.Glass.Cancel();F.Lode.Cancel();F.Brass.Cancel();F.Aurora.Cancel();
        FluxSoundAtGain(F.GetWorld(),FarSound::RadioOpen,.41f);
    }
    if(Choosing&&!Cancel)
    {
        F.Afterstorm.Cancel();F.PadFeel.TriggerHeld=false;
        if(NextRole!=PriorRole)
        {
            Recipient=ChangeRecipient(Recipient,NextRole?1:-1);
            FluxSoundAtGain(F.GetWorld(),FarSound::RoutePage,.38f);
        }
        const FVector2D Thumb(Axis(EKeys::Gamepad_RightX),-Axis(EKeys::Gamepad_RightY));
        const bool Latched=Stick.SizeSquared()>=24.*24.;
        if(Thumb.SizeSquared()<.15)Engaged=false;
        float MX=0,MY=0;
        PC.GetInputMouseDelta(MX,MY);
        if(!Engaged&&Thumb.SizeSquared()>.26)Stick=Thumb*110.;
        else if(FMath::Abs(MX)+FMath::Abs(MY)>.005f)
        {
            Stick+=FVector2D(MX,-MY)*3.1;
            if(Stick.SizeSquared()>105.*105.)Stick=Stick.GetSafeNormal()*105.;
        }
        if(Stick.SizeSquared()>=24.*24.)
        {
            const double Angle=FMath::Atan2(Stick.X,-Stick.Y);
            Selection=WheelChoice(Angle*CallCount/(2.*UE_DOUBLE_PI),Selection,Latched);
        }
        if(NextKey!=PrevKey)
        {
            Selection=ECall((int32(Selection)+(NextKey?1:-1)+CallCount)%CallCount);
            Stick=FVector2D::ZeroVector;Engaged=Thumb.SizeSquared()>=.15;
        }
        if(Direct>=0)
        {
            Selection=ECall(Direct);Stick=FVector2D::ZeroVector;Engaged=Thumb.SizeSquared()>=.15;
        }
    }
    const bool Confirm=Choosing&&(Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter)||Tap(EKeys::LeftMouseButton));
    // The press owns the View edge. Normal stick, aim and trigger updates
    // continue through a quick ping, until the command wheel really opens.
    const bool Consume=Choosing||Cancel;
    if(!Still||Cancel||Confirm)
    {
        if(!Cancel)Command(F,Choosing?Selection:ECall::Mark,Choosing?Recipient:INDEX_NONE);
        if(Choosing)
        {
            F.Quick.Fence(F,PC);
            // Both alternate melee layouts use a button the radio owns.
            // An action in progress can finish, but held wheel buttons must
            // not repeat a swing on the first resumed tick.
            const int32 Scheme=F.P->Edges.Layout;
            if((Scheme==2&&Held(EKeys::Gamepad_RightShoulder))||(Scheme==1&&Held(EKeys::Gamepad_DPad_Left)))
            {
                F.Blades.WaitRelease=true;
                F.Blades.Repeating=false;
                F.Blades.Buffered=0;
            }
            F.PadFeel.BlockLook=F.PadFeel.BlockLook||FMath::Abs(Axis(EKeys::Gamepad_RightX))>.2f||
                FMath::Abs(Axis(EKeys::Gamepad_RightY))>.2f;
            F.Stick=F.Drift=FVector2D::ZeroVector;
        }
        Armed=Choosing=false;
    }
    return Consume;
}
}
