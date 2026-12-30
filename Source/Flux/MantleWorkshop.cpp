#include "MantleWorkshop.h"
#include "Attire.h"
#if defined(FLUX_VICTORY_MANTLES)
#include "ArmorShop.h"
#include "Field.h"
#include "IsleRules.h"
#include "AcousticBank.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"

namespace VictoryMantles
{
namespace Studio
{
static_assert(BrassIsles::Charts==12&&BrassIsles::Ports==4&&
    BrassIsles::Hart==0&&BrassIsles::Crab==1&&BrassIsles::Drake==2);
constexpr int ZoomSlots[]={0,5,8,12};
constexpr int SeatCount=4;
static_assert(UE_ARRAY_COUNT(ZoomSlots)==SeatCount);

static FString Goal(const FHistory& Record,int32 Id,bool Expedition)
{
    if(!Valid(Id))return TEXT("Free original appearance");
    if(Record.Loan)return TEXT("Practice loan only");
    const auto& Card=Spec(Id);
    if(Card.Guardian&&Expedition){
        if(Id==5)return FString::Printf(TEXT("All 3 guardians   %d/3"),Marks(Record.Guardians));
        return FString::Printf(TEXT("Defeat %s"),ANSI_TO_TCHAR(BrassIsles::Names[Id-2]));
    }
    return FString::Printf(TEXT("Wardens   %d / %d"),FMath::Min(Record.Wardens,Card.Wins),Card.Wins);
}

static void Nav(AField& Field)
{
    FluxSoundAtGain(Field.GetWorld(),FluxAcoustic::Navigation,.33f);
}
}

int32 FCollection::Location()const
{
    return Studio::ZoomSlots[FMath::Clamp(Focus,0,Studio::SeatCount-1)];
}

void FCollection::Adapt(FFieldSuit::FKit& Figure)const
{
    Figure.Mantle=Safe(Choice);
    if(!Sample)return;
    // Only the temporary model gets placeholders. Don't mutate the gear,
    // populate any of the ten ring sockets, or feed the fabricated ranks back.
    for(int I=0;I<Locations;++I){
        auto& Part=Figure.Slot[I];
        if(Part.Cut!=INDEX_NONE)continue;
        Part.Cut=0;
        Part.Tier=0;
        Part.Gem=Tone(Spec(Choice).Light);
    }
}

void FCollection::Close(FArmorShop& Shop)
{
    Active=false;
    Shop.Notice.Reset();
    Shop.Compare=Shop.Zoom=Shop.Drag=false;
    Shop.Pitch=Shop.YawSpeed=Shop.Idle=0;
    Shop.Yaw=-18.f;
    Shop.LastDir=0;
}

void FCollection::Equip(FArmorShop& Shop,AField& Field,bool Look,bool Bind)
{
    auto& Player=*Field.P;
    auto& Gear=Player.Attire;
    const bool Local=Field.Practice||Field.Proof.Active;
    if(!Active||(!Look&&!Bind))return;
    if(Shop.Compare){Shop.Notice=TEXT("Return to Preview to apply a change.");return;}
    if(!Ledger(Player).Earned(Choice)){Shop.Notice=TEXT("Locked. Earn this mantle before equipping.");return;}
    if(Player.ReadOnly()&&!Local){Shop.Notice=TEXT("This profile is read only.");return;}
    if(Look)Gear.Mantle=Choice;
    if(Bind&&Gear.MantleMove!=Choice){
        Gear.MantleMove=Choice;
        // A changed technique requires a new opener but preserves the lockout.
        Field.Ward.Kit.Relay.Cancel();
    }
    if(!Local)Field.Store();
    if(Field.SaveFail&&!Local){Shop.Notice=TEXT("Save failed. Apply again to retry.");return;}
    if(!Choice)
        Shop.Notice=Look&&Bind?TEXT("Original look. Technique off."):Look?TEXT("Original cuts restored."):TEXT("Technique off.");
    else if(Bind&&!WornPower(Gear).Rank())Shop.Notice=TEXT("Bound. Wear 3 body pieces to activate.");
    else if(Look&&!WornPower(Gear).Worn)Shop.Notice=TEXT("Look saved. Equip body armor to display.");
    else Shop.Notice=Look&&Bind?TEXT("Look and technique equipped."):Look?TEXT("Look equipped. Technique unchanged."):TEXT("Technique bound. Look unchanged.");
    FluxSoundAtGain(Field.GetWorld(),Cue(Choice,0),.65f);
}

bool FCollection::Route(FArmorShop& Shop,AField& Field,const FPageInput& Keys)
{
    auto& Player=*Field.P;
    const bool Hand=Shop.Slot>=Locations;
    auto Hit=[&](int X,int Y,int W,int H){return Field.Pointer.Hit(X,Y,W,H);};
    const bool Page=Keys.Shortcut||Hit(204,94,105,41);
    if(!Active){
        if(!Page&&!((!Hand&&Keys.Page<0)||(Hand&&Keys.Page>0)))return false;
        if(Shop.Pending(Player)){
            Shop.Notice=TEXT("Apply first, or press B to discard.");
            Studio::Nav(Field);return true;
        }
        Close(Shop);
        Active=true;Sample=true;Focus=0;
        const auto Record=Ledger(Player);
        Choice=Record.Allowed(Player.Attire.Mantle);
        if(!Choice){
            // Open on an earned preview when available. Never auto-equip.
            Choice=1;
            for(int I=1;I<=Styles;++I)if(Record.Earned(I)){Choice=I;break;}
        }
        Studio::Nav(Field);return true;
    }
    if(Keys.Page||Hit(35,94,74,41)||Hit(113,94,87,41)){
        const bool ToRings=Keys.Page<0||(!Keys.Page&&Hit(113,94,87,41));
        Close(Shop);
        Shop.Select(Field,ToRings?Locations:0);
        Studio::Nav(Field);return true;
    }
    if(Keys.Shortcut){Close(Shop);Studio::Nav(Field);return true;}
    int32 Wanted=Choice;
    bool Move=false;
    for(int I=0;I<=Styles;++I)if(Hit(35,143+I*65,275,61)){Wanted=I;Move=true;}
    if(Keys.Original){Wanted=0;Move=true;}
    if(!Move&&(Keys.Y||(Keys.X&&!Shop.Zoom))){
        const int Delta=Keys.Y?Keys.Y:Keys.X;
        Wanted=(Choice+Styles+1+Delta)%(Styles+1);
        Move=true;
    }
    if(Move){
        Choice=FMath::Clamp(Wanted,0,Styles);
        Shop.Notice.Reset();Shop.Compare=false;
        Studio::Nav(Field);return true;
    }
    if(Shop.Zoom&&(Keys.X||Hit(339,521,218,38)||Hit(564,521,216,38))){
        int Delta=Keys.X;
        if(!Delta)Delta=Hit(339,521,218,38)?-1:1;
        Focus=(Focus+Studio::SeatCount+Delta)%Studio::SeatCount;
        Shop.Zoom=true;Shop.Auto=Shop.Drag=false;
        Shop.Yaw=Shop.YawSpeed=Shop.Pitch=Shop.Idle=0;
        Shop.Notice.Reset();
        Studio::Nav(Field);return true;
    }
    if(Keys.Sample){
        Sample=!Sample;Shop.Compare=false;
        Shop.Notice.Reset();
        Studio::Nav(Field);return true;
    }
    if(Keys.Both||Keys.Look||Keys.Bind)Equip(Shop,Field,Keys.Both||Keys.Look,Keys.Both||Keys.Bind);
    return true;
}

void FCollection::Draw(const FArmorShop& Shop,AFluxHUD& HUD,const AField& Field,UCanvas& Canvas)const
{
    const auto& Player=*Field.P;
    const auto& Gear=Player.Attire;
    const auto Record=Ledger(Player);
    const auto Power=WornPower(Gear);
    const int Look=Record.Allowed(Gear.Mantle);
    const int Move=Record.Allowed(Gear.MantleMove);
    const bool Earned=Record.Earned(Choice);
    const bool Allowed=Earned&&!Shop.Compare;
    const bool Expedition=Player.JourneyId==1;
    const auto& Card=Spec(Choice);
    const float U=FMath::Min(Canvas.SizeX/1280.f,Canvas.SizeY/720.f);
    const float MX=(Canvas.SizeX/U-1280.f)*.5f,MY=(Canvas.SizeY/U-720.f)*.5f;
    const FLinearColor Sheet(.009f,.023f,.043f),Row(.018f,.043f,.071f),Line(.053f,.113f,.158f);
    const FLinearColor Text(.948f,.986f,1),Soft(.52f,.704f,.781f),Dim(.286f,.424f,.508f);
    const FLinearColor Gold(1.f,.653f,.187f),Mint(.118f,.96f,.776f);
    auto Accent=[](int I){return FMath::Lerp(Tone(Spec(I).Light),FLinearColor::White,.17f);};
    const auto ActiveColor=Accent(Choice);
    auto Box=[&](float X,float Y,float W,float Height,FLinearColor Color){
        HUD.DrawRect(Color,(MX+X)*U,(MY+Y)*U,W*U,Height*U);
    };
    auto Label=[&](const FString& Value,float X,float Y,float Size,FLinearColor Color,bool Center=false){
        FluxText(&Canvas,Value,(MX+X)*U,(MY+Y)*U,Size*U,Color,Center);
    };
    auto Name=[](const char* Value){return FString(ANSI_TO_TCHAR(Value));};
    auto Button=[&](int X,int Y,int W,int Height,const FString& Value,FLinearColor Color,bool On=false){
        const bool Over=Field.Pointer.Over(X,Y,W,Height);
        Box(X,Y,W,Height,Over?FMath::Lerp(Row,Color,.24f):On?FMath::Lerp(Sheet,Color,.115f):Sheet);
        if(Over||On)Box(X,Y+Height-3,W,3,Color);
        Label(Value,X+W*.5f,Y+(Height-20)*.5f,17,Color,true);
    };
    auto Meter=[&](float X,float Y,float W,int Current,int Needed,FLinearColor Color){
        Box(X,Y,W,5,Line);
        if(Current>0&&Needed>0)Box(X,Y,W*FMath::Min(1.f,float(Current)/Needed),5,Color);
    };

    for(int I=0;I<=Styles;++I){
        const int Y=143+I*65;
        const auto Color=Accent(I);
        const bool Cursor=Choice==I;
        const bool Over=Field.Pointer.Over(35,Y,275,61);
        const bool Owned=Record.Earned(I);
        Box(35,Y,275,61,Cursor?FMath::Lerp(Row,Color,.123f):Over?Line:Sheet);
        Box(35,Y,Cursor?5:2,61,Owned||Cursor?Color:Dim);
        Label(Name(Spec(I).Name),49,Y+7,19,Cursor?Color:Text);
        Label(Owned?Name(Spec(I).Technique):Studio::Goal(Record,I,Expedition),49,Y+34,14,Owned?Soft:Gold);
        const TCHAR* Mark=Look==I&&Move==I?TEXT("BOTH"):Look==I?TEXT("LOOK"):Move==I?TEXT("MOVE"):
            Owned?TEXT(""):TEXT("LOCK");
        Label(Mark,280,Y+11,13,Owned?Mint:Gold,true);
    }
    Label(Record.Loan?TEXT("RANGE LOAN    /    ALL FIVE"):FString::Printf(TEXT("%d / %d     MANTLES EARNED"),Record.Count(),Styles),
        38,547,15,Mint);
    Label(TEXT("LB / RB   or   Q / E     Change page"),37,580,15,Soft);
    if(Shop.Zoom){
        Button(339,521,218,38,TEXT("<   Previous detail"),Soft);
        Button(564,521,216,38,TEXT("Next detail   >"),Soft);
    }

    Box(813,93,423,515,Sheet);Box(813,93,423,3,ActiveColor);
    Label(Name(Card.Name),830,104,25,Text);
    Label(Record.Loan&&Choice?TEXT("LOAN"):Earned?TEXT("OWNED"):TEXT("LOCKED"),1176,112,15,Earned?Mint:Gold,true);
    Label(Name(Card.Details),830,139,16,Soft);
    if(Choice){
        int X=831;
        for(int N=0;N<3;++N){
            const auto Part=N==0?0:N==1?5:8;
            const FString Fitted=Name(FluxAttire::Location[Part]);
            Label(Fitted.ToUpper(),X,172,14,Gear.At(Part)>=0?Mint:Dim);
            Box(X,194,114,3,Gear.At(Part)>=0?Mint:Line);
            X+=133;
        }
        const auto Route=Studio::Goal(Record,Choice,Expedition);
        Label(Route,830,209,17,Earned?Mint:Gold);
        if(Expedition&&Choice>1&&!Record.Loan)
            Label(FString::Printf(TEXT("or %d/%d Wardens"),FMath::Min(Record.Wardens,Card.Wins),Card.Wins),1073,212,15,Soft);
        else if(!Expedition&&Choice>1&&!Record.Loan)
            Label(TEXT("On this character"),1066,212,14,Soft);
        Meter(830,240,389,Earned?Card.Wins:Record.Wardens,Card.Wins,ActiveColor);
    }else{
        Label(TEXT("Restore the appearance of equipped pieces."),830,177,16,Text);
        Label(TEXT("You can also switch off just the technique."),830,207,16,Soft);
    }
    Box(824,260,400,126,Row);
    Label(Name(Card.Technique),836,270,22,ActiveColor);
    if(Choice){
        Label(TEXT("WITHIN 5 S"),1160,274,14,Soft,true);
        Label(Name(Verb(Card.From))+TEXT("    >    ")+Name(Verb(Card.To)),836,303,18,Text);
        Label(TEXT("10 s cooldown after a benefit."),836,333,15,Soft);
        Label(TEXT("One timer across all five techniques."),836,357,15,Soft);
    }else{
        Label(TEXT("The original 3 and 6 piece set bonuses"),836,313,16,Text);
        Label(TEXT("stay active when their armor is worn."),836,341,16,Text);
    }
    const int Rank=Power.Rank();
    Label(FString::Printf(TEXT("I      /     %d body pieces worn    /    need %d"),Power.Worn,Required),830,400,15,Rank?Mint:Soft);
    Meter(830,423,389,Power.Worn,Required,Mint);
    Label(Name(Card.Reward),830,433,17,Rank==1?Text:Soft);
    Label(FString::Printf(TEXT("II     /     %d worn at level %d+    /    need %d"),Power.Trained,AdvanceLevel,Advanced),
        830,464,15,Rank==2?Mint:Soft);
    Meter(830,488,389,Power.Trained,Advanced,Mint);
    Label(Name(Card.Stronger),830,499,17,Rank==2?Text:Soft);
    Box(824,532,400,65,Row);
    Label(FString(TEXT("Look    /    "))+Name(Spec(Look).Name),836,540,16,Accent(Look));
    Label(FString(TEXT("Move   /    "))+Name(Spec(Move).Technique),836,566,16,Accent(Move));
    if(Move)Label(Rank==2?TEXT("RANK II"):Rank?TEXT("RANK I"):TEXT("INACTIVE"),1170,568,14,Rank?Mint:Gold,true);

    FString Help=Shop.Notice;
    if(Shop.Compare)Help=TEXT("Showing equipped armor. LT / U returns to the preview.");
    else if(Help.IsEmpty()&&Shop.Zoom)
        Help=FString(TEXT("Left / right    Inspect details     /     "))+Name(FluxAttire::Location[Location()])+TEXT("     Up / down    Select a mantle");
    else if(Help.IsEmpty())Help=Sample?
        TEXT("Sample pieces fill empty body slots only in preview. Equip a helmet, cuirass and belt for all moving parts."):
        TEXT("Showing worn pieces only. The look preserves dyes, rarity, item upgrades and rings.");
    Label(Help,39,618,16,Shop.Notice.IsEmpty()||Shop.Compare?Soft:Gold);
    Button(34,642,218,51,TEXT("RT / Del   Original"),Soft);
    Button(261,642,218,51,Choice?TEXT("X / R   Wear look"):TEXT("X / R   Clear look"),Allowed?Mint:Dim);
    Button(488,642,218,51,Choice?TEXT("Y / T   Bind move"):TEXT("Y / T   Clear move"),Allowed?Text:Dim);
    Button(715,642,218,51,Sample?TEXT("L3 / G   Worn only"):TEXT("L3 / G   Full sample"),Soft);
    Button(942,642,303,51,Choice?TEXT("A / Enter    Equip both"):TEXT("A / Enter    Clear both"),Allowed?ActiveColor:Dim,Allowed);
}
}
#endif
