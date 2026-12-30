// Included in FluxBook. Match the existing 1280 x 720 letterboxed spellbook.
static const FLinearColor BondColor[]={{.09f,.84f,.91f},{1,.53f,.12f},{.72f,.37f,1}};
static void CompanionArt(FPanel& D,int Id,float X,float Y,float Edge)
{
 static TStrongObjectPtr<UTexture2D> Icons[3];
 static bool Tried[3]={};
 if(!Tried[Id]){
  Tried[Id]=true;
  const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Moonwell%d.png"),Id);
  if(FPaths::FileExists(Path))Icons[Id].Reset(FImageUtils::ImportFileAsTexture2D(Path));
 }
 if(Icons[Id].IsValid())D.H->DrawTexture(Icons[Id].Get(),D.X0+X*D.U,D.Y0+Y*D.U,Edge*D.U,Edge*D.U,0,0,1,1);
 else D.Rune(3,X+Edge*.5f,Y+Edge*.5f,Edge*.32f,BondColor[Id]);
}

static void DrawBonds(AFluxHUD* HUD,AField* F,UCanvas* Canvas)
{
 FPanel D(HUD,Canvas);
 const auto& P=*F->P;
 const auto& Menu=F->Bonds;
 const auto R=P.Bond();
 const int K=FMath::Clamp(Menu.Row,0,2),G=FMath::Clamp(Menu.Gift,0,2),MK=P.SpellMK(3);
 const auto S=P.Spell(3);
 const auto Accent=BondColor[K];
 const FLinearColor Blue(.042f,.079f,.116f),Muted(.63f,.74f,.83f);
 const TCHAR* Roles[]={TEXT("Pursue and interrupt"),TEXT("Shield the caster"),TEXT("Rush distant prey")};
 const TCHAR* Source[]={TEXT("Cast Spirit Wolf to reach MK 3."),TEXT("Defeat Sentinel or Bastion."),TEXT("Defeat Wisp or Specter.")};
 const TCHAR* Trait[]={
  TEXT("Full damage on every bite."),
  TEXT("Deflect bolts within 3.3 m of you."),
  TEXT("Rush foes 5 to 17.1 m away.")};
 const TCHAR* Limit[]={
  TEXT("Pin or recover mana with a gift."),
  TEXT("3 blocks per pack, 3s apart."),
  TEXT("Rush adds 55% of base every 2.4s.")};
 const TCHAR* Gifts[][3]={
  {TEXT("Use your classic spell and talents."),TEXT("+0.18s stun on ordinary enemies."),TEXT("First bite per foe gives 3 mana, up to 12.")},
  {TEXT("Stay close and intercept enemy shots."),TEXT("4 blocks per pack, 2s apart."),TEXT("A block primes one bite for +75% of base.")},
  {TEXT("Start at range to build up speed."),TEXT("Rush new targets after just 1.6s."),TEXT("After rushing, +22% base on 2 bites vs that foe.")}};

 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 D.Box(52,37,5,60,Accent);
 D.Text(TEXT("SPELLBOOK     /     SUMMON"),73,34,16,Accent);
 D.Text(TEXT("Moonwell"),71,51,38,White);
 D.Text(FString::Printf(TEXT("SPIRIT WOLF     MK %02d"),MK),402,44,19,White);
 D.Text(P.SpellSlot(0)==3?TEXT("Left     LT + LB  /  1"):P.SpellSlot(1)==3?
  TEXT("Right     LT + RB  /  2"):TEXT("Bind Spirit Wolf in Spellbook"),402,73,16,Muted);
 D.Text(TEXT("NEXT CAST"),688,42,15,Muted);
 D.Text(FString::Printf(TEXT("%s    /    %s"),Menu.FormName(S.Form),Menu.GiftName(S.Form,S.Gift)),688,67,19,BondColor[S.Form]);
 FluxLesson::Draw(*HUD,*Canvas,*F,FluxLesson::EPage::Moonwell,3,Accent);
 D.Text(TEXT("01    FORM"),53,126,17,Muted);
 D.Text(TEXT("02    BITE PREVIEW"),401,126,17,Muted);
 D.Text(TEXT("03    GIFT    /    CHOOSE ONE"),758,126,17,Muted);
 for(int I=0;I<3;++I){
  const float Y=157.f+127.f*I;
  const auto Color=BondColor[I];
  const bool Here=I==K;
  D.Box(52,Y,326,118,Here?Color:Card);
  D.Box(56,Y+3,319,112,Here?Blue:Card);
  CompanionArt(D,I,61,Y+11,94);
  D.Text(Menu.FormName(I),162,Y+14,21,Here?Color:White);
  D.Text(Roles[I],162,Y+47,16,Muted);
  const TCHAR* State=I==S.Form?TEXT("EQUIPPED"):!R.Own(I)?TEXT("LOCKED"):TEXT("OWNED");
  D.Text(State,162,Y+81,15,I==S.Form?Color:White);
  if(I)D.Text(FString::Printf(TEXT("%s%d / 4"),R.Track==I?TEXT("PIN  "):TEXT(""),R.Marks(I)),265,Y+81,15,R.Track==I?Gold:Muted);
  D.Box(758,Y,469,118,I==G?Accent:Card);
  D.Box(762,Y+3,462,112,I==G?Blue:Card);
  D.Text(Menu.GiftName(K,I),782,Y+18,22,I==G?Accent:White);
  D.Text(!R.Can(K,I,MK)?TEXT("LOCKED"):R.Code==K*3+I?TEXT("EQUIPPED"):TEXT("AVAILABLE"),1150,Y+22,14,Muted,true);
  D.Text(Gifts[K][I],782,Y+62,17,White);
 }
 D.Box(400,157,335,372,Card);
 D.Box(400,157,335,3,Accent);
 CompanionArt(D,K,456,159,223);
 const float Power=S.Damage;
 D.Text(FString::Printf(TEXT("%.1f bite    /    %.1f base"),Power*MoonBond::Bite(K),Power),567,374,20,Accent,true);
 D.Text(FString::Printf(TEXT("%d in pack    /    %.2fs interval"),S.Count,S.Interval),567,402,16,White,true);
 D.Text(Trait[K],567,441,17,White,true);
 D.Text(K==1&&G==1?TEXT("4 blocks per pack, 2s apart."):Limit[K],567,467,17,Muted,true);
 D.Text(K==1&&G==2?FString::Printf(TEXT("Primed bite    %.1f"),Power*(.72f+.75f)):
  K==2?FString::Printf(TEXT("Rush    %.1f"),Power*(.88f+.55f)):
  FString::Printf(TEXT("%.1fs duration    /    %.1f mana"),S.Duration,S.Cost),567,496,16,Accent,true);

 D.Box(52,546,1175,80,Card);
 D.Text(Source[K],72,556,18,Accent);
 const auto Why=Menu.Lock(P,K,G);
 const bool Range=F->Proof.Active;
 const bool Practice=F->Practice&&!Range;
 const bool Pin=R.Missing(K);
 const TCHAR* Goal=!K?TEXT("Gifts at MK 3"):TEXT("2 marks for form    /    4 + MK 3 for gifts");
 D.Text(Goal,402,556,16,White);
 D.Text(K&&R.Claimed(K)==P.Wave?TEXT("Found here"):K?TEXT("One per form per sector"):TEXT("Free changes"),758,556,16,Muted);
 D.Text(S.Focused?TEXT("Pack Bell active"):TEXT("Shared talents"),1117,556,15,Gold,true);
 const int Bonus=P.EliteRewardWave==P.Wave?0:R.Next(P.Wave);
 const FString Help=Bonus?FString::Printf(TEXT("First boss favors %s. Track a form to steer the bonus."),Menu.FormName(Bonus)):
   R.Missing(1)||R.Missing(2)?FString(TEXT("Track your choice for the next sector. Retrying keeps finds.")):
   FString(TEXT("Both tracks complete. Gifts change behavior on the next cast."));
 const FString Info=F->SaveFail?FString(TEXT("Save failed. Your choice is active for this session.")):
  Practice?FString(TEXT("Practice preview. Return to the campaign to equip or earn.")):
  !Menu.Notice.IsEmpty()?Menu.Notice:Range?FString(TEXT("Range choices last until exit. Finds are disabled.")):
  !Why.IsEmpty()?Why+TEXT("  ")+Help:Help;
 D.Text(Info,72,588,17,Gold);
 D.Text(TEXT("UP / DOWN    Form"),53,655,16,White);
 D.Text(TEXT("LEFT / RIGHT    Gift"),258,655,16,White);
 D.Text(R.Own(K)?TEXT("A / ENTER    Select"):TEXT("A / ENTER    Track"),489,655,16,!Practice&&(R.Own(K)?Why.IsEmpty():!Range)?Accent:Grey);
 D.Text(R.Track==K&&K?TEXT("X / R    Untrack"):TEXT("X / R    Track"),736,655,16,Pin&&!Practice&&!Range?White:Grey);
 D.Text(TEXT("B / TAB    Spellbook"),1014,655,16,White);
 for(int I=0;I<3;++I){
  D.Highlight(F->Pointer,SpellDesk::Form(I));
  D.Highlight(F->Pointer,SpellDesk::Gift(I));
 }
 for(auto Area:{SpellDesk::Select,SpellDesk::Remove,SpellDesk::Back})D.Highlight(F->Pointer,Area);
}
