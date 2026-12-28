#include "CaravanArsenal.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "UObject/StrongObjectPtr.h"

namespace CaravanBench
{
    static UTexture2D* Portrait(int32 Die)
    {
        static TStrongObjectPtr<UTexture2D> Cards[3];
        static bool Tried[3]={};
        if(!CaravanLaw::Signature(Die))return nullptr;
        const int32 I=Die-CaravanLaw::Giltspike;
        if(!Tried[I])
        {
            Tried[I]=true;
            const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("HuntCore%d.png"),I+1);
            Cards[I].Reset(FImageUtils::ImportFileAsTexture2D(Path));
        }
        return Cards[I].Get();
    }
}

void FCaravanArsenal::Draw(AFluxHUD& H,const AField& F,UCanvas& C)
{
    using namespace CaravanLaw;
    const auto& W=F.Patterns;
    const int32 Id=W.Board.Id,Die=W.Board.Choice;
    if(!F.P||Id<0||Id>=F.P->GunCount()||(!Signature(Die)&&Die))return;
    const auto& P=*F.P;
    const int32 Fitted=PatternLaw::Worn(P,Id);
    const auto Codex=Book(P);
    const int32 Rank=Level(Codex,Die),Preview=FMath::Max(1,Rank);
    const bool Allowed=PatternLaw::CanPrint(P,Id,Die);
    const float U=FMath::Min(C.SizeX/1280.f,C.SizeY/720.f);
    const float X0=(C.SizeX-1280.f*U)*.5f,Y0=(C.SizeY-720.f*U)*.5f;
    const FLinearColor Deep(.003f,.008f,.016f),Panel(.013f,.027f,.05f),Shade(.007f,.016f,.031f);
    const FLinearColor White(.94f,.99f,1),Grey(.54f,.68f,.79f),Line(.042f,.089f,.143f),Mint(.22f,.94f,.77f);
    const FLinearColor Key=Die?W.Ink(Die):Grey;
    auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Color){
        H.DrawRect(Color,X0+X*U,Y0+Y*U,Width*U,Height*U);
    };
    auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Color,bool Center=false){
        FluxText(&C,S,X0+X*U,Y0+Y*U,Size*U,Color,Center);
    };
    auto Plate=[&](int32 Kind,float X,float Y,float Width){
        if(auto* Art=CaravanBench::Portrait(Kind))
            H.DrawTexture(Art,X0+X*U,Y0+Y*U,Width*U,.75f*Width*U,0,0,1,1);
        else Text(FString::Printf(TEXT("0%d"),Kind-Giltspike+1),X+Width*.5f,Y+Width*.16f,Width*.28f,W.Ink(Kind),true);
    };
    Rect(0,0,1280,720,Deep);
    Text(TEXT("Hunt cores"),42,18,40,White);
    Text(TEXT("EXPEDITION   /   WEAPON FORGE"),347,19,16,Mint);
    Text(TEXT("LB / RB or E    Return to weapon patterns"),347,45,19,Grey);
    Text(FString::Printf(TEXT("Collected    %d / 3"),Discoveries(Codex)),1101,31,23,Mint,true);
    Rect(42,84,1196,1,Line);
    Text(P.Gun(Id).Name,45,96,27,White);
    Text(FString::Printf(TEXT("Fitted    /    %s"),W.Name(Fitted)),440,102,20,Fitted?W.Ink(Fitted):Grey);
    Text(TEXT("One core or pattern per gun. Free to change."),801,104,17,Grey);
    const TCHAR* Verbs[]={TEXT("Hold aim, then pierce"),TEXT("Hip fire, then aim"),TEXT("Hit, then reload")};
    for(int32 I=0;I<3;++I)
    {
        const int32 Kind=Giltspike+I,Grade=Level(Codex,Kind);
        const float Y=146+I*128;
        const auto Hue=W.Ink(Kind);
        Rect(42,Y,370,117,Kind==Die?Line:Panel);
        if(Kind==Die)Rect(42,Y,5,117,Hue);
        Plate(Kind,50,Y+8,135);
        Text(W.Name(Kind),191,Y+10,25,Kind==Die?White:Hue);
        Text(Verbs[I],191,Y+45,17,Grey);
        Text(!Grade?TEXT("LOCKED"):Fitted==Kind?TEXT("FITTED"):TEXT("READY"),191,Y+80,15,Grade?Mint:Grey);
        for(int32 J=0;J<3;++J)Rect(282+J*33,Y+83,27,9,J<Grade?Hue:Deep);
    }
    Rect(432,146,806,373,Panel);
    Rect(432,146,806,3,Key);
    if(Die)
    {
        const bool Rail=Die==Giltspike,Birds=Die==Murmur;
        const TCHAR* Family=Rail?TEXT("TOLLHORN"):Birds?TEXT("WAXWING"):TEXT("CASKGUARD");
        Text(FString::Printf(TEXT("%s    /    %s"),Family,!Rank?TEXT("LOCKED PREVIEW"):Rank==3?TEXT("MASTERED"):TEXT("RECOVERED")),457,165,16,Key);
        Text(W.Name(Die),454,189,37,White);
        Text(Rank?FString::Printf(TEXT("Rank %d of 3"),Rank):FString(TEXT("Rank 1 preview")),681,200,19,Key);
        Plate(Die,891,151,342);
        if(Rail)
        {
            Text(FString::Printf(TEXT("Hold aim for %.2fs. Hit while aiming."),Brace(Preview)),458,247,19,White);
            Text(FString::Printf(TEXT("Pierce the target and %d more in line"),Followers(Preview)),458,275,19,White);
            Text(FString::Printf(TEXT("up to %.0f m behind it. Cover stops the shot."),Reach(Preview)*.01f),458,303,18,Grey);
        }
        else if(Birds)
        {
            Text(FString::Printf(TEXT("Land up to %d hip shots to store darts."),CaravanLaw::Darts(Preview)),458,247,19,White);
            Text(TEXT("Aim within 5s to release stored darts."),458,275,19,White);
            Text(TEXT("Fallen marks pass to visible foes within 7 m."),458,303,18,Grey);
        }
        else
        {
            Text(TEXT("Reload within 5s of a direct hit."),458,247,19,White);
            Text(FString::Printf(TEXT("%d pulses hit up to 4 foes each."),Pulses(Preview)),458,275,19,White);
            Text(FString::Printf(TEXT("Radius %.2f m. Empty reloads also count."),Radius(Preview)*.01f),458,303,18,Grey);
        }
        const TCHAR* Unit=Rail?TEXT("per target"):Birds?TEXT("per dart"):TEXT("per pulse");
        Text(FString::Printf(TEXT("%.0f damage %s    /    %.1fs recovery"),CaravanLaw::Power(P.DPSFor(Id),Die),Unit,Recovery),458,342,19,Key);
        Rect(458,401,750,1,Line);
        Text(TEXT("RANK 2"),458,420,16,Rank>=2?Mint:Grey);
        Text(Rail?TEXT("Pierce a second foe behind the target"):Birds?TEXT("Store a fourth dart"):TEXT("Increase radius to 4.35 m"),574,416,20,White);
        Text(TEXT("RANK 3"),458,460,16,Rank>=3?Mint:Grey);
        Text(Rail?TEXT("Aim in 0.32s and reach 18 m"):Birds?TEXT("Store a fifth dart"):TEXT("Release a fourth pulse"),574,456,20,White);
    }
    else
    {
        Text(TEXT("REMOVE"),457,165,16,Grey);
        Text(TEXT("Bare weapon"),455,195,37,White);
        Text(FString::Printf(TEXT("Remove %s from this gun."),W.Name(Fitted)),457,262,21,White);
        Text(TEXT("Keep all recovered cores, ranks and rolled traits."),457,308,19,Grey);
        Text(TEXT("Changing a core clears its effects and keeps its recovery timer."),457,349,19,Grey);
        Text(TEXT("Move up or down to preview a core again."),457,417,19,Mint);
    }
    Rect(42,536,1196,85,Shade);
    Text(TEXT("Sector 5+"),62,548,20,Mint);
    Text(TEXT("Interrupt a marked elite and defeat it. Earn one reward per sector."),220,547,20,White);
    const TCHAR* Goal=Discoveries(Codex)<3?TEXT("The first three hunts give different cores. Fit one on any owned gun."):
        Total(Codex)<9?TEXT("Hunt again with a core fitted to rank it up. A full core passes the reward to the next one."):
        TEXT("Collection complete. Each new hunt now pays 16 alloy.");
    Text(Goal,62,584,18,Grey);
    FString Notice=W.Note;
    if(Notice.IsEmpty())
    {
        if(!Allowed)Notice=TEXT("Preview only. Earn this core on a hunt.");
        else if(Fitted==Die)Notice=TEXT("Already fitted.");
        else Notice=FString::Printf(TEXT("Change    /    %s    to    %s     /     Keep all rolled traits."),W.Name(Fitted),W.Name(Die));
    }
    Text(Notice,45,633,18,White);
    Text(TEXT("D-pad / Arrows   Browse"),45,672,17,Grey);
    Text(TEXT("X / R   Preview removal"),386,672,17,Grey);
    Text(!Allowed?TEXT("Locked"):Fitted==Die?TEXT("Fitted"):Die?TEXT("A / Enter   Fit core"):TEXT("A / Enter   Remove"),748,672,18,Allowed&&Fitted!=Die?Mint:Grey);
    Text(TEXT("B / Esc   Forge"),1068,672,17,White);
}
