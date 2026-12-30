#include "KitBag.h"
#include "Field.h"
#include "Loadout.h"
#include "PrismRules.h"
#include "BenchRules.h"
#include "QuickRules.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"

namespace KitBagDesk
{
using FluxTitle::FRect;
constexpr FRect Return{994,36,228,46};
constexpr FRect Page(int I){return {58.f+203*I,103,194,44};}
constexpr FRect Filter{878,103,344,44};
constexpr FRect Entry(int I){return {58,177+48.f*I,545,45};}
constexpr FRect Prev{58,573,104,39},Next{500,573,103,39};
constexpr FRect Save{58,638,300,49},Action{915,638,307,49},Line{370,638,270,49},Find{653,638,250,49};
static bool Hit(const AField& F,FRect R){return F.Pointer.Hit(R.X,R.Y,R.W,R.H);}
static int Worn(const UFluxSave& P,int Category)
{
    switch(Category){
        case FKitBagMenu::Guns:return P.Equipped;
        case FKitBagMenu::Armor:return P.Plate;
        case FKitBagMenu::Melee:return P.Edges.Worn();
        default:{
            const auto Equipped=FFluxGearKit::Capture(P);
            return P.Kits.Packs.IndexOfByPredicate([&](const FFluxGearKit& K){return K.Same(Equipped);});
        }
    }
}
static FKitBagMenu::FStats Sheet(const UFluxSave& P)
{
    FKitBagMenu::FStats Out;
    Out.Power=P.Damage();Out.DPS=P.DPSFor(P.Equipped);Out.Mag=P.Magazine();Out.Reload=P.ReloadTime();
    Out.Strike=P.Edges.Stats(P.Edges.Worn(),P.Level).Power;
    const auto Plate=FFluxArmor::Stats(P);
    Out.WardDelay=Plate.Delay;Out.Block=Plate.Cut;Out.Reserve=Plate.Reserve;
    return Out;
}
static void Persist(AField& F,FString& Feedback)
{
    if(F.Practice||F.Proof.Active){Feedback+=TEXT("    /    Practice only");return;}
    F.Store();
    if(F.SaveFail)Feedback=TEXT("Changed in memory. Retry saving before exiting.");
}
static void Sound(AField& F,int Id=13)
{
    FluxSoundAtGain(F.GetWorld(),Id,.48f);
}
}

void FKitBagMenu::Open(AField& F,APlayerController& PC)
{
    if(!F.P||!F.Ready||Active)return;
    *this=FKitBagMenu{};
    Active=true;Owner=F.P.Get();
    F.Quick.Fence(F,PC);
    Refresh(F,KitBagDesk::Worn(*F.P,Kits));
    KitBagDesk::Sound(F);
}

void FKitBagMenu::Refresh(AField& F,int Prefer)
{
    if(!Owner.IsValid()||Owner.Get()!=F.P.Get())return;
    const auto& P=*F.P;
    Visible.Reset();Confirm=EConfirm::None;
    auto Add=[&](int Id){
        if(!Favorites||P.Kits.Star(P,Tab,Id))Visible.Add(Id);
    };
    if(Tab==Kits){
        Favorites=false;
        for(int I=0;I<FFluxKitBag::Slots;++I)Visible.Add(I);
    }else{
        if(Tab==Guns)for(int Id:P.Owned){
            if(Id>=0&&Id<P.GunCount()&&P.Rolls.IsValidIndex(Id))Add(Id);
        }
        if(Tab==Armor)for(int I=0;I<UndertowPlate::Count;++I){
            if(P.PlateRank(I)>0)Add(I);
        }
        if(Tab==Melee)for(int I=0;I<EdgeLaw::Count;++I){
            if(P.Edges.Owned(I))Add(I);
        }
        auto Rank=[&](int Id){
            if(Tab==Guns)return P.Rarity(Id);
            if(Tab==Melee)return EdgeLaw::Grade(Id);
            return P.PlateRank(Id);
        };
        Visible.Sort([&](int A,int B){
            const bool AStar=P.Kits.Star(P,Tab,A),BStar=P.Kits.Star(P,Tab,B);
            if(AStar!=BStar)return AStar;
            const int L=Rank(A),R=Rank(B);
            return L==R?A<B:L>R;
        });
    }
    const int Index=Visible.IndexOfByKey(Prefer);
    Row=Index!=INDEX_NONE?Index:FMath::Clamp(Row,0,FMath::Max(0,Visible.Num()-1));
    Style=Tab==Armor&&Selected()==P.Plate?P.Lining:0;
    Inspect(P);
}

void FKitBagMenu::Inspect(const UFluxSave& P)
{
    Proposal=FFluxGearKit::Capture(P);
    Current=KitBagDesk::Sheet(P);Preview=Current;Problem.Reset();
    const int Pick=Selected();
    if(Pick==INDEX_NONE){Problem=Favorites?TEXT("No stars here yet. Switch to All."):TEXT("No items collected yet.");return;}
    if(Tab==Kits){
        Proposal=P.Kits.Packs.IsValidIndex(Pick)?P.Kits.Packs[Pick]:FFluxGearKit{};
    }else if(Tab==Guns){
        Proposal.Gun=Pick;Proposal.Prism=P.PrismKit(Pick);Proposal.Fit=P.Bench.Get(Pick);
    }else if(Tab==Armor){
        Proposal.Plate=Pick;Proposal.Lining=Style;
    }else Proposal.Edge=Pick;
    if(!Proposal.Available(P,Problem)||Proposal.Same(FFluxGearKit::Capture(P)))return;
    // One preview at a selection change, never in Draw. All numbers use
    // the game's live skill, item and armor formulas on a disposable copy.
    auto* Copy=DuplicateObject<UFluxSave>(&P,GetTransientPackage());
    if(!Copy){Problem=TEXT("Could not inspect this item. Reopen the Kit Bag.");return;}
    if(Proposal.Equip(*Copy,Problem))Preview=KitBagDesk::Sheet(*Copy);
}

bool FKitBagMenu::Apply(AField& F,APlayerController& PC)
{
    if(!Active||Confirm!=EConfirm::Apply||!Owner.IsValid()||F.P.Get()!=Owner.Get())return false;
    auto& P=*F.P;
    const auto Before=FFluxGearKit::Capture(P);
    if(!AtPrompt.Same(Before)||!Previous.Same(Proposal)||
        (Tab==Kits&&(!P.Kits.Packs.IsValidIndex(Selected())||!Proposal.Same(P.Kits.Packs[Selected()])))){
        Notice=TEXT("Selection changed. Inspect the kit again.");return false;
    }
    if(Before.Same(Proposal)){Notice=TEXT("Already equipped.");return false;}
    Notice=FLoadoutRules::Blocked(F);
    if(!Notice.IsEmpty())return false;
    if(F.Blades.Active()||F.Blades.Applying||F.Blades.Buffered>0){
        Notice=TEXT("Finish the melee swing before equipping.");return false;
    }
    const float Vitality=FMath::Clamp(F.HP/FMath::Max(P.MaxHP(),.01f),0.f,1.f);
    const float Timer=P.Cooldown();
    if(!Proposal.Equip(P,Notice))return false;
    if(Before.Plate!=Proposal.Plate||Before.Lining!=Proposal.Lining)F.Ward.Change();
    if(Before.Edge!=Proposal.Edge)F.Blades.Boost=0;
    if(Before.Gun!=Proposal.Gun||Before.Prism!=Proposal.Prism||Before.Fit!=Proposal.Fit){
        F.Mags.Add(Before.Gun,F.Ammo);
        F.Equip();
        F.Ammo=FMath::Clamp(F.Ammo,0,P.Magazine());
        F.Mags.Add(P.Equipped,F.Ammo);
    }
    F.Heal=QuickRules::Ratio(F.Heal,Timer,P.Cooldown());
    F.Pulse=QuickRules::Ratio(F.Pulse,Timer,P.Cooldown());
    F.HP=P.MaxHP()*Vitality;
    F.Cursor=P.Owned.IndexOfByKey(P.Equipped);
    F.Firing=false;F.BlockTrigger=F.BindTrigger=true;
    F.Vector.PinReady=false;F.Vector.PageHeld=0;
    Active=false;Confirm=EConfirm::None;Owner.Reset();
    F.BenchDesk.End(F,PC);
    Notice=Tab==Kits?TEXT("Kit equipped"):TEXT("Item equipped");
    KitBagDesk::Persist(F,Notice);
    F.Message(Notice,88);
    return true;
}

void FKitBagMenu::Input(AField& F,APlayerController& PC,bool Accept)
{
    if(!Active)return;
    if(!Owner.IsValid()||Owner.Get()!=F.P.Get()){*this=FKitBagMenu{};return;}
    auto& P=*F.P;
    auto Click=[&](FluxTitle::FRect R){return KitBagDesk::Hit(F,R);};
    auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
    const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Click(KitBagDesk::Return)||
        PC.WasInputKeyJustPressed(EKeys::Tab);
    if(Back){
        if(Confirm!=EConfirm::None){Confirm=EConfirm::None;Notice=TEXT("Canceled.");}
        else{Active=false;Owner.Reset();F.Quick.Fence(F,PC);}
        KitBagDesk::Sound(F);return;
    }
    const bool OK=Accept||PC.WasInputKeyJustPressed(EKeys::Enter)||Click(KitBagDesk::Action);
    const int Item=Selected();
    if(Confirm!=EConfirm::None){
        // A second, explicit acceptance is required. Other controls are inert
        // while a replacement or an equip confirmation is on screen.
        if(!OK)return;
        if(Confirm==EConfirm::Apply){
            if(Apply(F,PC))return;
        }else if(Confirm==EConfirm::Save&&Tab==Kits){
            const auto Now=P.Kits.Packs.IsValidIndex(Item)?P.Kits.Packs[Item]:FFluxGearKit{};
            if(!AtPrompt.Same(FFluxGearKit::Capture(P))||!Previous.Same(Now))
                Notice=TEXT("The selection changed. Save again.");
            else if(P.Kits.Save(P,Item,Notice)){
                Notice=FString::Printf(TEXT("%s kit saved."),FFluxKitBag::Role(Item));
                KitBagDesk::Persist(F,Notice);KitBagDesk::Sound(F,88);
            }
        }
        Confirm=EConfirm::None;Refresh(F,Item);return;
    }
    bool Rebuild=false;
    int NewTab=Tab;
    const int Turn=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
    if(Turn)NewTab=(Tab+Turn+4)%4;
    for(int I=0;I<4;++I)if(Click(KitBagDesk::Page(I)))NewTab=I;
    if(Tab!=NewTab){Tab=NewTab;Favorites=false;Rebuild=true;}
    if(Press(EKeys::Gamepad_FaceButton_Top,EKeys::K)||Click(KitBagDesk::Filter)){
        if(Tab==Kits)Tab=Guns;
        Favorites=!Favorites;Rebuild=true;
    }
    if(Rebuild||Press(EKeys::Gamepad_LeftThumbstick,EKeys::T)||Click(KitBagDesk::Find)){
        const int Worn=KitBagDesk::Worn(P,Tab);
        if(!Rebuild)Favorites=false;
        Row=0;Refresh(F,Rebuild?INDEX_NONE:Worn);
        Notice=!Rebuild&&Worn==INDEX_NONE?TEXT("No match for your current gear."):TEXT("");
        KitBagDesk::Sound(F);return;
    }
    const int Count=Visible.Num();
    if(!Count)return;
    int X=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||Click(KitBagDesk::Next))-
        int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||Click(KitBagDesk::Prev));
    int Y=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down)||PC.WasInputKeyJustPressed(EKeys::MouseScrollDown))-
        int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||PC.WasInputKeyJustPressed(EKeys::MouseScrollUp));
    const auto Axis=F.PadFeel.MoveRaw;
    const double Magnitude=FMath::Max(FMath::Abs(Axis.X),FMath::Abs(Axis.Y));
    if(Magnitude<.33)StickArmed=true;
    if(StickArmed&&Magnitude>.70){
        if(FMath::Abs(Axis.X)>FMath::Abs(Axis.Y))X=Axis.X>0?1:-1;
        else Y=Axis.Y>0?-1:1;
        StickArmed=false;
    }
    int NextRow=Row;
    if(Y)NextRow=(Row+Y+Count)%Count;
    if(X){
        const int Pages=(Count+Rows-1)/Rows;
        NextRow=FMath::Min(Count-1,((Row/Rows+X+Pages)%Pages)*Rows+Row%Rows);
    }
    for(int I=0;I<Rows;++I){
        const int Target=(Row/Rows)*Rows+I;
        if(Target<Count&&Click(KitBagDesk::Entry(I)))NextRow=Target;
    }
    if(NextRow!=Row){
        Row=NextRow;Notice.Reset();
        Style=Tab==Armor&&Selected()==P.Plate?P.Lining:0;
        Inspect(P);KitBagDesk::Sound(F);return;
    }
    if(Tab==Armor&&(Press(EKeys::Gamepad_RightThumbstick,EKeys::L)||Click(KitBagDesk::Line))){
        if(P.PlateRank(Item)<UndertowPlate::StyleRank)Notice=TEXT("Reinforce this armor to rank 3 for more linings.");
        else{Style=(Style+1)%3;Notice.Reset();Inspect(P);}
        KitBagDesk::Sound(F);return;
    }
    if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::F)||Click(KitBagDesk::Save)){
        if(Tab==Kits){
            AtPrompt=FFluxGearKit::Capture(P);
            if(!AtPrompt.Available(P,Notice))return;
            Previous=P.Kits.Packs.IsValidIndex(Item)?P.Kits.Packs[Item]:FFluxGearKit{};
            Confirm=EConfirm::Save;
            Notice=FString::Printf(TEXT("%s the %s kit with your equipped gear?"),Previous.Empty()?TEXT("Save"):TEXT("Replace"),FFluxKitBag::Role(Item));
        }else if(P.Kits.Toggle(P,Tab,Item)){
            Notice=P.Kits.Star(P,Tab,Item)?TEXT("Starred."):TEXT("Star removed. Gear retained.");
            KitBagDesk::Persist(F,Notice);Refresh(F,Item);
        }
        KitBagDesk::Sound(F);return;
    }
    if(OK){
        if(!Problem.IsEmpty()){Notice=Problem;return;}
        AtPrompt=FFluxGearKit::Capture(P);
        if(Proposal.Same(AtPrompt)){Notice=TEXT("Already equipped.");return;}
        Previous=Proposal;Confirm=EConfirm::Apply;
        Notice=Tab==Kits?TEXT("Equip this entire kit? Your skills and spells stay as they are."):
            TEXT("Equip this item? You keep all your current gear.");
        KitBagDesk::Sound(F);
    }
}

void FKitBagMenu::Draw(AFluxHUD& HUD,AField& F,UCanvas& Canvas)
{
    if(!Active||!Owner.IsValid()||F.P.Get()!=Owner.Get())return;
    const auto& P=*F.P;
    const int Pick=Selected();
    const float Unit=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float DX=(Canvas.SizeX-1280*Unit)*.5f,DY=(Canvas.SizeY-720*Unit)*.5f;
    const FLinearColor BG(.004f,.009f,.017f),Panel(.011f,.024f,.043f),Elevated(.026f,.053f,.084f),
        Grid(.069f,.118f,.17f),Muted(.53f,.70f,.81f),White(.96f,.99f,1.f),Teal(.19f,.96f,.8f),
        Gold(1.f,.64f,.22f),Coral(1.f,.39f,.26f);
    auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor Hue,bool Center=false){
        FluxText(&Canvas,S,DX+X*Unit,DY+Y*Unit,Size*Unit,Hue,Center);
    };
    auto Box=[&](float X,float Y,float W,float H,FLinearColor Hue){
        HUD.DrawRect(Hue,DX+X*Unit,DY+Y*Unit,W*Unit,H*Unit);
    };
    auto Stroke=[&](float X,float Y,float A,float B,float Thick,FLinearColor Hue){
        HUD.DrawLine(DX+X*Unit,DY+Y*Unit,DX+A*Unit,DY+B*Unit,Hue,Thick*Unit);
    };
    const bool Asking=Confirm!=EConfirm::None;
    auto Button=[&](FluxTitle::FRect R,const FString& Caption,FLinearColor Hue,bool Highlight=false,bool Enabled=true){
        const bool Bright=Enabled&&Highlight;
        const bool On=Enabled&&F.Pointer.Over(R.X,R.Y,R.W,R.H);
        Box(R.X,R.Y,R.W,R.H,Bright?Hue:On?Grid:Enabled?Elevated:Panel);
        Box(R.X,R.Y,3,R.H,Enabled?Hue:Grid);
        Text(Caption,R.Center(),R.Y+(R.H-22)*.5f,17,Bright?BG:Enabled?White:Muted,true);
    };
    auto Star=[&](float X,float Y,bool Lit,FLinearColor Hue){
        for(int J=0;J<10;++J){
            const float A=(J*.2f-.5f)*PI,B=A+PI*.2f;
            const float M=J%2?5.f:10.5f,N=J%2?10.5f:5.f;
            if(Lit&&!(J%2))Stroke(X,Y,X+9.f*FMath::Cos(A),Y+9.f*FMath::Sin(A),4.2f,Hue);
            Stroke(X+M*FMath::Cos(A),Y+M*FMath::Sin(A),X+N*FMath::Cos(B),Y+N*FMath::Sin(B),Lit?3.5f:1.6f,Hue);
        }
        if(Lit)Box(X-3,Y-3,6,6,Hue);
    };
    auto GearColor=[&](int Gun){return Gun>=0&&Gun<P.GunCount()?P.LootColor(Gun):Muted;};
    auto GunName=[&](int Gun){return Gun>=0&&Gun<P.GunCount()?P.Gun(Gun).Name:TEXT("No weapon");};
    auto ArmorName=[](int ArmorId){return UndertowPlate::Valid(ArmorId)?FFluxArmor::Name(ArmorId):TEXT("No armor");};
    auto BladeName=[](int EdgeId){return EdgeLaw::Valid(EdgeId)?EdgeText::Name(EdgeId):TEXT("No melee");};
    auto Kit=[&](int Index){return P.Kits.Packs.IsValidIndex(Index)?P.Kits.Packs[Index]:FFluxGearKit{};};
    const FFluxGearKit Equipped=FFluxGearKit::Capture(P);
    const bool Empty=Tab==Kits&&Proposal.Empty();
    const auto& Shown=Empty||Confirm==EConfirm::Save?Equipped:Proposal;
    const FLinearColor Category[]={Teal,FLinearColor(.34f,.77f,1.f),FLinearColor(.73f,.6f,1.f),Gold};
    const auto Accent=Category[Tab];
    HUD.DrawRect(BG,0,0,Canvas.SizeX,Canvas.SizeY);
    Box(0,0,1280,4,Accent);
    Text(TEXT("KIT BAG"),58,31,38,White);
    int Saved=0;
    for(const auto& K:P.Kits.Packs)Saved+=!K.Empty();
    Text(FString::Printf(TEXT("GUNSMITH    /    %d OF 8 KITS    /    %s"),Saved,
        F.Practice?TEXT("PRACTICE ONLY"):TEXT("PERSONAL GEAR")),267,47,16,Accent);
    Button(KitBagDesk::Return,Asking?TEXT("B / ESC    Cancel"):TEXT("B / ESC    Gunsmith"),Muted);
    const TCHAR* Tabs[]={TEXT("Kits"),TEXT("Guns"),TEXT("Armor"),TEXT("Melee")};
    for(int I=0;I<4;++I)Button(KitBagDesk::Page(I),Tabs[I],Category[I],Tab==I,!Asking);
    Button(KitBagDesk::Filter,Tab==Kits?TEXT("Y / K    Starred guns"):Favorites?TEXT("Y / K    Show all"):TEXT("Y / K    Starred only"),Gold,Favorites,!Asking);
    Text(TEXT("LB / RB    Q / E     Change tab"),58,151,14,Muted);
    Text(TEXT("Up / down    Browse"),354,151,14,Muted);
    const int First=(Row/Rows)*Rows;
    for(int I=0;I<Rows;++I){
        const auto Rect=KitBagDesk::Entry(I);
        if(!Visible.IsValidIndex(First+I)){Box(Rect.X,Rect.Y,Rect.W,Rect.H,Panel);continue;}
        const int Id=Visible[First+I];
        const bool Here=First+I==Row;
        const bool Pinned=Tab!=Kits&&P.Kits.Star(P,Tab,Id);
        bool Worn=KitBagDesk::Worn(P,Tab)==Id;
        FString Name,Meta;
        auto Hue=Accent;
        if(Tab==Kits){
            const auto K=Kit(Id);
            Name=FFluxKitBag::Role(Id);
            Meta=K.Empty()?TEXT("Empty"):GunName(K.Gun);
            Hue=GearColor(K.Gun);
            Worn=K.Same(Equipped);
        }else if(Tab==Guns){
            Name=GunName(Id);Hue=GearColor(Id);
            Meta=FString::Printf(TEXT("T%d   /   MK %d"),P.Rarity(Id),P.GunLevel(Id));
        }else if(Tab==Armor){
            Name=ArmorName(Id);Hue=FFluxArmor::Tint(Id);
            Meta=FString::Printf(TEXT("Rank %d"),P.PlateRank(Id));
        }else{
            Name=BladeName(Id);Meta=EdgeText::Grade(Id);
        }
        const bool Hover=!Asking&&F.Pointer.Over(Rect.X,Rect.Y,Rect.W,Rect.H);
        Box(Rect.X,Rect.Y,Rect.W,Rect.H,Here?Grid:Hover?Elevated:Panel);
        Box(Rect.X,Rect.Y,4,Rect.H,Here?Accent:Hue);
        if(Tab==Kits)Text(FString::Printf(TEXT("%02d"),Id+1),86,Rect.Y+12,16,Here?Accent:Muted,true);
        else Star(86,Rect.Y+22,Pinned,Pinned?Gold:Muted);
        Text(Name,111,Rect.Y+10,Name.Len()>20?16:19,White);
        Text(Meta,449,Rect.Y+12,Meta.Len()>19?13:15,Hue,true);
        if(Worn)Text(TEXT("ON"),567,Rect.Y+12,15,Teal,true);
    }
    if(!Visible.Num()){
        Text(Favorites?TEXT("No starred items"):TEXT("Nothing collected here yet"),330,300,23,White,true);
        Text(Favorites?TEXT("Y / K   Show all items"):TEXT("Earn gear in combat or buy armor under Crew."),330,348,16,Muted,true);
    }
    const int Pages=FMath::Max(1,(Visible.Num()+Rows-1)/Rows);
    Button(KitBagDesk::Prev,TEXT("<"),Accent,false,!Asking&&Pages>1);
    Button(KitBagDesk::Next,TEXT(">"),Accent,false,!Asking&&Pages>1);
    Text(FString::Printf(TEXT("Left / right    %d of %d    /    %d items"),1+Row/Rows,Pages,Visible.Num()),331,582,16,Muted,true);

    Box(621,177,601,381,Panel);Box(621,177,601,3,Accent);
    Text(Empty?TEXT("READY TO SAVE"):Confirm==EConfirm::Save?TEXT("EQUIPPED GEAR"):TEXT("GEAR PREVIEW"),641,192,15,Accent);
    Text(FString::Printf(TEXT("%s     /     %s"),Tabs[Tab],Tab==Kits?FFluxKitBag::Role(Pick):TEXT("Compare")),1008,192,15,Muted);
    if(Visible.Num()){
        Text(GunName(Shown.Gun),641,218,25,White);
        int Parts=0;
        for(int I=0;I<BenchRules::Sockets;++I)Parts+=BenchRules::Read(Shown.Fit,I)!=0;
        Text(FString::Printf(TEXT("%d fitted    /    %s + %s"),Parts,::Prism::Name(::Prism::Part(Shown.Prism,0)),
            ::Prism::Name(::Prism::Part(Shown.Prism,1))),982,224,14,Muted);
        const FString Plate=Shown.Plate==INDEX_NONE?TEXT("No armor"):
            FString::Printf(TEXT("%s    /    %s"),ArmorName(Shown.Plate),FFluxArmor::StyleName(Shown.Plate,Shown.Lining));
        Text(Plate,641,255,17,White);
        Text(BladeName(Shown.Edge),641,280,17,White);
        Box(641,310,561,1,Grid);
        Text(TEXT("LOADOUT"),641,317,14,Muted);
        Text(TEXT("NOW"),884,317,14,Muted,true);
        Text(TEXT("AFTER"),1010,317,14,Muted,true);
        Text(TEXT("CHANGE"),1140,317,14,Muted,true);
        auto Measure=[&](int N,const TCHAR* Key,double A,double B,bool Decimal,bool Lower=false){
            const float Y=343+N*26;
            // The comparison should match the two numbers the player can see.
            auto Displayed=[&](double V){
                const double UnitSize=FMath::Abs(V)>=1.e6?10000.:FMath::Abs(V)>=10000.?100.:Decimal?.01:1.;
                return FMath::RoundToDouble(V/UnitSize)*UnitSize;
            };
            A=Displayed(A);B=Displayed(B);
            auto Format=[&](double V,bool Sign){
                const TCHAR* Prefix=Sign&&V>0?TEXT("+"):TEXT("");
                if(FMath::Abs(V)>=1.e6)return FString::Printf(TEXT("%s%.2fM"),Prefix,V/1.e6);
                if(FMath::Abs(V)>=10000.)return FString::Printf(TEXT("%s%.1fk"),Prefix,V/1000.);
                return Decimal?FString::Printf(TEXT("%s%.2f"),Prefix,V):FString::Printf(TEXT("%s%.0f"),Prefix,V);
            };
            Text(Key,641,Y,16,Muted);
            Text(Format(A,false),884,Y,16,Muted,true);
            Text(Format(B,false),1010,Y,17,White,true);
            const bool Equal=Format(A,false)==Format(B,false);
            const auto Hue=Equal?Muted:(B>A)!=Lower?Teal:Coral;
            Text(Equal?FString(TEXT("-")):Format(B-A,true),1140,Y,16,Hue,true);
        };
        const auto& Dest=Confirm==EConfirm::Save?Current:Preview;
        Measure(0,TEXT("Damage / pellet"),Current.Power,Dest.Power,false);
        Measure(1,TEXT("Sustained DPS"),Current.DPS,Dest.DPS,false);
        Measure(2,TEXT("Magazine"),Current.Mag,Dest.Mag,false);
        Measure(3,TEXT("Reload (s)"),Current.Reload,Dest.Reload,true,true);
        Measure(4,TEXT("Melee power"),Current.Strike,Dest.Strike,false);
        Measure(5,TEXT("Armor block (%)"),Current.Block,Dest.Block,false);
        Measure(6,TEXT("Shield reserve (%)"),Current.Reserve,Dest.Reserve,false);
        Measure(7,TEXT("Armor reset (s)"),Current.WardDelay,Dest.WardDelay,true,true);
    }else{
        Text(TEXT("Select an item to compare it with your gear."),921,340,18,Muted,true);
    }
    const FString Tip=Tab==Kits?TEXT("Saved kits follow your upgrades. Skills and spells stay equipped."):
        Tab==Guns?TEXT("Two or more starred guns limit Y / Q cycling to those favorites."):
        Tab==Armor?TEXT("Rank 3 opens two more linings. Stars keep your armor easy to find."):
        TEXT("Equipping a weapon preserves its family training.");
    const FString Info=!Notice.IsEmpty()?Notice:!Problem.IsEmpty()?Problem:Tip;
    Text(Info,625,582,Info.Len()>65?14:16,Asking?Gold:Notice.IsEmpty()&&Problem.IsEmpty()?Muted:Accent);
    Button(KitBagDesk::Save,Tab==Kits?TEXT("X / F    Save current"):P.Kits.Star(P,Tab,Pick)?TEXT("X / F    Remove star"):TEXT("X / F    Star item"),Gold,false,!Asking&&Pick>=0);
    Button(KitBagDesk::Line,Tab==Armor?TEXT("R3 / L    Next lining"):TEXT("Gear only"),Muted,false,!Asking&&Tab==Armor&&Pick>=0);
    Button(KitBagDesk::Find,TEXT("L3 / T    Equipped"),Muted,false,!Asking);
    Button(KitBagDesk::Action,Confirm==EConfirm::Save?TEXT("A / ENTER    Confirm save"):
        Confirm==EConfirm::Apply?TEXT("A / ENTER    Confirm equip"):TEXT("A / ENTER    Equip"),Asking?Gold:Teal,true,Asking||(!Empty&&Pick>=0&&Problem.IsEmpty()));
}
