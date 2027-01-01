#pragma once

#include "CoreMinimal.h"
#include "Core/PrismTypes.h"
#include "Styles/PrismStyleAsset.h"
#include "PrismDragStyle.generated.h"

class UPrismTooltipStyle;

/** The design of an item that is carried out of a Prism Tile View, and of the places it is carried over. */
USTRUCT(BlueprintType)
struct PRISMUI_API FPrismDragLook
{
	GENERATED_BODY()

	FPrismDragLook();

	/** What lies under the carried item: its shadow, and a fill for an entry that has none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carried Item")
	FPrismShapeAppearance Carried;

	/** Size of the carried item, as a share of its tile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carried Item", meta = (ClampMin = "0.1", UIMax = "1.5"))
	float CarriedScale = 1.08f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carried Item", meta = (ClampMin = "0", ClampMax = "1"))
	float CarriedOpacity = 1.f;

	/** With keys or a gamepad, how far the carried item is held off the place it is over, as a share of the tile, so the place shows. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Carried Item")
	FVector2D CarriedOffset = FVector2D(-0.16, -0.22);

	/** Opacity of the tile the item was taken from, until it is put down. 0 hides it, 1 leaves it as it is. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Places", meta = (ClampMin = "0", ClampMax = "1"))
	float SourceOpacity = 0.4f;

	/** Drawn over the place the item can be put in. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Places")
	FPrismShapeAppearance Allowed;

	/** Drawn over a place the game refuses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Places")
	FPrismShapeAppearance Refused;

	/** The design of the tooltip that says why a place is refused. Empty: the built-in Prism Tooltip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reason")
	TObjectPtr<UPrismTooltipStyle> TooltipStyle;

	/** A tooltip design the theme has by this name. None, or a name the theme does not have: the theme's Tooltip.Default, or else the built-in design. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Reason", meta = (EditCondition = "TooltipStyle == nullptr", GetOptions = "PrismUI.PrismThemeLibrary.GetTooltipStyleOptions"))
	FName TooltipStyleName;

	/** An item is picked up. None is silent, as for each of these. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName PickUpSound = TEXT("Sound.Toggle");

	/** It is put down. A sound the game plays in On Item Dropped is heard in its place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName DropSound = TEXT("Sound.Click");

	/** The player tries to put it in a refused place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName RefuseSound = TEXT("Sound.Error");

	/** The player gives up, or puts it back where it was. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sounds", meta = (GetOptions = "PrismUI.PrismThemeLibrary.GetSoundTokenOptions"))
	FName CancelSound = TEXT("Sound.Back");
};

/** A shared design for carrying items: assign it to many Prism Tile Views and edit it once. */
UCLASS(BlueprintType, meta = (DisplayName = "Prism Drag Style"))
class PRISMUI_API UPrismDragStyle : public UPrismStyleAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Style", meta = (ShowOnlyInnerProperties))
	FPrismDragLook Look;
};
