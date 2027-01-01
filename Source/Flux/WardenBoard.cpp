#include "Relics.h"
#include "Field.h"
#include "Campaign.h"
#include "Type.h"
#include "Highcourt.h"
#include "BreakshoreCounter.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace WardenDesk
{
    constexpr int Ranks=Highcourt::OriginalCount,Variants=Highcourt::Variants,Page=6;
    static_assert(Highcourt::Count==Ranks*(Variants-1));
    static FName Film(int Family,int Face){
        const int Number=Face<3?Family*3+Face:54+Family;
        return FName(*FString::Printf(TEXT("warden%02d"),Number));
    }
    static FString Caption(int Family,int Face){
        const int Type=Highcourt::Original[Family];
        const int Id=Highcourt::Ticket(Type,Face);
        return Id<0?FString(FluxRun::Name(Type)):Highcourt::Title(Id).ToUpper();
    }
    static const TCHAR* Risk(int Id){
        static constexpr const TCHAR* Lines[]={
            TEXT("Cinder hits delay a recovering heal."),
            TEXT("Arc hits drain seven mana."),
            TEXT("Brine hits throw you off your feet."),
            TEXT("Sun hits delay your next signature."),
            TEXT("Void hits slow spell recovery."),
            TEXT("Rime hits delay a recovering dash.")};
        return Lines[int(Highcourt::Cards[Id].Kind)];
    }
    static const TCHAR* Lesson(int Family){
        static constexpr const TCHAR* Lines[]={
            TEXT("Move across the beam. Keep the next rock in sight."),
            TEXT("Track the wing line. Save a dash for the descent."),
            TEXT("Break a glowing coil before finishing the body."),
            TEXT("Leave the bright lane. Turn back as it fades."),
            TEXT("Keep room to retreat. Reload after the impact."),
            TEXT("Change direction as the pattern locks."),
            TEXT("Break a glowing jaw before finishing the body."),
            TEXT("Draw the attack wide, then return to midrange."),
            TEXT("Stay in motion. Change lanes between volleys."),
            TEXT("Pick a side. Fire from the corner, then change cover."),
            TEXT("Keep your escape lane off the edge of the shell."),
            TEXT("Raise your aim. Move between bursts of fire."),
            TEXT("Track the moving ring. Cross through a gap."),
            TEXT("Watch the beat. Move before the next pulse."),
            TEXT("Leave the roots behind you. Keep a path to open ground."),
            TEXT("Track the lit target. Change lanes before the strike."),
            TEXT("Make space for the impact. Fire at the exposed target."),
            TEXT("Stay out of crossing lines. Track the active target.")
        };
        static_assert(UE_ARRAY_COUNT(Lines)==Ranks);
        return Lines[Family];
    }
    // Draw the exact, round-ended collision strokes, scaled in centimeters.
    // The local forward axis points up the card. No approximated hit boxes.
    static void Chart(UCanvas* Surface,const Highcourt::FStencil& Shape,FVector2D At,float Scale,FLinearColor Color){
        TArray<FCanvasUVTri> Sheet;
        auto Tri=[&](FVector2D A,FVector2D B,FVector2D C){
            FCanvasUVTri Face{};
            Face.V0_Pos=A;Face.V1_Pos=B;Face.V2_Pos=C;
            Face.V0_Color=Face.V1_Color=Face.V2_Color=Color;
            Sheet.Add(Face);
        };
        auto Disc=[&](FVector2D C,double T){
            const int N=20;
            FVector2D P=C+FVector2D(T,0.);
            for(int I=1;I<=N;++I){
                const double Theta=2.*UE_DOUBLE_PI*I/N;
                FVector2D Q=C+FVector2D(FMath::Cos(Theta),FMath::Sin(Theta))*T;
                Tri(C,P,Q);P=Q;
            }
        };
        Sheet.Reserve(Shape.Size*42);
        for(int J=0;J<Shape.Size;++J){
            const auto& S=Shape.Stroke[J];
            const FVector2D A=At+FVector2D(S.B,-S.A)*Scale;
            const FVector2D B=At+FVector2D(S.D,-S.C)*Scale;
            const double Radius=S.R*Scale;
            Disc(A,Radius);
            if(A.Equals(B,.001))continue;
            const FVector2D N=FVector2D(A.Y-B.Y,B.X-A.X).GetSafeNormal()*Radius;
            Tri(A-N,B-N,A+N);Tri(B-N,B+N,A+N);Disc(B,Radius);
        }
        if(Sheet.Num())Surface->K2_DrawTriangle(nullptr,MoveTemp(Sheet));
    }
}

void FFluxRelics::Study(AField& F)
{
    int Trial=Highcourt::HostIndex(FluxRelic::Source(Row));
    if(Trial<0||!F.Practice||!F.P||F.Proof.Active||!F.Story||F.Story==F.P)return;
    Dossier=Trial;Visage=Verse=0;Confirm=true;ReadSince=F.Clock;
}
void FFluxRelics::Choose(AField& F,APlayerController& PC,bool Accept)
{
    using namespace WardenDesk;
    if(!F.Practice||F.Proof.Active||!F.P||!F.Story||F.Story==F.P||!F.HasBoss||!F.Ready||F.Wait>0||F.Dead||F.Clear||
        Dossier<0||Dossier>=Ranks||Visage<0||Visage>=Variants){Confirm=false;return;}
    const auto Tap=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
    const auto& Mouse=F.Pointer;
    if(Mouse.Hit(1034,641,186,46)){Confirm=false;return;}
    int Step=int(Tap(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-
        int(Tap(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
    int Shift=int(Tap(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Tap(EKeys::Gamepad_DPad_Left,EKeys::Left));
    int Flip=int(Tap(EKeys::Gamepad_RightShoulder,EKeys::E)||Mouse.Hit(366,97,66,42))-
        int(Tap(EKeys::Gamepad_LeftShoulder,EKeys::Q)||Mouse.Hit(36,97,64,42));
    if(Step||Shift||Flip){
        Dossier=(Dossier+Step+Flip*Page+Ranks)%Ranks;
        Visage=(Visage+Shift+Variants)%Variants;Verse=0;ReadSince=F.Clock;return;
    }
    for(int I=0;I<Page;++I)if(Mouse.Hit(36,147+I*74,396,68)){
        Dossier=Dossier/Page*Page+I;Verse=0;ReadSince=F.Clock;return;
    }
    for(int J=0;J<Variants;++J)if(Mouse.Hit(456+196*J,97,190,49)){
        Visage=J;Verse=0;ReadSince=F.Clock;return;
    }
    const int Host=Highcourt::Original[Dossier],Id=Highcourt::Ticket(Host,Visage);
    if(Tap(EKeys::Gamepad_RightThumbstick,EKeys::H)||Mouse.Hit(467,166,352,198)){
        const auto Advice=Id<0?FString(Lesson(Dossier)):Highcourt::Counter(Id)+TEXT(". ")+Risk(Id);
        F.Reel.Open(F,Film(Dossier,Visage),Caption(Dossier,Visage),Advice);return;
    }
    if(Tap(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Mouse.Hit(826,293,390,66)){
        if(Highcourt::Valid(Id)){Verse=(Verse+1)%3;ReadSince=F.Clock;}
        else {Visage=1;ReadSince=F.Clock;}
        return;
    }
    if(!Accept&&!Mouse.Hit(779,641,236,46))return;
    // Nothing is committed to the disposable fight until this distinct press.
    TrialType=Host;TrialFace=Visage;TrialWave=F.P->Wave;
    F.Sector();F.BlockTrigger=true;F.PadFeel.Exit(F,PC);
}

void FFluxRelics::Roster(AFluxHUD* HUD,AField& F,UCanvas* Canvas)const
{
    using namespace WardenDesk;
    namespace H=Highcourt;
    if(!F.Story||Dossier<0||Dossier>=Ranks||Visage<0||Visage>=Variants||Verse<0||Verse>2)return;
    const float S=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X0=(Canvas->SizeX-1280*S)*.5f,Y0=(Canvas->SizeY-720*S)*.5f;
    const int Host=H::Original[Dossier],Id=H::Ticket(Host,Visage),Start=Dossier/Page*Page;
    const bool Special=H::Valid(Id),Peak=Dossier>=15;
    const FLinearColor Ink(.003f,.008f,.016f),Slate(.009f,.023f,.04f),Rule(.04f,.094f,.137f),
        Ice(.1f,.92f,.82f),Fog(.48f,.65f,.77f),White(.93f,.97f,1.f),Gold(1,.608f,.134f);
    const FLinearColor Hue=Special?H::Tone(Id).GetClamped():Ice;
    auto Box=[&](float X,float Y,float W,float L,FLinearColor C){HUD->DrawRect(C,X0+X*S,Y0+Y*S,W*S,L*S);};
    auto Line=[&](float X,float Y,float A,float B,FLinearColor C,float T=1){HUD->DrawLine(X0+X*S,Y0+Y*S,X0+A*S,Y0+B*S,C,T*S);};
    auto Text=[&](const FString& V,float X,float Y,float Size,FLinearColor C,float Width,bool Center=false){
        const float Fit=FMath::Min(1.f,Width/FMath::Max(1.f,FluxTextWidth(V,Size)));
        FluxText(Canvas,V,X0+X*S,Y0+(Y+.5f*Size*(1-Fit))*S,Size*S*Fit,C,Center);
    };
    auto Over=[&](float X,float Y,float W,float L){return F.Pointer.Over(X,Y,W,L);};
    auto Medalled=[&](int Card){return Card>=0&&(F.Story->HighcourtStars&(int64(1)<<Card));};
    auto Cleared=[&](int Card){return Card>=0&&(F.Story->HighcourtLedger&(int64(1)<<Card));};
    HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
    Box(36,29,5,44,Ice);
    Text(TEXT("Warden Gauntlet"),58,26,36,White,353);
    Text(TEXT("LOAN KIT    /    NO REWARDS"),455,40,17,Ice,333);
    Text(FString::Printf(TEXT("COUNTER MEDALS    %02d / %d"),H::Medals(*F.Story),H::Count),815,40,17,Gold,282);
    Text(FString::Printf(TEXT("%02d / %d"),Dossier*Variants+Visage+1,H::Encounters),1121,32,25,White,112);
    Box(36,81,1208,1,Rule);
    for(int J=0;J<2;++J){
        const float Left=J?366:36;
        Box(Left,97,66,42,Over(Left,97,66,42)?Rule:Slate);
        Text(J?TEXT("RB"):TEXT("LB"),Left+33,106,19,Ice,46,true);
    }
    Text(FString::Printf(TEXT("LINEUP     %d / 3"),1+Dossier/Page),232,107,18,Fog,228,true);
    for(int J=0;J<Page;++J){
        const int K=Start+J,Type=H::Original[K];
        const bool Current=K==Dossier;
        const float Y=147+74*J;
        Box(36,Y,396,68,Current?Rule:Over(36,Y,396,68)?FLinearColor(.02f,.054f,.08f):Slate);
        if(Current)Box(36,Y,4,68,Ice);
        Text(FString::Printf(TEXT("%02d"),K+1),56,Y+20,20,Current?Ice:Fog,42);
        Text(FluxRun::Name(Type),105,Y+9,20,White,228);
        const int Core=FluxRelic::Core(Type);
        Text(Core?Name(Core):TEXT("Summit"),105,Y+35,17,Core?Fog:Gold,233);
        for(int Face=1;Face<Variants;++Face){
            int Card=H::Ticket(Type,Face);
            const float X=325+27*Face,M=Y+34;
            FLinearColor Mark=Medalled(Card)?Gold:Cleared(Card)?Ice:Current?Fog:Rule;
            Line(X-8,M,X,M-9,Mark,2);Line(X,M-9,X+8,M,Mark,2);
            Line(X+8,M,X,M+9,Mark,2);Line(X,M+9,X-8,M,Mark,2);
            if(Cleared(Card))Box(X-3,M-3,6,6,Mark);
        }
    }
    for(int J=0;J<Variants;++J){
        const float X=456+196*J;
        const bool Chosen=J==Visage;
        Box(X,97,190,49,Chosen?Hue:Over(X,97,190,49)?Rule:Slate);
        Text(Caption(Dossier,J),X+95,110,18,Chosen?Ink:White,174,true);
    }
    Box(456,156,780,218,Slate);
    const bool Motion=F.Tune[6]>.5f&&F.OutputCab.Applied.Flash>25;
    const double T=Motion&&Special?FMath::Max(0.,double(F.Clock)-ReadSince)/H::Tell(Id,Verse):0.;
    const int Event=int(T)%6,Next=H::Index(Id,Verse,Event);
    const float Fraction=Motion?float(T-int(T)):1.f;
    if(H::Rival(Id)){
        Box(467,166,352,198,Ink);
        const int Turn=Event+1;
        const auto Word=H::Cards[Id].Song[Next];
        const auto Attack=H::Draw(Word,Verse,(Id+Turn)%2?-1:1);
        const auto Shape=H::Sweep(Id,Verse,Turn,Fraction).Move(Attack);
        const auto Center=FVector2D(X0+564*S,Y0+271*S);
        constexpr float Scale=.065f;
        for(int I=-2;I<=2;++I){
            Box(564+I*32,193,1,154,Rule);
            Box(484,271+I*32,161,1,Rule);
        }
        Chart(Canvas,Shape,Center,Scale*S,Hue*.67f);
        for(int I=0;I<20;++I){
            const auto Step=Breakshore::Demonstrate(Id,Verse,Turn,I*.05,Attack);
            Box(563+float(Step.Y)*Scale,270-float(Step.X)*Scale,2,2,Gold);
        }
        const auto Hero=Breakshore::Demonstrate(Id,Verse,Turn,Fraction,Attack);
        const float HX=564+float(Hero.Y)*Scale,HY=271-float(Hero.X)*Scale;
        if(Hero.Shoot)Line(HX,HY,564,347,Gold,3.f);
        Box(HX-6,HY-6,12,12,Ink);Box(HX-4,HY-4,8,8,White);
        Line(557,351,564,342,Gold,2);Line(564,342,571,351,Gold,2);
        Text(H::Call(Word),659,176,18,White,147);
        if(!F.Reel.Draw(*HUD,*Canvas,F,Film(Dossier,Visage),X0+650*S,Y0+202*S,162*S)){
            Text(TEXT("LIVE DRILL"),659,236,17,Hue,148);
        }
        Text(TEXT("White   You"),657,299,15,White,145);
        Text(TEXT("Gold   Counter"),657,317,15,Gold,146);
        Text(Fraction<.6f?TEXT("Turning"):TEXT("Locked"),657,335,15,Fog,138);
        Box(468,359,350*Fraction,3,Hue);
    }else if(!F.Reel.Draw(*HUD,*Canvas,F,Film(Dossier,Visage),X0+467*S,Y0+166*S,352*S)){
        Box(467,166,352,198,Ink);
        Text(Caption(Dossier,Visage),643,244,25,Hue,312,true);
    }
    Box(475,173,139,27,FLinearColor(.001f,.004f,.01f,.87f));
    Text(TEXT("R3 / H   Film"),482,177,15,Over(467,166,352,198)?Gold:White,128);
    Text(Peak?TEXT("SUMMIT"):TEXT("FIELD WARDEN"),839,175,16,Gold,219);
    Text(Special?FString::Printf(TEXT("FORM   %d"),Visage):FString(TEXT("ORIGINAL")),1090,175,16,Fog,128);
    Text(Caption(Dossier,Visage),839,204,28,White,378);
    Text(Special?FString(Risk(Id)):FString(Peak?TEXT("Break the lit target to interrupt."):Short(FluxRelic::Core(Host))),839,248,18,Fog,376);
    Box(839,289,374,1,Rule);
    const bool Hover=Over(826,293,390,66);
    Text(Special?FString::Printf(TEXT("Y / C    Phase %d    /    %s HP"),Verse+1,Verse==0?TEXT("100 - 66%"):Verse==1?TEXT("66 - 33%"):TEXT("33 - 0%")):
        FString(TEXT("Y / C    Study the next form")),839,305,19,Hover?Gold:Ice,372);
    Text(Special?FString::Printf(TEXT("%.2f s warning    /    %.2f s opening"),H::Tell(Id,Verse),H::Vulnerable(Id,Verse)):
        FString(TEXT("Change forms with Left and Right")),839,335,16,Fog,370);

    if(Special){
        for(int K=0;K<3;++K){
            const float X=456+K*262;
            const auto Word=H::Cards[Id].Song[K];
            const bool Live=Next==K;
            Box(X,386,256,167,Slate);
            const auto Center=FVector2D(X0+(X+128)*S,Y0+452*S);
            for(int D=0;D<5;++D){
                Box(X+68+30*D,394,1,117,Rule);
                Box(X+64,393+30*D,128,1,Rule);
            }
            const auto Figure=H::Draw(Word,Verse,(Id+Event+1)%2?-1:1);
            Chart(Canvas,H::Sweep(Id,Verse,Event+1,Live?Fraction:1.).Move(Figure),Center,(H::Rival(Id)?.043f:.053f)*S,
                Live?Hue:FLinearColor(.22f,.4f,.55f));
            Box(X+125,449,6,6,White);
            Text(H::Call(Word),X+128,519,19,Live?White:Fog,234,true);
            if(Live)Box(X,550,256*Fraction,3,Hue);
        }
        Text(H::Counter(Id),456,568,21,White,360);
        const int Unpaid=(Cleared(Id)?0:H::Allowance(Id))+(Medalled(Id)?0:H::Trophy(Id,true)-H::Allowance(Id));
        Text(!Unpaid?FString(TEXT("Counter medal earned")):FString::Printf(TEXT("%s   /   +%d alloy"),
            Cleared(Id)?TEXT("Medal remaining"):TEXT("Win with medal"),Unpaid),840,569,18,Gold,386);
    }else{
        Box(456,386,780,167,Slate);
        Text(TEXT("FIELD NOTES"),479,403,16,Ice,200);
        Text(Lesson(Dossier),479,432,23,White,740);
        Box(479,478,731,1,Rule);
        Text(Peak?FString(TEXT("Summit forms use higher threat ranks.")):FString::Printf(TEXT("Relic    /    %s"),Name(FluxRelic::Core(Host))),
            479,493,20,Gold,733);
        Text(TEXT("Pick another form to study its attacks and counter."),479,522,17,Fog,731);
        Text(TEXT("Earn a medal with one counter or two clean escapes in a winning fight."),456,568,18,Fog,772);
    }
    Text(TEXT("Blue   Clear       Gold   Medal"),40,595,15,Fog,390);
    Text(TEXT("Only campaign wins pay alloy. Practice restarts your current Gauntlet fight."),456,598,16,Fog,781);
    Box(36,630,1208,1,Rule);
    Text(TEXT("UP / DOWN    Boss"),39,652,18,White,185);
    Text(TEXT("LEFT / RIGHT    Form"),255,652,18,White,220);
    Text(TEXT("LB RB  /  Q E    Lineup"),507,652,18,Fog,248);
    Box(779,641,236,46,Over(779,641,236,46)?White:Ice);
    Text(TEXT("A / ENTER    Fight"),897,651,19,Ink,212,true);
    Box(1034,641,186,46,Over(1034,641,186,46)?Rule:Slate);
    Text(TEXT("B / ESC    Back"),1127,652,18,White,172,true);
}
