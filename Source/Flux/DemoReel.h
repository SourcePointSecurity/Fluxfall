#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
class UTexture2D;
class AFluxHUD;
class APlayerController;
class AField;
class UCanvas;

// A single muted inspection surface shared by the class, spell, companion
// and crew desks. Replays contain pixels only. They can't run game code.
struct FReel
{
 static constexpr uint32 Tag=0x314C5246u;
 static constexpr uint32 Marked=0x324C5246u;
 static constexpr int Limit=140;
 static FName Foe(int Id){return FName(*FString::Printf(TEXT("foe%02d"),Id));}
 static FName Hero(int Id){return FName(*FString::Printf(TEXT("pilot%02d"),Id));}
 static FName Signature(int Id){return FName(*FString::Printf(TEXT("power%02d"),Id));}
 static FName Skill(int Id,int N){return FName(*FString::Printf(TEXT("skill%03d"),18*Id+N));}
 static FName Echo(int Id,int Col,int Step){return FName(*FString::Printf(TEXT("echo%03d"),15*Id+3*Step+Col));}
 static FName Form(int Id,int C,int Mode){return FName(*FString::Printf(TEXT("form%03d"),Id*6+2*C+Mode-1));}
 static FName Path(int Id,int C){return FName(*FString::Printf(TEXT("path%02d"),3*Id+C));}
 static FName Spell(int Id){return FName(*FString::Printf(TEXT("spell%02d"),Id));}
 static FName Pet(int Id){return FName(*FString::Printf(TEXT("pet%02d"),Id));}
 static FName Edge(int Id){return FName(*FString::Printf(TEXT("edge%02d"),Id));}
 static FName Gun(int Id){return FName(*FString::Printf(TEXT("gun%02d"),Id));}
 bool Active=false,Paused=false,Freeze=false;
 // Playback preferences apply only to the large player. Drag and stick
 // gates belong to a single open clip and are thrown away on a switch.
 bool SeekReady=false,Dragging=false;
 uint8 SpeedStep=0;
 float PlayRate()const{return SpeedStep==1?.5f:SpeedStep==2?.25f:1.f;}
 FName Chosen;
 FString Heading,Hint;
 // Clip selection is intentionally separate from the draft and its cursor.
 int32 ClipNode=INDEX_NONE;
 TArray<FString> HintLines;
 mutable FName Playing;
 mutable float Cursor=0,Stamp=0;
 mutable int32 Rate=0,W=0,H=0,Frame=-1,Cue=-1,Installs=0,Decoded=0;
 mutable TArray<int32> Offsets;
 mutable TArray<uint8> Data;
 mutable TStrongObjectPtr<UTexture2D> Surface;
 // Keep the last other resolution while toggling between panel and theatre.
 mutable TStrongObjectPtr<UTexture2D> AlternateSurface;
 int Count()const{return FMath::Max(0,Offsets.Num()-1);}
 // The first fully resolved frame follows the cue. All playback controls
 // and the gold mark use the same inclusive first-to-last timeline.
 int EffectFrame()const{return Cue<0?Count()/3:FMath::Clamp(Cue+1,0,FMath::Max(0,Count()-1));}
 float PositionOf(int Index)const{return float(Index)/FMath::Max(1,Count()-1);}
 float EffectX()const{return 107.f+845.f*PositionOf(EffectFrame());}
 int FrameAt(float X)const{return FMath::RoundToInt(FMath::Clamp((X-107.f)/845.f,0.f,1.f)*FMath::Max(0,Count()-1));}
 bool Load(FName Key)const;
 bool Decode(int Index)const;
 void Open(AField& F,FName Key,FString Title,FString Help,int32 Node=INDEX_NONE);
 void Input(AField& F,APlayerController& PC);
 bool Draw(AFluxHUD& HUD,UCanvas& Canvas,const AField& F,FName Key,float X,float Y,float Width)const;
 void Large(AFluxHUD& HUD,UCanvas& Canvas,const AField& F)const;
 void Reset();
#if !UE_BUILD_SHIPPING
 static void Capture(AField& F,FName Key,float Time,int Frames=48,int FPS=18,bool Mark=false);
 static bool Filming();
#endif
};
