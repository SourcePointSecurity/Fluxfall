#include "CrewPanel.h"
#include "OperatorReels.h"
#include "Field.h"
#include "Hero.h"
#include "AudioFX.h"
#include "Type.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "InputCoreTypes.h"
#include "UObject/StrongObjectPtr.h"

namespace Crew
{
    bool CanCast(const AField& F)
    {
        if(!F.P || F.HeroCD>0 || !Valid(F.P->Hero))return false;
        if(F.ActiveCrew.Stamp==F.Age && F.ActiveCrew.Hero==F.P->Hero)return false;
        return F.P->Hero!=Tern || F.GetCharacterMovement()->IsMovingOnGround();
    }

    void Start(AField& F)
    {
        if(!F.P || (F.ActiveCrew.Stamp==F.Age && F.ActiveCrew.Hero==F.P->Hero))return;
        F.ActiveCrew=Build(F.P.Get());
        F.ActiveCrew.Stamp=F.Age;
        const FUtility U=Utility(F.ActiveCrew,float(F.GetVelocity().Size2D()),F.Shield,F.P->MaxHP());
        F.Magic.Mana=FMath::Min(F.Magic.MaxMana,F.Magic.Mana+U.Mana);
        F.Heal=FMath::Max(0.f,F.Heal-U.Recovery);
        if(!F.InNova)F.Pulse=FMath::Max(0.f,F.Pulse-U.Recovery);
        F.DashCD=FMath::Max(0.f,F.DashCD-U.DashReduction);
        F.Shield+=U.Shield;
    }

    struct FPairInfo {const TCHAR* Name; const TCHAR* Text;};
    static const FPairInfo Shared[]={
        {TEXT("Tap the well"),TEXT("Gain 15 mana on a successful cast.")},
        {TEXT("Second pulse"),TEXT("Heal and Nova recover 1.5s on cast.")},
        {TEXT("Running start"),TEXT("Cast at 3 m/s or faster to trim 2s off evade.")},
        {TEXT("Brace"),TEXT("Cast at rest for 7% HP as shield, up to 25%.")}
    };
    static const FPairInfo Styles[][2]={
        {{TEXT("Fast draw"),TEXT("66% shot interval instead of 78%. Lasts 2s less.")},
         {TEXT("Long draw"),TEXT("90% shot interval instead of 78%. Lasts 2s longer.")}},
        {{TEXT("Hard shell"),TEXT("32% HP barrier. Regen drops to 3.5% HP/s.")},
         {TEXT("Open air"),TEXT("No barrier. Regen rises to 11% HP/s.")}},
        {{TEXT("Pinpoint"),TEXT("30% more impact damage. 25% smaller radius.")},
         {TEXT("Wide orbit"),TEXT("28% larger radius. 35% less impact damage.")}},
        {{TEXT("Flash fire"),TEXT("25% stronger burns. Lose 2s of incendiary rounds.")},
         {TEXT("Slow burn"),TEXT("2s more incendiary rounds. 20% weaker burns.")}},
        {{TEXT("Stand ground"),TEXT("Mark for 3s longer. No dash on cast.")},
         {TEXT("Long stride"),TEXT("25% faster dash. Marks last 2s less.")}},
        {{TEXT("Close escort"),TEXT("20% shorter shot interval. Lose 6m of range.")},
         {TEXT("High orbit"),TEXT("Gain 8m of range. 20% longer shot interval.")}},
        {{TEXT("Hard return"),TEXT("50% more reflected damage. 25% smaller net.")},
         {TEXT("Wide net"),TEXT("30% larger net. 35% less reflected damage.")}},
        {{TEXT("Deep well"),TEXT("40% more pulse damage. 30% smaller radius.")},
         {TEXT("Undertow"),TEXT("25% larger radius. 30% less pulse damage.")}},
        {{TEXT("Resupply"),TEXT("Trade landing stun for 30% of a mag and 10 mana.")},
         {TEXT("Thunderhead"),TEXT("2x stun, 25% wider ring. 25% less forward speed.")}},
        {{TEXT("Shelter"),TEXT("Double shield pulses. No mana pulses.")},
         {TEXT("Shock line"),TEXT("Trade shield for a 0.45s stun on non-bosses.")}},
        {{TEXT("Needlepoint"),TEXT("One target. 3 strikes at 90% each. Extra thread adds hits.")},
         {TEXT("Constellation"),TEXT("Mark 3 more foes. Double stun. Each hit deals 60%.")}},
        {{TEXT("Shelter chime"),TEXT("Trade damage for 3.5% HP as shield per bolt. Cap 40%.")},
         {TEXT("Thunderclap"),TEXT("Hold 3 more bolts. Deal 40% more damage per bolt.")}},
        {{TEXT("Fast cut"),TEXT("2 fewer shots. Hit 45% harder in 2.6 seconds.")},
         {TEXT("Slow reel"),TEXT("2 extra shots in 5.4s. Double stun. Deal 65% each.")}},
        {{TEXT("Catch guard"),TEXT("2 fewer targets. +40% damage. Catch for 13% shield.")},
         {TEXT("Chain drive"),TEXT("2 extra foes. 70% longer stun. Deal 75% each.")}},
        {{TEXT("First light"),TEXT("Short guard. One bolt, one foe. +70% on catch.")},
         {TEXT("Halo sweep"),TEXT("Wide slash. 5 bolts, 8 foes. 68% damage each.")}},
        {{TEXT("Courtyard"),TEXT("Wide lane. 9 pulses over 7.2s at 70% damage.")},
         {TEXT("Conduit"),TEXT("Narrow. 8 hits at 105%. Mana replaces shield.")}},
        {{TEXT("Duelist"),TEXT("Narrow disc. One foe per pass at 140% damage.")},
         {TEXT("Wake"),TEXT("Wide disc. Up to 6 foes per pass at 70% damage.")}},
        {{TEXT("Punch"),TEXT("Tight +15% blast. Next 2 gun hits get +24%.")},
         {TEXT("Barrage"),TEXT("Wide 70% blast. Stun replaces armor break.")}},
        {{TEXT("Brushfire"),TEXT("35% more damage. Returns 1 second earlier.")},
         {TEXT("Hearthbound"),TEXT("Half damage. +14% shield, 3 mana per lure.")}},
        {{TEXT("Solo"),TEXT("One target at 160%. Tighter scoring window.")},
         {TEXT("Choir"),TEXT("Body hits on the full beat. +2 foes at 65%.")}},
        {{TEXT("Burning glass"),TEXT("All rays deal 20% more damage to one target. No split.")},
         {TEXT("Kaleidoscope"),TEXT("One more target per ray. Each takes 70% damage.")}},
        {{TEXT("Overdrive"),TEXT("35% more damage. Hit 2 foes and lose 3m of range.")},
         {TEXT("Rescue"),TEXT("70% damage. Gain 3% HP as shield per wave, up to 25%.")}},
        {{TEXT("Sun thread"),TEXT("31% more damage. Narrow the effect by 28%.")},{TEXT("Trade wind"),TEXT("37% wider effect. Deal 80% damage.")}},
        {{TEXT("Slag punch"),TEXT("22% more damage with 17% more time between hits.")},{TEXT("Fast forge"),TEXT("23% faster pulses at 86% damage.")}},
        {{TEXT("Lagoon"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Safe water"),TEXT("Gain 2.5% shield per pulse, up to 35%. Deal 79%.")}},
        {{TEXT("Worker"),TEXT("23% faster pulses at 86% damage.")},{TEXT("Royal brood"),TEXT("One extra pulse. 8% slower at 89% damage.")}},
        {{TEXT("Long cast"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Short rope"),TEXT("26% more damage. Lose 20% of your range.")}},
        {{TEXT("Soft plume"),TEXT("Restore 1.5% HP per pulse. Deal 81% damage.")},{TEXT("Broad wing"),TEXT("37% wider effect. Deal 80% damage.")}},
        {{TEXT("Full shadow"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Last claw"),TEXT("22% more damage with 17% more time between hits.")}},
        {{TEXT("Rifle rivet"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Ratchet"),TEXT("23% faster pulses at 86% damage.")}},
        {{TEXT("Backwater"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Becalmed"),TEXT("One extra pulse. 8% slower at 89% damage.")}},
        {{TEXT("Full charge"),TEXT("22% more damage with 17% more time between hits.")},{TEXT("High rail"),TEXT("35% more range with a 12% narrower effect.")}},
        {{TEXT("Live wire"),TEXT("Gain 3 mana per pulse. Deal 83% damage.")},{TEXT("Clear ice"),TEXT("31% more damage. Narrow the effect by 28%.")}},
        {{TEXT("Full moon"),TEXT("22% more damage with 17% more time between hits.")},{TEXT("Crescent"),TEXT("23% faster pulses at 86% damage.")}},
        {{TEXT("Rose glass"),TEXT("Gain 2.5% shield per pulse, up to 35%. Deal 79%.")},{TEXT("Glass spear"),TEXT("31% more damage. Narrow the effect by 28%.")}},
        {{TEXT("Swarm cloud"),TEXT("One extra pulse. 8% slower at 89% damage.")},{TEXT("Close buzz"),TEXT("26% more damage. Lose 20% of your range.")}},
        {{TEXT("Keyhole"),TEXT("31% more damage. Narrow the effect by 28%.")},{TEXT("Sandbags"),TEXT("Gain 2.5% shield per pulse, up to 35%. Deal 79%.")}},
        {{TEXT("Flash point"),TEXT("23% faster pulses at 86% damage.")},{TEXT("Fire rain"),TEXT("37% wider effect. Deal 80% damage.")}},
        {{TEXT("Depth charge"),TEXT("22% more damage with 17% more time between hits.")},{TEXT("Rescue kit"),TEXT("Restore 1.5% HP per pulse. Deal 81% damage.")}},
        {{TEXT("Long breath"),TEXT("One extra pulse. 8% slower at 89% damage.")},{TEXT("Fang jet"),TEXT("31% more damage. Narrow the effect by 28%.")}},
        {{TEXT("Open hand"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Stored sun"),TEXT("Gain 3 mana per pulse. Deal 83% damage.")}},
        {{TEXT("Quick wing"),TEXT("23% faster pulses at 86% damage.")},{TEXT("Wide prongs"),TEXT("37% wider effect. Deal 80% damage.")}},
        {{TEXT("Far edge"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Ice teeth"),TEXT("22% more damage with 17% more time between hits.")}},
        {{TEXT("Corkscrew"),TEXT("23% faster pulses at 86% damage.")},{TEXT("Hard rock"),TEXT("22% more damage with 17% more time between hits.")}},
        {{TEXT("Rip tide"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Deep pull"),TEXT("One extra pulse. 8% slower at 89% damage.")}},
        {{TEXT("Handoff"),TEXT("26% more damage. Lose 20% of your range.")},{TEXT("Mercy run"),TEXT("Restore 1.5% HP per pulse. Deal 81% damage.")}},
        {{TEXT("Silver ray"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Needle beam"),TEXT("31% more damage. Narrow the effect by 28%.")}},
        {{TEXT("Late bloom"),TEXT("One extra pulse. 8% slower at 89% damage.")},{TEXT("Seed bank"),TEXT("Gain 3 mana per pulse. Deal 83% damage.")}},
        {{TEXT("High dawn"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Hot hinge"),TEXT("23% faster pulses at 86% damage.")}},
        {{TEXT("Low tenor"),TEXT("22% more damage with 17% more time between hits.")},{TEXT("Ringing mile"),TEXT("35% more range with a 12% narrower effect.")}},
        {{TEXT("Rain pool"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Spring cell"),TEXT("Gain 3 mana per pulse. Deal 83% damage.")}},
        {{TEXT("Exact cut"),TEXT("31% more damage. Narrow the effect by 28%.")},{TEXT("Long jaws"),TEXT("37% wider effect. Deal 80% damage.")}},
        {{TEXT("Long descent"),TEXT("One extra pulse. 8% slower at 89% damage.")},{TEXT("Crush depth"),TEXT("22% more damage with 17% more time between hits.")}},
        {{TEXT("Jockey"),TEXT("23% faster pulses at 86% damage.")},{TEXT("Rescue wing"),TEXT("Restore 1.5% HP per pulse. Deal 81% damage.")}},
        {{TEXT("Safe harbor"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Front gate"),TEXT("26% more damage. Lose 20% of your range.")}},
        {{TEXT("Flood plain"),TEXT("37% wider effect. Deal 80% damage.")},{TEXT("Drum line"),TEXT("23% faster pulses at 86% damage.")}},
        {{TEXT("High throw"),TEXT("35% more range with a 12% narrower effect.")},{TEXT("Cloud burst"),TEXT("One extra pulse. 8% slower at 89% damage.")}},
        {{TEXT("First tide"),TEXT("Restore 1.5% HP per pulse. Deal 81% damage.")},{TEXT("Long orbit"),TEXT("35% more range with a 12% narrower effect.")}},
        {{TEXT("Freight train"),TEXT("One extra pulse. 8% slower at 89% damage.")},{TEXT("Iron canopy"),TEXT("Gain 2.5% shield per pulse, up to 35%. Deal 79%.")}},
        {{TEXT("Narrow eye"),TEXT("31% more damage. Narrow the effect by 28%.")},{TEXT("Live current"),TEXT("Gain 3 mana per pulse. Deal 83% damage.")}},
    };
    static_assert(UE_ARRAY_COUNT(Styles)==Count);
    static const FPairInfo& Detail(int H,int Node)
    {
        return Node<4?Shared[Node]:Styles[H][Node%2];
    }
    FString Description(const FCast& S)
    {
        if(OperatorRules::Valid(S.Hero)){
            static const TCHAR* const Guide[]={
            TEXT("Sweep crossing fans. The last cut strikes down the middle."),
            TEXT("Hammer an aimed site with widening shockwaves."),
            TEXT("Grow a healing pool. Its pulses hit nearby foes."),
            TEXT("Jump between nearby targets. A lone foe takes repeat hits."),
            TEXT("Latch on and drag one ordinary foe toward you."),
            TEXT("Circle a moving blade around you while you run."),
            TEXT("Slash ahead and erase incoming bolts around you."),
            TEXT("Lock a rivet onto the foe nearest your sights."),
            TEXT("Chill a fixed pool and collapse its center on the last hit."),
            TEXT("Drive a rolling shock front along a straight lane."),
            TEXT("Chain a freezing arc from your aim into nearby foes."),
            TEXT("Cut alternating diagonals through your point of aim."),
            TEXT("Catch hostile bolts and send glass shards back."),
            TEXT("Launch a hovering drone to needle exposed enemies."),
            TEXT("Charge and fire piercing shots down your sights."),
            TEXT("Call down a volley of burning flares around a site."),
            TEXT("Drop mines along your trail and blast pursuing enemies."),
            TEXT("Spray a growing arc of corrosive fire ahead."),
            TEXT("Capture bolts into a shield and flash nearby foes."),
            TEXT("Fire a lance to the left, center and right in turn."),
            TEXT("Roll a freezing wheel out and back to your hand."),
            TEXT("Burrow forward and burst under the far end of a lane."),
            TEXT("Draw enemies into a pool, then push them away."),
            TEXT("Alternate two parallel lanes. Finish across both."),
            TEXT("Strike a visible foe and bank the ray off its armor."),
            TEXT("Sweep petals around a site and detonate the center."),
            TEXT("Sweep upwards to mark a group. Steer between volleys."),
            TEXT("Stun on the outward swing. Move to guide the return."),
            TEXT("Three wells take turns. Stand in one to recover."),
            TEXT("Two rails cross. Score a heavier hit near the joint."),
            TEXT("The cage tightens. Keep enemies inside for the collapse."),
            TEXT("Aim twins at one target and its flanks. Hits boost speed."),
            TEXT("Face ordinary shots. Each catch charges a wide return."),
            TEXT("Roll a swelling shockwave down a lane to push foes."),
            TEXT("Pins close around your aim. Burning foes keep taking damage."),
            TEXT("Two healing lights circle you. Lead them through a crowd."),
            TEXT("Follow a moving screen. Hits reload your magazine."),
            TEXT("Twin currents spiral inwards and pull ordinary foes."),
            };
            static_assert(UE_ARRAY_COUNT(Guide)==OperatorRules::Total);
            return Guide[S.Hero-OperatorRules::First];
        }
        switch(S.Hero)
        {
            case 0:return FString::Printf(TEXT("Refill your magazine. Fire %.0f%% faster for %.0fs."),(1.f/FMath::Max(.01f,S.ShotInterval)-1.f)*100.f,S.Duration);
            case 1:return FString::Printf(TEXT("Restore %.1f%% HP/s for %.0fs. Initial barrier of %.0f%s."),
                S.Regen*100,S.Duration,S.Mode?S.Shield*100:55.f+15*S.Rank(2),S.Mode?TEXT("% HP"):TEXT(" HP"));
            case 2:return TEXT("Pull visible enemies together and stun them.");
            case 3:return FString::Printf(TEXT("Ignite nearby foes and fire incendiary rounds for %.0fs."),S.Duration);
            case 4:return FString::Printf(TEXT("%s and mark foes for %.0fs."),S.Dash>0?TEXT("Dash, reload"):TEXT("Hold position, reload"),S.Mark);
            case 5:return FString::Printf(TEXT("Drones attack within %.0fm every %.2fs for %.0fs."),S.Range*.01f,S.Interval,S.Duration);
            case 6:return FString::Printf(TEXT("Intercept bolts within %.1fm and return fire for %.0fs."),(4.25f+S.Rank(1))*S.Radius,S.Duration);
            case 7:return FString::Printf(TEXT("Trap enemies in a %.1fm gravity well for %.0fs."),(7.3f+2*S.Rank(1))*S.Radius,S.Duration);
            case Tern:
                if(S.Mode==1)return FString::Printf(TEXT("Lift off. Land to reload %.0f%% of a mag and gain %.0f mana."),S.Mag*100,S.Mana);
                return FString::Printf(TEXT("Lift off from the ground. Land to stun within %.1fm for %.2fs."),S.Radius*.01f,S.Stun);
            case Briar:
                if(S.Mode==2)return FString::Printf(TEXT("Kite pulses %d times. Gain %.0f mana and stun for %.2fs."),S.Pulses(),S.Mana,S.Stun);
                return FString::Printf(TEXT("Stay within %.1fm for %d pulses of %.1f%% shield and %.0f mana."),S.Radius*.01f,S.Pulses(),S.Shield*100,S.Mana);
            case Lyra:
                if(S.Mode==1)return FString::Printf(TEXT("Shoot one foe within %.0fm. After %.1fs, strike it %d times."),S.Range*.01f,S.Duration,S.Shots);
                return FString::Printf(TEXT("Shoot up to %d foes within %.0fm. Strike visible marks after %.1fs."),S.Targets,S.Range*.01f,S.Duration);
            case Beryl:
                return FString::Printf(TEXT("Place a guard. After %d bolts or %.0fs, release a %.1fm wave."),S.Capacity,S.Duration,S.Range*.01f);
            case Echo:
                return FString::Printf(TEXT("Replay your last 4s. Up to %d hits in %.1fs within %.0fm."),S.Shots,S.Duration,S.Range*.01f);
            case Kora:
                return FString::Printf(TEXT("Guard %.2fs for %d bolt%s. Slash up to %d within %.1fm."),S.Duration,S.Capacity,S.Capacity==1?TEXT(""):TEXT("s"),S.Targets,S.Range*.01f);
            case Vale:
                return FString::Printf(TEXT("%.1fm lane. %d pulses hit %d max. Cross once for %.1f%s."),S.Radius*.02f,S.Shots,S.Targets,S.Mode==2?S.Mana:100*S.Shield,S.Mode==2?TEXT(" mana"):TEXT("% shield"));
            case Juno:
                return FString::Printf(TEXT("Throw %.0fm. Up to %d per pass. %.2fm radius. %d charges."),S.Range*.01f,S.Targets,S.Radius*.01f,S.Capacity);
            case Suri:
                return FString::Printf(TEXT("Gun hits fire rays for %.1fs. Spells boost the next %d."),S.Duration,S.Capacity);
            case Kest:
                return FString::Printf(TEXT("Face foes. Move %.0fm or cast a spell to fire another wave."),S.Dash*.01f);
            case Rill:
                return FString::Printf(TEXT("Send a fox %.0fm to lure fire. Recall for a %.1fm burst."),S.Range*.01f,S.Radius*.01f);
            case Orris:
                return FString::Printf(TEXT("Hit on %d beats. Aim the chord at %d %s within %.0fm."),S.Shots,S.Targets,S.Targets==1?TEXT("foe"):TEXT("foes"),S.Range*.01f);
            case Cairn:
                return FString::Printf(TEXT("Mobile mortar. %d shells at %.1fm. %.2fm blast hits up to %d."),S.Shots,S.Range*.01f,S.Radius*.01f,S.Targets);
            case Ferris:
                return FString::Printf(TEXT("Cast %.1fm. Saw jumps %.0fm between up to %d foes."),S.Range*.01f,S.Radius*.01f,S.Targets);
            default:return {};
        }
    }
    FCast Preview(const UFluxSave& Save,int H)
    {
        if(!Valid(H))return {};
        int R[Nodes]={},C[Rows]={};
        for(int J=0;J<Nodes;J++){
            const int I=H*Nodes+J;
            if(Save.HeroRanks.IsValidIndex(I))R[J]=Save.HeroRanks[I];
        }
        for(int J=0;J<Rows;J++){
            const int I=H*Rows+J;
            if(Save.HeroChoices.IsValidIndex(I))C[J]=Save.HeroChoices[I];
        }
        return Snapshot(H,R,C,Save.Shards);
    }
    UTexture2D* Picture(int H)
    {
        if(!Valid(H))return nullptr;
        static TStrongObjectPtr<UTexture2D> Faces[4];
        static int Owner[4]={-1,-1,-1,-1};
        static const TCHAR* Files[]={TEXT("KeelVega.png"),TEXT("KeelMoss.png"),TEXT("KeelLux.png"),TEXT("KeelFlint.png"),
            TEXT("KeelNyx.png"),TEXT("KeelSol.png"),TEXT("KeelRook.png"),TEXT("KeelIris.png"),TEXT("KeelTern.png"),TEXT("KeelBriar.png"),TEXT("KeelLyra.png"),TEXT("KeelBeryl.png"),TEXT("Echo.png"),TEXT("Ferris.png"),TEXT("Kora.png"),TEXT("Vale.png"),TEXT("Juno.png"),TEXT("Cairn.png"),TEXT("Rill.png"),TEXT("Orris.png"),TEXT("Suri.png"),TEXT("Kest.png"),TEXT("Ziva.png"),TEXT("Garr.png"),TEXT("Ione.png"),TEXT("Hexa.png"),TEXT("Omar.png"),TEXT("Seya.png"),TEXT("Nox.png"),TEXT("Tycho.png"),TEXT("Oona.png"),TEXT("Brax.png"),TEXT("Tala.png"),TEXT("Orin.png"),TEXT("Vexa.png"),TEXT("Ulix.png"),TEXT("Zeno.png"),TEXT("Amra.png"),TEXT("Ivo.png"),TEXT("Reko.png"),TEXT("Opia.png"),TEXT("Wren.png"),TEXT("Neve.png"),TEXT("Doro.png"),TEXT("Suko.png"),TEXT("Jada.png"),TEXT("Voss.png"),TEXT("Myra.png"),
            TEXT("Aris.png"),TEXT("Beck.png"),TEXT("Ceto.png"),TEXT("Dian.png"),TEXT("Enzo.png"),TEXT("Faye.png"),TEXT("Goro.png"),TEXT("Hali.png"),TEXT("Ivar.png"),TEXT("Lumi.png"),TEXT("Pax.png"),TEXT("Yara.png")};
        static_assert(UE_ARRAY_COUNT(Files)==Count);
        const int Slot=H%4;
        auto& Pic=Faces[Slot];
        if(Owner[Slot]!=H){Pic.Reset();Owner[Slot]=H;}
        if(!Pic.IsValid())Pic.Reset(FImageUtils::ImportFileAsTexture2D(FPaths::ProjectContentDir()/TEXT("Portraits")/Files[H]));
        return Pic.Get();
    }
    FString TrainingEffect(const FCast& S,int Node)
    {
        if(S.Hero==Orris && S.Mode==1 && Node==5)return TEXT("+10% base Solo damage");
        if(S.Hero==Cairn && S.Mode==2 && Node==5)return TEXT("+0.15s stun on ordinary enemies");
        if(S.Hero==Vale && S.Mode==2 && Node==5)return TEXT("+5 mana on crossing");
        if(S.Hero==Lyra && S.Mode==1 && Node==3)return TEXT("+1 strike on the same foe");
        if(S.Hero==Lyra && S.Mode==2 && Node==5)return TEXT("+0.3s stun per target");
        if(S.Hero==Beryl && S.Mode==1 && Node==2)return TEXT("+0.75% max HP as shield per bolt");
        if(S.Hero==Tern && S.Mode==1)
        {
            if(Node==4)return TEXT("+5% magazine refilled on landing");
            if(Node==5)return TEXT("+2 mana on landing");
        }
        if(S.Hero==Briar)
        {
            if(S.Mode==1 && Node==3)return TEXT("+2% max HP shield per pulse");
            if(S.Mode==1 && Node==5)return TEXT("+0.5% max HP shield per pulse");
            if(S.Mode==2 && Node==3)return TEXT("+0.05s stun per pulse");
        }
        if(S.Hero==1 && Node==2)
        {
            if(S.Mode==1)return TEXT("+2% max HP barrier on cast");
            if(S.Mode==2)return TEXT("+0.5% max HP restored per second");
        }
        return Effect(S.Hero,Node);
    }
    FString Training(const FCast& S,int Focus,bool Advanced)
    {
        if(!Valid(S.Hero)||!NodeValid(Focus))return {};
        if(Advanced){
            const auto& Info=Detail(S.Hero,Focus);
            return FString(Info.Name)+TEXT(" (")+Info.Text+TEXT(")");
        }
        return FString(Talent(S.Hero,Focus))+TEXT(" (")+TrainingEffect(S,Focus)+TEXT(")");
    }
}

void FCrewPanel::Input(AField& F,APlayerController& PC,bool Accept)
{
    UFluxSave* P=F.P.Get();
    if(!P || !Crew::Valid(P->Hero))return;
    namespace Card=OperatorCards;
    auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
    auto Hit=[&](Card::FZone Z){return F.Pointer.Hit(Z.X,Z.Y,Z.W,Z.H);};
    if(Card::Watch(F,PC,Screening,P->Hero,false,F.HeroNode,Advanced)){Flick={};Across={};return;}
    if(Hit(Card::Close)){F.HeroPage=false;F.Quick.Fence(F,PC);return;}
    if(Hit(Card::Armor)){F.Ward.Open(F);return;}
    if(Hit(Card::Loadouts)){F.Builds.Open(F);return;}
    if(Hit(Card::Paths)){F.Paths.Open(F);return;}
    const int Step=int(Press(EKeys::Gamepad_FaceButton_Top,EKeys::C)||Hit(Card::After))-
        int(Press(EKeys::Gamepad_LeftShoulder,EKeys::V)||Hit(Card::Before));
    const float Before=Crew::Cooldown(P);
    if(Step)
    {
        if(P->Hero==Crew::Tern)
        {
            F.GetCharacterMovement()->AirControl=.55f;
            F.GetCharacterMovement()->GravityScale=F.Anomaly==1?.6f:1.f;
        }
        F.Paths.Cancel();
        F.Mobility.Reset(F);
        P->Hero=(P->Hero+Crew::Count+Step)%Crew::Count;
        F.Inlay.Bind(F);
        F.PowerTime=F.LastCast=0;
        F.ActiveCrew=Crew::FCast{};
        F.HeroCD=Crew::Retimed(F.HeroCD,Before,Crew::Cooldown(P));
        F.BadgeSwap();F.Store();FluxSound(F.GetWorld(),FluxAcoustic::Navigation);
        return;
    }
    if(Hit(Card::Talents)||Hit(Card::Advanced)){Advanced=Hit(Card::Advanced);return;}
    if(Press(EKeys::Gamepad_RightShoulder,EKeys::K)||Hit(Card::TurnPage)){Advanced=!Advanced;return;}
    const auto Move=F.PadFeel.MoveRaw;
    const bool Block=F.PadFeel.BlockMove||F.Rejoin.BlockPad;
    const bool Vertical=FMath::Abs(Move.Y)>=FMath::Abs(Move.X);
    const int X=Across.Move(Vertical?0.f:float(-Move.X),F.Clock,Block);
    const int Y=Flick.Move(Vertical?float(Move.Y):0.f,F.Clock,Block);
    const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right)||X>0)-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left)||X<0);
    const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down)||Y>0)-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up)||Y<0);
    F.HeroNode=((F.HeroNode/2+DY+3)%3)*2+((F.HeroNode+DX+2)%2);
    if(DX||DY){FluxSound(F.GetWorld(),FluxAcoustic::Navigation);return;}
    for(int I=0;I<Crew::Nodes;++I)if(Hit(Card::Node(I))){
        if(I!=F.HeroNode){F.HeroNode=I;FluxSound(F.GetWorld(),FluxAcoustic::Navigation);return;}
        Accept=true;break;
    }
    bool Changed=false;
    if(Press(EKeys::Gamepad_FaceButton_Left,EKeys::R)||Hit(Card::Undo))
    {
        if(Advanced)Changed=Crew::ClearChoice(P,F.HeroNode/2);
        else if(Crew::Points(P)<Crew::Budget(P->Shards)){Crew::Reset(P);Changed=true;}
    }
    else if(Accept||Hit(Card::Apply))Changed=Advanced?Crew::Select(P,F.HeroNode):Crew::Learn(P,F.HeroNode);
    if(Changed)
    {
        if(Before!=Crew::Cooldown(P))F.HeroCD=Crew::Retimed(F.HeroCD,Before,Crew::Cooldown(P));
        F.Store();FluxSound(F.GetWorld(),17);
    }
}

void FCrewPanel::Draw(AFluxHUD* HUD,AField& F,UCanvas* Canvas) const
{
    namespace Card=OperatorCards;
    if(F.Builds.Active){F.Builds.Draw(HUD,F,Canvas);return;}
    if(F.Ward.Active){F.Ward.Draw(HUD,F,Canvas);return;}
    const auto* P=F.P.Get();
    if(!P || !HUD || !Canvas || !Crew::Valid(P->Hero))return;
    const int H=P->Hero,Selected=Crew::Bound(F.HeroNode,0,5);
    const auto S=Crew::Build(P);
    const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
    const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
    const FLinearColor BG(.004f,.01f,.018f,.98f),Ink(.005f,.014f,.024f),Panel(.018f,.034f,.052f),
        Grid(.055f,.105f,.14f),White(.94f,.98f,1),Grey(.49f,.64f,.73f),Gold(1,.62f,.16f);
    const FLinearColor Accent=Crew::Color(H);
    auto Box=[&](float X,float Y,float W,float Height,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,Height*U);};
    auto Label=[&](const FString& Str,float X,float Y,float Size,FLinearColor C,bool Center=false){
        FluxText(Canvas,Str,X0+X*U,Y0+Y*U,Size*U,C,Center);
    };
    const auto Hot=[&](Card::FZone Zone){return Zone.Has(F.Pointer.X,F.Pointer.Y);};
    auto Button=[&](Card::FZone Zone,const FString& Word,FLinearColor Hue,bool Picked=false,float Size=17,bool Enabled=true){
        const bool Over=Enabled&&Hot(Zone);
        if(!Enabled)Hue=Grey;
        Box(Zone.X,Zone.Y,Zone.W,Zone.H,Picked||Over?Hue:Ink);
        if(!Picked&&!Over)Box(Zone.X,Zone.Y,3,Zone.H,Hue);
        Label(Word,Zone.Center(),Zone.Middle()-Size*.55f,Size,Picked||Over?Ink:Hue,true);
    };
    HUD->DrawRect(BG,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
    Box(48,33,1184,197,Panel);
    Box(48,33,1184,4,Accent);
    auto* Pic=Crew::Picture(H);
    if(F.Paths.Active){F.Paths.Draw(HUD,F,Canvas,Pic);return;}
    if(Pic)HUD->DrawTexture(Pic,X0+48*U,Y0+37*U,168*U,192*U,0,0,1,1);
    Card::Preview(*HUD,*Canvas,F,H,false);
    Label(FString::Printf(TEXT("CREW    /    %02d OF %02d"),H+1,Crew::Count),237,49,16,Accent);
    Label(F.Practice?TEXT("PRACTICE    /    UNSAVED"):F.HeroCD>0?FString::Printf(TEXT("Ready in %.1fs"),F.HeroCD):
        FString(TEXT("POWER READY")),418,49,16,Grey);
    Button(Card::Before,TEXT("LB / V   Previous"),White);
    Button(Card::After,TEXT("Y / C    Next"),White);
    Label(Crew::Name(H),235,73,41,White);
    Label(Card::Role(H),420,88,19,Grey);
    Label(FString::Printf(TEXT("DOWN / Z    %s    /    %.0fs"),Crew::Power(H),S.Cooldown),645,91,20,Accent);
    Label(Crew::Description(S),237,123,19,White);
    Label(S.Mode?FString(TEXT("STYLE    /    "))+Crew::Detail(H,3+S.Mode).Name:
        FString(TEXT("STYLE    /    STANDARD")),237,152,16,Grey);
    Label(FString::Printf(TEXT("Warden shards    %d"),P->Shards),647,152,16,Gold);
    Button(Card::Armor,F.Trek.Mode(F)?TEXT("L3 / O   Armor sets"):TEXT("L3 / O    Armor"),Gold,false,16);
    Button(Card::Loadouts,F.Trek.Mode(F)?TEXT("VIEW / BKSP   Loadouts + Spell Loom"):TEXT("VIEW / BACKSPACE   Loadouts"),Gold,false,16);
    Button(Card::Paths,FString(TEXT("RT / P   Paths   /   "))+(FOperatorPaths::Read(*P,H)?SlipPaths::ActionName(H,FOperatorPaths::Read(*P,H)):
        P->Level>=2?TEXT("Choose"):TEXT("LV 2")),Gold,false,16);
    Button(Card::Talents,TEXT("TALENTS"),Accent,!Advanced,18);
    Button(Card::Advanced,TEXT("ADVANCED"),Accent,Advanced,18);
    if(Advanced){
        int Equipped=0;
        for(int Row=0;Row<Crew::Rows;++Row)Equipped+=int(Crew::Choice(P,Row)>0);
        Label(FString::Printf(TEXT("Active choices   %d / %d"),Equipped,Crew::Rows),502,257,18,Gold);
        Label(TEXT("Pick one per row. Switching costs no talent points."),745,258,17,Grey);
    }else{
        Label(FString::Printf(TEXT("Talent points   %d / %d"),Crew::Points(P),Crew::Budget(P->Shards)),502,257,18,Gold);
        Label(TEXT("Earn a point per new warden, up to nine for each hero."),745,258,17,Grey);
    }

    for(int I=0;I<6;++I)
    {
        const int Row=I/2;
        const auto Rect=Card::Node(I);
        const float X=Rect.X,Y=Rect.Y;
        const bool Focus=Selected==I,Unlocked=Advanced?P->Shards>=Crew::Requires(Row):Crew::Open(P,I);
        const bool Chosen=Advanced && Crew::Choice(P,Row)==I%2+1;
        const auto& Info=Crew::Detail(H,I);
        FString State;
        if(Advanced)
        {
            State=Chosen?TEXT("ACTIVE"):Unlocked?TEXT("AVAILABLE"):FString::Printf(TEXT("%d SHARDS"),Crew::Requires(Row));
        }
        else State=Unlocked?FString::Printf(TEXT("%d / 2"),Crew::Rank(P,I)):FString(TEXT("LOCKED"));
        if(I>=2 && !Advanced)Box(X+22,Y-10,3,10,Unlocked?Accent:Grid);
        Box(X,Y,Rect.W,Rect.H,Focus?Accent:Hot(Rect)?Grid:Panel);
        if(Chosen)Box(X,Y,6,77,Gold);
        Label(Advanced?Info.Name:Crew::Talent(H,I),X+19,Y+8,23,Focus?Ink:Unlocked?White:Grey);
        Label(State,X+505,Y+12,15,Focus?Ink:Chosen?Gold:Unlocked?Accent:Grey,true);
        const FString Effect=Advanced?FString(Info.Text):Crew::TrainingEffect(S,I);
        Label(Effect,X+19,Y+42,17,Focus?Ink:Unlocked?White:Grey);
    }
    FString Hint;
    if(Advanced)
    {
        const int Need=Crew::Requires(Selected/2);
        if(Need>P->Shards)Hint=FString::Printf(TEXT("Earn %d more warden shard%s to unlock this pair. You keep the shards."),Need-P->Shards,Need-P->Shards==1?TEXT(""):TEXT("s"));
        else if(Selected<2)Hint=TEXT("Triggers once when your hero power starts. Mana can fuel either equipped spell.");
        else if(Selected<4)Hint=TEXT("Your movement at cast decides the effect. Brace never reduces an existing shield.");
        else Hint=TEXT("Choose a different style or clear this row to use the standard power.");
    }
    else if(!Crew::Open(P,Selected))Hint=FString(TEXT("Learn "))+Crew::Talent(H,Selected-2)+TEXT(" first.");
    else if(Crew::Rank(P,Selected)==2)Hint=TEXT("Fully trained. Reset talents to move points without changing advanced choices.");
    else if(!Crew::Points(P))Hint=Crew::Budget(P->Shards)<9?TEXT("Defeat another warden for a point, or reset this hero's talents."):
        TEXT("All nine points assigned. Reset this hero's talents to reallocate.");
    else Hint=TEXT("Each rank costs one point. Your other heroes keep their own builds.");
    if((!Advanced&&Crew::Open(P,Selected)&&Crew::Points(P)&&Crew::Rank(P,Selected)<2)||
       (Advanced&&Selected>=4&&P->Shards>=Crew::Requires(2))){
        if(H==Crew::Lyra)Hint=FString::Printf(TEXT("%.0f damage per hit. Stun %.2fs once per foe. Regain sight within %.1fs if a mark hides."),
          S.LoomDamage(P->Level),S.Stun,Crew::SightGrace);
        if(H==Crew::Echo)Hint=FString::Printf(TEXT("%.0f per replay. %.2fs stun. First hit adds %.0f%% shield. No history gives weaker shots."),
          S.TraceDamage(P->Level),S.Stun,S.Shield*100);
        if(H==Crew::Ferris)Hint=FString::Printf(TEXT("%.0f per foe. %.2fs stun. Chain through visible targets, then meet the saw on its return."),
          S.SawDamage(P->Level),S.Stun);
        if(H==Crew::Kora)Hint=FString::Printf(TEXT("Face incoming bolts. Catch within %.2fs for a perfect parry. %.0f to %.0f damage.%s"),
            S.Mark,S.SunDamage(P->Level,0,false),S.SunDamage(P->Level,S.Capacity,true),S.Mode==1?TEXT(" +25% vs foes below 35% HP."):TEXT(""));
        if(H==Crew::Vale)Hint=FString::Printf(TEXT("Place within %.1fm. Each pulse hits for %.0f. Brief stun on pulses 1, 4 and 7. %s"),
            S.Range*.01f,S.StoneDamage(P->Level),S.Mode==2?TEXT("Recover mana once."):TEXT("Shield stops at 25% HP."));
        if(H==Crew::Juno)Hint=FString::Printf(TEXT("%.0f per pass. Shoot before return for +%.0f%% per hit. Move to steer the return."),
            S.DiscDamage(P->Level),S.Mark*100);
        if(H==Crew::Suri)Hint=FString::Printf(TEXT("%.0f damage every %.2fs within %.0fm. Bright rays hit for %.0f%s"),S.RayDamage(P->Level,false),
          S.Interval,S.Range*.01f,S.RayDamage(P->Level,true),S.Mode==1?TEXT("."):TEXT(" and split to one more foe within 6m."));

        if(OperatorRules::Valid(H))Hint=FString::Printf(
            TEXT("%d pulses, %.0f base damage each. Up to %d per pulse. %.1f m range, %.2fs apart, %.1fs total."),
            S.Shots,OperatorRules::Damage(S,P->Level),S.Targets,S.Range*.01f,S.Interval,S.Duration);
        if(H==Crew::Kest)Hint=FString::Printf(TEXT("Start charged. %.0f damage to %d foes within %.1fm. Move %.0fm or cast a spell to recharge. Lasts %.1fs."),
          S.JetDamage(P->Level),S.Targets,S.Range*.01f,S.Dash*.01f,S.Duration);
        if(H==Crew::Rill)Hint=FString::Printf(TEXT("Lure up to %d shots. %.0f base damage. Each distraction adds 8%%. Down / Z recalls after 0.55s."),
            S.Capacity,S.FoxDamage(P->Level,0));
        if(H==Crew::Orris)Hint=FString::Printf(TEXT("%.0f damage per note plus a base hit. Crit within %.0fms. Body hits get %.0fms. Aim through the last chime."),
            S.PealDamage(P->Level,0),1000*S.Mark,(S.Mode==2?1000:500)*S.Mark);
        if(H==Crew::Cairn)Hint=S.Stun>0?
            FString::Printf(TEXT("%.0f damage after 0.68s. Stuns regular foes for %.2fs. Lead moving packs."),S.MortarDamage(P->Level),S.Stun):
            FString::Printf(TEXT("%.0f damage after 0.68s. +%.0f%% to %d gun hit%s within %.2fs of impact."),S.MortarDamage(P->Level),S.Control*100,S.Capacity,S.Capacity==1?TEXT(""):TEXT("s"),S.Mark);
        if(H==Crew::Beryl)Hint=S.Mode==1?
          FString::Printf(TEXT("Catch within %.2fm. Up to %.0f shield at full charge. A charged wave stuns for %.1fs."),
            S.Radius*.01f,S.BellShield(S.Capacity,P->MaxHP(),0),S.Stun):
          FString::Printf(TEXT("Catch within %.2fm. %.0f damage per bolt. A charged wave stuns for %.1fs."),
            S.Radius*.01f,S.BellDamage(P->Level,1),S.Stun);
    }
    if(Hot(Card::CrewClip))Hint=Card::Tip(H);
    if(F.Clock<F.Builds.ReceiptUntil)Hint=F.Builds.Receipt;
    if(F.SaveFail)Hint=TEXT("Save failed. Changes are active for this session.");
    Box(48,574,1184,46,Panel);
    Label(Hint,67,585,18,F.SaveFail?Gold:White);
    Label(TEXT("LS / D-PAD    Select"),49,650,17,Grey);
    Button(Card::TurnPage,TEXT("RB / K    Page"),Grey);
    const int Pick=Crew::Choice(P,Selected/2);
    const bool Locked=Advanced?P->Shards<Crew::Requires(Selected/2):!Crew::Open(P,Selected);
    const bool Maxed=Advanced?Pick==1+Selected%2:Crew::Rank(P,Selected)==2;
    const bool CanLearn=!Locked&&!Maxed&&(Advanced||Crew::Points(P)>0);
    const bool CanClear=Advanced?Pick!=0:Crew::Points(P)<Crew::Budget(P->Shards);
    const TCHAR* Apply=Locked?TEXT("Locked"):Maxed?(Advanced?TEXT("Already active"):TEXT("Fully trained")):
        !CanLearn?TEXT("No points left"):Advanced?TEXT("A / ENTER    Choose"):
        Crew::Rank(P,Selected)>0?TEXT("A / ENTER    Rank up"):TEXT("A / ENTER    Learn");
    Button(Card::Apply,Apply,Accent,false,17,CanLearn);
    Button(Card::Undo,Advanced?TEXT("X / R    Clear row"):TEXT("X / R    Reset talents"),Gold,false,17,CanClear);
    Button(Card::Close,TEXT("B / TAB    Armory"),White);
}
