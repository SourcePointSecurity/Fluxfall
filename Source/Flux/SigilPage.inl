// Included by SpellUI.cpp inside FluxBook. The Foci shelf owns this subpage.
static const FLinearColor InkColor[]={{.62f,.34f,1},{1,.46f,.08f},{.09f,.94f,.52f},{1,.26f,.18f}};
static void SigilPortrait(FPanel& D,int I,float X,float Y,float W)
{
 static TStrongObjectPtr<UTexture2D> Art[4];
 static bool Read[4]={};
 if(!Read[I]){
  Read[I]=true;
  const FString Path=FPaths::ProjectContentDir()/TEXT("Portraits")/FString::Printf(TEXT("Vanguard%d.png"),I+1);
  if(FPaths::FileExists(Path))Art[I].Reset(FImageUtils::ImportFileAsTexture2D(Path));
 }
 if(Art[I].IsValid())D.H->DrawTexture(Art[I].Get(),D.X0+X*D.U,D.Y0+Y*D.U,W*D.U,W*D.U,0,0,1,1);
 else D.Rune(I,X+W*.5f,Y+W*.5f,W*.32f,InkColor[I]);
}

static void DrawSigils(AFluxHUD* HUD,AField* F,UCanvas* Canvas)
{
 FPanel D(HUD,Canvas);
 const auto& P=*F->P;
 const auto& Menu=F->Insignia;
 const auto Shelf=P.SigilShelf();
 const int I=FMath::Clamp(Menu.Row,0,3),Kind=I+1,Id=VanguardInk::Catalyst(Kind);
 const int K=FMath::Clamp(Menu.School,0,UFluxSave::SchoolCount-1),Equipped=P.Catalyst(K);
 const bool Own=Shelf.Has(Kind),Etched=Shelf.Fine(Kind),Wearing=Equipped==Id;
 const bool Disabled=F->Practice&&!F->Proof.Active;
 const auto Accent=InkColor[I];
 const FLinearColor Raised(.039f,.079f,.11f),Soft(.67f,.78f,.83f);
 const TCHAR* Tag[]={TEXT("Chain stun"),TEXT("Field reload"),TEXT("Life and shield"),TEXT("Mana and evade")};
 const TCHAR* Counter[][2]={
  {TEXT("Jump the ankle-high fence"),TEXT("or evade across it.")},
  {TEXT("Jump over the moving front"),TEXT("or step out of its path.")},
  {TEXT("Interrupt the heal tether."),TEXT("No patient means two bolts.")},
  {TEXT("Sidestep the dive"),TEXT("or break line of sight.")}
 };
 const TCHAR* Effect[][3]={
  {TEXT("Land a critical shot near other foes."),TEXT("Stun up to two ordinary foes within"),TEXT("5.5 m for 0.65s. Walls stop the arc.")},
  {TEXT("Shoot a foe within 10 m while not"),TEXT("reloading. Refill 25% of the magazine,"),TEXT("rounded down, at least one round.")},
  {TEXT("Shoot two foes or the same boss twice."),TEXT("Recover 6% max HP. Excess becomes"),TEXT("shield up to 15% of max HP.")},
  {TEXT("Hit from 16 m or fire a shot in the air"),TEXT("that connects. Gain up to 6 mana and"),TEXT("trim your evade cooldown by 1.5s.")}
 };
 HUD->DrawRect(Ink,0,0,Canvas->SizeX,Canvas->SizeY);
 D.Box(52,33,5,65,Accent);
 D.Text(TEXT("SPELLBOOK    /    ELITE DROPS"),73,31,16,Accent);
 D.Text(TEXT("Vanguard sigils"),71,52,34,White);
 FluxLesson::Draw(*HUD,*Canvas,*F,FluxLesson::EPage::Sigils,K,Accent);
 D.Text(TEXT("CATALYST SLOT    /    LEFT OR RIGHT TO CHANGE SCHOOL"),505,38,16,Soft);
 D.Text(P.SpellName(K),505,66,23,Tint[K]);
 const TCHAR* Side=P.SpellSlot(0)==K?TEXT("LEFT SLOT"):P.SpellSlot(1)==K?TEXT("RIGHT SLOT"):TEXT("UNBOUND");
 D.Text(Side,793,72,16,Soft);
 for(int J=0;J<UFluxSave::SchoolCount;++J){
  const float X=934.f+37.f*J;
  D.Box(X,47,35,44,J==K?Tint[J]:Card);
  D.Rune(J,X+17.5f,69,12,J==K?Ink:Tint[J]);
 }
 for(int J=0;J<4;++J){
  const int Item=J+1;
  const float Y=131.f+108.f*J;
  const FLinearColor C=InkColor[J];const bool Here=I==J;
  D.Box(52,Y,342,100,Here?C:Card);D.Box(55,Y+3,336,94,Here?Raised:Card);
  SigilPortrait(D,J,59,Y+7,85);
  D.Text(P.CatalystName(Item+4),152,Y+12,21,Here?C:White);
  D.Text(Tag[J],152,Y+41,16,Soft);
  D.Text(Shelf.Fine(Item)?TEXT("ETCHED"):Shelf.Has(Item)?TEXT("OWNED"):TEXT("LOCKED"),152,Y+69,14,C);
  if(Equipped==Item+4)D.Text(TEXT("EQUIPPED"),282,Y+69,14,White);
 }
 D.Box(411,131,320,424,Card);D.Box(411,131,320,3,Accent);
 D.Text(TEXT("DROP SOURCE"),571,151,16,Soft,true);
 SigilPortrait(D,I,463,175,216);
 D.Text(Menu.Role(Kind),571,389,26,Accent,true);
 D.Text(Counter[I][0],571,434,17,White,true);
 D.Text(Counter[I][1],571,458,17,White,true);
 D.Text(TEXT("Defeat once to keep this sigil."),571,507,16,Soft,true);

 D.Box(748,131,479,424,Card);
 D.Text(Etched?TEXT("ETCHED     /     6s WINDOW"):TEXT("BASE     /     4s WINDOW"),771,150,16,Accent);
 D.Text(P.CatalystName(Id),771,178,27,White);
 D.Text(TEXT("Land a primary spell hit, then use your gun."),771,224,17,Soft);
 for(int J=0;J<3;++J)D.Text(Effect[I][J],771,254.f+24.f*J,18,White);
 D.Box(771,349,430,1,Grey);
 D.Text(TEXT("YOUR BUILD"),771,364,15,Soft);
 D.Text(TEXT("NOW"),1060,364,15,Soft,true);
 D.Text(TEXT("SIGIL"),1168,364,15,Accent,true);
 const auto Current=P.Spell(K),Preview=P.PreviewSigil(K);
 auto Stat=[&](int Index,const TCHAR* What,float Now,float NewValue){
  const float Y=389.f+26.f*Index;
  D.Text(What,771,Y,17,Soft);
  D.Text(FString::Printf(TEXT("%.1f"),Now),1060,Y,16,White,true);
  D.Text(FString::Printf(TEXT("%.1f"),NewValue),1168,Y,16,Accent,true);
 };
 const float Scale=K==3?MoonBond::Bite(Current.Form):1.f;
 Stat(0,K==3?TEXT("Bite damage"):TEXT("Hit damage"),Current.Damage*Scale,Preview.Damage*Scale);
 Stat(1,TEXT("Cost in mana"),Current.Cost,Preview.Cost);
 Stat(2,TEXT("Cooldown in seconds"),Current.Cooldown,Preview.Cooldown);
 Stat(3,TEXT("Range in metres"),Current.Radius*.01f,Preview.Radius*.01f);
 D.Text(FString::Printf(TEXT("Current    /    %s%s"),P.CatalystName(Equipped),Equipped==4?TEXT("    +4% ward"):TEXT("")),771,511,16,Soft);
 const TCHAR* Hint=Etched?TEXT("One window per cast. A newer charged sigil replaces the previous one."):
   TEXT("Etch for 6s by landing a critical hit or stun during the tell, or defeat this elite in two sectors.");
 D.Text(Hint,54,578,17,Gold);
 const FString Note=F->SaveFail?FString(TEXT("Save failed. Your gear changes are active for this session.")):
  Disabled?FString(TEXT("Practice preview only. Return to your campaign to equip a sigil.")):
  !Menu.Status.IsEmpty()?Menu.Status:F->Proof.Active?FString(TEXT("Range changes are temporary. No drops here.")):
  FString(TEXT("One catalyst per school. Changing it keeps your gear and clears the active window."));
 D.Text(Note,54,605,16,Soft);
 D.Box(53,640,1174,1,Raised);
 D.Text(TEXT("UP / DOWN    Sigil"),53,659,16,White);
 D.Text(TEXT("LEFT / RIGHT    School"),263,659,16,White);
 D.Text(Wearing?TEXT("EQUIPPED"):TEXT("A / ENTER    Equip"),513,659,16,!Disabled&&Own&&!Wearing?Accent:Grey);
 D.Text(TEXT("X / R    Remove sigil"),743,659,16,!Disabled&&Equipped>=5?White:Grey);
 D.Text(TEXT("B / TAB    Foci"),1042,659,16,White);
 for(int J=0;J<UFluxSave::SchoolCount;++J)D.Highlight(F->Pointer,SpellDesk::Rune(J));
 for(int J=0;J<4;++J)D.Highlight(F->Pointer,SpellDesk::Sigil(J));
 for(auto Area:{SpellDesk::Select,SpellDesk::Remove,SpellDesk::Back})D.Highlight(F->Pointer,Area);
}
