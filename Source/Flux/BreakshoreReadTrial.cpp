#include "BreakshoreReads.h"
#include "BreakshoreReadArt.h"
#include "BreakshoreFauna.h"
#include "Field.h"
#include "FieldContacts.h"
#include "Highcourt.h"
#include "HighcourtArt.h"
#include "PolarGallery.h"
#include "Tactics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFluxReadCoverage,"Flux.Breakshore.Warnings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::CommandletContext|EAutomationTestFlags::ProductFilter)
bool FFluxReadCoverage::RunTest(const FString&)
{
    namespace R=BreakshoreReads;
    using E=R::ESign;
    if(R::Describe(0,0,false,false,false)!=E::Slash||R::Describe(1,0,false,false,false)!=E::Dart||
       R::Describe(4,0,false,false,true)!=E::Rush||R::Describe(2,0,false,false,false)!=E::Blast||
       R::Describe(10,0,false,true,false)!=E::Aid||R::Describe(10,0,false,false,false)!=E::Dart||
       R::Describe(5,0,true,false,false)!=E::Warden||R::Describe(27,0,false,false,false)!=E::None)
        return TestTrue(TEXT("Attack shape follows the committed action"),false);
    for(int Kind=1;Kind<=10;++Kind)if(R::Describe(0,Kind,false,false,false)==E::None)
        return TestTrue(TEXT("Species coverage"),false);
    for(int Kind=11;Kind<=14;++Kind)for(int Beat=0;Beat<2;++Beat){
        const auto V=BreakshoreFauna::Pattern(Kind,Beat);
        if(R::FirstOpen(V,0)!=E::None||R::FirstOpen(V,15)==E::None)
            return TestTrue(TEXT("Coastal attack masks"),false);
    }
    R::FSort Pool;
    for(int I=0;I<48;++I){
        R::FRow Row;
        Row.Score=I*.02;Row.Opponent=I;
        Pool.Push(Row);
    }
    if(Pool.Seen!=48||Pool.Used!=8||Pool.Candidate[0].Opponent!=47||
       R::Budget(false,false)!=4||R::Budget(false,true)!=3||R::Budget(true,true)!=2)
        return TestTrue(TEXT("Crowds keep only the highest priorities"),false);
    for(int Id=0;Id<Highcourt::Encounters;++Id){
        R::FImpact Kick;
        Kick.Catch(0,0,1500,true);
        if(Kick.Amount(.07)!=0.)return TestTrue(TEXT("No response to blocked shots"),false);
        for(int Hz:{12,30,60,90,144,240}){
            Kick={};
            for(int J=0;J<Hz;++J){
                const float At=float(J)/Hz;
                Kick.Catch(At,1.f+Id*2.f,1500.,J%2==0);
                if(Kick.Amount(At)<0.||Kick.Amount(At)>1.)
                    return TestTrue(TEXT("Rapid damage saturates"),false);
            }
            if(Kick.Amount(.99)<=0.||Kick.Amount(1.3)!=0.)return TestTrue(TEXT("Armor returns to rest"),false);
        }
    }
    return TestTrue(TEXT("One bounded dynamic section"),R::Capacity==76&&R::Shapes==6);
}
#endif

#if !UE_BUILD_SHIPPING
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

namespace BreakshoreReads
{
namespace Replays
{
constexpr int Views=15;
// The first six show one attack at a time. Pressure views use four
// independent lines, then a second rank and a frozen burst of real bolts.
// Paired shots use the same boss before and after a confirmed HP loss.
constexpr int District[]={2,2,2,2,350,350,350,350,350,354,354,35,35,358,358};
constexpr int Host[]={0,1,16,10,2,3};
constexpr int Expected[]={0,1,2,4,3,1};
static_assert(UE_ARRAY_COUNT(District)==Views&&UE_ARRAY_COUNT(Host)==6);
static bool After(int I){return I==10||I==12||I==14;}
static bool Pressure(int I){return I>=6&&I<=8;}
static int Armor(int I){return I<11?INDEX_NONE:I<13?36:3;}
struct FLog
{
    TWeakObjectPtr<AField> Owner;
    TWeakObjectPtr<AActor> Cover;
    int Shot=0,Frame=0,Step=0,Checks=0,Images=0,Crowd=0,Heavy=0,Compact=0,Blocks=0;
    int Bosses=0,Hits=0,Sections=0,Peak=0,Signs=0,Mask=0,Queries=0,Collected=0,Joints=0;
    double Sum=0.,Worst=0.;
    bool Done=false;
    FVector Forward=FVector::ForwardVector;
};
static void Clear(AField& F)
{
    for(auto& B:F.Bots)if(IsValid(B.Actor))B.Actor->Destroy();
    F.Bots.Reset();F.ResetFX();F.Squad.Reset();F.Orders.Reset(F);F.Packs.Reset();
    F.Opening.Active=F.BossPending=F.HasBoss=false;
    F.Left=99;F.Spawn=999;F.Anomaly=0;F.Age=4.f;
    F.HP=F.P->MaxHP();F.SinceHit=6;
    F.Shield=F.Evade=F.ToastTime=F.Bind=F.Fire=F.Reload=F.Swap=F.Hurt=0;
}
static FVector Offset(int I,int Seat)
{
    if(Pressure(I)){
        const double Scale=Seat<4?1.:1.34;
        const double Column=(Seat%4-1.5)*304.;
        return FVector(872.*Scale,Column*Scale,0.);
    }
    if(I==3)return Seat?FVector(851.,281.,0.):FVector(792.,-98.,0.);
    if(I>=9)return FVector(877.,0.,0.);
    return FVector(I==0?317.:I==5?899.:688.,0.,0.);
}
static bool Park(AField& F,FLog& T)
{
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Ground=F.Nav.OnFloor(F.GetActorLocation());
    F.Nav.Update(F.GetActorLocation());
    // Test the actual lanes so a new obstruction cannot turn a screenshot
    // into a view through a wall. Try nearby stand-off distances first.
    for(double Scale:{1.,.86,.72,1.13})for(int K=0;K<36;++K){
        const auto Heading=FRotator(0.,K*10.,0.);
        const auto Forward=Heading.Vector();
        const auto Side=FVector::UpVector^Forward;
        bool Good=true;
        for(int Seat=0;Seat<F.Bots.Num();++Seat){
            auto& B=F.Bots[Seat];
            const auto Point=F.Nav.OnFloor(Ground+Heading.RotateVector(Offset(T.Shot,Seat))*Scale);
            if(FMath::Abs(Ground.Z-Point.Z)>14||!F.Nav.Walkable(Point)){Good=false;break;}
            const auto Hub=Point+FVector(0,0,B.Lift+119.*B.Scale);
            if(!FluxContact::Path(&F,Hub,Eye)||!FluxContact::Path(&F,Hub+Side*112.,Eye)||
               !FluxContact::Path(&F,Hub-Side*112.,Eye)){Good=false;break;}
            B.Pos=B.Prev=Point;B.Lock=F.GetActorLocation();
            B.Turn=float((Eye-Point).Rotation().Yaw);
            B.Actor->SetActorLocationAndRotation(B.At(85),FRotator(0,B.Turn,0));
        }
        if(!Good)continue;
        T.Forward=Forward;
        return true;
    }
    return false;
}
static bool Spawn(AField& F,FLog& T)
{
    const int I=T.Shot;
    const int Count=I==3?2:I==6?4:Pressure(I)?8:1;
    const int Card=Armor(I);
    const int Leader=Card<0?5:Highcourt::Cards[Card].Host;
    static constexpr int Front[]={0,1,16,2,9,3,1,16};
    F.HasBoss=I>=9;F.BossType=INDEX_NONE;
    for(int Seat=0;Seat<Count;++Seat){
        const int Type=Pressure(I)?Front[Seat]:I>=9?Leader:Seat?1:Host[I];
        if(I==5){
            // The ordinary species probe uses its own dispatch switch.
            // Bind the guest rig through the live Lifeline entry point.
            auto& Guest=F.Bots.AddDefaulted_GetRef();
            Guest.Actor=F.GetWorld()->SpawnActor<AActor>();
            if(!Guest.Actor)return false;
            auto* Root=NewObject<USceneComponent>(Guest.Actor);
            Guest.Actor->SetRootComponent(Root);Root->RegisterComponent();
            Guest.Scale=1.f;Guest.Max=Guest.HP=54.f;Guest.Type=Type;
            Guest.Pos=Guest.Prev=F.Nav.OnFloor(F.GetActorLocation()+FVector(769.,0,0));
            if(!FluxLife::RecruitGuest(F,Guest,54.f,BreakshoreFauna::Slipfin))return false;
        }else F.AddBot(Type);
        if(F.Bots.Num()!=Seat+1)return false;
        auto& B=F.Bots.Last();
        if(B.Type!=Type||!IsValid(B.Actor)||(I==5&&!B.Maneuver.Coastal)||B.Diadem)return false;
        B.Pattern=B.Variant=0;B.Stun=B.Flash=B.Wind=B.Strike=B.Dash=B.Guard=B.Disrupt=0;
        B.Attack=8;B.Max=B.HP=10000.f;
        if(I==3&&Seat)B.HP=3600.f;
    }
    if(!Park(F,T))return false;
    if(I>=9){
        F.BossType=Leader;
        auto& B=F.Bots[0];
        if(!B.Boss()||B.CrownFight)return false;
        if(Card>=0&&(!Highcourt::Bind(F,B,Card)||!B.Diadem->Rig||!B.Diadem->Rig->Bound()))return false;
        ++T.Bosses;
    }
    for(int Seat=0;Seat<Count;++Seat){
        auto& B=F.Bots[Seat];
        if(I==3&&Seat)continue;
        B.WindMax=FluxTactics::Warning(B.Type);
        if(I==5){
            F.Anim(B,.016f,0);
            FluxLife::Tell(F,B);
            if(!B.Maneuver.Coastal->Armed||!B.Maneuver.Coastal->Mask)return false;
        }
        if(I==3){
            B.Sight.Aiding=true;B.Sight.Patient=F.Bots[1].At(110);
            B.Sight.NextLook=F.Age+50.f;
        }
        const float Fraction=Pressure(I)?.14f+.05f*Seat:I==0?.83f:I==1?.49f:.184f;
        B.Wind=B.WindMax*Fraction;
    }
    if(I==7||I==8){
        // The projectile positions are a frozen cross-section of two lines
        // of fire. Zero power isolates the presentation check from damage.
        const auto Eye=F.Eye->GetComponentLocation();
        const auto Across=FVector::UpVector^T.Forward;
        for(int J=0;J<24;++J){
            const double X=244.+(J%8)*70.;
            const double Y=(J%2?1.:-1.)*(76.+(J%7)*37.);
            const auto At=Eye+T.Forward*X+Across*Y+FVector(0.,0.,J%3==0?85.:-93.);
            F.Bolt(At,Eye+Across*(Y*.31),870.f,0.f);
        }
    }
    return true;
}
static void Face(AField& F,APlayerController& PC,FLog& T)
{
    const int I=T.Shot;
    const auto& B=F.Bots[0];
    const auto Eye=F.Eye->GetComponentLocation();
    const auto Target=I==5?FluxLife::Body(B):B.At(I>=9?119.f:106.f);
    PC.SetControlRotation(Pressure(I)?T.Forward.Rotation():(Target-Eye).Rotation());
    F.Eye->SetFieldOfView(Pressure(I)?84.f:I==0?83.f:I>=9?66.f:71.f);
}
static AActor* Screen(AField& F)
{
    auto* Body=F.GetWorld()->SpawnActor<AActor>();
    if(!Body)return nullptr;
    auto* Blocker=NewObject<UBoxComponent>(Body);
    Body->SetRootComponent(Blocker);
    Blocker->SetBoxExtent(FVector(54.,54.,136.));
    Blocker->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Blocker->SetCollisionResponseToAllChannels(ECR_Ignore);
    Blocker->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    Blocker->SetCanEverAffectNavigation(false);
    Blocker->SetGenerateOverlapEvents(false);
    Blocker->SetWorldLocation((F.Eye->GetComponentLocation()+F.Bots[0].At(112))*.5);
    Blocker->RegisterComponent();return Body;
}
static bool VerifyPlates(AField& F,FLog& T,bool Still)
{
    auto& B=F.Bots[0];
    if(!B.Diadem||!B.Diadem->Rig)return false;
    const auto& Rig=*B.Diadem->Rig;
    const FTransform Root=B.Actor->GetActorTransform();
    const auto Contact=B.ArmorImpact;
    if(!Rig.Bound()||Contact.Amount(F.Age)<.4)return false;
    // Sample twice at the same animation time. Only armor is allowed to
    // react. A motion-off fixture must match its unstruck pose exactly.
    FTransform Posed[HighcourtArt::FRig::Capacity];
    for(int J=0;J<Rig.Parts;++J){
        if(!Rig.Mesh[J].IsValid())return false;
        Posed[J]=Rig.Mesh[J]->GetRelativeTransform();
    }
    B.ArmorImpact={};
    Highcourt::Pose(F,B);
    int Different=0;
    for(int J=0;J<Rig.Parts;++J){
        const auto Base=Rig.Mesh[J]->GetRelativeTransform();
        Different+=int(!Posed[J].Equals(Base,.0001));
    }
    B.ArmorImpact=Contact;
    Highcourt::Pose(F,B);
    T.Joints+=Different;
    for(int J=0;J<Rig.Parts;++J)if(!Posed[J].Equals(Rig.Mesh[J]->GetRelativeTransform(),.0001))return false;
    return Root.Equals(B.Actor->GetActorTransform(),.0001)&&(Still?Different==0:Different>0);
}
}

void Trial(AField& F,float Previous)
{
    static Replays::FLog T;
    if(Previous<=0||T.Owner.Get()!=&F){T={};T.Owner=&F;}
    if(T.Done)return;
    const int I=T.Shot;
    const auto* Command=FCommandLine::Get();
    const bool Pictures=FParse::Param(Command,TEXT("FluxShots"));
    auto* PC=Cast<APlayerController>(F.GetController());
    auto End=[&](bool OK){
        T.Done=true;F.TrialFail|=!OK;
        UE_LOG(LogTemp,Display,TEXT("ReadTrial cost meanMs=%.4f maxMs=%.4f traces=%d samples=%d armorJoints=%d lights=0 ticks=0"),
            T.Sum/FMath::Max(1,T.Collected),T.Worst,T.Queries,T.Collected,T.Joints);
        UE_LOG(LogTemp,Display,TEXT("ReadTrial complete %s signs=%d crowd=%d heavy=%d compact=%d blocks=%d bosses=%d hits=%d sections=%d peak=%d views=%d checks=%d writes=%d"),
            F.TrialFail?TEXT("FAIL"):TEXT("PASS"),T.Signs,T.Crowd,T.Heavy,T.Compact,T.Blocks,
            T.Bosses,T.Hits,T.Sections,T.Peak,T.Images,T.Checks,F.P?int(F.P->SaveRevision()):-1);
        FPlatformMisc::RequestExit(false);
    };
    auto Check=[&](bool Valid,const TCHAR* What){
        ++T.Checks;
        if(!Valid){
            FAudit A;
            Inspect(F,A);
            UE_LOG(LogTemp,Error,TEXT("ReadTrial FAIL %s shot=%d step=%d frame=%d seen=%d kept=%d blocked=%d overlap=%d fragments=%d"),
                What,I,T.Step,T.Frame,A.Seen,A.Count,A.Rejected,A.Overlaps,A.Response);
            End(false);
        }
        return Valid;
    };
    if(!Check(F.TrialMode&&F.Test&&!F.Automation&&!F.Practice&&!F.Proof.Active&&F.P&&F.Eye&&PC&&
        F.P->GetOuter()==GetTransientPackage()&&!F.SaveFail&&!F.P->SaveRevision()&&!F.TrialFail&&
        FParse::Param(Command,TEXT("NoGamepad"))&&FParse::Param(Command,TEXT("RenderOffscreen"))&&F.Clock<120.f,
        TEXT("isolated display and profile")))return;
    F.Wait=.45f;F.Ready=true;F.Menu=F.Chart=false;
    if(F.Clock<.34f||(Pictures&&FScreenshotRequest::IsScreenshotRequested()))return;
    if(I==Replays::Views){
        Replays::Clear(F);
        End(!F.ThreatMarks&&T.Signs==Shapes&&T.Mask==63&&T.Images==Replays::Views&&T.Blocks==1&&T.Bosses==3&&T.Hits==3&&
            T.Crowd==4&&T.Heavy==3&&T.Compact==2&&T.Sections==1&&T.Peak==Capacity*2);
        return;
    }
    const bool Hit=Replays::After(I),Still=I==8||I>=13;
    if(auto* HUD=PC->GetHUD())HUD->bShowHUD=I<9;
    if(!T.Step){
        if(!I||Replays::District[I]!=Replays::District[I-1]){
            auto& P=*F.P;
            P.JourneyId=P.PetSlot=0;P.Level=25;P.CampaignSeed=F.Seed=757;
            P.Wave=PolarGallery::Sector(F.Seed,Replays::District[I]);P.CacheWave=0;
            if(!Check(P.Wave>0,TEXT("live campaign district")))return;
            F.Sector();F.Wait=.45f;
            F.GetCharacterMovement()->StopMovementImmediately();
            F.GetCharacterMovement()->DisableMovement();
        }
        F.Tune[6]=Still?0.f:1.f;
        F.OutputCab.Applied.Compact=I==8?1:0;
        F.OutputCab.Applied.Flash=Still?0:100;
        if(!Hit)Replays::Clear(F);
        T.Step=1;T.Frame=0;return;
    }
    if(T.Step==1){
        if(++T.Frame<4)return;
        if(!Hit){
            if(!Check(Replays::Spawn(F,T),TEXT("live opponent, rig and unobstructed lane")))return;
        }else{
            if(!Check(F.Bots.Num()==1&&F.Bots[0].Boss(),TEXT("same boss as prior view")))return;
            auto& B=F.Bots[0];
            B.Wind=0;
            const float Health=B.HP;
            F.Damage(0,210.f,I==12);
            if(!Check(B.HP<Health&&B.HP>0&&B.ArmorImpact.Peak>0&&B.ArmorImpact.Critical==(I==12),
                TEXT("confirmed loss and critical reaction")))return;
            ++T.Hits;
        }
        Replays::Face(F,*PC,T);
        T.Step=2;T.Frame=0;return;
    }
    if(T.Step==3){
        if(++T.Frame<3)return;
        Present(F);FAudit A;
        if(!Check(T.Cover.IsValid()&&Inspect(F,A)&&A.Count==0&&A.Rejected==1&&A.Sections==0,
            TEXT("solid cover immediately retires a mark")))return;
        T.Cover->Destroy();++T.Blocks;T.Step=T.Frame=0;++T.Shot;return;
    }
    ++T.Frame;
    F.Age+=1.f/60;
    for(auto& B:F.Bots){
        B.Flash=FMath::Max(0.f,B.Flash-1.f/60);
        F.Anim(B,1.f/60,0);
        if(B.Diadem)Highcourt::Pose(F,B);
    }
    Replays::Face(F,*PC,T);
    const auto& Lead=F.Bots[0];
    const auto Position=Lead.Pos;
    const float Before=Lead.HP,Time=Lead.Wind;
    const int Shots=F.Bolts.Num(),Hazards=F.Zones.Num(),Active=F.Bots.Num();
    Present(F);FAudit Audit;
    if(!Check(Inspect(F,Audit),TEXT("finite, collision-free batch with fixed topology")))return;
    if(!Check(Position==Lead.Pos&&Before==Lead.HP&&Time==Lead.Wind&&Shots==F.Bolts.Num()&&Hazards==F.Zones.Num()&&Active==F.Bots.Num(),
        TEXT("read-only timing, actor, health and hazards")))return;
    T.Queries=FMath::Max(T.Queries,Audit.Queries);
    T.Sections=FMath::Max(T.Sections,Audit.Sections);T.Peak=FMath::Max(T.Peak,Audit.Faces);
    if(T.Frame>1){
        T.Sum+=Audit.Millis;T.Worst=FMath::Max(T.Worst,Audit.Millis);++T.Collected;
    }
    if(T.Frame==(Hit?5:12)){
        if(I<6){
            if(!Check(Audit.Count==1&&Audit.Sign[0]==Replays::Expected[I]&&Audit.Phase[0]==(I==0?1:I==1?2:3),
                TEXT("one readable sign and correct timer")))return;
        }else if(I<9){
            const int Want=I==6?4:I==7?3:2;
            if(!Check(Audit.Count==Want&&Audit.Seen==(I==6?4:8)&&(I==6||Shots>=24),
                TEXT("alternating density under two ranks of fire")))return;
            if(I==6)T.Crowd=Audit.Count;
            if(I==7)T.Heavy=Audit.Count;
            if(I==8)T.Compact=Audit.Count;
        }else if(Hit){
            if(I>=12&&!Check(Replays::VerifyPlates(F,T,Still),TEXT("armor motion, reduced motion, host and restore")))return;
            if(!Check(Audit.Count==0&&Audit.Response==2&&Lead.ArmorImpact.Amount(F.Age)>.4&&Audit.Sections==1,
                TEXT("paired armor flakes at confirmed impact")))return;
            if(!Check(Audit.FragmentCount==(I==12?6:4),TEXT("two or three strips per shoulder")))return;
        }else if(!Check(Audit.Count==1&&Audit.Sign[0]==int(ESign::Warden)&&!Audit.Response,
                         TEXT("warden cast before impact")))return;
        int32 W=0,H=0;PC->GetViewportSize(W,H);
        const double Aspect=(W>0&&H>0)?double(W)/H:16./9.;
        for(int J=0;J<Audit.FragmentCount;++J){
            const auto& P=Audit.Fragments[J];
            if(!Check(P.Width>0&&P.Width<.008&&Abs(P.X)<.47&&Abs(P.Y)<.41/Aspect&&
                      Abs(P.U)<.47&&Abs(P.V)<.41/Aspect,TEXT("visible finite impact strip")))return;
            UE_LOG(LogTemp,Display,TEXT("ReadTrial strip shot=%d slot=%d x=%.7f y=%.7f u=%.7f v=%.7f width=%.7f"),
                I,J,.5+P.X,.5-P.Y*Aspect,.5+P.U,.5-P.V*Aspect,P.Width);
        }
        for(int J=0;J<Audit.Count;++J){
            const auto& P=Audit.Marks[J];
            if(!(T.Mask&(1<<Audit.Sign[J])))++T.Signs;
            T.Mask|=1<<Audit.Sign[J];
            UE_LOG(LogTemp,Display,TEXT("ReadTrial ink shot=%d sign=%d x=%.7f y=%.7f span=%.7f phase=%d"),
                I,Audit.Sign[J],.5+P.X,.5-P.Y*Aspect,P.Span,Audit.Phase[J]);
        }
        ++T.Images;
        if(Pictures)FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Read%02d.png"),I),false,false);
    }
    if(T.Frame<(Hit?21:15))return;
    if(Hit&&!Check(!Audit.Count&&!Audit.Response&&!Audit.Sections&&Lead.ArmorImpact.Amount(F.Age)==0.,
        TEXT("impact retires with no visible tail")))return;
    if(I==1){
        auto& B=F.Bots[0];
        for(int J=0;J<4;++J){
            const float Clock=B.Wind;
            if(!J)B.Cloaked=true;
            if(J==1)B.Stun=1;
            if(J==2)B.Wind=0;
            if(J==3)B.Actor->SetActorHiddenInGame(true);
            Present(F);FAudit Empty;
            if(!Check(Inspect(F,Empty)&&!Empty.Count&&!Empty.Sections,TEXT("no stale warning")))return;
            B.Cloaked=false;B.Stun=0;B.Wind=Clock;B.Actor->SetActorHiddenInGame(false);
        }
        T.Cover=Replays::Screen(F);
        T.Step=3;T.Frame=0;return;
    }
    if(I==3){
        auto& B=F.Bots[0];
        B.Signals.Forecast=true;
        for(bool Repair:{false,true}){
            B.Signals.Repair=Repair;
            B.Sight.Aiding=!Repair;
            Present(F);FAudit Forecast;
            if(!Check(Inspect(F,Forecast)&&Forecast.Count==1&&
                      Forecast.Sign[0]==int(Repair?ESign::Aid:ESign::Dart),
                      TEXT("conductor follows the committed forecast")))return;
        }
        B.Disrupt=.16f;
        Present(F);FAudit Interrupted;
        if(!Check(Inspect(F,Interrupted)&&!Interrupted.Count,
                  TEXT("interrupted forecast has no lingering heal sign")))return;
    }
    if(I==5||I==9){
        auto& B=F.Bots[0];
        B.Disrupt=.16f;
        Present(F);FAudit Slow;
        if(!Check(Inspect(F,Slow)&&Slow.Count==(I==5?0:1),
                  TEXT("disruption cancels Slipfin but leaves the Warden cast live")))return;
        B.Disrupt=0;
    }
    ++T.Shot;T.Step=T.Frame=0;
}
}
#endif
