#include "SkillUI.h"
#include "Mentor.h"
#include "Progress.h"
#include "Type.h"
#include "GameFramework/HUD.h"

int32 MoveSkill(int32 Node, int32 DX, int32 DY)
{
    const int32 Current = FMath::Clamp(Node, 0, UFluxSave::Nodes*4-1);
    return (Current/15)*15 + 3 * ((Current/3 + 5 + DY%5)%5) + (Current%3 + 3 + DX%3)%3;
}

void DrawSkillTree(AHUD* HUD, const UFluxSave* P, int32 Node, float Width, float Height, UCanvas* Canvas, bool Teach)
{
    if (!HUD || !P || !Canvas || Width<=0 || Height<=0) return;
    Node = MoveSkill(Node,0,0);
    const int32 Offset=Node/15*15;
    const bool Doctrine=Offset==30,Arts=Offset==45;
    const float U=FMath::Min(Width/1280.f,Height/720.f);
    const float OX=(Width-1280*U)/2, OY=(Height-720*U)/2;
    const FLinearColor Ink(.003f,.008f,.016f), Card(.014f,.029f,.048f), Edge(.060f,.107f,.152f);
    const FLinearColor Text(.92f,.97f,1), Soft(.48f,.63f,.71f), Dim(.26f,.36f,.43f), Gold(1,.56f,.14f);
    const FLinearColor Accent[]={{.12f,.91f,.91f},{.32f,1,.60f},{.67f,.47f,1}};
    const auto Bright=Arts?FLinearColor(.91f,.72f,.29f):Accent[P->Spec];
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Color){
        HUD->DrawRect(Color,OX+X*U,OY+Y*U,W*U,H*U);
    };
    auto Line=[&](float X,float Y,float A,float B,FLinearColor Color,float Thickness=2){
        HUD->DrawLine(OX+X*U,OY+Y*U,OX+A*U,OY+B*U,Color,Thickness*U);
    };
    auto Label=[&](const FString& Title,float X,float Y,float Size,FLinearColor Color,bool Center=false){
        FluxText(Canvas,Title,OX+X*U,OY+Y*U,Size*U,Color,Center);
    };
    auto Diamond=[&](float X,float Y,float Size,FLinearColor Color){
        for (int32 I : {-1,1}) for (int32 J : {-1,1}) Line(X+Size*I,Y,X,Y+Size*J,Color);
    };
    HUD->DrawRect(FLinearColor(.001f,.004f,.01f,.82f),0,0,Width,Height);
    Box(32,28,1216,664,FLinearColor(.004f,.009f,.020f,.96f));
    Box(32,28,1216,3,Edge);
    Box(32,28,198,3,Bright);
    Label(Arts?TEXT("04    /    WEAPON ARTS"):Doctrine?TEXT("03    /    DOCTRINES"):Offset?TEXT("02    /    ASCENSION"):TEXT("01    /    SPECIALIZATION"),58,48,17,Bright);
    Label(Arts?FString(TEXT("L3 / T     Spellbook")):Doctrine?
        FString::Printf(TEXT("L3 / T     Weapon Arts    +%d"),P->Points(45)):Offset?
        FString::Printf(TEXT("L3 / T     Doctrines    +%d"),P->Points(30)):
        FString::Printf(TEXT("L3 / T     Ascension    +%d"),P->Points(15)),350,48,17,Gold);
    Label(FString(Arts?P->Gun().Name:P->SpecName()).ToUpper(),56,Arts?80:69,Arts?28:46,Text);
    if (Arts)
    {
        static const TCHAR* Families[]={TEXT("AUTOMATIC"),TEXT("CLOSE QUARTERS"),TEXT("PRECISION")};
        Label(FString::Printf(TEXT("MK %d    /    %s"),P->GunLevel(P->Equipped),Families[P->ArtFamily(P->Equipped)]),364,85,21,Soft);
    }
    else if(P->JourneyId==1)
    {
        Label(P->Spec==2?TEXT("Heal/Nova -30%   Spells -20% CD, -15% mana"):P->SpecBonus(),364,73,17,Soft);
        Label(P->Spec==0?TEXT("Jump again   /   Sidejet in the stick direction"):
            P->Spec==1?TEXT("Jump again   /   Brake for a narrow ledge"):TEXT("Jump again   /   Lift higher near the peak"),364,98,17,Bright);
    }
    else if(P->Spec==2)
    {
        Label(P->SpecBonus(),364,74,18,Soft);
        Label(TEXT("Spellbook   -20% cooldown   -15% mana"),364,97,17,Soft);
    }
    else Label(P->SpecBonus(),364,85,22,Soft);
    Label(Arts?FString::Printf(TEXT("%d WEAPON XP TO NEXT MK"),P->GunNextXP(P->Equipped)-P->GunXP[P->Equipped]):
        FString::Printf(TEXT("LEVEL %02d    /    %d XP TO NEXT LEVEL"),P->Level,P->NextXP()-P->XP),808,49,17,Soft);
    const int32 Unspent=P->Points(Node);
    Label(Doctrine?FString::Printf(TEXT("%d   OPEN ROW%s"),Unspent,Unspent==1?TEXT(""):TEXT("S")):
      FString::Printf(TEXT("%02d   POINT%s AVAILABLE"),Unspent,Unspent==1?TEXT(""):TEXT("S")),806,78,29,Gold);
    Box(56,132,1166,1,Edge);

    for (int32 Col=0;Col<3;++Col)
    {
        const float X=56+Col*243;
        Label(P->Branch(Col,Node),X+113,151,17,Bright,true);
        for (int32 Row=0;Row<5;++Row)
        {
            const int32 I=Offset+Row*3+Col;
            const int32 Rank=P->Rank(I), Limit=P->MaxRank(I);
            const float Y=183+Row*82;
            const bool On=I==Node, Ready=P->Requirement(I).IsEmpty(), Crown=Row==4;
            const FLinearColor Tone=Crown?Gold:Bright;
            const FLinearColor Color=On?Ink:Rank?Tone:Ready?Text:Dim;
            if (Row>0 && !Doctrine)
            {
                const FLinearColor Link=P->Rank(I-3)?Tone:Edge;
                Box(X+112,Y-21,2,21,Link);
                if (Rank || Ready) { Line(X+108,Y-11,X+113,Y-6,Link); Line(X+118,Y-11,X+113,Y-6,Link); }
            }
            if (On) Box(X-3,Y-3,232,68,FLinearColor(Tone.R,Tone.G,Tone.B,.26f));
            Box(X,Y,226,62,On?Tone:Card);
            if (!On) Box(X,Y,3,62,Rank?Tone:Edge);
            const float CX=X+26,CY=Y+31;
            if (Crown)
            {
                Diamond(CX,CY,14,Color);
                Diamond(CX,CY,6,Color);
            }
            else if (P->Spec==0)
            {
                Diamond(CX,CY,9,Color);
                for(int32 J:{-1,1}) {Line(CX+6*J,CY,CX+14*J,CY,Color);Line(CX,CY+6*J,CX,CY+14*J,Color);}
            }
            else if(P->Spec==1)
            {
                Box(CX-3,CY-11,6,22,Color);Box(CX-11,CY-3,22,6,Color);
            }
            else
            {
                Line(CX+5,CY-13,CX-7,CY+1,Color,3);
                Line(CX-7,CY+1,CX+7,CY-1,Color,3);
                Line(CX+7,CY-1,CX-5,CY+13,Color,3);
            }
            Label(P->Node(I).Name,X+49,Y+9,20,On?Ink:(Ready||Rank?Text:Soft));
            for(int32 K=0;K<Limit;++K)
            {
                const float A=X+49+K*33;
                Box(A,Y+42,28,5,K<Rank?Color:On?FLinearColor(Tone.R*.42f,Tone.G*.42f,Tone.B*.42f):Edge);
            }
            if (Doctrine) Label(Rank?FString(TEXT("ACTIVE")):FString::Printf(TEXT("LV %d"),10+20*Row),X+163,Y+35,14,Color);
            else Label(FString::Printf(TEXT("%d/%d"),Rank,Limit),X+181,Y+35,15,Color);
        }
    }

    const auto& Chosen=P->Node(Node);
    const FString Lock=P->Requirement(Node);
    const bool Capstone=Node-Offset>=12;
    Box(786,151,436,422,Card);
    Box(786,151,3,422,Capstone?Gold:Bright);
    Label(FString::Printf(TEXT("%s     /     %s"),P->Branch(Node%3,Node),Capstone?TEXT("CAPSTONE"):TEXT("PASSIVE")),809,171,17,Capstone?Gold:Bright);
    Label(Chosen.Name,807,200,34,Text);
    Label(Doctrine?FString::Printf(TEXT("LEVEL %d     /     ONE PER ROW"),10+20*((Node-30)/3)):FString::Printf(TEXT("RANK   %d / %d     %s"),P->Rank(Node),P->MaxRank(Node),Capstone?TEXT("ONE PER PAGE"):TEXT("EFFECT PER RANK")),809,250,16,Soft);
    TArray<FString> Words;
    FString(Chosen.Effect).ParseIntoArrayWS(Words);
    FString RowText;
    float TY=283;
    for (const FString& Word : Words)
    {
        if (RowText.Len()+Word.Len()>33)
        {
            Label(RowText,809,TY,21,Text);
            TY+=27;
            RowText.Reset();
        }
        if (!RowText.IsEmpty()) RowText+=TEXT(" ");
        RowText+=Word;
    }
    Label(RowText,809,TY,21,Text);
    Box(809,383,389,43,Lock.IsEmpty()?Bright:Edge);
    Label(Lock.IsEmpty()?FString(Doctrine?TEXT("A   /   ENTER      SELECT FOR FREE"):TEXT("A   /   ENTER       LEARN    -1 PT")):Lock,1003,394,18,Lock.IsEmpty()?Ink:Text,true);
    if (Doctrine)
    {
        const int32 Row=(Node-30)/3,Pick=P->DoctrinePick(Row);
        Label(TEXT("CURRENT CHOICE    /    THIS ROW"),809,448,16,Gold);
        Label(Pick?P->Node(30+3*Row+Pick-1).Name:TEXT("No doctrine selected"),809,475,22,Text);
        Label(TEXT("Select another to replace it instantly."),809,510,17,Soft);
        Label(FString::Printf(TEXT("%.0f HP       %.1f DMG       %d ROUNDS"),P->MaxHP(),P->Damage(),P->Magazine()),809,538,18,Soft);
    }
    else if (Offset && Capstone)
    {
        const int32 Link=Offset+6+(Node+1)%3;
        Label(Arts?TEXT("LINKED SKILLS    /    10 EARLIER POINTS"):TEXT("LINKED SKILLS    /    12 EARLIER POINTS"),809,448,16,Gold);
        Label(FString::Printf(TEXT("%s     %s"),P->Rank(Node-3)?TEXT("[+]"):TEXT("[ ]"),P->Node(Node-3).Name),809,479,19,P->Rank(Node-3)?Bright:Soft);
        Label(FString::Printf(TEXT("%s     %s"),P->Rank(Link)?TEXT("[+]"):TEXT("[ ]"),P->Node(Link).Name),809,508,19,P->Rank(Link)?Bright:Soft);
        Label(Arts?TEXT("Applies with this weapon equipped."):TEXT("Stacks with the base capstone."),809,539,16,Soft);
    }
    else if (Arts)
    {
        const int32 Id=P->Equipped;
        Label(P->JourneyId==1?FString(TEXT("Crossstitch   /   "))+P->PrecisionText(Id):P->PrecisionText(Id),809,447,P->JourneyId==1?17:20,Gold);
        if(P->JourneyId==1){
            const int RankNow=P->PrecisionRank(Id);
            Label(FString::Printf(TEXT("+%d%% past 16 m    /    +1 each crit, >16 m, >25 m"),2*RankNow),809,476,16,Text);
            Label(RankNow?TEXT("Crit two foes 2–13 m apart within 7 s."):TEXT("10 marks unlock Crossstitch on this gun."),809,506,17,Soft);
            Label(RankNow>=3?TEXT("Slows up to 3, cuts 1 bolt. 9 s recovery."):TEXT("Slows up to 3. Cuts a bolt at 70 marks."),809,532,17,Soft);
        }else{
            Label(FString::Printf(TEXT("+%d%% damage beyond 16 m"),2*P->PrecisionRank(Id)),809,476,18,Text);
            Label(TEXT("Earn 1 for a headshot, 1 past 16 m and"),809,506,17,Soft);
            Label(TEXT("1 past 25 m. All can count on one shot."),809,532,17,Soft);
        }
    }
    else if (Capstone)
    {
        static const TCHAR* const Passives[][3] = {
            {TEXT("Headshots return one round per shot."), TEXT("Every third kill fills the magazine."), TEXT("Evading grants 25 shield.")},
            {TEXT("Healing grants 50 shield."), TEXT("Healing resets evade."), TEXT("Kills reset evade.")},
            {TEXT("Casting Nova fills the magazine."), TEXT("Evading freezes nearby enemies."), TEXT("Healing resets Nova.")}
        };
        Label(P->Rank(Node)?TEXT("BONUS PASSIVE    /    ACTIVE"):TEXT("BONUS PASSIVE"),809,448,16,Gold);
        Label(Passives[P->Spec][Node-12],809,477,19,Text);
        if (P->Spec==2 && Node==13) Label(TEXT("7 m radius. 2s freeze, 0.4s on wardens."),809,504,17,Soft);
        Label(FString::Printf(TEXT("%.0f HP       %.1f DMG       %d ROUNDS"),P->MaxHP(),P->Damage(),P->Magazine()),809,534,18,Soft);
    }
    else
    {
        Label(TEXT("ACTIVE BUILD"),809,448,16,Bright);
        Label(FString::Printf(TEXT("%.0f HP       %.1f DMG       %d ROUNDS"),P->MaxHP(),P->Damage(),P->Magazine()),809,478,19,Text);
        Label(FString::Printf(TEXT("Heal  %.1fs      Nova  %.1fs"),14*P->Cooldown(),10*P->Cooldown()),809,507,18,Soft);
        Label(FString::Printf(TEXT("%.2fs off both timers per kill"),P->Skills().Recovery),809,534,18,Soft);
    }
    const auto NextStep=Teach?FluxMentor::Route(*P,Offset/15):FluxMentor::Step{};
    if(NextStep.Presses>0)
    {
        const TCHAR* Names[]={TEXT("Core"),TEXT("Ascension"),TEXT("Doctrines"),TEXT("Weapon Arts"),TEXT("Spellbook")};
        const TCHAR* Detail=NextStep.Board==3?P->Gun(P->Equipped).Name:
            NextStep.Board==4?P->SpellName(P->SpellSlot(0)):P->SpecName();
        Label(FString::Printf(TEXT("%s    +%d    /    %s     /     Press L3 or T  %d %s"),
            Names[NextStep.Board],NextStep.Balance,Detail,NextStep.Presses,NextStep.Presses==1?TEXT("time"):TEXT("times")),56,593,17,Gold);
    }
    else Label(Arts?TEXT("Earn points at MK 2 to 13, then 20, 30 and 40. Weapon builds survive specialization changes."):Doctrine?TEXT("Choose one per row in each specialization. X / R clears the selected doctrine."):Offset?TEXT("Earn 1 point every two levels from 25 to 59. Refunding a link refunds its capstone."):
        TEXT("Each spec gets 1 point per level to 24. Ascension starts at 25 with separate points."),56,593,17,Soft);
    Label(P->Level>=8?TEXT("VIEW / BKSP   Lens techniques"):TEXT("VIEW / BKSP   Lens at LV 8"),945,593,17,Gold);
    Box(56,629,1166,1,Edge);
    Label(TEXT("D-PAD / ARROWS   Move"),56,650,17,Text);
    Label(Doctrine?TEXT("A / ENTER   Select"):TEXT("A / ENTER   Learn"),282,650,17,Bright);
    Label(TEXT("X / R   Refund"),459,650,17,Text);
    Label(TEXT("LB / Z   Reset page"),618,650,17,Text);
    Label(TEXT("Y / C   Switch spec"),807,650,17,Gold);
    Label(TEXT("B / TAB   Armory"),1030,650,17,Text);
}
