#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CommonTileView.h"
#include "Core/PrismThemeRegistry.h"
#include "PrismDragGhost.generated.h"

class UPrismShape;
struct FPrismDragLook;

/**
 * A view of one item, which makes the entry of a carried item. An entry asks the list it is in for its item (Get List Item),
 * so one outside of every list would show nothing.
 */
UCLASS(Transient, NotBlueprintable, HideDropdown)
class UPrismDragGhostView : public UCommonTileView
{
	GENERATED_BODY()

public:
	void Show(TSubclassOf<UUserWidget> InEntryClass, UObject& Item, FVector2D TileSize);
};

/** The carried item as the player sees it: an entry of its own, over the screen. Kept by the view for the next time. */
UCLASS(Transient, NotBlueprintable, HideDropdown)
class UPrismDragGhost : public UUserWidget, public IPrismThemedWidget
{
	GENERATED_BODY()

public:
	/** Puts the item on the screen, as big as its tile. Owner is the view it comes from: its player, world and theme. */
	static UPrismDragGhost* Show(UPrismDragGhost* Reused, UWidget& Owner, TSubclassOf<UUserWidget> EntryClass, UObject& Item, FVector2D TileSize, const FPrismDragLook& Look);

	/** Moves its centre, in viewport units. */
	void MoveTo(FVector2D Centre);

	//~ UUserWidget
	virtual bool Initialize() override;

	//~ IPrismThemedWidget
	virtual const UWidget* GetThemeParent() const override { return ThemeParent.Get(); }
	virtual void HandleThemeChanged() override {}

private:
	UPROPERTY(Transient)
	TObjectPtr<UPrismShape> Panel;

	UPROPERTY(Transient)
	TObjectPtr<UPrismDragGhostView> View;

	TWeakObjectPtr<const UWidget> ThemeParent;
};
