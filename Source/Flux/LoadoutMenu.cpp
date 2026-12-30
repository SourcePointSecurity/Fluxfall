#include "Loadout.h"
#include "Field.h"
#include "Hero.h"
#include "Campaign.h"
#include "AudioFX.h"
#include "Type.h"
#include "Engine/Canvas.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectGlobals.h"

void FLoadoutMenu::Reset(AField& F)
{
 *this=FLoadoutMenu{};
 F.Loom.Board.Active=false;
 F.LoadoutPreview=nullptr;
}

void FLoadoutMenu::Open(AField& F)
{
 if(!F.P||!F.Menu||!F.HeroPage)return;
 FLoadoutRules::Repair(*F.P);
 Guided=BossPlan=Repath=Armed=PairMode=false;PairOwner.Reset();Binding.Begin();
 Active=true;ReceiptUntil=0;Row=FMath::Clamp(Row,0,int32(FLoadoutRules::Slots)-1);Refresh(F);
 F.Vector.PinReady=false;F.Vector.PageHeld=0;F.PadFeel.Sprinting=false;
}

void FLoadoutMenu::Refresh(AField& F)
{
 Page=0;Confirm=false;Notice.Reset();Changes.Reset();
 const auto& B=F.P->Presets[Row];
 Tag=B.Label;
 Compare(F,B);
}

void FLoadoutMenu::Compare(AField& F,const FFluxPreset& B)
{
 F.LoadoutPreview=FLoadoutRules::Preview(*F.P,B,Problem);
 const UFluxSave* D=F.LoadoutPreview.Get();
 if(!D)return;
 // Compare destination trees, including inactive heroes, weapons and schools.
 // This is what a recall would replace, even if another build is equipped.
 UFluxSave* Before=DuplicateObject<UFluxSave>(F.P.Get(),GetTransientPackage());
 if(!Before){Problem=TEXT("Unable to compare allocations.");F.LoadoutPreview=nullptr;return;}
 Before->Hero=B.Hero;Before->Spec=B.Spec;Before->Equipped=B.Gun;
 auto Diff=[&](const FString& Group,const FString& Choice,const FString& From,const FString& To){
  if(From!=To)Changes.Add(FChange{Group,Choice,From,To});
 };
 auto Number=[&](const FString& Group,const FString& Choice,int From,int To){
  if(From!=To)Diff(Group,Choice,FString::FromInt(From),FString::FromInt(To));
 };
 if(F.Trek.Mode(F)){
  const int OldFit=Filigree::Kit(*Before),NewFit=Filigree::Kit(*D);
  for(int I=0;I<Filigree::Slots;++I)Diff(TEXT("Atelier"),FInlay::SocketName(I),
   FInlay::Item(Filigree::At(OldFit,I)),FInlay::Item(Filigree::At(NewFit,I)));
  const int From=SpellLoom::Worn(*Before),To=SpellLoom::Worn(*D);
  for(int I=0;I<3;++I)Diff(TEXT("Spell Loom"),I==0?TEXT("Anchor"):I==1?TEXT("Shot"):TEXT("Effect"),
   FSpellLoom::Piece(I,SpellLoom::Piece(From,I)),FSpellLoom::Piece(I,SpellLoom::Piece(To,I)));
 }
 {
  auto Study=[](const UFluxSave& S,int Step)->FString{
   const int Page=FluxFieldcraft::PageOf(S.FieldStudy.Word(S.Bench.Loan));
   if(Page<0)return Step<0?TEXT("Off"):TEXT("-");
   if(Step<0)return ANSI_TO_TCHAR(FluxFieldcraft::Names[Page]);
   const int T=FluxFieldcraft::Tier(S.FieldStudy.Marks(Page,S.Bench.Loan));
   if(Step>=T)return TEXT("Locked");
   const int Node=Step*2+FluxFieldcraft::Pick(S.FieldStudy.Bits(Page,S.Bench.Loan),Step);
   return ANSI_TO_TCHAR(FluxFieldcraft::Choices[Page][Node].Title);
  };
  Diff(TEXT("Fieldcraft"),TEXT("Reload"),Study(*Before,-1),Study(*D,-1));
  for(int Step=0;Step<FluxFieldcraft::Depth;++Step)
   Diff(TEXT("Fieldcraft"),ANSI_TO_TCHAR(FluxFieldcraft::Row[Step]),Study(*Before,Step),Study(*D,Step));
 }
 const int OldLegacy=Before->LegacyCode(B.Gun),NewLegacy=D->LegacyCode(B.Gun);
 Diff(TEXT("Gun Legacy"),TEXT("Path"),ANSI_TO_TCHAR(GunLegacy::Name(OldLegacy)),ANSI_TO_TCHAR(GunLegacy::Name(NewLegacy)));
 Diff(TEXT("Gun Legacy"),TEXT("Opener"),ANSI_TO_TCHAR(GunLegacy::Action(OldLegacy)),ANSI_TO_TCHAR(GunLegacy::Action(NewLegacy)));
 Diff(TEXT("Gun Legacy"),TEXT("Finish"),ANSI_TO_TCHAR(GunLegacy::Finish(OldLegacy)),ANSI_TO_TCHAR(GunLegacy::Finish(NewLegacy)));
 if(F.Trek.Mode(F))Diff(TEXT("Expedition"),TEXT("Dash wake"),FWake::Name(Wakecraft::Worn(*Before)),FWake::Name(Wakecraft::Worn(*D)));
 for(int I=0;I<6;++I)Number(Crew::Name(B.Hero),Crew::Talent(B.Hero,I),Crew::Rank(Before,I),Crew::Rank(D,I));
 auto Side=[](int I){return I==1?TEXT("Left"):I==2?TEXT("Right"):TEXT("Standard");};
 for(int I=0;I<3;++I)
  Diff(Crew::Name(B.Hero),FString::Printf(TEXT("Advanced row %d"),I+1),Side(Crew::Choice(Before,I)),Side(Crew::Choice(D,I)));
 for(int V=0;V<SlipPaths::Rows;++V){
  const int H=B.Hero,I=SlipPaths::StageRow(V);
  Diff(Crew::Name(H),I==0?TEXT("Opening"):I==1?TEXT("Style"):I==2?TEXT("Finish"):TEXT("Action"),
   FOperatorPaths::Choice(H,FOperatorPaths::Read(*Before,H),I),
   FOperatorPaths::Choice(H,FOperatorPaths::Read(*D,H),I));
 }
 for(int I=0;I<60;++I){
  const TCHAR* Group=I<15?D->SpecName():I<30?TEXT("Ascension"):I<45?TEXT("Doctrine"):TEXT("Weapon art");
  Number(Group,D->Node(I).Name,Before->Rank(I),D->Rank(I));
 }
 for(int I=0;I<4;I++)Diff(TEXT("Lens"),FString::Printf(TEXT("Technique row %d"),I+1),
  FTechnique::Choice(B.Spec,I,Lens::Pick(Before->LensCode(B.Spec),I)),
  FTechnique::Choice(B.Spec,I,Lens::Pick(D->LensCode(B.Spec),I)));
 Diff(TEXT("Moonwell"),TEXT("Companion"),FCompanionMenu::FormName(Before->WolfForm()),FCompanionMenu::FormName(D->WolfForm()));
 Diff(TEXT("Moonwell"),TEXT("Gift"),FCompanionMenu::GiftName(Before->WolfForm(),Before->WolfGift()),FCompanionMenu::GiftName(D->WolfForm(),D->WolfGift()));
 Diff(TEXT("Cultivar"),TEXT("Relic graft"),FFluxRelics::Name(Before->Scion),FFluxRelics::Name(D->Scion));
 Diff(TEXT("Workshop"),TEXT("Secondary trait"),Before->AffixText(B.Gun,true),D->AffixText(B.Gun,true));
 for(int Socket=0;Socket<2;++Socket)
  Diff(TEXT("Prismforge"),Socket?TEXT("Coupler"):TEXT("Rail"),Prism::Name(Before->PrismPart(B.Gun,Socket)),Prism::Name(D->PrismPart(B.Gun,Socket)));
 for(int K:{B.First,B.Second}){
  Diff(D->SpellName(K),TEXT("Verse"),ANSI_TO_TCHAR(FluxVerses::Option(K,Before->VerseChoice(K))),
   ANSI_TO_TCHAR(FluxVerses::Option(K,D->VerseChoice(K))));
  Diff(D->SpellName(K),TEXT("Catalyst"),D->CatalystName(Before->Catalyst(K)),D->CatalystName(D->Catalyst(K)));
  for(int I=0;I<9;++I)Number(D->SpellName(K),D->SpellNode(K,I).Name,Before->SpellRank(K,I),D->SpellRank(K,I));
  for(int I=0;I<SpellEvo::Nodes;++I)
   Number(D->SpellName(K),ANSI_TO_TCHAR(SpellEvo::Choice(K,I).Name),
    SpellEvo::Pick(Before->EvolutionCode(K),I),SpellEvo::Pick(D->EvolutionCode(K),I));
 }
}

void FLoadoutMenu::Input(AField& F,APlayerController& PC,bool Accept)
{
 if(!Active||!F.P||!F.P->Presets.IsValidIndex(Row)){Reset(F);return;}
 auto Press=[&](FKey Pad,FKey Key){return PC.WasInputKeyJustPressed(Pad)||PC.WasInputKeyJustPressed(Key);};
 const bool Back=Press(EKeys::Gamepad_FaceButton_Right,EKeys::Escape)||Press(EKeys::Gamepad_Special_Left,EKeys::BackSpace)||
  Press(EKeys::Gamepad_Special_Right,EKeys::Tab);
 if(Guided){GuideInput(F,PC,Accept);return;}
 if(F.Loom.Board.Active){F.Loom.Input(F,PC,Accept);return;}
 if(!Confirm&&!Back&&F.Trek.Mode(F)&&Press(EKeys::Gamepad_RightThumbstick,EKeys::G)){
  F.Loom.Board.Open(SpellLoom::Worn(*F.P));F.Loom.Note.Reset();return;
 }
 if(!Confirm&&!Back&&F.Trek.Mode(F)&&Press(EKeys::Gamepad_LeftThumbstick,EKeys::T)){
  Guided=true;BossPlan=F.HasBoss;Repath=false;Binding.Begin();Guide(F);
  FluxSound(F.GetWorld(),13);return;
 }
 if(Back){
  if(Confirm){Confirm=false;Notice.Reset();return;}
  Active=false;F.LoadoutPreview=nullptr;Changes.Reset();return;
 }
 auto& Slot=F.P->Presets[Row];
 const int DY=int(Press(EKeys::Gamepad_DPad_Down,EKeys::Down))-int(Press(EKeys::Gamepad_DPad_Up,EKeys::Up));
 const int DX=int(Press(EKeys::Gamepad_DPad_Right,EKeys::Right))-int(Press(EKeys::Gamepad_DPad_Left,EKeys::Left));
 const int Step=int(Press(EKeys::Gamepad_RightShoulder,EKeys::E))-int(Press(EKeys::Gamepad_LeftShoulder,EKeys::Q));
 if(DY||DX||Step){
  Confirm=false;Notice.Reset();
  if(DY){Row=(Row+FLoadoutRules::Slots+DY)%FLoadoutRules::Slots;Refresh(F);}
  else if(DX)Tag=(Tag+FLoadoutRules::Labels+DX)%FLoadoutRules::Labels;
  else Page=(Page+Pages()+Step)%Pages();
  return;
 }
 const bool Save=Press(EKeys::Gamepad_FaceButton_Left,EKeys::R);
 const bool Rename=Press(EKeys::Gamepad_FaceButton_Top,EKeys::C);
 const bool OK=Accept||PC.WasInputKeyJustPressed(EKeys::Enter);
 if(Confirm&&(!OK||Save||Rename))return;
 if(!Confirm&&Save&&Slot.Version!=0){Confirm=true;Notice.Reset();return;}
 if(Save||Confirm){
  const auto Build=FLoadoutRules::Capture(*F.P,Tag);
  Confirm=false;
  if(!FLoadoutRules::Preview(*F.P,Build,Notice))return;
  Slot=Build;
  if(!F.Practice)F.Store();
  Refresh(F);Notice=F.Practice?TEXT("Saved in this practice profile only."):TEXT("Saved. Future weapon upgrades carry into this build.");
  FluxSound(F.GetWorld(),33);return;
 }
 if(Rename){
  if(!FLoadoutRules::Valid(Slot)){Notice=TEXT("Save a build first. Left and right choose its label.");return;}
  if(Slot.Label==Tag){Notice=TEXT("Choose a new label with left or right first.");return;}
  Slot.Label=Tag;
  if(!F.Practice)F.Store();
  Notice=TEXT("Label changed. All build choices are unchanged.");FluxSound(F.GetWorld(),13);return;
 }
 if(!OK)return;
 if(!FLoadoutRules::Apply(F,Slot,Notice))return;
 Active=false;F.LoadoutPreview=nullptr;Changes.Reset();
 Receipt=FString(TEXT("Equipped   /   "))+FLoadoutRules::Name(Slot.Label)+TEXT("     +     ")+F.P->Gun().Name;
 ReceiptUntil=F.Clock+2.4f;F.Message(Receipt,33);
}

void FLoadoutMenu::Draw(AFluxHUD* HUD,const AField& F,UCanvas* Canvas)const
{
 const UFluxSave* P=F.P.Get();
 if(!P||!P->Presets.IsValidIndex(Row)||!HUD||!Canvas)return;
 if(Guided){GuideDraw(*HUD,F,*Canvas);return;}
 if(F.Loom.Board.Active){F.Loom.Draw(*HUD,F,*Canvas);return;}
 const auto& Slot=P->Presets[Row];
 const auto* Draft=F.LoadoutPreview.Get();
 const float U=FMath::Min(Canvas->SizeX/1280.f,Canvas->SizeY/720.f);
 const float X0=(Canvas->SizeX-1280*U)*.5f,Y0=(Canvas->SizeY-720*U)*.5f;
 const FLinearColor BG(.003f,.009f,.019f,.99f),Card(.012f,.029f,.051f),Tile(.02f,.053f,.086f),Line(.08f,.16f,.22f);
 const FLinearColor White(.94f,.99f,1),Muted(.50,.68f,.78f),Gold(1,.62f,.2f),Mint(.15f,.91f,.78f),Dark(.005f,.016f,.032f);
 auto Box=[&](float X,float Y,float W,float H,FLinearColor C){HUD->DrawRect(C,X0+X*U,Y0+Y*U,W*U,H*U);};
 auto Text=[&](const FString& S,float X,float Y,float Size,FLinearColor C,bool Center=false){
  FluxText(Canvas,S,X0+X*U,Y0+Y*U,Size*U,C,Center);
 };
 auto Fit=[&](const FString& S,float X,float Y,float W,FLinearColor C){
  const float Size=FMath::Clamp(W/(.54f*FMath::Max(S.Len(),1)),15.f,20.f);
  Text(S,X,Y+(20-Size)*.5f,Size,C);
 };
 HUD->DrawRect(BG,0,0,float(Canvas->SizeX),float(Canvas->SizeY));
 Box(42,29,47,4,Mint);
 Text(TEXT("Loadouts"),40,40,41,White);
 Text(F.Practice?TEXT("PRACTICE   /   TEMPORARY"):F.Trek.Mode(F)?TEXT("CREW   /   EXPEDITION"):TEXT("CREW   /   CAMPAIGN"),252,55,17,F.Practice?Gold:Mint);
 if(F.Trek.Mode(F)){
  Text(TEXT("L3 / T   Gun + crew guide"),471,53,17,Gold);
  Text(TEXT("R3 / G   Spell Loom"),721,53,17,Mint);
  Text(TEXT("Up / Down  Slot    Left / Right  Label"),925,53,16,Muted);
 }else Text(TEXT("UP / DOWN    Slot        LEFT / RIGHT    Label"),789,53,19,Muted);
 for(int32 I=0;I<FLoadoutRules::Slots;++I){
  const float Y=106+110*I;
  const auto& Item=P->Presets[I];
  const bool Valid=FLoadoutRules::Valid(Item),Focus=Row==I,Pending=Focus&&Tag!=Item.Label;
  const FLinearColor Accent=Valid?Crew::Color(Item.Hero):Muted;
  Box(42,Y,311,101,Focus?Mint:Card);
  Box(42,Y,5,101,Focus?White:Accent);
  Text(FString::Printf(TEXT("%02d"),I+1),57,Y+12,20,Focus?Dark:Muted);
  Text(FLoadoutRules::Name(Focus?Tag:Item.Label),99,Y+9,24,Focus?Dark:White);
  if(Pending)Text(TEXT("*"),320,Y+12,20,Dark);
  if(Valid){
   Text(Crew::Name(Item.Hero),59,Y+42,18,Focus?Dark:Accent);
   Fit(UFluxSave::Gun(Item.Gun).Name,59,Y+66,274,Focus?Dark:White);
  }else Text(Item.Version?TEXT("Needs replacement"):TEXT("Empty slot"),59,Y+56,19,Focus?Dark:Muted);
 }
 Box(374,106,863,431,Card);
 const int PagesNow=Pages();
 const bool Details=Page>0&&Page<PagesNow;
 Text(Details?TEXT("BUILD CHANGES"):TEXT("OVERVIEW"),393,120,18,Mint);
 Text(Details?TEXT("BEFORE"):TEXT("EQUIPPED"),Details?857:589,120,17,Muted);
 Text(Details?TEXT("AFTER"):Draft?TEXT("SAVED BUILD"):TEXT("SAVE CURRENT"),Details?1044:914,120,17,Gold);
 Text(FString::Printf(TEXT("%d / %d"),Page+1,PagesNow),1180,120,17,Muted,true);
 if(!Details){
  auto Info=[](const UFluxSave& S,int I)->FString{
   switch(I){
    case 0:return FString::Printf(TEXT("%s   /   %s"),Crew::Name(S.Hero),*S.CallingName());
    case 1:return FString::Printf(TEXT("%s   /   %.0fs"),Crew::Power(S.Hero),Crew::Cooldown(&S));
    case 2:return FString::Printf(TEXT("%s   MK %d"),S.Gun().Name,S.GunLevel(S.Equipped));
    case 3:return S.AffixText(S.Equipped,true);
    case 4:return FString::Printf(TEXT("%.0f DPS   /   %.0f HP"),S.DPSFor(S.Equipped),S.MaxHP());
    case 5:case 6:{
     const int K=S.SpellSlot(I-5);
     return FString::Printf(TEXT("%s   /   %s"),*FluxVerses::Label(S,K),S.CatalystName(S.Catalyst(K)));
    }
    case 7:{const auto* R=ArcPair::Rule(S.SpellSlot(0),S.SpellSlot(1));return R?FString::Printf(TEXT("%s   %s"),R->Name,R->Effect):FString(TEXT("None"));}
    case 8:return S.RitualSlot>=0?S.RitualName(S.RitualSlot):TEXT("None");
    case 10:return FFluxArmor::Summary(S);
    case 11:return FInlay::Summary(Filigree::Kit(S));
    default:return FFluxRelics::Summary(S);
   }
  };
  static const TCHAR* Names[]={TEXT("Operator"),TEXT("Power"),TEXT("Weapon"),TEXT("Second trait"),TEXT("Sustain / HP"),TEXT("Left spell"),TEXT("Right spell"),TEXT("Spell pair"),TEXT("Focus"),TEXT("Boss relic"),TEXT("Armor")};
  const bool Expedition=F.Trek.Mode(F);
  for(int I=0;I<(Expedition?12:11);++I){
   const float Y=151+(Expedition?32:35)*I;
   const FString From=Info(*P,I),To=Draft?(I==11&&P->Presets[Row].InlayCode==INDEX_NONE?
    FString(TEXT("Keep operator's current fit")):Info(*Draft,I)):FString(TEXT("-"));
   if(!(I%2))Box(382,Y-2,847,Expedition?30:33,Tile);
   if(Draft&&From!=To)Box(898,Y+2,3,27,Mint);
   Text(I==11?TEXT("Atelier"):Names[I],393,Y+4,18,Muted);Fit(From,589,Y+4,294,White);
   Fit(To,914,Y+4,306,Draft&&From!=To?Mint:Muted);
  }
 }else{
  for(int I=0;I<9;++I){
   const int Index=(Page-1)*9+I;
   if(!Changes.IsValidIndex(Index))break;
   const auto& D=Changes[Index];const float Y=156+41*I;
   if(!(I%2))Box(382,Y-3,847,38,Tile);
   Fit(D.Group,393,Y+4,152,Muted);Fit(D.Choice,555,Y+4,286,White);
   Fit(D.Before,857,Y+4,178,Muted);Fit(D.After,1044,Y+4,179,Mint);
  }
 }
 const FString Block=FLoadoutRules::Blocked(F);
 FString Status=Notice;
 if(Status.IsEmpty()){
  if(!Problem.IsEmpty())Status=Problem;
  else if(!Block.IsEmpty())Status=Block;
  else if(Tag!=Slot.Label)Status=TEXT("Label preview. Press Y / C to rename without replacing this build.");
  else if(FLoadoutRules::Same(Slot,FLoadoutRules::Capture(*P,0)))Status=TEXT("Equipped. Ammo, cooldowns, weapon upgrades and pins stay live.");
  else if(Changes.Num())Status=FString::Printf(TEXT("%d allocation changes. LB / RB or Q / E to review before applying."),Changes.Num());
  else Status=TEXT("No rank changes. Ammo, cooldowns, weapon upgrades and pins stay live.");
 }
 if(F.SaveFail&&!F.Practice)Status=TEXT("Save failed. Changes are active for this session.");
 if(Confirm)Status=FString::Printf(TEXT("Replace %02d  %s with %s  /  %s?    A / Enter  Replace     B / Esc  Cancel"),Row+1,FLoadoutRules::Name(Slot.Label),Crew::Name(P->Hero),P->Gun().Name);
 Box(42,558,1195,55,Confirm?Gold:Tile);Box(42,558,5,55,Confirm?White:Gold);
 Fit(Status,61,575,1152,Confirm?Dark:White);
 Box(42,632,1195,1,Line);
 if(Confirm)Text(TEXT("Replacing this slot changes its saved choices only. Your equipment and progression stay yours."),60,650,19,Muted);
 else{
  Text(TEXT("A / Enter   Apply"),46,651,18,Draft&&Block.IsEmpty()?Mint:Muted);
  Text(TEXT("X / R   Save"),268,651,18,Gold);
  Text(TEXT("Y / C   Rename"),463,651,18,White);
  Text(TEXT("LB / RB   Q / E    Review"),683,651,18,PagesNow>1?White:Muted);
  Text(F.Trek.Routes.Hub.Dressing?TEXT("B / Esc   Departures"):TEXT("B / Esc   Crew"),F.Trek.Routes.Hub.Dressing?1044:1061,651,18,White);
 }
}
