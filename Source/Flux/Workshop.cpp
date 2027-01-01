#include "Workshop.h"
#include "Field.h"
#include "LootUI.h"
#include "Type.h"
#include "AudioFX.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace FluxWorkshop
{
    using E=Tempest::EAction;
    FString TierLabel(int32 Tier)
    {
        return Tier?FString::Printf(TEXT("Tier %d"),Tier):FString(TEXT("Standard"));
    }
    int32 Option(const FFluxRoll& R,int32 Row)
    {
        for(int32 I=0;I<Tempest::TraitCount;++I)
            if(I!=R.Primary && I!=R.Secondary && Row--==0)return I;
        return INDEX_NONE;
    }
    FString Trait(int32 Index,int32 Base)
    {
        const FString Name=UTF8_TO_TCHAR(Tempest::Trait(Index));
        if(!Base)return Name;
        const int32 Amount=Tempest::Amount(Index,Base);
        return Amount%10?FString::Printf(TEXT("%+.1f%%  %s"),Amount*.1,*Name):
            FString::Printf(TEXT("%+d%%  %s"),Amount/10,*Name);
    }
    FString Reason(const Tempest::FStatus& Status)
    {
        if(Status.Why==Tempest::EReason::Funds)
            return FString::Printf(TEXT("Need %d more Sparks to research this trait."),Status.Shortfall);
        if(Status.Why==Tempest::EReason::Level)
            return FString::Printf(TEXT("Unlocks at operator level %d."),Status.RequiredLevel);
        return FString(UTF8_TO_TCHAR(Status.Message()));
    }
    E ChoiceAction(const FFluxRoll& R,int32 Choice)
    {
        return R.LearnedTraits&Tempest::Bit(Choice)?E::Equip:E::Research;
    }
}

void FWorkshop::Reset(){*this=FWorkshop{};}

void FWorkshop::Open(AField& F)
{
    Reset();
    if(!F.P || F.P->Owned.IsEmpty())return;
    if(!F.P->Owned.IsValidIndex(F.Cursor))F.Cursor=0;
    GunId=F.P->Owned[F.Cursor];
    Tier=Tempest::Bound(F.P->TempestDraft().SelectedTier,0,Tempest::TierCount);
    F.Menu=true;
    Active=true;
}

void FWorkshop::Commit(AField& F,Tempest::EAction Action,int32 Choice)
{
    using namespace FluxWorkshop;
    UFluxSave* P=F.P.Get();
    const bool Gear=Action==E::Equip || Action==E::Research || Action==E::Restore;
    const bool Held=Gear && GunId==P->Equipped;
    const float BeforeReload=Held?P->ReloadTime():1.f;
    const float BeforeShot=Held?P->IntervalFor(GunId):1.f;
    const auto State=P->ApplyTempest(GunId,Action,Choice,F.Practice);
    Confirm=false;
    if(!State.Allowed()){Notice=Reason(State);return;}
    if(Gear)
    {
        const int32 Cap=P->MagazineFor(GunId);
        if(Held)
        {
            F.Ammo=FMath::Clamp(F.Ammo,0,Cap);
            F.Mags.Add(GunId,F.Ammo);
            if(F.Reload>0)F.Reload*=P->ReloadTime()/FMath::Max(.001f,BeforeReload);
            if(F.Fire>0)F.Fire*=P->IntervalFor(GunId)/FMath::Max(.001f,BeforeShot);
        }
        else if(int32* Ammo=F.Mags.Find(GunId))*Ammo=FMath::Clamp(*Ammo,0,Cap);
        Notice=Action==E::Research?TEXT("Researched and equipped. Original retained."):
               Action==E::Restore?TEXT("Original restored. Learned traits retained."):TEXT("Alternate equipped for free.");
    }
    else if(Action==E::LowerNow)
    {
        F.RetuneChallenge(Choice);
        Notice=TEXT("Tier lowered. No clear bonus this sector.");
    }
    else Notice=TierLabel(Choice)+TEXT(" scheduled for the next sector.");
    F.Store();
    if(F.SaveFail)Notice=TEXT("Save failed. Change active in this session.");
    FluxSound(F.GetWorld(),33);
}

void FWorkshop::Input(AField& F,APlayerController& PC,bool Accept)
{
    using namespace FluxWorkshop;
    if(!Active || !F.P || !F.P->Owned.Contains(GunId)){Reset();return;}
    auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
    if(Press(EKeys::Gamepad_FaceButton_Right,EKeys::I) || Press(EKeys::Gamepad_Special_Right,EKeys::Tab) ||
       PC.WasInputKeyJustPressed(EKeys::Escape))
    {
        if(Confirm){Confirm=false;Notice.Reset();}
        else Reset();
        return;
    }
    if(Confirm)
    {
        if(Accept)Commit(F,Pending,Target);
        return;
    }
    const int32 GunStep=int32(Press(EKeys::Gamepad_RightShoulder,EKeys::K))-int32(Press(EKeys::Gamepad_LeftShoulder,EKeys::V));
    const int32 DX=int32(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int32(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
    const int32 DY=int32(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int32(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
    if(GunStep)
    {
        F.Cursor=MoveLoot(F.P.Get(),F.Cursor,F.LootSort,F.LootFilter,GunStep);
        GunId=F.P->Owned[F.Cursor];
        Research=true;Row=0;Notice.Reset();return;
    }
    if(DX||DY)
    {
        if(DX)Research=DX>0;
        if(Research)Row=(Row+DY+6)%6;
        else Tier=(Tier+DY+6)%6;
        Notice.Reset();return;
    }
    const bool Alt=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
    if(!Alt && !Accept)return;
    const auto& R=F.P->Roll(GunId);
    Target=Research?Option(R,Row):Tier;
    Pending=Research?(Alt?E::Restore:ChoiceAction(R,Target)):(Alt?E::LowerNow:E::Schedule);
    const auto Result=F.P->CheckTempest(GunId,Pending,Target,F.Practice);
    if(!Result.Allowed()){Notice=Reason(Result);return;}
    if(Result.Cost || Result.Forfeits){Confirm=true;return;}
    Commit(F,Pending,Target);
}

void FWorkshop::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const
{
    using namespace FluxWorkshop;
    if(!Active || !HUD || !Canvas || !F.P || !F.P->Owned.Contains(GunId))return;
    const UFluxSave* P=F.P.Get();
    const auto D=P->TempestDraft();
    const auto& R=P->Roll(GunId);
    const auto Color=P->LootColor(GunId);
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
    const FLinearColor BG(.004f,.009f,.018f,.985f),Ink(.006f,.017f,.028f),Panel(.014f,.031f,.052f),
        Grid(.035f,.074f,.105f),Teal(.12f,.93f,.82f),Gold(1,.61f,.17f),White(.94f,.98f,1),
        Grey(.49f,.64f,.73f),Dim(.27f,.40f,.50f),Red(1,.35f,.21f),Focus(.024f,.15f,.16f);
    auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,X0+U*X,Y0+U*Y,U*W,U*H);};
    auto Text=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Center=false){
        FluxText(Canvas,Str,X0+X*U,Y0+Y*U,Size*U,C,Center);
    };
    auto Ratio=[&](float Value,float X,float Y,FLinearColor C){
        Text(FString::Printf(TEXT("%.2fx"),Value),X,Y,17,C,true);
    };
    HUD->DrawRect(BG,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(48,37,5,46,Teal);
    Text(TEXT("WORKSHOP"),69,36,39,White);
    Text(F.Practice?TEXT("PRACTICE    /    READ ONLY"):FString::Printf(TEXT("SECTOR %d    /    LV %d"),P->Wave,P->Level),325,50,17,F.Practice?Gold:Grey);
    Text(TEXT("ACTIVE"),594,32,14,Grey);
    Text(TierLabel(F.ChallengeTier),594,51,23,White);
    Text(TEXT("NEXT SECTOR"),754,32,14,Grey);
    Text(TierLabel(D.SelectedTier),754,51,23,Teal);
    Text(TEXT("ON CLEAR"),926,32,14,Grey);
    const int32 BaseBonus=Tempest::Rules(F.ChallengeTier).Bounty;
    const auto& Objective=F.FieldPosts.Merit;
    const bool Station=Objective.Banked()&&!D.Suspended&&Objective.District==P->Wave&&
        Objective.Tier==D.Tier&&D.Tier>0&&!F.Practice&&!P->ReadOnly();
    const bool ExtraRoom=Tempest::PreviewGrant(D,BaseBonus+1)>BaseBonus;
    const int32 ClearCredit=Tempest::PreviewGrant(D,BaseBonus+int32(Station));
    const FString ClearLabel=D.Suspended?FString(TEXT("Forfeited")):
        (BaseBonus && !ClearCredit)?FString(TEXT("Wallet full")):
        ClearCredit==1?FString(TEXT("+1 Spark")):FString::Printf(TEXT("+%d Sparks"),ClearCredit);
    Text(ClearLabel,926,51,21,D.Suspended?Red:White);
    Box(1078,28,154,54,Grid);
    Text(TEXT("SPARKS"),1155,31,14,Gold,true);
    Text(FString::FromInt(D.Sparks),1155,47,26,Gold,true);

    Box(48,105,573,430,Panel);
    Box(637,105,595,430,Panel);
    Box(48,105,573,4,Research?Grid:Teal);
    Box(637,105,595,4,Research?Teal:Grid);
    Text(TEXT("Challenge"),67,119,26,Research?Grey:White);
    Text(TEXT("HP  /  DAMAGE TAKEN  /  MAX BONUS"),314,128,14,Grey);
    Text(TEXT("TIER"),68,165,14,Grey);
    const float Columns[]={234,320,399,474,564};
    const TCHAR* Headers[]={TEXT("DISTRICT"),TEXT("WARDEN"),TEXT("HORDE"),TEXT("TAKEN"),TEXT("SPARKS")};
    for(int32 K=0;K<5;++K)Text(Headers[K],Columns[K],165,14,Grey,true);
    for(int32 T=0;T<=Tempest::TierCount;++T)
    {
        const auto Rule=Tempest::Rules(T);
        const float Y=191.f+42.f*T;
        const bool Chosen=Tier==T,On=Chosen&&!Research,Locked=P->Level<Rule.Level;
        Box(57,Y,555,39,On?Teal:Chosen?Focus:Ink);
        if(T==F.ChallengeTier)Box(57,Y,4,39,Gold);
        const auto Main=On?Ink:Locked?Dim:White;
        Text(TierLabel(T),69,Y+9,18,Main);
        if(Locked || T==D.SelectedTier)
            Text(Locked?FString::Printf(TEXT("LV%d"),Rule.Level):FString(TEXT("NEXT")),146,Y+11,13,On?Ink:Locked?Gold:Teal);
        Ratio(Rule.DistrictHP,Columns[0],Y+10,Main);Ratio(Rule.WardenHP,Columns[1],Y+10,Main);
        Ratio(Rule.MobHP,Columns[2],Y+10,Main);Ratio(Rule.Incoming,Columns[3],Y+10,Main);
        Text(FString::Printf(TEXT("+%d"),Rule.Bounty),Columns[4],Y+9,18,On?Ink:Locked?Dim:Gold,true);
    }
    const auto Choice=P->CheckTempest(GunId,E::Schedule,Tier,F.Practice);
    const auto Down=P->CheckTempest(GunId,E::LowerNow,Tier,F.Practice);
    Text(!Choice.Allowed()?Reason(Choice):FString(TEXT("Schedule "))+TierLabel(Tier)+TEXT(" for the next sector."),67,456,19,
        Choice.Why==Tempest::EReason::Level?Gold:Teal);
    if(Down.Allowed())Text(Down.Forfeits?TEXT("Lowering now forfeits this sector's clear bonus."):TEXT("Lower now with no additional cost."),67,489,17,Gold);
    else
    {
        const int32 Unlocked=Tempest::Highest(P->Level);
        const FString Detail=Unlocked<Tempest::TierCount
            ?FString::Printf(TEXT("Tier %d opens at LV %d.  Healing stays unchanged."),Unlocked+1,Tempest::Rules(Unlocked+1).Level)
            :FString(TEXT("All challenge tiers available.  Healing stays unchanged."));
        Text(Detail,67,489,17,Grey);
    }

    const bool Rolled=Tempest::Options(R.TempestGear())!=0;
    Text(P->Gun(GunId).Name,658,119,26,Color);
    Text(FString::Printf(TEXT("%s    /    MK %d"),P->RarityName(GunId),P->GunLevel(GunId)),1024,126,16,Color);
    Text(TEXT("PRIMARY"),658,164,14,Grey);
    Text(P->AffixText(GunId,false),739,162,17,White);
    for(int32 I=0;I<6;++I)
    {
        const float Y=191.f+42.f*I;
        const int32 TraitId=Option(R,I);
        const bool Learned=(R.LearnedTraits&Tempest::Bit(TraitId))!=0;
        const bool Chosen=Row==I,On=Chosen&&Research;
        const bool Equipped=Rolled&&R.EffectiveSecondary()==TraitId;
        Box(646,Y,577,39,On?Teal:Chosen?Focus:Ink);
        if(Equipped)Box(646,Y,4,39,Gold);
        Text(Trait(TraitId,Rolled?R.SecondValue:0),659,Y+9,18,On?Ink:Rolled?White:Grey);
        Text(!Rolled?TEXT("LOCKED"):Equipped?TEXT("EQUIPPED"):Learned?TEXT("FREE"):TEXT("12 SPARKS"),
             1147,Y+10,16,On?Ink:!Rolled?Dim:Learned?Teal:Gold,true);
    }
    const int32 TraitId=Option(R,Row);
    const auto Action=ChoiceAction(R,TraitId);
    const auto Alt=P->CheckTempest(GunId,Action,TraitId,F.Practice);
    Text(TEXT("ACTIVE"),658,457,14,Grey);
    Text(P->AffixText(GunId,true),752,453,19,Rolled?Teal:Grey);
    Text(TEXT("ORIGINAL"),658,491,14,Grey);
    Text(Rolled?Trait(R.Secondary,R.SecondValue):FString(TEXT("Requires a Rare or better weapon.")),752,487,18,White);

    if(Rolled&&StarKit::Gun(GunId)){
        const int RankNow=FMath::Max(3,P->TemperRank(GunId));
        const bool Match=StarKit::Fits(GunId,R.Primary)||StarKit::Fits(GunId,TraitId);
        const float Current=StarKit::Cut(RankNow,P->Attuned(GunId));
        const float Future=StarKit::Cut(RankNow,Match);
        Text(FString::Printf(TEXT("Conduit %d    %s    %.2fs now   /   %.2fs selected"),RankNow,
            UFluxSave::SpellName(StarKit::School(GunId)),Current,Future),657,516,15,
            Future>Current?Teal:Future<Current?Gold:Grey);
    }
    Box(48,550,1184,76,Panel);
    Box(48,550,4,76,Gold);
    const FString Info=Research?(!Alt.Allowed()?Reason(Alt):Action==E::Equip?FString(TEXT("Equip this learned secondary for free.")):
        FString(TEXT("Learn and equip this trait. Keep the original."))):
        FString(TEXT("Queue a tier for the next sector or lower the current tier."));
    Text(Notice.IsEmpty()?Info:Notice,68,561,18,F.SaveFail?Red:White);
    const int32 RouteCredit=Tempest::PreviewGrant(D,2);
    const bool CanTry=F.FieldPosts.Live&&F.FieldPosts.Decision.State!=BreakshorePosts::EStep::Spent&&F.FieldPosts.Offer(F);
    const TCHAR* RouteHint=F.Practice?TEXT("No Spark rewards in practice"):
        D.Suspended&&Objective.Attempted()?TEXT("Tier lowered. Station bonus lost."):
        Station?(ExtraRoom?TEXT("Clear total includes 1 station Spark"):TEXT("Station complete. No room after bounty.")):
        Objective.Active()?TEXT("Station goal active. KO resets it."):
        CanTry?(ExtraRoom?TEXT("Map M / Right   Station goal +1 on clear"):TEXT("No room for a station bonus.")):
        F.HasBoss?TEXT("No relay race in a boss district"):
        P->RouteRewardWave==P->Wave?TEXT("Relay run complete"):
        !F.LineOps.Present&&!F.Courier.Visible()?TEXT("No relay race in this area"):
        !RouteCredit?TEXT("Wallet full. Spend Sparks before a run."):
        P->BeaconWave==P->Wave?(RouteCredit==1?TEXT("Map relay run   +1 Spark"):TEXT("Map relay run   +2 Sparks")):
        (RouteCredit==1?TEXT("Secure relay, then map run   +1 Spark"):TEXT("Secure relay, then map run   +2 Sparks"));
    Text(FString::Printf(TEXT("Unchanged duplicates   %d / %d Sparks from LV 30    /    %s"),D.DuplicateSparks,Tempest::DuplicateLimit,RouteHint),
        68,592,16,Grey);
    Text(TEXT("LB / RB     V / K"),1045,561,17,Teal,true);
    Text(TEXT("Previous / next weapon"),1045,591,16,Grey,true);
    Text(TEXT("D-PAD / ARROWS    Select"),49,654,17,White);
    Text(Research?(Action==E::Equip?TEXT("A / ENTER    Equip"):TEXT("A / ENTER    Research")):TEXT("A / ENTER    Schedule"),
         365,654,17,F.Practice?Grey:Teal);
    Text(Research?TEXT("X / R    Restore original"):TEXT("X / R    Lower now"),730,654,17,F.Practice?Grey:Gold);
    Text(TEXT("B / TAB    Armory"),1052,654,17,White);

#if !UE_BUILD_SHIPPING
    if(Research)RenderedResearch=GunId;
#endif
    if(!Confirm)return;
    const bool Purchase=Pending==E::Research;
    HUD->DrawRect(FLinearColor(.001f,.004f,.01f,.88f),0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(286,211,708,288,Panel);
    Box(286,211,708,4,Gold);
    Text(Purchase?TEXT("Research secondary trait"):TEXT("Lower challenge now?"),322,237,29,White);
    Text(Purchase?FString(P->Gun(GunId).Name)+TEXT("    /    ")+Trait(Target,R.SecondValue):
        TierLabel(F.ChallengeTier)+TEXT("     >     ")+TierLabel(Target),322,291,22,Teal);
    Text(Purchase?FString::Printf(TEXT("Spend %d Sparks.  %d remaining."),Tempest::UnlockCost,D.Sparks-Tempest::UnlockCost):
        FString::Printf(TEXT("Forfeit this sector's bonus of up to %d Sparks."),BaseBonus),322,334,20,Gold);
    Text(Purchase?TEXT("Switch back to the original for free at any time."):
        TEXT("The lower tier will also be scheduled for next sector."),322,372,17,Grey);
    Box(322,414,636,1,Grid);
    Text(TEXT("A / ENTER    Confirm"),322,442,19,Teal);
    Text(TEXT("B / TAB    Cancel"),772,442,19,White);
}
