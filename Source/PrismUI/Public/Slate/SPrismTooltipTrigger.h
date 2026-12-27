#pragma once

#include "CoreMinimal.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

DECLARE_DELEGATE_OneParam(FOnPrismTooltipTriggerHoverChanged, bool);
DECLARE_DELEGATE_TwoParams(FOnPrismTooltipTriggerFocusChanged, bool, EFocusCause);

/**
 * Wraps a widget and reports when the pointer is over it and when focus is inside it.
 *
 * It draws nothing and handles no input: every event it sees is left unhandled, so the content and the widgets above
 * get it as before. It has to be hit-testable to be told about the pointer at all, which means its whole rectangle
 * counts as "over the content", gaps between children included.
 */
class PRISMUI_API SPrismTooltipTrigger : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPrismTooltipTrigger)
	{
	}
		SLATE_DEFAULT_SLOT(FArguments, Content)
		SLATE_EVENT(FOnPrismTooltipTriggerHoverChanged, OnHoverChanged)
		/** Focus moved into the content, out of it or inside it: whether it is inside now, and what moved it. */
		SLATE_EVENT(FOnPrismTooltipTriggerFocusChanged, OnFocusChanged)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	void SetContent(const TSharedRef<SWidget>& InContent);

	//~ SWidget
	virtual void OnMouseEnter(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual void OnMouseLeave(const FPointerEvent& MouseEvent) override;
	virtual void OnFocusChanging(const FWeakWidgetPath& PreviousFocusPath, const FWidgetPath& NewWidgetPath, const FFocusEvent& InFocusEvent) override;

private:
	FOnPrismTooltipTriggerHoverChanged OnHoverChanged;
	FOnPrismTooltipTriggerFocusChanged OnFocusChanged;
};
