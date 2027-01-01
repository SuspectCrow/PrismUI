#pragma once

#include "CoreMinimal.h"
#include "Blueprint/DragDropOperation.h"
#include "PrismItemDrag.generated.h"

class UPrismTileView;

/**
 * An item on its way from one Prism Tile View to another place, in the same view or in another one: what it is, where it
 * comes from and the place it is over. The same object for the mouse, the keys and a gamepad. The views' events hand it to
 * the game, which answers with Refuse; Prism itself never moves an item between lists.
 *
 * A Blueprint of this class, set as the view's Drag Drop Operation Class, can carry values of its own.
 */
UCLASS(BlueprintType, Blueprintable, meta = (DisplayName = "Prism Item Drag"))
class PRISMUI_API UPrismItemDrag : public UDragDropOperation
{
	GENERATED_BODY()

public:
	/** The item that is carried. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	UObject* GetItem() const { return Payload; }

	/** The view it was picked up in. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	UPrismTileView* GetSourceView() const;

	/** The item of the place it is over, which may be an empty place of the game. None while it is over no place. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	UObject* GetTargetItem() const { return TargetItem; }

	/** The view of the place it is over. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	UPrismTileView* GetTargetView() const;

	/**
	 * Says no: in On Can Pick Up the item stays where it is, in On Can Drop it cannot be put there.
	 *
	 * @param Reason  Shown beside the place the item cannot be put in. Empty shows only the refused look.
	 */
	UFUNCTION(BlueprintCallable, Category = "Prism UI|Item Drag")
	void Refuse(const FText& Reason);

	/** Whether the game said no to the place the item is over. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	bool IsRefused() const { return bRefused; }

	/** Why the place was refused. */
	UFUNCTION(BlueprintPure, Category = "Prism UI|Item Drag")
	const FText& GetReason() const { return Reason; }

	//~ UDragDropOperation
	virtual void Drop_Implementation(const FPointerEvent& PointerEvent) override;
	virtual void DragCancelled_Implementation(const FPointerEvent& PointerEvent) override;

private:
	friend class FPrismItemCarry;

	TWeakObjectPtr<UPrismTileView> SourceView;
	TWeakObjectPtr<UPrismTileView> TargetView;

	UPROPERTY(Transient)
	TObjectPtr<UObject> TargetItem;

	FText Reason;
	bool bRefused = false;
};
