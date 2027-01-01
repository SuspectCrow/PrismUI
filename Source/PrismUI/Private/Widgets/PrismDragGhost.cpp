#include "Widgets/PrismDragGhost.h"

#include "Blueprint/WidgetTree.h"
#include "GameFramework/PlayerController.h"
#include "Styles/PrismDragStyle.h"
#include "Widgets/PrismNativeTree.h"
#include "Widgets/PrismShape.h"

namespace PrismDragGhostPrivate
{
	/** Above dialogs, menus and notifications, below Prism tooltips (10000 by default), which say why a place is refused. */
	constexpr int32 ZOrder = 9500;
}

void UPrismDragGhostView::Show(TSubclassOf<UUserWidget> InEntryClass, UObject& Item, FVector2D TileSize)
{
	EntryWidgetClass = InEntryClass;
	SetEntryWidth(static_cast<float>(TileSize.X));
	SetEntryHeight(static_cast<float>(TileSize.Y));
	SetListItems(TArray<UObject*>{ &Item });
	// The same item as the last time may have changed since.
	RegenerateAllEntries();
	// One tile of exactly this size: a bar could only come from rounding.
	SetScrollbarVisibility(ESlateVisibility::Collapsed);
}

bool UPrismDragGhost::Initialize()
{
	if (PrismNativeTree::CreateIfNative(*this))
	{
		Panel = WidgetTree->ConstructWidget<UPrismShape>(UPrismShape::StaticClass(), TEXT("Panel"));
		Panel->SetContentAlignment(HAlign_Fill, VAlign_Fill);
		View = WidgetTree->ConstructWidget<UPrismDragGhostView>(UPrismDragGhostView::StaticClass(), TEXT("View"));
		Panel->SetContent(View);
		WidgetTree->RootWidget = Panel;
	}
	return Super::Initialize();
}

UPrismDragGhost* UPrismDragGhost::Show(UPrismDragGhost* Reused, UWidget& Owner, TSubclassOf<UUserWidget> EntryClass, UObject& Item, FVector2D TileSize, const FPrismDragLook& Look)
{
	UPrismDragGhost* Ghost = Reused;
	if (!Ghost)
	{
		APlayerController* Player = Owner.GetOwningPlayer();
		Ghost = Player ? CreateWidget<UPrismDragGhost>(Player, StaticClass()) : CreateWidget<UPrismDragGhost>(Owner.GetWorld(), StaticClass());
		if (!Ghost)
		{
			return nullptr;
		}
		// Something to look at: the pointer goes through it, to the places below.
		Ghost->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	Ghost->ThemeParent = &Owner;
	Ghost->Panel->SetAppearance(Look.Carried);
	FPrismSizeConstraints Size;
	Size.bOverrideWidth = true;
	Size.Width = TileSize.X;
	Size.bOverrideHeight = true;
	Size.Height = TileSize.Y;
	Ghost->Panel->SetSizeConstraints(Size);
	Ghost->SetRenderScale(FVector2D(Look.CarriedScale));
	Ghost->SetRenderOpacity(Look.CarriedOpacity);
	Ghost->View->Show(EntryClass, Item, TileSize);
	// Every time: the engine forgets it with the widget's place on the viewport.
	Ghost->SetAlignmentInViewport(FVector2D(0.5, 0.5));
	Ghost->AddToViewport(PrismDragGhostPrivate::ZOrder);
	return Ghost;
}

void UPrismDragGhost::MoveTo(FVector2D Centre)
{
	SetPositionInViewport(Centre, /*bRemoveDPIScale*/ false);
}
