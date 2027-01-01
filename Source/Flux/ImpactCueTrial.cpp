#include "Field.h"
#include "CombatGauges.h"

#if !UE_BUILD_SHIPPING
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

void FluxImpactCueTrial(AField& F,float Previous)
{
    using EKind=ImpactCue::EKind;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        ImpactCue::FReport Prior;
        float Start=-1,Health=0,StrikeTime=0;
        int32 Views=0,Saves=0;
        bool Bolt=false,Turn=false,Shield=false,Defeat=false,Done=false;
    };
    static FRun R;
    if(R.Owner.Get()!=&F||Previous<=0){R=FRun{};R.Owner=&F;}
    if(R.Done)return;
    const auto& Hit=F.LastImpact;
    auto End=[&](const TCHAR* Reason)
    {
        R.Done=true;
        if(Reason||F.TrialFail)
        {
            F.TrialFail=true;
            UE_LOG(LogTemp,Error,TEXT("ImpactCue complete FAIL %s t=%.3f age=%.3f hp=%.3f shield=%.3f since=%.3f evade=%.3f kind=%d lost=%.3f blocked=%.3f dead=%d wait=%.2f views=%d"),
                Reason?Reason:TEXT("prior failure"),F.Clock,F.Age,F.HP,F.Shield,F.SinceHit,F.Evade,int(Hit.Kind),
                Hit.Lost,Hit.Blocked,int(F.Dead),F.Wait,R.Views);
        }
        else UE_LOG(LogTemp,Display,TEXT("ImpactCue complete PASS bolt=%d turn=%d shield=%d protected=%d defeat=%d redeploy=1 views=%d"),
            int(R.Bolt),int(R.Turn),int(R.Shield),R.Saves,int(R.Defeat),R.Views);
        FPlatformMisc::RequestExit(false);
    };
    auto* PC=Cast<APlayerController>(F.GetController());
    if(!F.Test||!F.TrialMode||!PC||!F.P||F.P->GetOuter()!=GetTransientPackage()||F.Story||F.Practice||
       F.Proof.Active||F.GateEnabled||!FApp::CanEverRender()||
       !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))||
       !FParse::Param(FCommandLine::Get(),TEXT("FluxSiege")))
    {End(TEXT("isolated offscreen siege trial required"));return;}
    if(F.Clock>11.f){End(TEXT("automatic redeploy or capture timed out"));return;}
    if(F.Clock<.25f)return;
    auto Shot=[&](const TCHAR* Name)
    {
        if(FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
        {
            if(FScreenshotRequest::IsScreenshotRequested()){End(TEXT("capture overlap"));return;}
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(FString(Name)+TEXT(".png")),false,false);
        }
        UE_LOG(LogTemp,Display,TEXT("ImpactCue view %s t=%.2f"),Name,F.Clock);
        ++R.Views;
    };
    auto Clean=[&]()
    {
        return Hit.Kind==EKind::Other&&Hit.Toward.IsNearlyZero()&&!Hit.Boss&&!Hit.ShieldOnly&&
            !Hit.Protected&&!Hit.Lethal&&Hit.Lost==0&&Hit.Blocked==0&&Hit.PriorHP==0&&Hit.PriorShield==0&&!Hit.Visible(F.SinceHit);
    };
    auto Remember=[&](){R.Prior=Hit;R.Health=F.HP;R.StrikeTime=F.SinceHit;};
    auto Unchanged=[&]()
    {
        return F.HP==R.Health&&F.SinceHit>=R.StrikeTime&&Hit.Kind==R.Prior.Kind&&
            Hit.Toward.Equals(R.Prior.Toward,.001)&&Hit.Lost==R.Prior.Lost&&Hit.Blocked==R.Prior.Blocked&&
            Hit.Boss==R.Prior.Boss&&Hit.Protected==R.Prior.Protected&&Hit.ShieldOnly==R.Prior.ShieldOnly&&
            Hit.Lethal==R.Prior.Lethal&&Hit.PriorHP==R.Prior.PriorHP&&Hit.PriorShield==R.Prior.PriorShield;
    };
    if(R.Start<0)
    {
        // Only the transient test profile is used. Keep a live sector and its
        // normal damage, projectile, HUD, death and automatic retry updates.
        F.P->JourneyId=0;F.P->ProfileSlot=INDEX_NONE;F.P->CampaignSeed=F.Seed=757;
        F.P->Wave=1;F.P->PetSlot=FieldPet::Alone;
        F.Ready=true;F.Sector();
        F.Menu=F.Chart=false;F.BossPending=false;F.Left=7;F.Spawn=999;F.ToastTime=0;
        for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
        F.Bots.Reset();
        F.GetCharacterMovement()->StopMovementImmediately();
        PC->SetControlRotation(FRotator::ZeroRotator);
        if(!F.Opening.Siege.Enabled||F.Dead||F.Clear||!Clean()||F.P->MaxHP()!=100.f||F.HP!=100.f)
        {End(TEXT("initial campaign fixture"));return;}
        R.Start=F.Clock;return;
    }
    auto At=[&](float T){return Previous<R.Start+T&&F.Clock>=R.Start+T;};
    auto Bearing=[&](double X,double Y){return Hit.Bearing(PC->GetControlRotation().Yaw).Equals(FVector2D(X,Y),.015);};
    if(At(.50f))
    {
        const auto Here=F.GetActorLocation();
        F.Ammo=F.P->Magazine()/5;
        F.Mags.Add(F.P->Equipped,F.Ammo);
        R.Health=F.HP;
        F.Bolt(Here+FVector(0,250,0),Here,900,9);
        if(F.Bolts.Num()!=1||!Clean()){End(TEXT("projectile must travel before contact"));return;}
    }
    if(At(.85f))
    {
        if(!F.Bolts.IsEmpty()||Hit.Kind!=EKind::Bolt||Hit.Boss||Hit.ShieldOnly||Hit.Protected||Hit.Lethal||
           !Hit.Visible(F.SinceHit)||F.SinceHit>=.26f||!Bearing(1,0)||Hit.Lost<=0||Hit.Blocked!=0||
           FMath::Abs(Hit.Lost-(R.Health-F.HP))>.01f||Hit.PriorHP!=R.Health||Hit.PriorShield!=0.f)
        {End(TEXT("right-side projectile damage and bearing"));return;}
        R.Bolt=true;Remember();
        F.TakeHit(40,true,{EKind::Charge,FVector(-1,0,0)});
        if(!Unchanged()){End(TEXT("hit cooldown overwrote cue"));return;}
        const auto M=CombatGauges::Weapon(F.Ammo,F.P->Magazine(),F.Reload,F.P->ReloadTime());
        if(M.State!=CombatGauges::EReserve::Low||M.Fill!=M.Notch)
        {End(TEXT("low magazine boundary"));return;}
        Shot(TEXT("ImpactBolt"));
    }
    if(At(1.02f))
    {
        PC->SetControlRotation(FRotator(0,90,0));
        if(!Unchanged()||!Bearing(0,-1)||!Hit.Visible(F.SinceHit)||F.SinceHit<.26f)
        {End(TEXT("frozen world bearing after quarter turn"));return;}
        R.Turn=true;F.Evade=.08f;Remember();
        F.TakeHit(20,false,{EKind::Blast,FVector(0,-1,0)});
        if(!Unchanged()){End(TEXT("evaded hit overwrote cue"));return;}
    }
    if(At(1.16f))
    {
        if(F.Evade>0){End(TEXT("evasion did not expire"));return;}
        const auto Here=F.GetActorLocation();
        F.Calling.Aegis=.43f;Remember();
        F.Bolt(Here-FVector(0,210,0),Here,1100,12);
        if(F.Bolts.Num()!=1){End(TEXT("second projectile did not launch"));return;}
    }
    if(At(1.43f)&&(!F.Bolts.IsEmpty()||F.Calling.Aegis<=0||!Unchanged()||!Hit.Visible(F.SinceHit)))
    {End(TEXT("intercepted projectile overwrote cue"));return;}
    // Exercise the same X input as the game and inspect the actual
    // reload at the moment the player's shield absorbs the next hit.
    const bool Press=At(1.54f);
    if(Press||At(1.64f)){
        PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),
            EKeys::Gamepad_FaceButton_Left,Press?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    }
    if(At(1.76f))
    {
        if(F.SinceHit<.84f||Hit.Visible(F.SinceHit)||F.Calling.Aegis>0)
        {End(TEXT("expired arrow or interceptor"));return;}
        F.Shield=25;const float Before=F.HP;
        F.TakeHit(8,false,{EKind::Melee,FVector(1,0,0)});
        if(Hit.Kind!=EKind::Melee||!Hit.ShieldOnly||Hit.Lost!=0||Hit.Blocked<=0||Hit.Boss||Hit.Lethal||
           Hit.Protected||F.HP!=Before||Hit.PriorHP!=Before||FMath::Abs(Hit.PriorShield-25.f)>.01f||F.Shield<=0||FMath::Abs(25.f-F.Shield-Hit.Blocked)>.01f||!Bearing(-1,0))
        {End(TEXT("shield-only attribution"));return;}
        R.Shield=true;
    }
    if(At(1.97f))
    {
        if(!Hit.ShieldOnly||!Hit.Visible(F.SinceHit)){End(TEXT("shield cue did not persist"));return;}
        const auto M=CombatGauges::Weapon(F.Ammo,F.P->Magazine(),F.Reload,F.P->ReloadTime());
        const auto HP=CombatGauges::Vitals(F.HP,F.P->MaxHP(),F.Shield,Hit.PriorHP,Hit.PriorShield,F.SinceHit);
        if(M.State!=CombatGauges::EReserve::Cycling||M.Fill<=0||M.Fill>=1||M.Tenths<=0||
           HP.Absorbed<=0||HP.Damage>0||HP.Barrier<=0||HP.Opacity<=0)
        {End(TEXT("Xbox reload and active shield meter"));return;}
        Shot(TEXT("ImpactShield"));
    }
    if(At(2.50f))
    {
        F.HP=.8f*F.P->MaxHP();F.Shield=0;
        F.TakeHit(32,true,{EKind::Blast,FVector(0,1,0)});
        if(Hit.Kind!=EKind::Blast||!Hit.Boss||!Hit.Protected||Hit.Lethal||Hit.ShieldOnly||
           F.HP!=1.f||Hit.Lost!=79.f||F.Evade<1.24f||!Bearing(0,-1))
        {End(TEXT("lethal boss hit at 80 percent"));return;}
        ++R.Saves;
    }
    if(At(2.70f))
    {
        if(!Hit.Protected||!Hit.Visible(F.SinceHit)){End(TEXT("protected cue did not persist"));return;}
        const auto HP=CombatGauges::Vitals(F.HP,F.P->MaxHP(),F.Shield,Hit.PriorHP,Hit.PriorShield,F.SinceHit);
        if(!HP.Critical||HP.Opacity<=0||HP.Damage<.74f||HP.Absorbed>0)
        {End(TEXT("protected critical HP warning"));return;}
        Shot(TEXT("ImpactGuard"));
    }
    if(At(2.99f))
    {
        if(F.SinceHit<=.26f||F.Evade<=0){End(TEXT("missing Last Stand window"));return;}
        Remember();F.TakeHit(40,true,{EKind::Beam,FVector(1,0,0)});
        if(!Unchanged()){End(TEXT("protected follow-up overwrote cue"));return;}
    }
    if(At(4.06f))
    {
        if(F.Evade>0||Hit.Visible(F.SinceHit)){End(TEXT("escape window did not expire"));return;}
        if(F.Reload>0||F.Ammo!=F.P->Magazine()||
           CombatGauges::Vitals(F.HP,F.P->MaxHP(),F.Shield,Hit.PriorHP,Hit.PriorShield,F.SinceHit).Opacity!=0)
        {End(TEXT("X refill, full magazine and expired damage trail"));return;}
        UE_LOG(LogTemp,Display,TEXT("CombatGauge PASS ammo=low reload=X barrier=1 critical=1 refill=1"));
        F.HP=F.P->MaxHP();
        F.TakeHit(9.1f,true,{EKind::Quake,FVector(-1,0,0)});
        if(Hit.Kind!=EKind::Quake||!Hit.Boss||Hit.Lethal||!Hit.Protected||!Hit.Visible(F.SinceHit)||
           F.Evade<1.24f||F.HP<=1.f||F.HP>10.f||FMath::Abs(Hit.Lost+F.HP-100.f)>.01f)
        {End(TEXT("close call must preserve positive HP"));return;}
        ++R.Saves;
    }
    if(At(5.55f))
    {
        if(F.Evade>0||F.HP<=0||F.HP>=.8f*F.P->MaxHP())
        {End(TEXT("low-health defeat setup"));return;}
        const float Before=F.HP;
        F.TakeHit(32,true,{EKind::Beam,FVector(0,-1,0)});
        if(F.HP>0||!Hit.Boss||!Hit.Lethal||Hit.Protected||Hit.Visible(F.SinceHit)||
           Hit.Kind!=EKind::Beam||Hit.Lost!=Before||!FCString::Strstr(Hit.Advice(),TEXT("cover")))
        {End(TEXT("lethal damage credit or beam advice"));return;}
    }
    if(At(6.12f))
    {
        if(!F.Dead||F.Wait<=0||!Hit.Lethal||Hit.Kind!=EKind::Beam||Hit.Visible(F.SinceHit))
        {End(TEXT("defeat tip lost before redeployment"));return;}
        R.Defeat=true;Shot(TEXT("ImpactDefeat"));
    }
    if(R.Defeat&&!F.Dead&&F.Wait<=0&&!FScreenshotRequest::IsScreenshotRequested())
    {
        if(!F.Ready||F.Clear||F.P->Wave!=1||F.HP!=F.P->MaxHP()||!Clean()||
           !R.Bolt||!R.Turn||!R.Shield||R.Saves!=2||R.Views!=4)
        {End(TEXT("real sector retry did not clear report or missed a gate"));return;}
        End(nullptr);
    }
}
#endif
