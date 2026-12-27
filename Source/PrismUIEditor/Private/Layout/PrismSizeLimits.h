#pragma once

#include "Core/PrismTypes.h"
#include "CoreMinimal.h"

class IPropertyHandle;

enum class EPrismSizeLimit : uint8
{
	Width,
	Height,
	MinWidth,
	MinHeight,
	MaxWidth,
	MaxHeight,
	/** Width divided by height. */
	Ratio
};

/**
 * A Prism size as the Details rows edit it: a limit is a number or off, in place of a check box and a number. The struct is
 * written whole, because the panel has no property for a check box it shows inside another row. Each change is one undo step.
 */
class FPrismSizeLimits
{
public:
	/** Null when the property is not an FPrismSizeConstraints. */
	static TSharedPtr<FPrismSizeLimits> Make(const TSharedRef<IPropertyHandle>& Struct);

	/** Unset while only some of the selected objects have the limit. */
	TOptional<bool> IsOn(EPrismSizeLimit Limit) const;
	/** False only when no selected object has it. */
	bool IsOnAnywhere(EPrismSizeLimit Limit) const;
	/** Unset while it is off or differs. */
	TOptional<float> GetNumber(EPrismSizeLimit Limit) const;

	/** Turns the limit on. With a locked ratio the other side follows, so its own fixed size goes. */
	void Set(EPrismSizeLimit Limit, float Number);
	/** Turns the limit on at the size each widget has on screen now, so that nothing jumps. */
	void SetToShown(EPrismSizeLimit Limit);
	void Clear(TConstArrayView<EPrismSizeLimit> Limits);

	/** Locks the proportions each widget has now, or lets them go. */
	void ToggleRatio();

	bool CanEdit() const;

	/** Between these, Set shows each number at once, and all of them are one undo step. */
	void BeginDrag();
	void EndDrag();

	explicit FPrismSizeLimits(TSharedRef<IPropertyHandle> InStruct);
	~FPrismSizeLimits();
	UE_NONCOPYABLE(FPrismSizeLimits)

private:
	/** The values of the selected objects. */
	TArray<const FPrismSizeConstraints*> Read() const;

	/** Changes a copy of each object's value and writes those that differ. */
	void Edit(const FText& Title, TFunctionRef<void(FPrismSizeConstraints&, const UObject*)> Change);

	TSharedRef<IPropertyHandle> Struct;
	bool bDragging = false;
};
