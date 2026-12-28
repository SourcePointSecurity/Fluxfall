#include "Type.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"

void FluxText(UCanvas* Canvas,const FString& Text,float X,float Y,float Size,FLinearColor Color,bool Center){
 if(!Canvas||Text.IsEmpty())return;
 static TWeakObjectPtr<UFont> Face;
 if(!Face.IsValid())Face=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField"));
 UFont* Font=Face.IsValid()?Face.Get():GEngine->GetLargeFont();
 FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X),FMath::RoundToFloat(Y)),FText::FromString(Text),Font,Color);
 float K=Size/FMath::Max(Font->GetMaxCharHeight(),1.f);
 Item.Scale=FVector2D(K,K);Item.bCentreX=Center;
 Canvas->DrawItem(Item);
}
