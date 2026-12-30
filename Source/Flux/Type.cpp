#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"

static UFont* FluxFace(){
 static TWeakObjectPtr<UFont> Face;
 if(!Face.IsValid())Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
 return Face.IsValid()?Face.Get():GEngine->GetLargeFont();
}
float FluxTextWidth(const FString& Text,float Size){
 if(Text.IsEmpty()||!GEngine)return 0;
 UFont* Font=FluxFace();
 if(!Font)return 0;
 return Font->GetStringSize(*Text)*Size/FMath::Max(Font->GetMaxCharHeight(),1.f);
}
void FluxText(UCanvas* Canvas,const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Center){
 if(!Canvas||Text.IsEmpty())return;
 UFont* Font=FluxFace();
 FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X),FMath::RoundToFloat(Y)),FText::FromString(Text),Font,Color);
 float K=Size/FMath::Max(Font->GetMaxCharHeight(),1.f);
 Item.Scale=FVector2D(K,K);Item.bCentreX=Center;
 Canvas->DrawItem(Item);
}
