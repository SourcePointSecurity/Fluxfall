#include "TandemParty.h"
#include "Field.h"
#include "Type.h"
#include "Arena.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace Tandem
{
namespace Display
{
UTexture2D* Plate(int Role)
{
    static TStrongObjectPtr<UTexture2D> Art[2];
    static bool Tried[2]{};
    if(!Tried[Role]){
        Tried[Role]=true;
        const FString Path=FPaths::ProjectContentDir()/
            (Role?TEXT("Portraits/TandemCradle.png"):TEXT("Portraits/TandemFinch.png"));
        if(FPaths::FileExists(Path))Art[Role].Reset(FImageUtils::ImportFileAsTexture2D(Path));
    }
    return Art[Role].Get();
}
static const FLinearColor Back(.004f,.011f,.022f),Deep(.012f,.029f,.052f),Card(.015f,.045f,.068f),
    White(.94f,.976f,1),Soft(.52f,.704f,.78f),Rule(.067f,.131f,.189f),Gold(1,.68f,.2f),
    Ice(.196f,.939f,.778f),Coral(1,.337f,.15f),Blue(.184f,.699f,1),Violet(.77f,.56f,1);
static const TCHAR* Names[]={TEXT("Finch"),TEXT("Cradle")};
static const TCHAR* Degrees[]={TEXT("Ascent"),TEXT("Rival"),TEXT("Apex")};
static const TCHAR* Objectives[]={TEXT("Match the chime"),TEXT("Tow the core"),TEXT("Read the pair")};
static const TCHAR* Steps[][3]={
    {TEXT("Stand at the numbered station."),TEXT("Hold LT or right mouse through the chime."),TEXT("Your allies hold the other two stations.")},
    {TEXT("Meet Cradle at its blue pickup point."),TEXT("Take the cable to the gold station."),TEXT("Stand there briefly to dock the core.")},
    {TEXT("Stand on the gold station."),TEXT("Look at the named ally, then the other."),TEXT("Keep each in your sights for half a second.")}
};
}
void FParty::Board(AFluxHUD& H,const AField& F,UCanvas& C)const
{
    using namespace Display;
    const auto& S=F.Summit;
    const int Z=S.Row,T=S.Risk,Id=S.Pick;
    if(!TandemRun::Valid(Z)||!TandemRun::Valid(T))return;
    const auto& P=*F.P;
    const bool Can=TandemRun::Ready(P,Z,T,Id);
    const int Wins=SummitRules::Wins(P,Z),Clears=TandemRun::Clears(P,Z),Best=TandemRun::Best(P,Z);
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
    const float L=(C.SizeX-1280*U)*.5f,Y=(C.SizeY-720*U)*.5f;
    auto Rect=[&](float X,float B,float W,float D,FLinearColor Ink){H.DrawRect(Ink,L+X*U,Y+B*U,W*U,D*U);};
    auto Type=[&](const FString& Msg,float X,float B,float Size,FLinearColor Ink,bool Center=false){
        FluxText(&C,Msg,L+X*U,Y+B*U,Size*U,Ink,Center);
    };
    H.DrawRect(Back,0,0,float(C.SizeX),float(C.SizeY));
    Type(TEXT("PVE EXPEDITION     /     SUMMIT     /     SOLO + TWO ALLIES"),54,28,16,Ice);
    Type(TEXT("Tandem"),51,49,43,White);
    Type(FluxSummitName(Z),304,61,29,Soft);
    Type(FString::Printf(TEXT("%s     /     %d team wins"),Degrees[T],Clears),1033,58,21,Gold,true);
    Rect(53,113,1174,1,Rule);
    for(int Role=0;Role<2;++Role){
        const float Top=136+Role*210.f;
        const auto Tint=Role?Blue:Coral;
        Rect(54,Top,550,194,Deep);Rect(54,Top,4,194,Tint);
        // Draw the real articulated model studies, with room for the wings.
        for(int K=0;K<8;++K)Rect(78+K*34.f,Top+24,1,146,Card);
        for(int K=0;K<5;++K)Rect(72,Top+29+K*34.f,256,1,Card);
        if(auto* Tex=Plate(Role)){
            const float Offset=FMath::Sin(F.Clock*1.93f+Role*3.14f)*3.f;
            H.DrawTexture(Tex,L+64*U,Y+(Top+25+Offset)*U,274*U,142.48f*U,
                (Role?55.f:14.f)/1200.f,(Role?67.f:144.f)/768.f,1000.f/1200.f,520.f/768.f,White);
        }
        Type(Role?TEXT("02    /    ENGINEER"):TEXT("01    /    SCOUT"),344,Top+22,16,Tint);
        Type(Names[Role],342,Top+49,31,White);
        Type(Role?TEXT("Move near Cradle to"):TEXT("Stuns one nearby"),344,Top+99,19,White);
        Type(Role?TEXT("restore your shield."):TEXT("attacker for 1.1s."),344,Top+124,19,White);
        Type(Role?TEXT("Every 10 seconds"):TEXT("Every 7.2 seconds"),344,Top+157,16,Soft);
    }
    Rect(624,136,602,194,Card);Rect(624,136,602,3,Ice);
    Type(TEXT("LINK ONCE PER BOSS PHASE"),650,156,16,Ice);
    Type(Objectives[Z],648,181,30,White);
    for(int I=0;I<3;++I){
        Rect(652,237+27.f*I,5,5,Ice);
        Type(Steps[Z][I],671,226+27.f*I,19,White);
    }
    const int Grade=TandemRun::Floor(Clears,T,0);
    const bool Pure=Grade==11;
    const bool Owned=Id>=0&&Id<P.GunCount()&&P.Owned.Contains(Id);
    const bool TopTier=Pure||(Owned&&P.Rarity(Id)>=11);
    const auto Hue=TopTier?Ice:Gold;
    Rect(624,346,602,194,Deep);Rect(624,346,602,3,Hue);
    Type(Owned?TEXT("PERMANENT UPGRADE"):TEXT("GUARANTEED ON VICTORY"),650,365,16,Hue);
    const FString Gun=Id>=0&&Id<P.GunCount()?FString(P.Gun(Id).Name):FString(TEXT("Choose a target"));
    Type(Gun,649,393,Gun.Len()>22?20:24,White);
    Type(TopTier?TEXT("Aurora"):TEXT("Aurum +"),1110,394,23,Hue,true);
    for(int I=0;I<6;++I)Rect(651+I*90.f,438,83,6,I<Clears?Ice:I==Clears?Gold:Rule);
    Type(Clears>=6?TEXT("Six team wins secured. Aurora on every win."):
        Pure?TEXT("Win here again for guaranteed Aurora."):
        TEXT("Aurora on win 6 here or with three gold links on Apex."),650,459,17,Soft);
    Type(Best?FString::Printf(TEXT("Best   /   %s with %d gold links"),Degrees[(Best-1)/4],(Best-1)%4):
         Clears?FString(TEXT("Win again to set your best score.")):
         FString(TEXT("First team clear available")),650,496,18,Violet);
    Rect(54,556,1172,54,Deep);
    Type(Can?TEXT("Link for 5s of bonus damage. Beat the timer for more Alloy. Missing it still counts."):
        !Wins?TEXT("Beat this district in a standard Summit first."):
        T>SummitRules::Rank(Wins)?TEXT("Choose a lower threat on the Summit board."):TEXT("Return to the Summit board and choose an eligible weapon."),
        640,571,19,Can?White:Gold,true);
    Rect(54,633,1172,1,Rule);
    Type(Can?TEXT("A / Enter    Deploy team"):TEXT("Team unavailable"),54,658,21,Can?Ice:Soft);
    Type(TEXT("B / Esc    Return to Summit"),934,658,19,White);
}
}
