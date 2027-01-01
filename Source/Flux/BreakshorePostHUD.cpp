#include "BreakshorePosts.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace BreakshorePosts
{
namespace Legend
{
static const TCHAR* Letter(int Seat){return Seat?TEXT("B"):TEXT("A");}
static const TCHAR* Title(ECard Kind)
{
    if(Kind==ECard::Guard)return TEXT("GUARD");
    if(Kind==ECard::Spotter)return TEXT("SPOTTER");
    return TEXT("STRIDE");
}
static const TCHAR* Card(ECard Kind)
{
    if(Kind==ECard::Guard)return TEXT("Guard    shield + catch bolts");
    if(Kind==ECard::Spotter)return TEXT("Spotter    mana + mark foes");
    return TEXT("Stride    speed + free dash");
}
static const TCHAR* Goal(ECard Kind)
{
    if(Kind==ECard::Guard)return TEXT("3 gun hits after 2s untouched");
    if(Kind==ECard::Spotter)return TEXT("2 critical gun hits");
    return TEXT("3 gun hits within 3s of a dash");
}
static bool RoomForSpark(const AField& F)
{
    const auto D=F.P->TempestDraft();
    const int Bonus=Tempest::Rules(D.Tier).Bounty;
    return !D.Suspended&&Bonus>0&&Tempest::PreviewGrant(D,Bonus+1)>Bonus;
}
static FString AimLine(const FMerit& Merit,const AField& F)
{
    if(Merit.Kind==ECard::Guard){
        if(F.SinceHit<2.f)return FString::Printf(TEXT("DODGE   %.1fs"),2.f-F.SinceHit);
        return TEXT("GUARD   HIT");
    }
    if(Merit.Kind==ECard::Spotter)return TEXT("SPOTTER   CRIT");
    if(Merit.AfterDash>0)return FString::Printf(TEXT("HIT IN %.1fs"),Merit.AfterDash);
    return TEXT("DASH + HIT");
}
static const TCHAR* Turn(const AField& F,FVector End)
{
    const auto Gap=(End-F.GetActorLocation()).GetSafeNormal2D();
    const auto Front=F.GetControlRotation().Vector().GetSafeNormal2D();
    if((Front|Gap)>.93)return TEXT("AHEAD");
    if((Front|Gap)<-.93)return TEXT("BEHIND");
    return (Front^Gap).Z>0?TEXT("RIGHT"):TEXT("LEFT");
}
}

FString FPair::MeritReceipt()const
{
    const auto* Name=Legend::Title(Merit.Kind);
    if(Merit.State==EMerit::Paid)
        return FString::Printf(TEXT("%s completed    /    +%d Spark"),Name,Merit.Added);
    if(Merit.State==EMerit::Full)
        return FString::Printf(TEXT("%s completed    /    +0 Sparks, wallet full"),Name);
    if(Merit.State==EMerit::Forfeit)
        return FString::Printf(TEXT("%s    /    No bonus after a tier change"),Name);
    if(Merit.State==EMerit::Expired)
        return FString::Printf(TEXT("%s    /    %d of %d hits    /    Goal incomplete"),Name,Merit.Count,Merit.Required());
    return {};
}

FString FPair::Hint(const AField& F)const
{
    if(!Live||F.Dead||F.Clear||F.Menu||F.Chart||F.Swarm.Resting(F))return {};
    const auto Percent=FMath::Clamp(FMath::FloorToInt(100.f*Decision.Dwell/Decision.Goal()),0,99);
    if(Decision.State==EStep::Spent){
        if(MeritNote>0){
            if(Merit.Banked())return Legend::RoomForSpark(F)?TEXT("+1 SPARK ON CLEAR   /   KO RESETS"):TEXT("GOAL MET   /   WALLET FULL");
            if(Merit.State==EMerit::Forfeit)return TEXT("TIER LOWERED   /   BONUS LOST");
            if(Merit.State==EMerit::Expired)return TEXT("GOAL EXPIRED   /   NO BONUS");
        }
        if(Merit.Active()&&Note<=1.25f){
            FString Task=FString::Printf(TEXT("%s   %d/%d   %.1fs"),*Legend::AimLine(Merit,F),
                Merit.Count,Merit.Required(),Merit.Left);
            if(Grant.Time>0)Task+=FString::Printf(TEXT("   /   PERK %.0fs"),FMath::CeilToFloat(Grant.Time));
            return Task;
        }
        if(Grant.Time<=0)return {};
        if(Note>0){
            const auto* Used=Legend::Title(Order.Type[Decision.Start]);
            if(Grant.Mask==Bit(Order.Type[Decision.Start]))return FString::Printf(TEXT("%s   /   ONLINE"),Used);
            return FString::Printf(TEXT("%s   +   %s   /   LINKED"),Used,Legend::Title(Order.Type[1-Decision.Start]));
        }
        FString Line=FString::Printf(TEXT("%.1f s"),Grant.Time);
        if(Grant.Has(ECard::Guard)&&Grant.Catch>0)Line+=FString::Printf(TEXT("    GUARD %d"),Grant.Catch);
        if(Grant.Has(ECard::Spotter))Line+=TEXT("    SPOTTER");
        if(Grant.Has(ECard::Stride))Line+=FString::Printf(TEXT("    STRIDE %d"),Grant.Refund);
        return Line.Len()>7?Line:FString{};
    }
    if(Decision.State==EStep::Charged){
        return FString::Printf(TEXT("KEEP AIM  %d%%   /   RELEASE TO LINK %s"),Percent,Legend::Letter(1-Decision.Start));
    }
    if(Decision.State==EStep::Carrying){
        const int Other=1-Decision.Start;
        if(Percent>0)return FString::Printf(TEXT("LINKING %s    %d%%   /   %.1f s"),Legend::Letter(Other),Percent,Decision.Left);
        const auto Goal=Site[Other].Floor;
        const auto Metres=FVector::Dist2D(F.GetActorLocation(),Goal)/100.;
        if(Nearby==Other&&Metres<=3.55)
            return FString::Printf(TEXT("AIM AT %s   LT / RMB   /   %.1f s"),Legend::Letter(Other),Decision.Left);
        const auto& Guide=F.Guideway;
        if(Guide.PostPin(F)==Other&&Guide.Guided(Site[Other].Approach()))
            return FString::Printf(TEXT("%s   %.0f m VIA %s    /    %.1f s"),Legend::Letter(Other),
                Guide.Path.Length*.01,Legend::Turn(F,Guide.Path.Legs[1]),Decision.Left);
        return FString::Printf(TEXT("%s   %.0f m %s    /    %.1f s"),Legend::Letter(Other),Metres,Legend::Turn(F,Goal),Decision.Left);
    }
    if(Note>0)return TEXT("LINK EXPIRED   /   AIM TO RETRY");
    if(Nearby<0)return {};
    const auto* Name=Legend::Title(Order.Type[Nearby]);
    const auto* Seat=Legend::Letter(Nearby);
    if(Percent>0)return FString::Printf(TEXT("%s   %s   /   CHARGING %d%%"),Seat,Name,Percent);
    if(FVector::DistSquared2D(F.GetActorLocation(),Site[Nearby].Floor)>Radius*Radius)
        return FString::Printf(TEXT("%s   %s    /    MOVE CLOSER"),Seat,Name);
    if(Offer(F))return FString::Printf(TEXT("%s   %s   /   AIM LT / RMB   /   GOAL"),Seat,Name);
    return FString::Printf(TEXT("%s   %s   /   STAND + AIM LT / RMB"),Seat,Name);
}

void FPair::Chart(AFluxHUD& HUD,const AField& F,UCanvas& Canvas,float X,float Y,float K,float Unit)const
{
    if(!Live||F.Foundry.Panel||F.Soundings.Panel||F.TrailHunt.Details||F.Swarm.Resting(F))return;
    const auto Ice=FLinearColor(.39f,.95f,.94f);
    const auto Gold=FLinearColor(1.f,.72f,.25f);
    const auto Dark=FLinearColor(.004f,.016f,.028f);
    const auto Ash=FLinearColor(.56f,.68f,.76f);
    const bool Closed=Decision.State==EStep::Spent;
    const auto& Guide=F.Guideway;
    const int Selected=Guide.PostPin(F);
    const auto Instruction=Closed?FString(TEXT("Stations spent")):
        Decision.State==EStep::Carrying?FString::Printf(TEXT("LT / RMB   Aim at %s to link     %.1f s"),Legend::Letter(1-Decision.Start),Decision.Left):
        FString(TEXT("LT / RMB   Hold for one or release to link"));
    FString Line=FString::Printf(TEXT("A   %s     /     B   %s     /     %s"),
        Legend::Card(Order.Type[0]),Legend::Card(Order.Type[1]),*Instruction);
    if(Guide.CanPinPost(F)){
        const int Next=Guide.NextPost(F);
        Line+=Next>=0?FString::Printf(TEXT("     /     D-pad left / Left    Pin %s"),Legend::Letter(Next)):
            FString(TEXT("     /     D-pad left / Left    Clear pin"));
    }
    FString Task;
    if(Merit.Banked()||Merit.Active()||(!Closed&&Offer(F))){
        const auto* Prize=Legend::RoomForSpark(F)?TEXT("+1 Spark on clear"):TEXT("No room after bounty");
        if(Merit.Banked())
            Task=FString::Printf(TEXT("%s goal met    /    %s    /    KO or lowering tier resets it"),Legend::Title(Merit.Kind),Prize);
        else if(Merit.Active())
            Task=FString::Printf(TEXT("%s    /    %s    /    %d of %d    /    %.1fs    /    %s    /    KO resets"),
                Legend::Title(Merit.Kind),Legend::Goal(Merit.Kind),Merit.Count,Merit.Required(),Merit.Left,Prize);
        else
            Task=FString::Printf(TEXT("First pick    /    15s    /    A   %s    /    B   %s    /    %s    /    KO resets"),
                Legend::Goal(Order.Type[0]),Legend::Goal(Order.Type[1]),Prize);
    }else if(Closed&&Merit.Attempted())Task=MeritReceipt();
    const bool PairLines=!Task.IsEmpty();
    const float Size=FMath::Min(PairLines?14.f:16.f,16512.f/FMath::Max(1.f,FluxTextWidth(Line,16)));
    // Match the dossier footer above the sheet. The route pin and jump
    // legend already occupy Y-301, inside the main map border.
    HUD.DrawRect(Dark,(X-766)*Unit,(Y-345)*Unit,1092*Unit,31*Unit);
    FluxText(&Canvas,Line,(X-220)*Unit,(Y-(PairLines?346.f:339.f))*Unit,Size*Unit,Closed?Ash:Ice,true);
    if(PairLines){
        const float Second=FMath::Min(14.f,16512.f/FMath::Max(1.f,FluxTextWidth(Task,16)));
        FluxText(&Canvas,Task,(X-220)*Unit,(Y-331)*Unit,Second*Unit,Gold,true);
    }
    if(Closed)return;
    for(int J=0;J<2;++J){
        if(!Site[J].Body.IsValid())continue;
        const float Pin=X+float(Site[J].Floor.Y)*K,B=Y-float(Site[J].Floor.X)*K;
        float A=Pin;
        const auto Ink=J==Selected?Gold:Decision.Entered()?(J==Decision.Start?Ash:Gold):Ice;
        // Keep the letter visible while standing at the station. A short
        // leader ends at the true point. The player and combat markers
        // still paint last and can never be hidden by the badge.
        const auto Player=F.GetActorLocation();
        if(FMath::Abs(B-Y+float(Player.X)*K)<20.f&&FMath::Abs(Pin-X-float(Player.Y)*K)<20.f){
            const float Side=Pin>=X+float(Player.Y)*K?1.f:-1.f;
            A+=Side*26.f;
            const float Begin=FMath::Min(Pin,A);
            HUD.DrawRect(Dark,Begin*Unit,(B-2)*Unit,26*Unit,4*Unit);
            HUD.DrawRect(Ink,Begin*Unit,(B-1)*Unit,26*Unit,2*Unit);
        }
        HUD.DrawRect(Ink,(A-10)*Unit,(B-11)*Unit,20*Unit,22*Unit);
        if(J!=Selected)HUD.DrawRect(Dark,(A-8)*Unit,(B-9)*Unit,16*Unit,18*Unit);
        FluxText(&Canvas,Legend::Letter(J),A*Unit,(B-8)*Unit,15*Unit,J==Selected?Dark:Ink,true);
    }
}
}
