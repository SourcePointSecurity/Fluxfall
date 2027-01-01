#include "Outlands.h"
#if !UE_BUILD_SHIPPING
#include "OutlandsPrivate.h"
#include "ShoulderKit.h"
#include "Field.h"
#include "Finish.h"
#include "WorkshopRig.h"
#include "VectorRig.h"
#include "RivetCycle.h"
#include "PrismRules.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Independent shoulder receiver on an isolated profile. Use the normal
// fitting budget, never an impossible one-of-every-part loadout.
void FOutlands::KitTrial(AField& F,APlayerController& PC,float Before)
{
    using Outland::FShoulderKit;
    constexpr int Families=Rivet::Families;
    constexpr int Extra=8;
    struct FRun
    {
        TWeakObjectPtr<AField> Owner;
        TWeakObjectPtr<UProceduralMeshComponent> Receiver;
        int Checks=0,Tick=-1,Armed=0,Barrels=0,Fitted=0,Lenses=0,Pendants=0,Plates=0;
        int Done=0,Stowed=0,Photos=0,Palms=0;
        double Contact=0.;
        int Id[Families]{};
        int Coverage[BenchRules::Functional]{};
        bool Closed=false;
    };
    static FRun R;
    if(Before<=0||R.Owner.Get()!=&F){R=FRun{};R.Owner=&F;}
    if(R.Closed)return;
    auto Check=[&](bool Good,const TCHAR* Label)
    {
        ++R.Checks;
        if(Good)return true;
        R.Closed=true;F.TrialFail=true;
        UE_LOG(LogTemp,Error,TEXT("ShoulderKit FAIL %s t=%.4f tick=%d family=%d checks=%d mounted=%d shots=%d"),
            Label,F.Clock,R.Tick,F.P?F.P->Gun().Model:INDEX_NONE,R.Checks,R.Fitted,R.Photos);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if(!Check(F.TrialMode&&F.Test&&FShoulderKit::Enabled()&&!F.Automation&&!F.TrialFail&&!F.Practice&&!F.SaveFail&&
        F.P&&F.P->GetOuter()==GetTransientPackage()&&!F.P->SaveRevision()&&!F.Story&&F.Clock<88.f&&
        FParse::Param(FCommandLine::Get(),TEXT("NoGamepad"))&&FApp::CanEverRender()&&
        FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"))&&Outland::ShoulderGame(F),TEXT("isolated developer profile")))return;
    auto Cross=[&](float At){return F.Clock>=At&&Before<At;};
    if(Cross(.22f)||Cross(.29f))
        PC.InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_FaceButton_Bottom,
            Cross(.22f)?IE_Pressed:IE_Released,FPlatformTime::Cycles64()));
    if(F.Clock<.73f)return;
    if(!Check(F.Ready&&State&&!F.Menu&&!F.Dead&&F.Wait<=0,TEXT("third person deployment")))return;
    if(FParse::Param(FCommandLine::Get(),TEXT("FluxBraceReview"))){ReviewBrace(F,PC);return;}
    auto& P=*F.P;
    auto& S=*State;
    F.HP=P.MaxHP();
    if(R.Tick<0)
    {
        if(!Check(S.Third&&S.Rig.Actor()&&WorldWeapon(F),TEXT("armed on entry")))return;
        R.Receiver=const_cast<UProceduralMeshComponent*>(WorldWeapon(F));
        P.Owned.Reset();P.Contracts=40;
        for(int32 I=0;I<P.GunCount();++I)P.Owned.Add(I);
        P.Bench.Range();P.Bench.Assembled.Init(0,P.GunCount());
        P.Skins.Init(0,P.GunCount());
        P.PrismMask=255;P.PrismRepair();
        for(int M=0;M<Families;++M)
        {
            int Id=0;
            while(Id<P.GunCount()&&P.Gun(Id).Model!=M)++Id;
            if(!Check(Id<P.GunCount(),TEXT("family firearm")))return;
            R.Id[M]=Id;
        }
        F.Tune[6]=1.f;
        P.QuickEnabled=false;
    }
    ++R.Tick;
    // Five frames per receiver, then change the same model in place.
    const int Cycle=R.Tick/5,N=R.Tick%5;
    if(Cycle>=Families+Extra)
    {
        if(N==0){FirstPerson=true;return;}
        if(N==2)
        {
            const FVector Safe(88.,92.,111.);
            if(!Check(!S.Third&&!WorldWeapon(F)&&S.Rig.Actor()->IsHidden()&&
               FlashSocket(F,Safe)==Safe&&CaseSocket(F,FTransform(Safe)).GetLocation()==Safe,
               TEXT("first person emitters and stow")))return;
            FirstPerson=false;
        }
        if(N<4||FScreenshotRequest::IsScreenshotRequested())return;
        if(!Check(S.Third&&WorldWeapon(F)==R.Receiver.Get()&&R.Done==Families+Extra&&
             R.Pendants>0&&R.Lenses>0&&R.Plates>0&&R.Fitted>Families&&R.Armed==R.Done&&R.Barrels>0&&!P.SaveRevision(),
             TEXT("all models, perspectives and accessories")))return;
        int Choices=0;
        for(int Mask:R.Coverage)for(int I=0;I<8;++I)Choices+=(Mask>>I)&1;
        if(!Check(Choices==BenchRules::Inventory,TEXT("all part choices")))return;
        if(!Check(R.Palms==Families+Extra,TEXT("all grip placements")))return;
        UE_LOG(LogTemp,Display,TEXT("ShoulderKit gloves pairs=%d maxGap=%.5f"),R.Palms,R.Contact);
        R.Closed=true;
        UE_LOG(LogTemp,Display,TEXT("ShoulderKit complete PASS mode=%d families=%d changes=%d choices=%d checks=%d rigs=%d parts=%d glass=%d prisms=%d charms=%d muzzles=%d cleaned=%d shots=%d writes=0"),
           int32(P.JourneyId),Families,Extra,Choices,R.Checks,R.Done,R.Fitted,R.Lenses,R.Plates,R.Pendants,R.Barrels,R.Stowed,R.Photos);
        FPlatformMisc::RequestExit(false);
        return;
    }
    const int Model=Cycle<Families?Cycle:0;
    const int Id=R.Id[Model];
    const int Sample=Cycle%8+1;
    if(N==0)
    {
        int64 Code=0;
        const bool Bare=Cycle==Families+Extra-1;
        if(!Bare)
        {
            // Four different functional parts are always affordable, even
            // at three points each. The rotation visits all 120 choices.
            for(int Step=0;Step<4;++Step)
            {
                const int Slot=(Cycle*4+Step)%BenchRules::Functional;
                Code=BenchRules::Set(Code,Slot,Sample);
            }
            Code=BenchRules::Set(Code,BenchRules::Charm,Sample);
            Code=BenchRules::Set(Code,BenchRules::Tint,Sample);
        }
        const int PrismId=Bare||Cycle%3?0:Prism::Pair(1+Cycle%4,5+Cycle%4);
        if(!Check(P.Equip(Id)&&P.Bench.Fit(P,Id,Code)&&P.PrismFit(Id,PrismId),TEXT("legal fitted loan")))return;
        P.Skins[Id]=Bare?0:Sample;
        if(!Check(Enamel::Index(&P,Id)==P.Skins[Id],TEXT("finish owned")))return;
        F.Equip();F.FillMag();F.Fire=F.Cast=F.Swap=F.Kick=F.Aim=F.Reload=F.Rebound=0;
        F.BlockTrigger=true;F.ToastTime=0;
    }
    if(N==1){F.Aim=1.f;F.Kick=.91f;return;}
    if(N!=3)return;
    const auto* Gun=WorldWeapon(F);
    if(!Check(Gun&&Gun==R.Receiver.Get()&&Gun->GetOwner()==S.Rig.Actor()&&Gun->IsRegistered()&&Gun->IsVisible()&&
       !Gun->IsCollisionEnabled()&&Gun!=F.Weapon.Get()&&Gun->GetNumSections()>0&&Gun->GetMaterial(0)&&
       P.Equipped==Id&&P.Gun().Model==Model&&F.Weapon&&F.Weapon->bHiddenInGame,TEXT("separate receiver and perspective")))return;
    if(!Check(Gun->GetComponentTransform().Equals(CaseSocket(F,FTransform::Identity),.001),TEXT("casing socket")))return;
    bool Both=false;
    if(!Check(S.Rig.Gloves(R.Contact,Both)&&Both,TEXT("trigger and support hand")))return;
    ++R.Palms;
    FVector Port,Direction;
    if(!Check(F.RivetFX.Port(F,Port,Direction)&&FVector::Dist(Port,Gun->GetComponentLocation())<135.&&
        !Direction.ContainsNaN()&&Direction.IsNormalized(),TEXT("ejection source")))return;
    const FVector Tip=FlashSocket(F,FVector::ZeroVector);
    const auto Exit=FWorkshopRig::Socket(Model,FWorkshopRig::Muzzle).GetLocation();
    const auto Actual=Gun->GetComponentTransform().InverseTransformPosition(Tip);
    if(!Check(!Actual.ContainsNaN()&&Actual.X+.01>=Exit.X&&FMath::Abs(Actual.Y)<.015&&
        FMath::Abs(Actual.Z-Exit.Z)<.015&&Tip.Equals(S.Rig.Muzzle(),.015),TEXT("barrel-aligned shot effects")))return;
    ++R.Armed;
    if(Actual.X>Exit.X+.3)++R.Barrels;
    TInlineComponentArray<UProceduralMeshComponent*> Pieces(S.Rig.Actor());
    bool Sockets[FShoulderKit::Count]{};
    int Charms=0;
    for(auto* C:Pieces)
    {
        if(!C||!C->ComponentHasTag(FName(TEXT("FluxFieldKit"))))continue;
        if(!Check(C->GetOwner()==Gun->GetOwner()&&C->GetAttachParent()==Gun&&C->GetNumSections()&&
           C->IsRegistered()&&!C->IsCollisionEnabled()&&C->IsVisible()&&!C->bHiddenInGame&&C->GetMaterial(0)&&
           !C->GetRelativeTransform().ContainsNaN()&&C->GetRelativeTransform().GetRotation().IsNormalized(),
           TEXT("visible, bounded noncolliding field accessory")))return;
        int Index=INDEX_NONE;
        for(int K=0;K<FShoulderKit::Count;++K)
            if(C->ComponentHasTag(FName(*FString::Printf(TEXT("FluxMount%02d"),K)))){Index=K;break;}
        if(Index==INDEX_NONE){++Charms;continue;}
        if(!Check(!Sockets[Index],TEXT("mount not duplicated")))return;
        Sockets[Index]=true;
        if(Index<FShoulderKit::Main)
        {
            const int Part=P.Bench.Part(Id,Index);
            auto Socket=FWorkshopRig::FittedSocket(Model,Index,Part);
            if(!Check(Part&&Socket.GetLocation().Equals(C->GetRelativeLocation(),.005)&&
                Socket.GetRotation().Equals(C->GetRelativeTransform().GetRotation(),.005),TEXT("correct workshop fit")))return;
        }
        ++R.Fitted;
    }
    const bool PrismRail=P.PrismPart(Id,0)!=0;
    const bool PrismSide=P.PrismPart(Id,1)!=0;
    if(!Check(Sockets[6]!=PrismRail&&Sockets[13]==PrismRail&&Sockets[14]==PrismRail&&
       Sockets[15]==PrismSide&&Sockets[16]==PrismSide&&Charms==(P.Bench.Part(Id,BenchRules::Charm)?FCharmRig::Parts:0),
       TEXT("scope, prism shoes and charm selection")))return;
    R.Lenses+=int(Sockets[6]);R.Plates+=int(PrismRail);R.Pendants+=int(Charms>0);
    for(int K=0;K<BenchRules::Functional;++K)
    {
        const int Part=P.Bench.Part(Id,K);
        if(Part)R.Coverage[K]|=1<<(Part-1);
        const int Mount=K<6?K:K>=BenchRules::Legacy?FShoulderKit::Aux+K-BenchRules::Legacy:INDEX_NONE;
        if(Mount<0)continue;
        if(!Check(Sockets[Mount]==(Part!=0),TEXT("part removal")))return;
        R.Stowed+=int(!Part);
    }
    ++R.Done;
    if((Cycle==7||Cycle==26||Cycle==38||Cycle==53||Cycle==100||Cycle==134||Cycle==164||Cycle>=Families)&&
       FParse::Param(FCommandLine::Get(),TEXT("FluxShots")))
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("ShoulderKit%03d.png"),Cycle),false,false);
        ++R.Photos;
    }
}
#endif
