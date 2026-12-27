#pragma once

#include "CoreMinimal.h"

class IPropertyHandle;

/**
 * Writes a property while the mouse drags a value: every step shows at once, and the whole drag is one undo step.
 * Several properties, such as the left and right of a padding, get the same value together.
 */
class FPrismDragEdit
{
public:
	explicit FPrismDragEdit(TSharedRef<IPropertyHandle> InHandle);
	FPrismDragEdit(TArray<TSharedRef<IPropertyHandle>> InHandles, FText InName);
	/** Ends a drag its owner did not live to end. */
	~FPrismDragEdit();
	UE_NONCOPYABLE(FPrismDragEdit)

	void Begin();
	/** The value as text. Outside a drag it is an undo step of its own, or nothing when the property has it already. */
	void Set(const FString& Value);
	void End();

	/** The first property. */
	const TSharedRef<IPropertyHandle>& GetHandle() const { return Handles[0]; }

private:
	FText GetTitle() const;

	TArray<TSharedRef<IPropertyHandle>> Handles;
	/** What the undo step says was edited. */
	FText Name;
	/** The last value of the drag. Empty: nothing was set yet. */
	FString LastValue;
	bool bDragging = false;
};
