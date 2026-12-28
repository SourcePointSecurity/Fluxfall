#include "TrainingDesk.h"
#include "Field.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

bool FTrainingDesk::Input(AField& F,APlayerController& PC,bool Accept)
{
    if(!F.Menu || F.Practice || F.Proof.Active || !F.P || !F.P->Owned.IsValidIndex(F.Cursor) ||
       F.Dead || F.Clear || F.Wait>0 || !F.Ready || !ForgeOrder::Training(F.ForgeRow))
    {
        Active=Review=false;
        return false;
    }
    const int Gun=F.P->Owned[F.Cursor];
    if(!Price.Matches(ForgeOrder::Quote(*F.P,Gun,F.ForgeRow)))Stale=true;
    auto Tap=[&](FKey A,FKey B){return PC.WasInputKeyJustPressed(A)||PC.WasInputKeyJustPressed(B);};
    ForgeOrder::FInput K;
    K.Cancel=Tap(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Tap(EKeys::Gamepad_Special_Right,EKeys::Tab)
        ||Tap(EKeys::Gamepad_LeftThumbstick,EKeys::T)||PC.WasInputKeyJustPressed(EKeys::RightMouseButton);
    K.Accept=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
    K.Held=PC.IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)||PC.IsInputKeyDown(EKeys::Enter)||PC.IsInputKeyDown(EKeys::SpaceBar);
    K.Next=Tap(EKeys::Gamepad_FaceButton_Left,EKeys::F);
    K.Max=Tap(EKeys::Gamepad_FaceButton_Top,EKeys::G);
    K.Up=Tap(EKeys::Gamepad_DPad_Up,EKeys::Up);
    K.Down=Tap(EKeys::Gamepad_DPad_Down,EKeys::Down);
    K.Left=Tap(EKeys::Gamepad_DPad_Left,EKeys::Left);
    K.Right=Tap(EKeys::Gamepad_DPad_Right,EKeys::Right);
    const auto Event=Step(K);
    if(Event==ForgeOrder::EAction::Stay)return false;
    F.Quick.Fence(F,PC);
    if(Event!=ForgeOrder::EAction::Purchase)return false;
    if(Buy(*F.P,Gun,F.ForgeRow))return true;
    Active=Stale=true;
    return false;
}

void FTrainingDesk::Draw(AFluxHUD& HUD,const AField& F,UCanvas& Canvas)const
{
    const auto& Q=Price;
    if(!F.P||Q.Gun<0||Q.Gun>=F.P->GunCount())return;
    const auto& P=*F.P;
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float X=Canvas.SizeX*.5f-448*U,Y=Canvas.SizeY*.5f-274*U;
    const FLinearColor Deep(.004f,.012f,.024f),Panel(.015f,.036f,.061f),Edge(.06f,.13f,.18f);
    const FLinearColor Ice(.14f,.94f,.86f),Gold(1,.6f,.18f),White(.97f,.98f,1),Soft(.56f,.72f,.82f);
    const auto Tint=Review?Gold:Ice;
    auto Box=[&](float L,float T,float W,float H,FLinearColor C){HUD.DrawRect(C,X+U*L,Y+U*T,W*U,H*U);};
    auto Label=[&](const FString& Text,float L,float T,float Size,FLinearColor C,bool Center=false){
        FluxText(&Canvas,Text,X+L*U,Y+T*U,Size*U,C,Center);
    };
    HUD.DrawRect(FLinearColor(.001f,.003f,.009f,.88f),0,0,float(Canvas.SizeX),float(Canvas.SizeY));
    Box(0,0,896,548,Deep);Box(0,0,896,4,Tint);
    Label(Q.Row==17?TEXT("FORGE    /    TRAINING"):TEXT("FORGE    /    MASTERCLASS"),32,26,17,Tint);
    Label(P.Gun(Q.Gun).Name,31,54,32,White);
    Label(Review?TEXT("02    /    CHECK ORDER"):TEXT("01    /    CHOOSE PACKS"),721,34,19,Tint,true);
    const int Cost=Q.Rate*Quantity,Unit=ForgeOrder::Pack(Q.Row);
    Box(32,112,397,107,Panel);Box(444,112,420,107,Panel);
    Label(FString::Printf(TEXT("%d XP for %d Alloy per pack"),Unit,Q.Rate),50,129,18,Soft);
    Label(FString::Printf(TEXT("%d    /    %d packs"),Quantity,Q.Limit),50,168,25,Tint);
    Label(TEXT("TOTAL COST"),465,129,17,Soft);
    Label(FString::Printf(TEXT("%d Alloy     +%d XP"),Cost,Unit*Quantity),465,168,25,Gold);
    auto Values=[&](const TCHAR* Name,float L,int A,int B){
        Label(Name,L,247,15,Soft);
        Label(FString::Printf(TEXT("%d  >  %d"),A,B),L,276,19,A==B?White:Ice);
    };
    const int MK=P.GunLevel(Q.Gun),After=Q.Before+Unit*Quantity;
    const int EndMK=1+FMath::FloorToInt((FMath::Sqrt(49.0+.4*After)-7.0)/2.0);
    int Tier=1;
    for(int I=2;I<=UFluxSave::MaxTier;++I)if(UFluxSave::TierLevel(I)<=EndMK)Tier=I;
    Values(TEXT("MK"),36,MK,EndMK);
    Values(TEXT("SIGNATURE TIER"),220,P.SignatureTier(Q.Gun),Tier);
    Values(TEXT("WEAPON XP"),392,Q.Before,After);
    Values(TEXT("ALLOY"),652,Q.Wallet,Q.Wallet-Cost);
    Box(32,327,832,2,Edge);
    const int Need=Q.PacksToMark();
    if(Stale)Label(TEXT("The order changed. Close and reopen for a new quote."),35,360,20,Gold);
    else if(!Q.Limit)Label(P.ForgeLock(Q.Gun,Q.Row),35,360,20,Gold);
    else
    {
        if(Need)
            Label(FString::Printf(TEXT("Reach MK %d    /    %d XP needed    /    %d %s for %d Alloy"),
                MK+1,Q.Next-Q.Before,Need,Need==1?TEXT("pack"):TEXT("packs"),Need*Q.Rate),35,352,19,Soft);
        else Label(TEXT("Final MK    /    Only full packs fit before the XP limit."),35,352,19,Soft);
        if(Review)Label(TEXT("This spends Alloy permanently. Press again to confirm."),35,401,20,Gold);
        else
        {
            Label(TEXT("Left / right    1       Up / down    10"),35,406,18,White);
            Label(TEXT("X / F    Next MK"),395,406,18,Need&&Need<=Q.Limit?White:Soft*.55f);
            Label(TEXT("Y / G    Max order"),644,406,18,White);
        }
    }
    Box(32,460,832,2,Edge);
    if(!Stale&&Q.Limit)Label(Review?FString::Printf(TEXT("A / Enter    Spend %d Alloy"),Cost):FString(TEXT("A / Enter    Review order")),35,491,21,Tint);
    Label(TEXT("B / Esc    Cancel"),652,491,20,White);
}
